#include <algorithm>
#include "mealie_recipe_browser.h"
#include "mealie_style.h"
#include "esphome/core/log.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>

namespace esphome::mealie_recipe_browser {
static const char *const TAG = "mealie_recipe_browser";
namespace ui = tessera::ui;
namespace st = style;

static void format_compact_duration(uint32_t seconds, MealieRecipeBrowser *plugin,
                                    char *out, size_t out_size) {
  if (seconds == 0) {
    snprintf(out, out_size, "–");
    return;
  }
  const uint32_t days = seconds / 86400;
  const uint32_t hours = (seconds % 86400) / 3600;
  const uint32_t minutes = (seconds % 3600 + 59) / 60;
  if (days > 0 && hours > 0)
    snprintf(out, out_size, "%lu %s %lu %s", static_cast<unsigned long>(days), plugin->text("day_short"),
             static_cast<unsigned long>(hours), plugin->text("hour_short"));
  else if (days > 0)
    snprintf(out, out_size, "%lu %s", static_cast<unsigned long>(days), plugin->text("day_short"));
  else if (hours > 0 && minutes > 0)
    snprintf(out, out_size, "%lu %s %lu %s", static_cast<unsigned long>(hours), plugin->text("hour_short"),
             static_cast<unsigned long>(minutes), plugin->text("minute_short"));
  else if (hours > 0)
    snprintf(out, out_size, "%lu %s", static_cast<unsigned long>(hours), plugin->text("hour_short"));
  else
    snprintf(out, out_size, "%lu %s", static_cast<unsigned long>(minutes), plugin->text("minute_short"));
}

static void open_browser_card(MealieRecipeBrowser *plugin, int tile) {
  tessera::open_card(plugin->plugin_id(), "browser", "", tile, "");
}

// Tessera's fonts hold a fixed set of glyphs (packages/core.yaml); anything else is drawn as a box.
// Write vulgar fractions out, turn no-break spaces into spaces and drop characters the font lacks.
static std::string printable(const std::string &in) {
  static const struct { const char *from, *to; } words[] = {
      {"\xC2\xBD", "1/2"}, {"\xC2\xBC", "1/4"}, {"\xC2\xBE", "3/4"},
      {"\xE2\x85\x93", "1/3"}, {"\xE2\x85\x94", "2/3"}, {"\xE2\x85\x95", "1/5"}, {"\xE2\x85\x96", "2/5"},
      {"\xE2\x85\x97", "3/5"}, {"\xE2\x85\x98", "4/5"}, {"\xE2\x85\x99", "1/6"}, {"\xE2\x85\x9A", "5/6"},
      {"\xE2\x85\x9B", "1/8"}, {"\xE2\x85\x9C", "3/8"}, {"\xE2\x85\x9D", "5/8"}, {"\xE2\x85\x9E", "7/8"},
      {"\xC2\xA0", " "}, {"\xE2\x80\xAF", " "}, {"\xE2\x80\x89", " "}};
  std::string out;
  for (size_t i = 0; i < in.size();) {
    const unsigned char lead = static_cast<unsigned char>(in[i]);
    const size_t len = lead < 0x80 ? 1 : lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    const std::string ch = in.substr(i, len);
    i += len;
    bool replaced = false;
    for (const auto &w : words)
      if (ch == w.from) { out += w.to; replaced = true; break; }
    if (replaced) continue;
    if (ch == "\n" || ui::covers(ch, tessera::Font::BODY)) out += ch;
  }
  return out;
}

class RecipeBrowserTile : public tessera::Tile {
 public:
  explicit RecipeBrowserTile(MealieRecipeBrowser *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    tile_ = c.tile;
    const char *alexa_speaker = c.options["alexa_speaker"] | "";
    plugin_->alexa_speaker_entity_ = alexa_speaker ? alexa_speaker : "";
    plugin_->cooking_mode_entity_ = c.entity ? c.entity : "";
    std::vector<std::string> configured_exclusions;
    for (JsonVariantConst value : c.options["exclude_categories"].as<JsonArrayConst>()) {
      const char *name = value | "";
      if (name && *name) configured_exclusions.emplace_back(name);
    }
    if (configured_exclusions != plugin_->excluded_categories_) {
      plugin_->excluded_categories_ = std::move(configured_exclusions);
      plugin_->recipes_.clear();
      plugin_->total_recipes_ = 0;
      plugin_->total_pages_ = 1;
      plugin_->current_page_ = 1;
      plugin_->loaded_at_ = 0;
      plugin_->status_ = "not_loaded";
    }
    const int title_h = ui::line_height(st::LIST_TITLE_FONT);
    title_ = ui::label(c.parent, st::LIST_TITLE_FONT, st::LIST_TITLE_COLOR);
    ui::set_text(title_, plugin_->text("screen_title"));
    lv_obj_set_pos(title_, 0, (c.height - title_h) / 2);
    lv_obj_set_size(title_, c.width, title_h);
    lv_obj_set_style_text_align(title_, LV_TEXT_ALIGN_CENTER, 0);
  }

  void on_state(JsonObjectConst data) override {
    const char *state = data["state"] | "";
    const bool known = strcmp(state, "on") == 0 || strcmp(state, "off") == 0;
    plugin_->cooking_mode_available_ = !plugin_->cooking_mode_entity_.empty() && known;
    plugin_->cooking_mode_on_ = known && strcmp(state, "on") == 0;
  }

  void on_theme() override {
    ui::set_color(title_, st::LIST_TITLE_COLOR);
  }

  void on_tap() override {
    open_browser_card(plugin_, tile_);
  }

 private:
  MealieRecipeBrowser *plugin_;
  lv_obj_t *title_ = nullptr;
  int tile_ = -1;
};

class RecipeBrowserCard : public tessera::Card {
 public:
  explicit RecipeBrowserCard(MealieRecipeBrowser *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override {
    width_ = c.width;
    height_ = c.height;
    tile_ = c.tile;
    parent_ = c.parent;

    // Render the title inside the card; keep the native Tessera header title empty.
    screen_title_ = ui::label(c.parent, st::LIST_TITLE_FONT, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(screen_title_, 0, ui::px(st::CATEGORY_TOP_OFFSET_PX));
    category_x_ = width_ - width_ * 20 / 100;
    category_width_ = width_ * 20 / 100;
    category_height_ = ui::px(CATEGORY_BUTTON_HEIGHT_PX);
    const int header_gap = ui::px(st::LIST_TOP_GAP_PX);
    const int title_height = ui::line_height(st::LIST_TITLE_FONT);
    lv_obj_set_size(screen_title_, std::max(0, category_x_ - ui::px(16)), title_height);
    ui::set_text(screen_title_, plugin_->text("screen_title"));
    category_box_ = lv_obj_create(c.parent);
    lv_obj_set_pos(category_box_, category_x_, ui::px(st::CATEGORY_TOP_OFFSET_PX));
    lv_obj_set_size(category_box_, category_width_, category_height_);
    lv_obj_set_style_radius(category_box_, ui::px(st::CARD_RADIUS_PX), 0);
    lv_obj_set_style_bg_color(category_box_, ui::color(st::CARD_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(category_box_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(category_box_, st::CARD_BORDER_WIDTH, 0);
    lv_obj_set_style_border_color(category_box_, ui::color(st::CARD_BORDER_COLOR), 0);
    lv_obj_set_style_pad_all(category_box_, ui::px(6), 0);
    lv_obj_clear_flag(category_box_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(category_box_, LV_OBJ_FLAG_CLICKABLE);

    category_label_ = ui::label(category_box_, tessera::Font::BODY_LARGE, theme::INK);
    lv_obj_set_pos(category_label_, 0, ui::px(3));
    lv_obj_set_size(category_label_, category_width_ - ui::px(12), category_height_);
    lv_obj_set_style_pad_all(category_label_, 0, 0);
    lv_label_set_long_mode(category_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(category_label_, LV_TEXT_ALIGN_CENTER, 0);
    ui::set_text(category_label_, plugin_->active_category_name_.empty()
        ? plugin_->text("category_filter") : plugin_->active_category_name_.c_str());

    footer_height_ = ui::px(FOOTER_HEIGHT_PX);
    footer_y_ = height_ - footer_height_;
    // Start the recipe grid below the complete header row, including its top inset.
    // The title and category selector share one row and never overlap each other or the grid.
    list_top_ = ui::px(st::CATEGORY_TOP_OFFSET_PX) +
        std::max(title_height, category_height_) + header_gap;
    list_ = lv_obj_create(c.parent);
    lv_obj_set_pos(list_, 0, list_top_);
    lv_obj_set_size(list_, width_, footer_y_ - list_top_);
    lv_obj_set_style_bg_opa(list_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(list_, 0, 0);
    lv_obj_set_style_pad_all(list_, 0, 0);
    lv_obj_set_style_pad_row(list_, ui::px(st::CARD_GAP_PX), 0);
    lv_obj_set_style_pad_column(list_, ui::px(st::CARD_GAP_PX), 0);
    lv_obj_set_scrollbar_mode(list_, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(list_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(list_, LV_OBJ_FLAG_CLICKABLE);

    content_ = lv_obj_create(list_);
    lv_obj_set_pos(content_, 0, 0);
    lv_obj_set_size(content_, width_, footer_y_ - list_top_);
    lv_obj_set_style_bg_opa(content_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content_, 0, 0);
    lv_obj_set_style_pad_all(content_, 0, 0);
    lv_obj_clear_flag(content_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(content_, LV_OBJ_FLAG_CLICKABLE);

    const int gap = ui::px(st::CARD_GAP_PX);
    const int cols = st::CARD_COLUMNS;
    card_width_ = (width_ - (cols - 1) * gap) / cols;
    card_height_ = ui::px(st::CARD_HEIGHT_PX);
    for (size_t i = 0; i < MAX_VISIBLE_RECIPES; ++i) {
      cards_[i].panel = lv_obj_create(content_);
      lv_obj_set_size(cards_[i].panel, card_width_, card_height_);
      lv_obj_set_pos(cards_[i].panel, (static_cast<int>(i) % cols) * (card_width_ + gap),
                     (static_cast<int>(i) / cols) * (card_height_ + gap));
      lv_obj_set_style_radius(cards_[i].panel, ui::px(st::CARD_RADIUS_PX), 0);
      lv_obj_set_style_bg_opa(cards_[i].panel, LV_OPA_COVER, 0);
      lv_obj_set_style_border_width(cards_[i].panel, st::CARD_BORDER_WIDTH, 0);
      lv_obj_set_style_pad_all(cards_[i].panel, ui::px(st::CARD_PADDING_PX), 0);
      lv_obj_clear_flag(cards_[i].panel, LV_OBJ_FLAG_SCROLLABLE);
      lv_obj_remove_flag(cards_[i].panel, LV_OBJ_FLAG_CLICKABLE);

      cards_[i].name = ui::label(cards_[i].panel, st::CARD_NAME_FONT, st::CARD_NAME_COLOR);
      lv_obj_set_pos(cards_[i].name, 0, 0);
      lv_obj_set_size(cards_[i].name, card_width_ - 2 * ui::px(st::CARD_PADDING_PX),
                      ui::px(st::CARD_NAME_HEIGHT_PX));
      lv_label_set_long_mode(cards_[i].name, LV_LABEL_LONG_WRAP);

      const int meta_width = (card_width_ - 2 * ui::px(st::CARD_PADDING_PX) - ui::px(st::CARD_META_COLUMN_GAP_PX)) / 2;
      cards_[i].prep_meta = ui::label(cards_[i].panel, st::CARD_META_FONT, st::CARD_META_COLOR);
      lv_obj_set_pos(cards_[i].prep_meta, 0, ui::px(st::CARD_META_Y_PX));
      lv_obj_set_size(cards_[i].prep_meta, meta_width, ui::px(st::CARD_META_HEIGHT_PX));
      cards_[i].total_meta = ui::label(cards_[i].panel, st::CARD_META_FONT, st::CARD_META_COLOR);
      lv_obj_set_pos(cards_[i].total_meta, meta_width + ui::px(st::CARD_META_COLUMN_GAP_PX),
                     ui::px(st::CARD_META_Y_PX));
      lv_obj_set_size(cards_[i].total_meta, meta_width, ui::px(st::CARD_META_HEIGHT_PX));
      lv_obj_set_style_text_align(cards_[i].total_meta, LV_TEXT_ALIGN_RIGHT, 0);

      apply_card_colors(cards_[i]);
    }

    const int nav_size = ui::px(st::NAV_BUTTON_SIZE_PX);
    const int nav_width = nav_size * 3;
    const int nav_height = nav_size;  // 60 px: fit completely inside the footer
    const int nav_y = footer_y_ + (footer_height_ - nav_height) / 2;
    previous_x_ = ui::px(st::NAV_BUTTON_INSET_PX);
    next_x_ = width_ - ui::px(st::NAV_BUTTON_INSET_PX) - nav_width;
    previous_ = lv_obj_create(c.parent);
    lv_obj_set_pos(previous_, previous_x_, nav_y);
    lv_obj_set_size(previous_, nav_width, nav_height);
    style_nav_button(previous_);
    previous_icon_ = lv_line_create(previous_);
    lv_obj_set_pos(previous_icon_, (nav_width - nav_size) / 2, (nav_height - nav_size) / 2);
    lv_obj_set_size(previous_icon_, nav_size, nav_size);
    lv_line_set_points(previous_icon_, previous_points_, 3);
    style_nav_icon(previous_icon_);

    const int center_width = width_ - 2 * (nav_width + ui::px(st::NAV_BUTTON_INSET_PX));
    const int page_line_h = ui::line_height(st::LIST_STATUS_FONT);
    const int count_line_h = ui::line_height(tessera::Font::BODY_LARGE);
    const int status_block_h = page_line_h + count_line_h;
    const int status_y = nav_y + (nav_height - status_block_h) / 2;
    page_status_ = ui::label(c.parent, st::LIST_STATUS_FONT, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(page_status_, nav_width + ui::px(st::NAV_BUTTON_INSET_PX), status_y);
    lv_obj_set_size(page_status_, center_width, page_line_h);
    lv_obj_set_style_text_align(page_status_, LV_TEXT_ALIGN_CENTER, 0);
    count_label_ = ui::label(c.parent, tessera::Font::BODY_LARGE, theme::INK);
    lv_obj_set_pos(count_label_, nav_width + ui::px(st::NAV_BUTTON_INSET_PX),
                   status_y + page_line_h);
    lv_obj_set_size(count_label_, center_width, count_line_h);
    lv_obj_set_style_text_align(count_label_, LV_TEXT_ALIGN_CENTER, 0);

    next_ = lv_obj_create(c.parent);
    lv_obj_set_pos(next_, next_x_, nav_y);
    lv_obj_set_size(next_, nav_width, nav_height);
    style_nav_button(next_);
    next_icon_ = lv_line_create(next_);
    lv_obj_set_pos(next_icon_, (nav_width - nav_size) / 2, (nav_height - nav_size) / 2);
    lv_obj_set_size(next_icon_, nav_size, nav_size);
    lv_line_set_points(next_icon_, next_points_, 3);
    style_nav_icon(next_icon_);

    update_cards();
    plugin_->ensure_loaded();
  }

  void on_tick(uint32_t) override { update_cards(); }

  void on_theme() override {
    ui::set_color(screen_title_, st::LIST_TITLE_COLOR);
    ui::set_color(category_label_, theme::INK);
    if (category_box_) {
      lv_obj_set_style_bg_color(category_box_, ui::color(st::CARD_BG_COLOR), 0);
      lv_obj_set_style_border_color(category_box_, ui::color(st::CARD_BORDER_COLOR), 0);
    }
    ui::set_color(page_status_, st::LIST_TITLE_COLOR);
    ui::set_color(count_label_, theme::INK);
    style_nav_button(previous_);
    style_nav_button(next_);
    style_nav_icon(previous_icon_);
    style_nav_icon(next_icon_);
    for (auto &card : cards_) {
      apply_card_colors(card);
    }
  }

  void on_tap() override {
    const tessera::Point p = tessera::tap_point();
    if (p.x < 0 || p.y < 0) {
      ESP_LOGW(TAG, "Tap without valid card coordinates");
      return;
    }
    // The category box in the upper-right header opens the dynamic category selector.
    const int category_top = ui::px(st::CATEGORY_TOP_OFFSET_PX);
    if (p.y >= category_top && p.y < category_top + category_height_ &&
        p.x >= category_x_ && p.x < category_x_ + category_width_) {
      tessera::open_card(plugin_->plugin_id(), "categories", "", tile_, "");
      return;
    }
    // tap_point() is relative to the card's drawing area.
    const int nav_size = ui::px(st::NAV_BUTTON_SIZE_PX);
    const int nav_width = nav_size * 3;
    const int nav_height = nav_size;  // 60 px: fit completely inside the footer
    const int nav_y = footer_y_ + (footer_height_ - nav_height) / 2;
    ESP_LOGI(TAG,
             "Tap geometry: card=(%d,%d) tile_size=%dx%d footer_y=%d footer_h=%d "
             "prev=[%d..%d,%d..%d] next=[%d..%d,%d..%d] page=%u/%u",
             p.x, p.y, width_, height_, footer_y_, footer_height_,
             previous_x_, previous_x_ + nav_width, nav_y, nav_y + nav_height,
             next_x_, next_x_ + nav_width, nav_y, nav_y + nav_height,
             static_cast<unsigned>(plugin_->current_page_),
             static_cast<unsigned>(plugin_->total_pages_));
    if (plugin_->current_page_ > 1 &&
        p.x >= previous_x_ && p.x < previous_x_ + nav_width &&
        p.y >= nav_y && p.y < nav_y + nav_height) {
      ESP_LOGI(TAG, "Tap result: PREVIOUS enabled");
      plugin_->load_page(plugin_->current_page_ - 1);
      return;
    }
    if (plugin_->current_page_ < plugin_->total_pages_ &&
        p.x >= next_x_ && p.x < next_x_ + nav_width &&
        p.y >= nav_y && p.y < nav_y + nav_height) {
      ESP_LOGI(TAG, "Tap result: NEXT enabled");
      plugin_->load_page(plugin_->current_page_ + 1);
      return;
    }
    if (p.y >= footer_y_) {
      ESP_LOGI(TAG, "Tap result: FOOTER_MISS at (%d,%d)", p.x, p.y);
      return;
    }

    const auto &recipes = plugin_->recipes();

    const int gap = ui::px(st::CARD_GAP_PX);
    for (size_t i = 0; i < recipes.size() && i < MAX_VISIBLE_RECIPES; ++i) {
      const int card_x = (static_cast<int>(i) % st::CARD_COLUMNS) * (card_width_ + gap);
      const int card_y = list_top_ + (static_cast<int>(i) / st::CARD_COLUMNS) * (card_height_ + gap);
      if (p.x < card_x || p.x >= card_x + card_width_ ||
          p.y < card_y || p.y >= card_y + card_height_) continue;
      ESP_LOGD(TAG, "Recipe tap hit index %u at (%d,%d), card (%d,%d %dx%d)",
               static_cast<unsigned>(i), p.x, p.y, card_x, card_y, card_width_, card_height_);
      if (recipes[i].id.empty()) return;
      plugin_->selected_recipe_id_ = recipes[i].id;
      plugin_->selected_recipe_name_ = recipes[i].name;
      tessera::open_card(plugin_->plugin_id(), "recipe", "", tile_, "");
      return;
    }
    ESP_LOGI(TAG, "Tap result: RECIPE_MISS at card=(%d,%d), list_top=%d card=%dx%d gap=%d",
             p.x, p.y, list_top_, card_width_, card_height_, gap);
  }

 private:
  struct RecipeCard {
    lv_obj_t *panel = nullptr;
    lv_obj_t *name = nullptr;
    lv_obj_t *prep_meta = nullptr;
    lv_obj_t *total_meta = nullptr;
  };

  void style_nav_button(lv_obj_t *button) {
    if (!button) return;
    lv_obj_set_style_radius(button, ui::px(st::NAV_BUTTON_RADIUS_PX), 0);
    lv_obj_set_style_bg_color(button, ui::color(st::CARD_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(button, st::CARD_BORDER_WIDTH, 0);
    lv_obj_set_style_border_color(button, ui::color(st::CARD_BORDER_COLOR), 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
  }

  void style_nav_icon(lv_obj_t *line) {
    if (!line) return;
    lv_obj_set_style_line_width(line, ui::px(st::NAV_ICON_WIDTH_PX), 0);
    lv_obj_set_style_line_color(line, ui::color(st::LIST_TITLE_COLOR), 0);
    lv_obj_set_style_line_rounded(line, true, 0);
  }

  void apply_card_colors(RecipeCard &card) {
  if (!card.panel) return;
  const theme::Role bg_role = st::CARD_USE_ACCENT_BG ? st::CARD_ACCENT_BG_COLOR : st::CARD_BG_COLOR;
  const theme::Role name_role = st::CARD_USE_ACCENT_BG ? st::CARD_ACCENT_NAME_COLOR : st::CARD_NAME_COLOR;
  const theme::Role meta_role = st::CARD_USE_ACCENT_BG ? st::CARD_ACCENT_META_COLOR : st::CARD_META_COLOR;

  lv_obj_set_style_bg_color(card.panel, ui::color(bg_role), 0);
  lv_obj_set_style_border_color(card.panel, ui::color(st::CARD_BORDER_COLOR), 0);
  if (card.name) ui::set_color(card.name, name_role);
  if (card.prep_meta) ui::set_color(card.prep_meta, meta_role);
  if (card.total_meta) ui::set_color(card.total_meta, meta_role);
}

  void update_cards() {
    const auto &recipes = plugin_->recipes();
    for (size_t i = 0; i < MAX_VISIBLE_RECIPES; ++i) {
      if (i >= recipes.size()) {
        lv_obj_add_flag(cards_[i].panel, LV_OBJ_FLAG_HIDDEN);
        continue;
      }
      lv_obj_clear_flag(cards_[i].panel, LV_OBJ_FLAG_HIDDEN);
      ui::set_text(cards_[i].name, recipes[i].name);
      char prep[48];
      char total[48];
      format_compact_duration(recipes[i].prep_seconds, plugin_, prep, sizeof(prep));
      format_compact_duration(recipes[i].total_seconds, plugin_, total, sizeof(total));
      char prep_text[64];
      char total_text[64];
      snprintf(prep_text, sizeof(prep_text), "%s %s", plugin_->text("prep_short"), prep);
      snprintf(total_text, sizeof(total_text), "%s %s", plugin_->text("total_short"), total);
      ui::set_text(cards_[i].prep_meta, recipes[i].prep_seconds > 0 ? prep_text : "");
      ui::set_text(cards_[i].total_meta, recipes[i].total_seconds > 0 ? total_text : "");
    }

    char count_text[80];
    if (plugin_->total_recipes_ > 0) {
      const char *count_format = plugin_->total_recipes_ == 1
          ? plugin_->text("result_count_singular") : plugin_->text("result_count");
      snprintf(count_text, sizeof(count_text), count_format,
               static_cast<unsigned>(plugin_->total_recipes_));
    } else {
      snprintf(count_text, sizeof(count_text), "%s", plugin_->text(plugin_->status().c_str()));
    }
    ui::set_text(count_label_, count_text);

    char page_text[64];
    snprintf(page_text, sizeof(page_text), plugin_->text("page_status"),
             static_cast<unsigned>(plugin_->current_page_), static_cast<unsigned>(plugin_->total_pages_));
    ui::set_text(page_status_, page_text);
    const bool can_go_back = plugin_->current_page_ > 1;
    const bool can_go_forward = plugin_->current_page_ < plugin_->total_pages_;
    // Hide unavailable directions completely: first page shows only next, last only previous.
    // A single-page result set has no navigation arrows at all.
    if (can_go_back) {
      lv_obj_clear_flag(previous_, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(previous_icon_, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(previous_, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(previous_icon_, LV_OBJ_FLAG_HIDDEN);
    }
    if (can_go_forward) {
      lv_obj_clear_flag(next_, LV_OBJ_FLAG_HIDDEN);
      lv_obj_clear_flag(next_icon_, LV_OBJ_FLAG_HIDDEN);
    } else {
      lv_obj_add_flag(next_, LV_OBJ_FLAG_HIDDEN);
      lv_obj_add_flag(next_icon_, LV_OBJ_FLAG_HIDDEN);
    }

    const size_t rows = (recipes.size() + st::CARD_COLUMNS - 1) / st::CARD_COLUMNS;
    const int gap = ui::px(st::CARD_GAP_PX);
    const int content_height = rows == 0 ? 0 :
        static_cast<int>(rows) * card_height_ + static_cast<int>(rows - 1) * gap;
    lv_obj_set_height(content_, content_height);
    lv_obj_update_layout(content_);
  }

  static constexpr size_t MAX_VISIBLE_RECIPES = 20;
  static constexpr int CATEGORY_BUTTON_HEIGHT_PX = 48;
  static constexpr int FOOTER_HEIGHT_PX = 96;
  MealieRecipeBrowser *plugin_;
  int width_ = 0;
  int height_ = 0;
  int tile_ = -1;
  int list_top_ = 0;
  int card_width_ = 0;
  int card_height_ = 0;
  int footer_y_ = 0;
  int footer_height_ = 0;
  int category_x_ = 0;
  int category_width_ = 0;
  int category_height_ = 0;
  lv_obj_t *screen_title_ = nullptr;
  lv_obj_t *category_box_ = nullptr;
  lv_obj_t *category_label_ = nullptr;
  lv_obj_t *count_label_ = nullptr;
  lv_obj_t *previous_ = nullptr;
  lv_obj_t *previous_icon_ = nullptr;
  lv_obj_t *page_status_ = nullptr;
  lv_obj_t *next_ = nullptr;
  lv_obj_t *next_icon_ = nullptr;
  int previous_x_ = 0;
  int next_x_ = 0;
  lv_point_precise_t previous_points_[3] = {{31, 17}, {21, 27}, {31, 37}};
  lv_point_precise_t next_points_[3] = {{21, 17}, {31, 27}, {21, 37}};
  lv_obj_t *list_ = nullptr;
  lv_obj_t *content_ = nullptr;
  lv_obj_t *parent_ = nullptr;
  RecipeCard cards_[MAX_VISIBLE_RECIPES];
};

class CategoryBrowserCard : public tessera::Card {
 public:
  explicit CategoryBrowserCard(MealieRecipeBrowser *plugin) : plugin_(plugin) {}

  void open(const tessera::CardContext &c) override {
    width_ = c.width;
    height_ = c.height;
    tile_ = c.tile;
    title_ = ui::label(c.parent, st::LIST_TITLE_FONT, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(title_, 0, 0);
    lv_obj_set_size(title_, width_, ui::line_height(st::LIST_TITLE_FONT));
    ui::set_text(title_, plugin_->text("category_title"));

    status_ = ui::label(c.parent, st::LIST_STATUS_FONT, st::LIST_STATUS_COLOR);
    lv_obj_set_pos(status_, 0, ui::line_height(st::LIST_TITLE_FONT) + ui::px(st::LIST_STATUS_GAP_PX));
    lv_obj_set_size(status_, width_, ui::line_height(st::LIST_STATUS_FONT));

    const int top = ui::line_height(st::LIST_TITLE_FONT) +
        ui::line_height(st::LIST_STATUS_FONT) + ui::px(st::LIST_STATUS_GAP_PX + st::LIST_TOP_GAP_PX);
    const int gap = ui::px(st::CARD_GAP_PX);
    const int cols = st::CATEGORY_COLUMNS;
    const int row_h = ui::px(st::CATEGORY_BUTTON_HEIGHT_PX);
    const int cell_w = (width_ - (cols - 1) * gap) / cols;
    for (size_t i = 0; i < MAX_CATEGORY_ROWS; ++i) {
      cells_[i].panel = lv_obj_create(c.parent);
      lv_obj_set_pos(cells_[i].panel, (static_cast<int>(i) % cols) * (cell_w + gap),
                     top + (static_cast<int>(i) / cols) * (row_h + gap));
      lv_obj_set_size(cells_[i].panel, cell_w, row_h);
      lv_obj_set_style_radius(cells_[i].panel, ui::px(st::CARD_RADIUS_PX), 0);
      lv_obj_set_style_bg_color(cells_[i].panel, ui::color(st::CARD_BG_COLOR), 0);
      lv_obj_set_style_bg_opa(cells_[i].panel, LV_OPA_COVER, 0);
      lv_obj_set_style_border_width(cells_[i].panel, st::CARD_BORDER_WIDTH, 0);
      lv_obj_set_style_border_color(cells_[i].panel, ui::color(st::CARD_BORDER_COLOR), 0);
      lv_obj_set_style_pad_all(cells_[i].panel, ui::px(st::CARD_PADDING_PX), 0);
      lv_obj_remove_flag(cells_[i].panel, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_clear_flag(cells_[i].panel, LV_OBJ_FLAG_SCROLLABLE);
      cells_[i].label = ui::label(cells_[i].panel, tessera::Font::BODY_LARGE, theme::INK);
      lv_obj_set_pos(cells_[i].label, 0, 0);
      lv_obj_set_size(cells_[i].label, cell_w - 2 * ui::px(st::CARD_PADDING_PX),
                      row_h - 2 * ui::px(st::CARD_PADDING_PX));
      lv_label_set_long_mode(cells_[i].label, LV_LABEL_LONG_DOT);
      lv_obj_set_style_text_align(cells_[i].label, LV_TEXT_ALIGN_CENTER, 0);
      lv_obj_add_flag(cells_[i].panel, LV_OBJ_FLAG_HIDDEN);
    }
    update_categories();
    plugin_->load_categories();
  }

  void on_tick(uint32_t) override { update_categories(); }

  void on_theme() override {
    ui::set_color(title_, st::LIST_TITLE_COLOR);
    ui::set_color(status_, st::LIST_STATUS_COLOR);
    for (auto &cell : cells_) {
      ui::set_color(cell.label, theme::INK);
      if (cell.panel) {
        lv_obj_set_style_bg_color(cell.panel, ui::color(st::CARD_BG_COLOR), 0);
        lv_obj_set_style_border_color(cell.panel, ui::color(st::CARD_BORDER_COLOR), 0);
        lv_obj_set_style_border_width(cell.panel, st::CARD_BORDER_WIDTH, 0);
      }
    }
    update_categories();
  }

  bool on_back() override {
    open_browser_card(plugin_, tile_);
    return true;
  }

  void on_tap() override {
    const tessera::Point p = tessera::tap_point();
    if (p.x < 0 || p.y < 0) return;
    const int top = ui::line_height(st::LIST_TITLE_FONT) +
        ui::line_height(st::LIST_STATUS_FONT) + ui::px(st::LIST_STATUS_GAP_PX + st::LIST_TOP_GAP_PX);
    const int gap = ui::px(st::CARD_GAP_PX);
    const int cols = st::CATEGORY_COLUMNS;
    const int row_h = ui::px(st::CATEGORY_BUTTON_HEIGHT_PX);
    const int cell_w = (width_ - (cols - 1) * gap) / cols;
    if (p.y < top || p.x >= width_) return;
    const int col = p.x / (cell_w + gap);
    const int row = (p.y - top) / (row_h + gap);
    if (col < 0 || col >= cols || row < 0) return;
    const int local_x = p.x - col * (cell_w + gap);
    const int local_y = p.y - top - row * (row_h + gap);
    if (local_x >= cell_w || local_y >= row_h) return;
    const size_t index = static_cast<size_t>(row * cols + col);
    if (index >= visible_count_) return;
    if (index == 0) {
      plugin_->select_category("", "");
    } else {
      const auto &category = plugin_->categories_[index - 1];
      plugin_->select_category(category.id, category.name);
    }
    open_browser_card(plugin_, tile_);
  }

 private:
  struct Cell { lv_obj_t *panel = nullptr; lv_obj_t *label = nullptr; };
  static constexpr size_t MAX_CATEGORY_ROWS = 24;
  void update_categories() {
    const auto &categories = plugin_->categories_;
    visible_count_ = std::min(MAX_CATEGORY_ROWS, categories.size() + 1);
    for (size_t i = 0; i < MAX_CATEGORY_ROWS; ++i) {
      if (i >= visible_count_) {
        lv_obj_add_flag(cells_[i].panel, LV_OBJ_FLAG_HIDDEN);
        continue;
      }
      lv_obj_clear_flag(cells_[i].panel, LV_OBJ_FLAG_HIDDEN);
      const std::string name = i == 0 ? plugin_->text("all_recipes") : categories[i - 1].name;
      ui::set_text(cells_[i].label, name);
      const bool active = i == 0 ? plugin_->active_category_id_.empty()
          : categories[i - 1].id == plugin_->active_category_id_;
      lv_obj_set_style_border_color(cells_[i].panel,
          ui::color(active ? st::CATEGORY_ACTIVE_BORDER_COLOR : st::CARD_BORDER_COLOR), 0);
      lv_obj_set_style_border_width(cells_[i].panel,
          active ? st::CATEGORY_ACTIVE_BORDER_WIDTH : st::CARD_BORDER_WIDTH, 0);
    }
    const char *status_key = "categories_not_loaded";
    if (plugin_->categories_status_ == "loaded") status_key = "category_count";
    else if (plugin_->categories_status_ == "loading") status_key = "categories_loading";
    else if (plugin_->categories_status_ == "request_failed") status_key = "categories_request_failed";
    else if (plugin_->categories_status_ == "service_error") status_key = "categories_service_error";
    ui::set_text(status_, plugin_->text(status_key));
  }

  MealieRecipeBrowser *plugin_;
  int width_ = 0, height_ = 0, tile_ = -1;
  size_t visible_count_ = 0;
  lv_obj_t *title_ = nullptr;
  lv_obj_t *status_ = nullptr;
  Cell cells_[MAX_CATEGORY_ROWS];
};

class RecipeDetailCard : public tessera::Card {
 public:
  explicit RecipeDetailCard(MealieRecipeBrowser *plugin) : plugin_(plugin) {}
  ~RecipeDetailCard() override {
    if (plugin_->open_card_ == this) plugin_->open_card_ = nullptr;
  }

  // All objects are made here once (a card must not create or delete objects later):
  // a fixed pool of rows per column, shown, hidden and filled as the recipe arrives.
  void open(const tessera::CardContext &c) override {
    parent_ = c.parent;
    width_ = c.width;
    height_ = c.height;
    tile_ = c.tile;
    plugin_->open_card_ = this;
    chunk_ = 0;
    pending_text_.clear();
    pending_kind_.clear();
    pending_index_ = 0;
    if (plugin_->done_slug_ != plugin_->selected_recipe_id_) {
      plugin_->done_slug_ = plugin_->selected_recipe_id_;
      plugin_->done_[0].clear();
      plugin_->done_[1].clear();
      plugin_->selected_servings_ = 0.0f;
      plugin_->base_servings_ = 0.0f;
    }

    check_px_ = ui::px(st::CHECK_SIZE_PX);
    const int mark[3][2] = {{22, 52}, {42, 74}, {78, 28}};
    for (int i = 0; i < 3; ++i) {
      mark_points_[i].x = check_px_ * mark[i][0] / 100;
      mark_points_[i].y = check_px_ * mark[i][1] / 100;
    }

    const int title_line_height = ui::line_height(st::LIST_TITLE_FONT);
    title_ = ui::label(parent_, st::LIST_TITLE_FONT, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(title_, 0, 0);
    lv_obj_set_size(title_, width_, title_line_height);
    ui::set_text(title_, plugin_->selected_recipe_name_);

    const int header_offset = title_line_height + ui::px(st::DETAIL_META_GAP_PX);
    const int meta_line_height = ui::line_height(st::DETAIL_META_FONT);
    portion_button_size_ = std::min(ui::px(st::PORTION_BUTTON_SIZE_PX), std::max(28, width_ / 10));
    portion_label_width_ = std::min(ui::px(st::PORTION_LABEL_WIDTH_PX), width_ / 3);
    portion_gap_ = ui::px(st::PORTION_BUTTON_GAP_PX);
    const int header_height = std::max(meta_line_height, portion_button_size_);
    portion_y_ = (header_height - portion_button_size_) / 2;
    const int controls_width = 2 * portion_button_size_ + portion_label_width_ + 2 * portion_gap_;
    portion_minus_x_ = std::max(0, width_ - controls_width);
    portion_label_x_ = portion_minus_x_ + portion_button_size_ + portion_gap_;
    portion_plus_x_ = portion_label_x_ + portion_label_width_ + portion_gap_;

    cooking_group_width_ = ui::px(st::COOKING_MODE_GROUP_WIDTH_PX);
    cooking_gap_ = ui::px(st::COOKING_MODE_GAP_PX);
    cooking_x_ = std::max(0, portion_minus_x_ - cooking_gap_ - cooking_group_width_);
    cooking_y_ = (header_height - ui::px(st::COOKING_MODE_SWITCH_HEIGHT_PX)) / 2;
    cooking_track_x_ = cooking_x_ + ui::px(st::COOKING_MODE_LABEL_WIDTH_PX + st::COOKING_MODE_GAP_PX);
    cooking_status_x_ = cooking_track_x_ + ui::px(st::COOKING_MODE_SWITCH_WIDTH_PX + st::COOKING_MODE_GAP_PX);

    meta_ = ui::label(parent_, st::DETAIL_META_FONT, st::DETAIL_META_COLOR);
    lv_obj_set_pos(meta_, 0, header_offset + (header_height - meta_line_height) / 2);
    lv_obj_set_size(meta_, std::max(0, cooking_x_ - cooking_gap_), meta_line_height);
    ui::set_text(meta_, plugin_->text("detail_loading"));

    cooking_mode_label_ = ui::label(parent_, st::COOKING_MODE_FONT, st::COOKING_MODE_TEXT_COLOR);
    lv_obj_set_pos(cooking_mode_label_, cooking_x_, header_offset + (header_height - ui::line_height(st::COOKING_MODE_FONT)) / 2);
    lv_obj_set_size(cooking_mode_label_, ui::px(st::COOKING_MODE_LABEL_WIDTH_PX), ui::line_height(st::COOKING_MODE_FONT));
    ui::set_text(cooking_mode_label_, plugin_->text("cooking_mode"));

    cooking_mode_track_ = lv_obj_create(parent_);
    lv_obj_set_pos(cooking_mode_track_, cooking_track_x_, header_offset + cooking_y_);
    lv_obj_set_size(cooking_mode_track_, ui::px(st::COOKING_MODE_SWITCH_WIDTH_PX), ui::px(st::COOKING_MODE_SWITCH_HEIGHT_PX));
    lv_obj_remove_flag(cooking_mode_track_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(cooking_mode_track_, LV_OBJ_FLAG_SCROLLABLE);
    cooking_mode_knob_ = lv_obj_create(cooking_mode_track_);
    lv_obj_set_size(cooking_mode_knob_, ui::px(st::COOKING_MODE_KNOB_SIZE_PX), ui::px(st::COOKING_MODE_KNOB_SIZE_PX));
    lv_obj_remove_flag(cooking_mode_knob_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(cooking_mode_knob_, LV_OBJ_FLAG_SCROLLABLE);

    cooking_mode_status_ = ui::label(parent_, tessera::Font::BODY, st::DETAIL_META_COLOR);
    lv_obj_set_pos(cooking_mode_status_, cooking_status_x_, header_offset + (header_height - ui::line_height(tessera::Font::BODY)) / 2);
    lv_obj_set_size(cooking_mode_status_, ui::px(st::COOKING_MODE_STATUS_WIDTH_PX), ui::line_height(tessera::Font::BODY));
    update_cooking_mode_control();

    portion_minus_ = lv_obj_create(parent_);
    lv_obj_set_pos(portion_minus_, portion_minus_x_, header_offset + portion_y_);
    lv_obj_set_size(portion_minus_, portion_button_size_, portion_button_size_);
    portion_minus_label_ = ui::label(portion_minus_, tessera::Font::HEADLINE, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(portion_minus_label_, 0, (portion_button_size_ - ui::line_height(tessera::Font::HEADLINE)) / 2);
    lv_obj_set_size(portion_minus_label_, portion_button_size_, portion_button_size_);
    lv_obj_set_style_text_align(portion_minus_label_, LV_TEXT_ALIGN_CENTER, 0);
    ui::set_text(portion_minus_label_, "-");

    portion_label_ = ui::label(parent_, st::DETAIL_META_FONT, st::DETAIL_META_COLOR);
    lv_obj_set_pos(portion_label_, portion_label_x_, header_offset + (header_height - meta_line_height) / 2);
    lv_obj_set_size(portion_label_, portion_label_width_, meta_line_height);
    lv_obj_set_style_text_align(portion_label_, LV_TEXT_ALIGN_CENTER, 0);

    portion_plus_ = lv_obj_create(parent_);
    lv_obj_set_pos(portion_plus_, portion_plus_x_, header_offset + portion_y_);
    lv_obj_set_size(portion_plus_, portion_button_size_, portion_button_size_);
    portion_plus_label_ = ui::label(portion_plus_, tessera::Font::HEADLINE, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(portion_plus_label_, 0, (portion_button_size_ - ui::line_height(tessera::Font::HEADLINE)) / 2);
    lv_obj_set_size(portion_plus_label_, portion_button_size_, portion_button_size_);
    lv_obj_set_style_text_align(portion_plus_label_, LV_TEXT_ALIGN_CENTER, 0);
    ui::set_text(portion_plus_label_, "+");

    style_portion_button(portion_minus_);
    style_portion_button(portion_plus_);
    update_portion_controls();

    const int top = header_offset + header_height + ui::px(st::DETAIL_META_GAP_PX);
    const int gap = ui::px(st::DETAIL_COLUMN_GAP_PX);
    const int ingredient_width = (width_ - gap) * st::DETAIL_INGREDIENT_SHARE / 100;
    const int heading_h = ui::line_height(st::DETAIL_HEADING_FONT);
    const int rows_top = top + heading_h + ui::px(st::DETAIL_HEADING_GAP_PX);
    const int pager_h = ui::px(st::PAGER_BUTTON_PX);
    // Keep the chevrons centered when the pager buttons are scaled from the 48 px baseline.
    previous_points_[0] = {pager_h * 29 / 48, pager_h * 14 / 48};
    previous_points_[1] = {pager_h * 19 / 48, pager_h * 24 / 48};
    previous_points_[2] = {pager_h * 29 / 48, pager_h * 34 / 48};
    next_points_[0] = {pager_h * 19 / 48, pager_h * 14 / 48};
    next_points_[1] = {pager_h * 29 / 48, pager_h * 24 / 48};
    next_points_[2] = {pager_h * 19 / 48, pager_h * 34 / 48};
    const int rows_h = height_ - rows_top - pager_h - ui::px(st::PAGER_GAP_PX);
    const char *titles[2] = {"ingredients", "instructions"};
    const size_t pool[2] = {st::DETAIL_MAX_INGREDIENTS, st::DETAIL_MAX_STEPS};

    // A subtle separator sits in the middle of the existing gap between both columns.
    divider_ = lv_obj_create(parent_);
    const int divider_width = ui::px(st::DETAIL_DIVIDER_WIDTH_PX);
    const int divider_height = std::max(0, height_ - top - ui::px(st::DETAIL_DIVIDER_BOTTOM_INSET_PX));
    lv_obj_set_pos(divider_, ingredient_width + (gap - divider_width) / 2, top);
    lv_obj_set_size(divider_, divider_width, divider_height);
    lv_obj_set_style_bg_color(divider_, ui::color(st::DETAIL_DIVIDER_COLOR), 0);
    lv_obj_set_style_bg_opa(divider_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(divider_, 0, 0);
    lv_obj_set_style_radius(divider_, 0, 0);
    lv_obj_remove_flag(divider_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(divider_, LV_OBJ_FLAG_SCROLLABLE);

    for (int k = 0; k < 2; ++k) {
      Column &col = columns_[k];
      col.x = k == 0 ? 0 : ingredient_width + gap;
      col.width = k == 0 ? ingredient_width : width_ - gap - ingredient_width;
      col.top = rows_top;
      col.area_h = rows_h;
      col.pager_y = height_ - pager_h;
      col.title = ui::label(parent_, st::DETAIL_HEADING_FONT, st::DETAIL_HEADING_COLOR);
      lv_obj_set_pos(col.title, col.x, top);
      lv_obj_set_size(col.title, col.width, heading_h);
      ui::set_text(col.title, plugin_->text(titles[k]));

      const int text_x = col.x + check_px_ + ui::px(st::CHECK_GAP_PX);
      const int text_w = col.width - check_px_ - ui::px(st::CHECK_GAP_PX);
      col.rows.resize(pool[k]);
      for (auto &row : col.rows) {
        row.box = lv_obj_create(parent_);
        lv_obj_set_size(row.box, check_px_, check_px_);
        lv_obj_set_style_radius(row.box, ui::px(st::CHECK_RADIUS_PX), 0);
        lv_obj_set_style_border_width(row.box, st::CHECK_BORDER_WIDTH, 0);
        lv_obj_set_style_pad_all(row.box, 0, 0);
        lv_obj_remove_flag(row.box, LV_OBJ_FLAG_CLICKABLE);  // taps reach on_tap()
        lv_obj_clear_flag(row.box, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(row.box, LV_OBJ_FLAG_HIDDEN);

        row.mark = lv_line_create(row.box);
        lv_obj_set_pos(row.mark, 0, 0);
        lv_obj_set_size(row.mark, check_px_, check_px_);
        lv_line_set_points(row.mark, mark_points_, 3);
        lv_obj_set_style_line_width(row.mark, ui::px(3), 0);
        lv_obj_set_style_line_rounded(row.mark, true, 0);
        lv_obj_add_flag(row.mark, LV_OBJ_FLAG_HIDDEN);

        row.label = ui::label(parent_, st::DETAIL_TEXT_FONT, st::DETAIL_TEXT_COLOR);
        lv_obj_set_pos(row.label, text_x, rows_top);
        lv_obj_set_size(row.label, text_w, LV_SIZE_CONTENT);
        lv_label_set_long_mode(row.label, LV_LABEL_LONG_WRAP);
        lv_obj_add_flag(row.label, LV_OBJ_FLAG_HIDDEN);

        row.section_label = ui::label(parent_, tessera::Font::TITLE, st::DETAIL_TEXT_COLOR);
        lv_obj_set_pos(row.section_label, col.x, rows_top);
        lv_obj_set_size(row.section_label, col.width, LV_SIZE_CONTENT);
        lv_label_set_long_mode(row.section_label, LV_LABEL_LONG_WRAP);
        lv_obj_add_flag(row.section_label, LV_OBJ_FLAG_HIDDEN);

        if (k == 1) {
          row.separator = lv_obj_create(parent_);
          lv_obj_set_size(row.separator, 1, ui::px(st::DETAIL_STEP_SEPARATOR_HEIGHT_PX));
          lv_obj_set_style_bg_color(row.separator, ui::color(st::DETAIL_STEP_SEPARATOR_COLOR), 0);
          lv_obj_set_style_bg_opa(row.separator, LV_OPA_COVER, 0);
          lv_obj_set_style_border_width(row.separator, 0, 0);
          lv_obj_remove_flag(row.separator, LV_OBJ_FLAG_CLICKABLE);
          lv_obj_clear_flag(row.separator, LV_OBJ_FLAG_SCROLLABLE);
          lv_obj_add_flag(row.separator, LV_OBJ_FLAG_HIDDEN);
          row.timer_button = lv_obj_create(parent_);
          lv_obj_set_size(row.timer_button, ui::px(136), ui::px(40));
          lv_obj_remove_flag(row.timer_button, LV_OBJ_FLAG_CLICKABLE);
          lv_obj_clear_flag(row.timer_button, LV_OBJ_FLAG_SCROLLABLE);
          lv_obj_add_flag(row.timer_button, LV_OBJ_FLAG_HIDDEN);
          row.timer_label = ui::label(row.timer_button, tessera::Font::BODY_LARGE, st::LIST_TITLE_COLOR);
          lv_obj_set_pos(row.timer_label, 0, 0);
          lv_obj_set_size(row.timer_label, ui::px(136), ui::px(40));
          lv_obj_set_style_text_align(row.timer_label, LV_TEXT_ALIGN_CENTER, 0);
          ui::set_text(row.timer_label, plugin_->text("start_timer"));
          style_timer_button(row.timer_button, row.timer_label);
        }
      }

      // Pager of the column: previous, "1/2", next (only shown when the column has more than one page)
      const int pager = ui::px(st::PAGER_BUTTON_PX);
      col.prev_x = col.x;
      col.next_x = col.x + col.width - pager;
      col.prev = make_pager_button(col.prev_x, col.pager_y, pager, true, &col.prev_icon);
      col.next = make_pager_button(col.next_x, col.pager_y, pager, false, &col.next_icon);
      col.page_label = ui::label(parent_, st::PAGER_FONT, st::DETAIL_META_COLOR);
      lv_obj_set_pos(col.page_label, col.x + pager, col.pager_y + (pager - ui::line_height(st::PAGER_FONT)) / 2);
      lv_obj_set_size(col.page_label, col.width - 2 * pager, ui::line_height(st::PAGER_FONT));
      lv_obj_set_style_text_align(col.page_label, LV_TEXT_ALIGN_CENTER, 0);
      lv_obj_add_flag(col.page_label, LV_OBJ_FLAG_HIDDEN);
    }

    if (!plugin_->load_recipe(plugin_->selected_recipe_id_))
      ui::set_text(meta_, plugin_->text("detail_failed"));
  }

  void answer(JsonObjectConst m) {
    if ((m["re"] | 0u) != plugin_->detail_request_id_) return;
    if (!(m["ok"] | false)) {
      ESP_LOGE(TAG, "Recipe detail request failed: request=%u chunk=%u error=%s",
               static_cast<unsigned>(plugin_->detail_request_id_), chunk_,
               m["error"] | "unknown");
      ui::set_text(meta_, plugin_->text("detail_failed"));
      return;
    }

    JsonObjectConst r = m["result"].as<JsonObjectConst>();
    if (r.isNull()) {
      ESP_LOGE(TAG, "Recipe detail response has no result object: request=%u chunk=%u",
               static_cast<unsigned>(plugin_->detail_request_id_), chunk_);
      ui::set_text(meta_, plugin_->text("detail_failed"));
      return;
    }

    const uint32_t seconds = r["time"] | 0u;
    const uint32_t minutes = (seconds + 59) / 60;
    float base_servings = r["base_serv"] | 0.0f;
    const float response_servings = r["serv"] | 0.0f;
    if (base_servings <= 0.0f) base_servings = response_servings;
    if (base_servings > 0.0f && plugin_->base_servings_ <= 0.0f)
      plugin_->base_servings_ = base_servings;
    if (plugin_->selected_servings_ <= 0.0f && response_servings > 0.0f)
      plugin_->selected_servings_ = response_servings;

    char meta[64];
    if (minutes > 0)
      snprintf(meta, sizeof(meta), "%lu %s",
               static_cast<unsigned long>(minutes), plugin_->text("minutes"));
    else
      meta[0] = 0;
    ui::set_text(meta_, meta);
    update_portion_controls();

    JsonArrayConst parts = r["parts"].as<JsonArrayConst>();
    size_t ingredient_fragments = 0;
    size_t instruction_fragments = 0;
    size_t instruction_completed = 0;
    size_t max_fragment_bytes = 0;
    const size_t instructions_before = columns_[1].items.size();
    ESP_LOGI(TAG, "Recipe response: request=%u chunk=%u ok=1 parts=%u more=%s",
             static_cast<unsigned>(plugin_->detail_request_id_), chunk_,
             static_cast<unsigned>(parts.size()), (r["more"] | false) ? "true" : "false");
    for (JsonVariantConst raw_part : parts) {
      // The simulator uses compact tuples [kind, index, text, last] to keep a complete recipe below its 3.2 KB cap.
      // Real Home Assistant responses keep using named objects; both shapes are accepted here.
      JsonObjectConst part = raw_part.as<JsonObjectConst>();
      JsonArrayConst tuple = raw_part.as<JsonArrayConst>();
      const char *kind = "";
      unsigned index = 0;
      const char *fragment = "";
      bool last = false;
      uint32_t duration_seconds = 0;
      if (!tuple.isNull()) {
        if (tuple.size() < 4) continue;
        kind = tuple[0] | "";
        index = tuple[1] | 0u;
        fragment = tuple[2] | "";
        last = tuple[3] | false;
        if (tuple.size() > 4) duration_seconds = tuple[4] | 0u;
      } else {
        kind = part["kind"] | "";
        index = part["index"] | 0u;
        fragment = part["text"] | "";
        last = part["last"] | false;
        duration_seconds = part["duration_seconds"] | 0u;
      }
      const size_t fragment_bytes = strlen(fragment);
      if (fragment_bytes > max_fragment_bytes) max_fragment_bytes = fragment_bytes;
      if (kind[0] == 'i') ++ingredient_fragments;
      if (kind[0] == 's') {
        ++instruction_fragments;
        ESP_LOGI(TAG, "Instruction fragment: chunk=%u index=%u bytes=%u last=%s",
                 chunk_, index, static_cast<unsigned>(fragment_bytes), last ? "true" : "false");
      }
      if (!pending_kind_.empty() && (pending_kind_ != kind || pending_index_ != index)) {
        ESP_LOGW(TAG, "Recipe fragment sequence changed: pending_kind=%s pending_index=%u next_kind=%s next_index=%u pending_bytes=%u",
                 pending_kind_.c_str(), pending_index_, kind, index,
                 static_cast<unsigned>(pending_text_.size()));
        pending_text_.clear();
      }
      pending_kind_ = kind;
      pending_index_ = index;
      pending_text_ += printable(fragment);
      if (!last) continue;
      if (pending_kind_ == "i") add_item(0, pending_text_);
      else if (pending_kind_ == "g") add_item(0, pending_text_, true);
      else if (pending_kind_ == "h") add_item(1, pending_text_, true);
      else if (pending_kind_ == "s") {
        add_item(1, pending_text_, false, duration_seconds);
        ++instruction_completed;
      }
      pending_text_.clear();
      pending_kind_.clear();
      pending_index_ = 0;
    }
    ESP_LOGI(TAG, "Recipe chunk parsed: chunk=%u ingredient_fragments=%u instruction_fragments=%u instruction_completed=%u instruction_items_total=%u pending_kind=%s pending_bytes=%u max_fragment_bytes=%u",
             chunk_, static_cast<unsigned>(ingredient_fragments),
             static_cast<unsigned>(instruction_fragments), static_cast<unsigned>(instruction_completed),
             static_cast<unsigned>(columns_[1].items.size() - instructions_before),
             pending_kind_.c_str(), static_cast<unsigned>(pending_text_.size()),
             static_cast<unsigned>(max_fragment_bytes));

    // Compatibility with earlier bridge responses that exposed i0..i5 and s0..s2 instead of "parts".
    if (parts.isNull() || parts.size() == 0) {
      for (unsigned i = 0; i < 6; ++i) {
        char key[8];
        snprintf(key, sizeof(key), "i%u", i);
        const char *line = r[key] | "";
        if (*line) add_item(0, printable(line));
      }
      size_t legacy_instruction_count = 0;
      for (unsigned i = 0; i < 3; ++i) {
        char key[8];
        snprintf(key, sizeof(key), "s%u", i);
        const char *line = r[key] | "";
        if (*line) {
          add_item(1, printable(line));
          ++legacy_instruction_count;
        }
      }
      ESP_LOGI(TAG, "Legacy recipe fields: chunk=%u ingredients=%u instructions=%u",
               chunk_, static_cast<unsigned>(columns_[0].items.size()),
               static_cast<unsigned>(legacy_instruction_count));
    }

    ESP_LOGI(TAG, "Recipe detail totals: chunk=%u ingredients=%u instructions=%u",
             chunk_, static_cast<unsigned>(columns_[0].items.size()),
             static_cast<unsigned>(columns_[1].items.size()));
    for (auto &col : columns_) measure(col);

    if (r["more"] | false) {
      ++chunk_;
      if (!plugin_->load_recipe_chunk(chunk_))
        ui::set_text(meta_, plugin_->text("detail_failed"));
    }
  }

  void on_theme() override {
    ui::set_color(title_, st::LIST_TITLE_COLOR);
    ui::set_color(meta_, st::DETAIL_META_COLOR);
    ui::set_color(cooking_mode_label_, st::COOKING_MODE_TEXT_COLOR);
    update_cooking_mode_control();
    if (divider_) lv_obj_set_style_bg_color(divider_, ui::color(st::DETAIL_DIVIDER_COLOR), 0);
    ui::set_color(portion_label_, st::DETAIL_META_COLOR);
    style_portion_button(portion_minus_);
    style_portion_button(portion_plus_);
    update_portion_controls();
    for (int k = 0; k < 2; ++k) {
      Column &col = columns_[k];
      ui::set_color(col.title, st::DETAIL_HEADING_COLOR);
      ui::set_color(col.page_label, st::DETAIL_META_COLOR);
      style_pager_button(col.prev, col.prev_icon);
      style_pager_button(col.next, col.next_icon);
      for (size_t i = 0; i < col.rows.size(); ++i) {
        style_row(k, i);
        style_timer_button(col.rows[i].timer_button, col.rows[i].timer_label);
        if (col.rows[i].separator)
          lv_obj_set_style_bg_color(col.rows[i].separator, ui::color(st::DETAIL_STEP_SEPARATOR_COLOR), 0);
      }
    }
  }

  void on_state(JsonObjectConst data) override {
    const char *state = data["state"] | "";
    const bool known = strcmp(state, "on") == 0 || strcmp(state, "off") == 0;
    plugin_->cooking_mode_available_ = !plugin_->cooking_mode_entity_.empty() && known;
    plugin_->cooking_mode_on_ = known && strcmp(state, "on") == 0;
    update_cooking_mode_control();
  }

  bool on_back() override {
    // The recipe list is another card; opening it replaces this detail card.
    open_browser_card(plugin_, tile_);
    return true;
  }

  // A tap ticks an item off (or on again) or turns a column's page.
  void on_tap() override {
    const tessera::Point p = tessera::tap_point();
    if (p.x < 0 || p.y < 0) return;
    if (inside(p, cooking_x_, 0, cooking_group_width_, portion_button_size_)) {
      if (!plugin_->cooking_mode_available_ || plugin_->cooking_mode_entity_.empty()) return;
      const char *desired = plugin_->cooking_mode_on_ ? "off" : "on";
      if (!tessera::wish(plugin_->cooking_mode_entity_, tessera::Wish::ON_OFF, desired))
        ESP_LOGW(TAG, "Could not toggle Kochmodus entity %s", plugin_->cooking_mode_entity_.c_str());
      return;
    }
    if (plugin_->base_servings_ > 0.0f) {
      if (inside(p, portion_minus_x_, portion_y_, portion_button_size_, portion_button_size_)) {
        change_portions(-1.0f);
        return;
      }
      if (inside(p, portion_plus_x_, portion_y_, portion_button_size_, portion_button_size_)) {
        change_portions(1.0f);
        return;
      }
    }
    const int pager = ui::px(st::PAGER_BUTTON_PX);
    for (int k = 0; k < 2; ++k) {
      Column &col = columns_[k];
      if (col.starts.size() > 1) {
        if (inside(p, col.prev_x, col.pager_y, pager, pager)) {
          ESP_LOGI(TAG, "Pager tap: column=%s direction=PREVIOUS point=(%d,%d) page=%u/%u",
                   k == 0 ? "ingredients" : "instructions", p.x, p.y,
                   static_cast<unsigned>(col.page + 1), static_cast<unsigned>(col.starts.size()));
          if (col.page > 0) { --col.page; place(col); }
          return;
        }
        if (inside(p, col.next_x, col.pager_y, pager, pager)) {
          ESP_LOGI(TAG, "Pager tap: column=%s direction=NEXT point=(%d,%d) page=%u/%u",
                   k == 0 ? "ingredients" : "instructions", p.x, p.y,
                   static_cast<unsigned>(col.page + 1), static_cast<unsigned>(col.starts.size()));
          if (col.page + 1 < col.starts.size()) { ++col.page; place(col); }
          return;
        }
      }
      const size_t first = col.starts.empty() ? 0 : col.starts[col.page];
      const size_t last = (col.page + 1 < col.starts.size()) ? col.starts[col.page + 1] : col.heights.size();
      const int slack = ui::px(st::DETAIL_ROW_GAP_PX) / 2;
      for (size_t i = first; i < last && i < col.ys.size(); ++i) {
        const int hit_y = col.ys[i] - slack;
        const int hit_h = col.heights[i] + 2 * slack;
        if (!inside(p, col.x, hit_y, col.width, hit_h)) continue;
        ESP_LOGI(TAG, "Detail tap: column=%s item=%u point=(%d,%d) hit=[%d..%d,%d..%d]",
                 k == 0 ? "ingredients" : "instructions", static_cast<unsigned>(i),
                 p.x, p.y, col.x, col.x + col.width, hit_y, hit_y + hit_h);
        if (col.items[i].section) return;
        if (k == 1 && col.items[i].duration_seconds > 0 && !plugin_->alexa_speaker_entity_.empty()) {
          const int timer_w = ui::px(136);
          const int timer_h = ui::px(40);
          const int timer_x = col.x + col.width - timer_w;
          const int timer_y = col.ys[i] + std::max(0, (col.heights[i] - timer_h) / 2);
          if (inside(p, timer_x, timer_y, timer_w, timer_h)) {
            start_alexa_timer(col.items[i].duration_seconds);
            return;
          }
        }
        toggle(k, i);
        return;
      }
      ESP_LOGI(TAG, "Detail tap miss: column=%s point=(%d,%d) rows=%u page=%u/%u",
               k == 0 ? "ingredients" : "instructions", p.x, p.y,
               static_cast<unsigned>(col.items.size()), static_cast<unsigned>(col.page + 1),
               static_cast<unsigned>(std::max<size_t>(1, col.starts.size())));
    }
  }

 private:
  struct DetailItem {
    std::string text;
    bool section = false;
    uint32_t duration_seconds = 0;
  };
  struct Row {
    lv_obj_t *box = nullptr;
    lv_obj_t *mark = nullptr;
    lv_obj_t *label = nullptr;
    lv_obj_t *section_label = nullptr;
    lv_obj_t *timer_button = nullptr;
    lv_obj_t *timer_label = nullptr;
    lv_obj_t *separator = nullptr;
  };
  struct Column {
    lv_obj_t *title = nullptr;
    lv_obj_t *prev = nullptr, *prev_icon = nullptr, *next = nullptr, *next_icon = nullptr, *page_label = nullptr;
    int x = 0, width = 0, top = 0, area_h = 0, pager_y = 0, prev_x = 0, next_x = 0;
    std::vector<DetailItem> items;
    std::vector<int> heights;   // measured height of each item
    std::vector<int> ys;        // top of each item on the card (items of the shown page)
    std::vector<size_t> starts; // first item of each page
    size_t page = 0;
    std::vector<Row> rows;      // row i always shows item i
  };

  static bool inside(const tessera::Point &p, int x, int y, int w, int h) {
    return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
  }

  void style_portion_button(lv_obj_t *button) {
    if (!button) return;
    lv_obj_set_style_radius(button, ui::px(st::NAV_BUTTON_RADIUS_PX), 0);
    lv_obj_set_style_bg_color(button, ui::color(st::CARD_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(button, st::CARD_BORDER_WIDTH, 0);
    lv_obj_set_style_border_color(button, ui::color(st::CARD_BORDER_COLOR), 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
  }

  void update_cooking_mode_control() {
    if (!cooking_mode_track_ || !cooking_mode_knob_ || !cooking_mode_status_) return;
    const bool available = plugin_->cooking_mode_available_;
    const bool on = available && plugin_->cooking_mode_on_;
    const int track_w = ui::px(st::COOKING_MODE_SWITCH_WIDTH_PX);
    const int track_h = ui::px(st::COOKING_MODE_SWITCH_HEIGHT_PX);
    const int knob = ui::px(st::COOKING_MODE_KNOB_SIZE_PX);
    const int inset = ui::px(st::COOKING_MODE_KNOB_INSET_PX);
    lv_obj_set_style_radius(cooking_mode_track_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(cooking_mode_track_, ui::color(available
        ? (on ? st::COOKING_MODE_ACTIVE_COLOR : st::COOKING_MODE_INACTIVE_COLOR)
        : st::LIST_STATUS_COLOR), 0);
    lv_obj_set_style_bg_opa(cooking_mode_track_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(cooking_mode_track_, 0, 0);
    lv_obj_set_style_pad_all(cooking_mode_track_, 0, 0);
    lv_obj_set_style_radius(cooking_mode_knob_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(cooking_mode_knob_, ui::color(st::COOKING_MODE_KNOB_COLOR), 0);
    lv_obj_set_style_bg_opa(cooking_mode_knob_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(cooking_mode_knob_, 0, 0);
    lv_obj_set_pos(cooking_mode_knob_, on ? track_w - knob - inset : inset, (track_h - knob) / 2);
    const char *status_key = !available ? "cooking_mode_missing" : (on ? "cooking_mode_on" : "cooking_mode_off");
    ui::set_text(cooking_mode_status_, plugin_->text(status_key));
    ui::set_color(cooking_mode_status_, on ? st::COOKING_MODE_ACTIVE_COLOR : st::DETAIL_META_COLOR);
  }

  void update_portion_controls() {
    const bool available = plugin_->base_servings_ > 0.0f;
    set_hidden(portion_minus_, !available);
    set_hidden(portion_plus_, !available);
    set_hidden(portion_label_, !available);
    if (!available) return;

    const float servings = plugin_->selected_servings_ > 0.0f
        ? plugin_->selected_servings_ : plugin_->base_servings_;
    char text[48];
    const char *unit = plugin_->text(std::fabs(servings - 1.0f) < 0.05f ? "serving" : "servings");
    if (std::fabs(servings - std::round(servings)) < 0.05f)
      snprintf(text, sizeof(text), "%.0f %s", servings, unit);
    else
      snprintf(text, sizeof(text), "%.1f %s", servings, unit);
    ui::set_text(portion_label_, text);

    const bool can_decrease = servings > 1.0f;
    const bool can_increase = servings < 100.0f;
    lv_obj_set_style_border_color(portion_minus_,
        ui::color(can_decrease ? st::CARD_BORDER_COLOR : st::LIST_STATUS_COLOR), 0);
    lv_obj_set_style_border_color(portion_plus_,
        ui::color(can_increase ? st::CARD_BORDER_COLOR : st::LIST_STATUS_COLOR), 0);
    ui::set_color(portion_minus_label_, can_decrease ? st::LIST_TITLE_COLOR : st::LIST_STATUS_COLOR);
    ui::set_color(portion_plus_label_, can_increase ? st::LIST_TITLE_COLOR : st::LIST_STATUS_COLOR);
  }

  void change_portions(float delta) {
    if (plugin_->base_servings_ <= 0.0f) return;
    const float current = plugin_->selected_servings_ > 0.0f
        ? plugin_->selected_servings_ : plugin_->base_servings_;
    const float next = current + delta;
    if (next < 1.0f || next > 100.0f || std::fabs(next - current) < 0.01f) return;

    plugin_->selected_servings_ = next;
    chunk_ = 0;
    pending_text_.clear();
    pending_kind_.clear();
    pending_index_ = 0;

    for (Column &col : columns_) {
      col.items.clear();
      col.heights.clear();
      col.ys.clear();
      col.starts.clear();
      col.page = 0;
      set_hidden(col.prev, true);
      set_hidden(col.next, true);
      set_hidden(col.page_label, true);
      for (Row &row : col.rows) {
        set_hidden(row.box, true);
        set_hidden(row.mark, true);
        set_hidden(row.label, true);
        set_hidden(row.section_label, true);
        set_hidden(row.timer_button, true);
        set_hidden(row.separator, true);
      }
    }

    update_portion_controls();
    ESP_LOGI(TAG, "Reloading recipe for %.1f servings", plugin_->selected_servings_);
    if (!plugin_->load_recipe_chunk(0))
      ui::set_text(meta_, plugin_->text("detail_failed"));
  }

  static void set_hidden(lv_obj_t *object, bool hidden) {
    if (!object) return;
    if (hidden) lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
  }

  lv_obj_t *make_pager_button(int x, int y, int size, bool previous, lv_obj_t **icon) {
    lv_obj_t *button = lv_obj_create(parent_);
    lv_obj_set_pos(button, x, y);
    lv_obj_set_size(button, size, size);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(button, 0, 0);
    *icon = lv_line_create(button);
    lv_obj_set_pos(*icon, 0, 0);
    lv_obj_set_size(*icon, size, size);
    lv_line_set_points(*icon, previous ? previous_points_ : next_points_, 3);
    style_pager_button(button, *icon);
    lv_obj_add_flag(button, LV_OBJ_FLAG_HIDDEN);
    return button;
  }

  void style_timer_button(lv_obj_t *button, lv_obj_t *label) {
    if (!button) return;
    lv_obj_set_style_radius(button, ui::px(st::NAV_BUTTON_RADIUS_PX), 0);
    lv_obj_set_style_bg_color(button, ui::color(st::CARD_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(button, st::CARD_BORDER_WIDTH, 0);
    lv_obj_set_style_border_color(button, ui::color(st::CARD_BORDER_COLOR), 0);
    lv_obj_set_style_pad_all(button, 0, 0);
    ui::set_color(label, st::LIST_TITLE_COLOR);
  }

  void start_alexa_timer(uint32_t seconds) {
    if (seconds == 0 || plugin_->alexa_speaker_entity_.empty()) return;
    char command[96];
    if (seconds % 3600 == 0) {
      const uint32_t hours = seconds / 3600;
      snprintf(command, sizeof(command), "starte Timer %lu %s",
               static_cast<unsigned long>(hours), hours == 1 ? "Stunde" : "Stunden");
    } else if (seconds % 60 == 0) {
      const uint32_t minutes = seconds / 60;
      snprintf(command, sizeof(command), "starte Timer %lu %s",
               static_cast<unsigned long>(minutes), minutes == 1 ? "Minute" : "Minuten");
    } else {
      snprintf(command, sizeof(command), "starte Timer %lu %s",
               static_cast<unsigned long>(seconds), seconds == 1 ? "Sekunde" : "Sekunden");
    }

    JsonDocument fields;
    fields["text_command"] = command;
    const bool sent = tessera::action(
        "mealie_tessera_bridge.start_alexa_timer",
        plugin_->alexa_speaker_entity_, fields);
    if (!sent)
      ESP_LOGW(TAG, "Could not send Alexa timer action: speaker=%s command=%s",
               plugin_->alexa_speaker_entity_.c_str(), command);
    else
      ESP_LOGI(TAG, "Requested Alexa timer: speaker=%s seconds=%u command=%s",
               plugin_->alexa_speaker_entity_.c_str(), static_cast<unsigned>(seconds), command);
  }

  void style_pager_button(lv_obj_t *button, lv_obj_t *icon) {
    if (!button) return;
    lv_obj_set_style_radius(button, ui::px(st::NAV_BUTTON_RADIUS_PX), 0);
    lv_obj_set_style_bg_color(button, ui::color(st::CARD_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(button, st::CARD_BORDER_WIDTH, 0);
    lv_obj_set_style_border_color(button, ui::color(st::CARD_BORDER_COLOR), 0);
    lv_obj_set_style_line_width(icon, ui::px(st::NAV_ICON_WIDTH_PX), 0);
    lv_obj_set_style_line_color(icon, ui::color(st::LIST_TITLE_COLOR), 0);
    lv_obj_set_style_line_rounded(icon, true, 0);
  }

  bool is_done(int k, size_t i) const {
    const auto &done = plugin_->done_[k];
    return i < done.size() && done[i];
  }

  // Colours, tick and strike-through of one row, from its ticked state.
  void style_row(int k, size_t i) {
    if (i >= columns_[k].items.size() || i >= columns_[k].rows.size()) return;
    Row &row = columns_[k].rows[i];
    if (columns_[k].items[i].section) {
      set_hidden(row.box, true);
      set_hidden(row.mark, true);
      ui::set_color(row.section_label, st::DETAIL_TEXT_COLOR);
      return;
    }
    const bool done = is_done(k, i);
    lv_obj_set_style_bg_color(row.box, ui::color(st::CHECK_FILL_COLOR), 0);
    lv_obj_set_style_bg_opa(row.box, done ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(row.box, ui::color(done ? st::CHECK_FILL_COLOR : st::CHECK_BORDER_COLOR), 0);
    lv_obj_set_style_line_color(row.mark, ui::color(st::CHECK_MARK_COLOR), 0);
    set_hidden(row.mark, !done);
    ui::set_color(row.label, done ? st::DETAIL_DONE_COLOR : st::DETAIL_TEXT_COLOR);
    lv_obj_set_style_text_decor(row.label, done ? LV_TEXT_DECOR_STRIKETHROUGH : LV_TEXT_DECOR_NONE, 0);
  }

  void toggle(int k, size_t i) {
    auto &done = plugin_->done_[k];
    if (done.size() <= i) done.resize(i + 1, false);
    done[i] = !done[i];
    style_row(k, i);
  }

  void add_item(int k, const std::string &text, bool section = false, uint32_t duration_seconds = 0) {
    Column &col = columns_[k];
    if (text.empty() || col.items.size() >= col.rows.size()) return;
    DetailItem item;
    item.section = section;
    item.duration_seconds = section ? 0 : duration_seconds;
    if (k == 1 && !section) {
      size_t step_number = 1;
      for (const auto &existing : col.items)
        if (!existing.section) ++step_number;
      item.text = std::to_string(step_number) + ". " + text;
    } else {
      item.text = text;
    }
    col.items.push_back(std::move(item));
  }

  // Fills the rows with the items, measures their heights (the labels wrap) and builds the pages.
  void measure(Column &col) {
    const int k = &col == &columns_[0] ? 0 : 1;
    const size_t n = col.items.size();
    const int line = ui::line_height(st::DETAIL_TEXT_FONT);
    const int lead = std::max(line, check_px_);
    col.heights.assign(n, 0);
    for (size_t i = 0; i < n; ++i) {
      Row &row = col.rows[i];
      lv_obj_t *active_label = col.items[i].section ? row.section_label : row.label;
      if (!col.items[i].section) {
        const bool has_timer = k == 1 && col.items[i].duration_seconds > 0 &&
            !plugin_->alexa_speaker_entity_.empty();
        const int base_width = col.width - check_px_ - ui::px(st::CHECK_GAP_PX);
        const int timer_reserve = has_timer ? ui::px(144) : 0;
        lv_obj_set_width(row.label, std::max(40, base_width - timer_reserve));
        set_hidden(row.timer_button, !has_timer);
      }
      ui::set_text(active_label, col.items[i].text);
      set_hidden(active_label, false);  // a hidden label may not be measured; place() hides it again
      lv_obj_update_layout(active_label);
      const int text_h = lv_obj_get_height(active_label);
      const int item_line = col.items[i].section ? ui::line_height(tessera::Font::TITLE) : line;
      const int item_lead = col.items[i].section ? item_line : lead;
      col.heights[i] = std::max(item_lead, (item_lead - item_line) / 2 + text_h);
      style_row(k, i);
    }
    col.starts.assign(1, 0);
    int y = 0;
    for (size_t i = 0; i < n; ++i) {
      if (y > 0 && y + col.heights[i] > col.area_h) {
        col.starts.push_back(i);
        y = 0;
      }
      y += col.heights[i] + ui::px(st::DETAIL_ROW_GAP_PX);
    }
    if (col.page >= col.starts.size()) col.page = col.starts.size() - 1;
    place(col);
  }

  // Puts the rows of the shown page in a stack and hides the others.
  void place(Column &col) {
    const size_t n = col.heights.size();
    const size_t first = col.starts.empty() ? 0 : col.starts[col.page];
    const size_t last = (col.page + 1 < col.starts.size()) ? col.starts[col.page + 1] : n;
    const int line = ui::line_height(st::DETAIL_TEXT_FONT);
    const int lead = std::max(line, check_px_);
    const int text_x = col.x + check_px_ + ui::px(st::CHECK_GAP_PX);
    col.ys.assign(n, 0);
    int y = col.top;
    for (size_t i = 0; i < col.rows.size(); ++i) {
      Row &row = col.rows[i];
      const bool shown = i < n && i >= first && i < last;
      const bool section = i < n && col.items[i].section;
      set_hidden(row.box, !shown || section);
      set_hidden(row.mark, !shown || section || !is_done(&col == &columns_[0] ? 0 : 1, i));
      set_hidden(row.label, !shown || section);
      set_hidden(row.section_label, !shown || !section);
      const bool has_timer = shown && !section && &col == &columns_[1] &&
          col.items[i].duration_seconds > 0 && !plugin_->alexa_speaker_entity_.empty();
      set_hidden(row.timer_button, !has_timer);
      set_hidden(row.separator, true);
      if (!shown) continue;
      col.ys[i] = y;
      if (section) {
        lv_obj_set_pos(row.section_label, col.x, y);
      } else {
        lv_obj_set_pos(row.box, col.x, y + (lead - check_px_) / 2);
        lv_obj_set_pos(row.label, text_x, y + (lead - line) / 2);
        if (&col == &columns_[1]) {
          bool has_following_step = false;
          for (size_t next = i + 1; next < n; ++next) {
            if (!col.items[next].section) { has_following_step = true; break; }
          }
          if (has_following_step) {
            const int gap = ui::px(st::DETAIL_ROW_GAP_PX);
            const int separator_h = ui::px(st::DETAIL_STEP_SEPARATOR_HEIGHT_PX);
            const int divider_half_gap = ui::px((st::DETAIL_COLUMN_GAP_PX - st::DETAIL_DIVIDER_WIDTH_PX) / 2);
            const int separator_x = col.x - divider_half_gap + ui::px(st::DETAIL_STEP_SEPARATOR_INSET_PX);
            const int separator_right = col.x + col.width - ui::px(st::DETAIL_STEP_SEPARATOR_INSET_PX);
            lv_obj_set_pos(row.separator, separator_x,
                           y + col.heights[i] + std::max(0, (gap - separator_h) / 2));
            lv_obj_set_size(row.separator, std::max(0, separator_right - separator_x), separator_h);
            set_hidden(row.separator, false);
          }
        }
        if (has_timer) {
          const int timer_w = ui::px(136);
          const int timer_h = ui::px(40);
          lv_obj_set_pos(row.timer_button, col.x + col.width - timer_w,
                         y + std::max(0, (col.heights[i] - timer_h) / 2));
          lv_obj_set_size(row.timer_button, timer_w, timer_h);
          lv_obj_set_size(row.timer_label, timer_w, timer_h);
          char timer_text[48];
          format_compact_duration(col.items[i].duration_seconds, plugin_, timer_text, sizeof(timer_text));
          ui::set_text(row.timer_label, timer_text);
        }
      }
      y += col.heights[i] + ui::px(st::DETAIL_ROW_GAP_PX);
    }
    const bool paged = col.starts.size() > 1;
    set_hidden(col.prev, !paged || col.page == 0);
    set_hidden(col.next, !paged || col.page + 1 >= col.starts.size());
    set_hidden(col.page_label, !paged);
    if (paged) {
      char text[24];
      snprintf(text, sizeof(text), "%u/%u", static_cast<unsigned>(col.page + 1), static_cast<unsigned>(col.starts.size()));
      ui::set_text(col.page_label, text);
    }
  }

  MealieRecipeBrowser *plugin_;
  lv_obj_t *parent_ = nullptr;
  lv_obj_t *title_ = nullptr;
  lv_obj_t *meta_ = nullptr;
  lv_obj_t *divider_ = nullptr;
  lv_obj_t *cooking_mode_label_ = nullptr;
  lv_obj_t *cooking_mode_track_ = nullptr;
  lv_obj_t *cooking_mode_knob_ = nullptr;
  lv_obj_t *cooking_mode_status_ = nullptr;
  int cooking_x_ = 0, cooking_y_ = 0, cooking_group_width_ = 0, cooking_gap_ = 0;
  int cooking_track_x_ = 0, cooking_status_x_ = 0;
  lv_obj_t *portion_minus_ = nullptr;
  lv_obj_t *portion_minus_label_ = nullptr;
  lv_obj_t *portion_label_ = nullptr;
  lv_obj_t *portion_plus_ = nullptr;
  lv_obj_t *portion_plus_label_ = nullptr;
  int portion_minus_x_ = 0, portion_label_x_ = 0, portion_plus_x_ = 0;
  int portion_y_ = 0, portion_button_size_ = 0, portion_label_width_ = 0, portion_gap_ = 0;
  Column columns_[2];  // 0 ingredients, 1 steps
  std::string pending_text_;
  std::string pending_kind_;
  unsigned pending_index_ = 0;
  unsigned chunk_ = 0;
  int width_ = 0;
  int height_ = 0;
  int tile_ = -1;
  int check_px_ = 0;
  lv_point_precise_t mark_points_[3] = {{0, 0}, {0, 0}, {0, 0}};
  lv_point_precise_t previous_points_[3] = {{29, 14}, {19, 24}, {29, 34}};
  lv_point_precise_t next_points_[3] = {{19, 14}, {29, 24}, {19, 34}};
};

void MealieRecipeBrowser::setup() {
  add_tile("browser", [this]() { return new RecipeBrowserTile(this); });
  add_card("browser", [this]() { return new RecipeBrowserCard(this); }, true);
  add_card("categories", [this]() { return new CategoryBrowserCard(this); }, true);
  add_card("recipe", [this]() { return new RecipeDetailCard(this); }, true);
}

bool MealieRecipeBrowser::load_categories() {
  if (category_request_id_ != 0) return true;
  categories_status_ = "loading";
  JsonDocument request;
  request["ask"] = "call_service:mealie_tessera_bridge.get_categories";
  // Excluded categories must not show up in the filter list either.
  if (!excluded_categories_.empty()) {
    JsonArray excluded = request["data"]["exclude_categories"].to<JsonArray>();
    for (const auto &name : excluded_categories_) excluded.add(name);
  }
  category_request_id_ = tessera::send(this, request.as<JsonObjectConst>());
  if (category_request_id_ == 0) {
    categories_status_ = "request_failed";
    return false;
  }
  ESP_LOGI(TAG, "Requested Mealie categories (request %u)", static_cast<unsigned>(category_request_id_));
  return true;
}

void MealieRecipeBrowser::select_category(const std::string &id, const std::string &name) {
  active_category_id_ = id;
  active_category_name_ = name;
  recipes_.clear();
  total_recipes_ = 0;
  total_pages_ = 1;
  current_page_ = 1;
  loaded_at_ = 0;
  status_ = "not_loaded";
  load_page(1);
}

bool MealieRecipeBrowser::load_recipes() {
  current_page_ = 1;
  return load_page(1);
}

bool MealieRecipeBrowser::ensure_loaded() {
  if (status_ == "loading") return true;  // a load is already running
  if (loaded_at_ != 0 && millis() - loaded_at_ < RECIPE_REFRESH_MS) return true;  // keep even a valid empty result
  return load_page(current_page_);
}

bool MealieRecipeBrowser::load_page(size_t page) {
  if (page < 1) page = 1;
  if (total_pages_ > 0 && page > total_pages_) page = total_pages_;
  current_page_ = page;
  // recipes_ is not cleared: the list on the glass stays until the new page is complete (no blank tile).
  recipe_pages_received_ = 0;
  recipe_page_failures_ = 0;
  next_mealie_page_index_ = 0;
  request_started_ms_ = 0;
  // Keep the known library total visible while the next page is loading.
  for (size_t i = 0; i < MEALIE_PAGES_PER_VIEW; ++i) {
    recipe_request_ids_[i] = 0;
    recipe_page_received_[i] = false;
    recipe_page_items_[i].clear();
  }

  status_ = "loading";
  send_next_recipe_page();
  return true;
}

void MealieRecipeBrowser::send_next_recipe_page() {
  for (size_t i = 0; i < MEALIE_PAGES_PER_VIEW; ++i)
    if (recipe_request_ids_[i] != 0) return;

  const size_t first_mealie_page = (current_page_ - 1) * MEALIE_PAGES_PER_VIEW + 1;
  while (next_mealie_page_index_ < MEALIE_PAGES_PER_VIEW) {
    const size_t index = next_mealie_page_index_++;
    JsonDocument request;
    request["ask"] = "call_service:mealie_tessera_bridge.get_recipes";
    request["data"]["page"] = static_cast<unsigned>(first_mealie_page + index);
    if (!active_category_id_.empty())
      request["data"]["category"] = active_category_id_;
    if (!excluded_categories_.empty()) {
      JsonArray excluded = request["data"]["exclude_categories"].to<JsonArray>();
      for (const auto &name : excluded_categories_) excluded.add(name);
    }
    const uint32_t id = tessera::send(this, request.as<JsonObjectConst>());
    if (id) {
      recipe_request_ids_[index] = id;
      request_started_ms_ = millis();
      ESP_LOGI(TAG, "Requested Mealie page %u (request %u)",
               static_cast<unsigned>(first_mealie_page + index), static_cast<unsigned>(id));
      return;
    }
    ESP_LOGW(TAG, "Could not send request for Mealie page %u",
             static_cast<unsigned>(first_mealie_page + index));
    recipe_page_received_[index] = true;
    ++recipe_pages_received_;
    ++recipe_page_failures_;
  }

  if (recipe_pages_received_ == MEALIE_PAGES_PER_VIEW) {
    total_pages_ = total_recipes_ == 0 ? 1 : (total_recipes_ + MAX_RECIPES - 1) / MAX_RECIPES;
    status_ = recipes_.empty() ? "request_failed" :
              (recipe_page_failures_ ? "partial_results" : "loaded");
  }
}

void MealieRecipeBrowser::publish_recipe_pages() {
  std::vector<RecipeSummary> fresh;
  for (size_t i = 0; i < MEALIE_PAGES_PER_VIEW; ++i) {
    for (const auto &recipe : recipe_page_items_[i]) {
      if (fresh.size() >= MAX_RECIPES) break;
      fresh.push_back(recipe);
    }
  }
  // Keep the previous list on transient failures, but publish a successful empty result too.
  if (!fresh.empty() || recipe_page_failures_ == 0) {
    recipes_ = std::move(fresh);
    loaded_at_ = millis();
  }
  if (total_recipes_ > 0)
    total_pages_ = (total_recipes_ + MAX_RECIPES - 1) / MAX_RECIPES;
}

bool MealieRecipeBrowser::load_recipe(const std::string &slug) {
  if (slug.empty()) return false;
  selected_recipe_id_ = slug;
  return load_recipe_chunk(0);
}

bool MealieRecipeBrowser::load_recipe_chunk(size_t chunk) {
  if (selected_recipe_id_.empty()) return false;
  JsonDocument request;
  request["ask"] = "call_service:mealie_tessera_bridge.get_recipe";
  request["data"]["slug"] = selected_recipe_id_;
  request["data"]["chunk"] = static_cast<unsigned>(chunk);
  if (selected_servings_ > 0.0f)
    request["data"]["servings"] = selected_servings_;
  detail_request_id_ = tessera::send(this, request.as<JsonObjectConst>());
  ESP_LOGI(TAG, "Requested recipe detail: slug=%s chunk=%u request=%u",
           selected_recipe_id_.c_str(), static_cast<unsigned>(chunk),
           static_cast<unsigned>(detail_request_id_));
  return detail_request_id_ != 0;
}

void MealieRecipeBrowser::on_message(JsonObjectConst message) {
  const uint32_t received_id = message["re"] | 0u;
  if (received_id != 0 && received_id == category_request_id_) {
    category_request_id_ = 0;
    categories_.clear();
    if (!(message["ok"] | false)) {
      categories_status_ = "service_error";
      ESP_LOGW(TAG, "Mealie category request failed: %s", message["error"] | "unknown");
    } else {
      JsonArrayConst items = message["result"]["items"].as<JsonArrayConst>();
      if (items.isNull()) {
        categories_status_ = "service_error";
      } else {
        for (JsonObjectConst item : items) {
          CategorySummary category;
          category.id = item["id"] | "";
          category.name = printable(std::string(item["name"] | ""));
          if (!category.id.empty() && !category.name.empty())
            categories_.push_back(std::move(category));
        }
        categories_status_ = "loaded";
        ESP_LOGI(TAG, "Received %u Mealie categories", static_cast<unsigned>(categories_.size()));
      }
    }
    return;
  }
  if (received_id != 0 && received_id == detail_request_id_) {
    if (open_card_) open_card_->answer(message);
    return;
  }

  size_t page_index = MEALIE_PAGES_PER_VIEW;
  for (size_t i = 0; i < MEALIE_PAGES_PER_VIEW; ++i) {
    if (recipe_request_ids_[i] == received_id && received_id != 0) {
      page_index = i;
      recipe_request_ids_[i] = 0;
      break;
    }
  }
  if (page_index == MEALIE_PAGES_PER_VIEW) return;

  ++recipe_pages_received_;
  recipe_page_received_[page_index] = true;
  if (!(message["ok"] | false)) {
    const char *error = message["error"] | "unknown";
    ESP_LOGW(TAG, "Mealie page request %u failed: %s", static_cast<unsigned>(received_id), error);
    ++recipe_page_failures_;
  } else {
    JsonObjectConst result = message["result"].as<JsonObjectConst>();
    JsonArrayConst items = result["items"].as<JsonArrayConst>();
    if (items.isNull()) {
      ESP_LOGW(TAG, "Mealie page request %u returned no items array", static_cast<unsigned>(received_id));
      ++recipe_page_failures_;
    } else {
      ESP_LOGI(TAG, "Mealie page response %u: %u items, total %u",
               static_cast<unsigned>(received_id), static_cast<unsigned>(items.size()),
               static_cast<unsigned>(result["total"] | 0u));
      total_recipes_ = result["total"] | total_recipes_;
      for (JsonObjectConst item : items) {
        RecipeSummary recipe;
        recipe.id = item["id"] | "";
        recipe.name = printable(std::string(item["name"] | ""));
        if (recipe.name.empty() || recipe.id.empty()) continue;
        recipe.prep_seconds = item["prep_seconds"] | 0u;
        recipe.total_seconds = item["seconds"] | 0u;
        recipe.servings = item["servings"] | 0.0f;
        recipe_page_items_[page_index].push_back(std::move(recipe));
      }
    }
  }

  request_started_ms_ = 0;
  if (recipe_pages_received_ < MEALIE_PAGES_PER_VIEW) {
    send_next_recipe_page();
  } else {
    publish_recipe_pages();
    total_pages_ = total_recipes_ == 0 ? 1 : (total_recipes_ + MAX_RECIPES - 1) / MAX_RECIPES;
    if (recipes_.empty())
      status_ = recipe_page_failures_ ? "service_error" : "no_results";
    else
      status_ = recipe_page_failures_ ? "partial_results" : "loaded";
  }
}

void MealieRecipeBrowser::on_interval(uint32_t now_ms) {
  if (!request_started_ms_ || now_ms - request_started_ms_ < 15000) return;

  for (size_t i = 0; i < MEALIE_PAGES_PER_VIEW; ++i) {
    if (recipe_request_ids_[i] == 0) continue;
    ESP_LOGW(TAG, "Timed out waiting for Mealie page request %u",
             static_cast<unsigned>(recipe_request_ids_[i]));
    recipe_request_ids_[i] = 0;
    recipe_page_received_[i] = true;
    ++recipe_pages_received_;
    ++recipe_page_failures_;
    break;
  }
  request_started_ms_ = 0;
  if (recipe_pages_received_ < MEALIE_PAGES_PER_VIEW) {
    send_next_recipe_page();
  } else {
    publish_recipe_pages();
    total_pages_ = total_recipes_ == 0 ? 1 : (total_recipes_ + MAX_RECIPES - 1) / MAX_RECIPES;
    status_ = recipes_.empty() ? "service_error" : "partial_results";
  }
}
}  // namespace esphome::mealie_recipe_browser
