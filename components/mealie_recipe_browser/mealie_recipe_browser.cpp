#include "mealie_recipe_browser.h"
#include "mealie_style.h"
#include "esphome/core/log.h"
#include <cstdio>
#include <string>
#include <utility>

namespace esphome::mealie_recipe_browser {
static const char *const TAG = "mealie_recipe_browser";
namespace ui = tessera::ui;
namespace st = style;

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
    width_ = c.width;
    height_ = c.height;
    tile_ = c.tile;
    parent_ = c.parent;

    title_ = ui::label(c.parent, st::LIST_TITLE_FONT, st::LIST_TITLE_COLOR);
    ui::set_text(title_, plugin_->text("screen_title"));
    lv_obj_set_pos(title_, 0, 0);
    lv_obj_set_size(title_, width_ * 55 / 100, ui::line_height(st::LIST_TITLE_FONT));

    search_placeholder_ = ui::label(c.parent, st::LIST_STATUS_FONT, st::LIST_STATUS_COLOR);
    lv_obj_set_pos(search_placeholder_, width_ * 58 / 100, 0);
    lv_obj_set_size(search_placeholder_, width_ * 42 / 100, ui::line_height(st::LIST_TITLE_FONT));
    ui::set_text(search_placeholder_, plugin_->text("search_placeholder"));

    status_label_ = ui::label(c.parent, st::LIST_STATUS_FONT, st::LIST_STATUS_COLOR);
    lv_obj_set_pos(status_label_, 0, ui::line_height(st::LIST_TITLE_FONT) + ui::px(st::LIST_STATUS_GAP_PX));
    lv_obj_set_size(status_label_, width_, ui::line_height(st::LIST_STATUS_FONT));

    footer_height_ = ui::px(FOOTER_HEIGHT_PX);
    footer_y_ = height_ - footer_height_;
    list_top_ = ui::line_height(st::LIST_TITLE_FONT) + ui::line_height(st::LIST_STATUS_FONT) +
                ui::px(st::LIST_STATUS_GAP_PX + st::LIST_TOP_GAP_PX);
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
      lv_obj_set_style_bg_color(cards_[i].panel, ui::color(st::CARD_BG_COLOR), 0);
      lv_obj_set_style_bg_opa(cards_[i].panel, LV_OPA_COVER, 0);
      lv_obj_set_style_border_width(cards_[i].panel, st::CARD_BORDER_WIDTH, 0);
      lv_obj_set_style_border_color(cards_[i].panel, ui::color(st::CARD_BORDER_COLOR), 0);
      lv_obj_set_style_pad_all(cards_[i].panel, ui::px(st::CARD_PADDING_PX), 0);
      lv_obj_clear_flag(cards_[i].panel, LV_OBJ_FLAG_SCROLLABLE);
      lv_obj_remove_flag(cards_[i].panel, LV_OBJ_FLAG_CLICKABLE);

      cards_[i].name = ui::label(cards_[i].panel, st::CARD_NAME_FONT, st::CARD_NAME_COLOR);
      lv_obj_set_pos(cards_[i].name, 0, 0);
      lv_obj_set_size(cards_[i].name, card_width_ - 2 * ui::px(st::CARD_PADDING_PX),
                      ui::px(st::CARD_NAME_HEIGHT_PX));
      lv_label_set_long_mode(cards_[i].name, LV_LABEL_LONG_WRAP);

      cards_[i].meta = ui::label(cards_[i].panel, st::CARD_META_FONT, st::CARD_META_COLOR);
      lv_obj_set_pos(cards_[i].meta, 0, ui::px(st::CARD_META_Y_PX));
      lv_obj_set_size(cards_[i].meta, card_width_ - 2 * ui::px(st::CARD_PADDING_PX),
                      ui::px(st::CARD_META_HEIGHT_PX));
    }

    const int nav_size = ui::px(st::NAV_BUTTON_SIZE_PX);
    const int nav_y = footer_y_ + (footer_height_ - nav_size) / 2;
    previous_x_ = ui::px(st::NAV_BUTTON_INSET_PX);
    next_x_ = width_ - ui::px(st::NAV_BUTTON_INSET_PX) - nav_size;
    previous_ = lv_obj_create(c.parent);
    lv_obj_set_pos(previous_, previous_x_, nav_y);
    lv_obj_set_size(previous_, nav_size, nav_size);
    style_nav_button(previous_);
    previous_icon_ = lv_line_create(previous_);
    lv_obj_set_pos(previous_icon_, 0, 0);
    lv_obj_set_size(previous_icon_, nav_size, nav_size);
    lv_line_set_points(previous_icon_, previous_points_, 3);
    style_nav_icon(previous_icon_);

    page_status_ = ui::label(c.parent, st::LIST_STATUS_FONT, st::LIST_TITLE_COLOR);
    lv_obj_set_pos(page_status_, nav_size + ui::px(st::NAV_BUTTON_INSET_PX),
                   footer_y_ + (footer_height_ - ui::line_height(st::LIST_STATUS_FONT)) / 2);
    lv_obj_set_size(page_status_, width_ - 2 * (nav_size + ui::px(st::NAV_BUTTON_INSET_PX)),
                    ui::line_height(st::LIST_STATUS_FONT));
    lv_obj_set_style_text_align(page_status_, LV_TEXT_ALIGN_CENTER, 0);

    next_ = lv_obj_create(c.parent);
    lv_obj_set_pos(next_, next_x_, nav_y);
    lv_obj_set_size(next_, nav_size, nav_size);
    style_nav_button(next_);
    next_icon_ = lv_line_create(next_);
    lv_obj_set_pos(next_icon_, 0, 0);
    lv_obj_set_size(next_icon_, nav_size, nav_size);
    lv_line_set_points(next_icon_, next_points_, 3);
    style_nav_icon(next_icon_);

    update_cards();
    plugin_->ensure_loaded();
  }

  void on_tick(uint32_t) override { update_cards(); }

  void on_theme() override {
    ui::set_color(title_, st::LIST_TITLE_COLOR);
    ui::set_color(status_label_, st::LIST_STATUS_COLOR);
    ui::set_color(search_placeholder_, st::LIST_STATUS_COLOR);
    ui::set_color(page_status_, st::LIST_TITLE_COLOR);
    style_nav_button(previous_);
    style_nav_button(next_);
    style_nav_icon(previous_icon_);
    style_nav_icon(next_icon_);
    for (auto &card : cards_) {
      ui::set_color(card.name, st::CARD_NAME_COLOR);
      ui::set_color(card.meta, st::CARD_META_COLOR);
    }
  }

  void on_tap() override {
    const tessera::Point p = tessera::tap_point();
    if (p.x < 0 || p.y < 0) {
      ESP_LOGW(TAG, "Tap without valid tile coordinates");
      return;
    }
    // tap_point() is relative to the tile parent. Log the full geometry to compare
    // with the screen controller's "screen=x,y" diagnostics.
    const int nav_size = ui::px(st::NAV_BUTTON_SIZE_PX);
    const int nav_y = footer_y_ + (footer_height_ - nav_size) / 2;
    ESP_LOGI(TAG,
             "Tap geometry: tile=(%d,%d) tile_size=%dx%d footer_y=%d footer_h=%d "
             "prev=[%d..%d,%d..%d] next=[%d..%d,%d..%d] page=%u/%u",
             p.x, p.y, width_, height_, footer_y_, footer_height_,
             previous_x_, previous_x_ + nav_size, nav_y, nav_y + nav_size,
             next_x_, next_x_ + nav_size, nav_y, nav_y + nav_size,
             static_cast<unsigned>(plugin_->current_page_),
             static_cast<unsigned>(plugin_->total_pages_));
    if (p.y >= nav_y && p.y < nav_y + nav_size) {
      if (p.x >= previous_x_ && p.x < previous_x_ + nav_size) {
        ESP_LOGI(TAG, "Tap result: PREVIOUS %s",
                 plugin_->current_page_ > 1 ? "enabled" : "disabled");
        if (plugin_->current_page_ > 1) plugin_->load_page(plugin_->current_page_ - 1);
        return;
      }
      if (p.x >= next_x_ && p.x < next_x_ + nav_size) {
        ESP_LOGI(TAG, "Tap result: NEXT %s",
                 plugin_->current_page_ < plugin_->total_pages_ ? "enabled" : "disabled");
        if (plugin_->current_page_ < plugin_->total_pages_) plugin_->load_page(plugin_->current_page_ + 1);
        return;
      }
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
      tessera::open_card(plugin_->plugin_id(), "recipe", "", tile_, recipes[i].name);
      return;
    }
    ESP_LOGI(TAG, "Tap result: RECIPE_MISS at tile=(%d,%d), list_top=%d card=%dx%d gap=%d",
             p.x, p.y, list_top_, card_width_, card_height_, gap);
  }

 private:
  struct RecipeCard {
    lv_obj_t *panel = nullptr;
    lv_obj_t *name = nullptr;
    lv_obj_t *meta = nullptr;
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

  void update_cards() {
    const auto &recipes = plugin_->recipes();
    for (size_t i = 0; i < MAX_VISIBLE_RECIPES; ++i) {
      if (i >= recipes.size()) {
        lv_obj_add_flag(cards_[i].panel, LV_OBJ_FLAG_HIDDEN);
        continue;
      }
      lv_obj_clear_flag(cards_[i].panel, LV_OBJ_FLAG_HIDDEN);
      ui::set_text(cards_[i].name, recipes[i].name);
      char meta[80];
      const uint32_t minutes = (recipes[i].total_seconds + 59) / 60;
      if (minutes > 0 && recipes[i].servings > 0)
        snprintf(meta, sizeof(meta), "%lu %s  ·  %.1f %s",
                 static_cast<unsigned long>(minutes), plugin_->text("minutes"), recipes[i].servings, plugin_->text("servings"));
      else if (minutes > 0)
        snprintf(meta, sizeof(meta), "%lu %s", static_cast<unsigned long>(minutes), plugin_->text("minutes"));
      else if (recipes[i].servings > 0)
        snprintf(meta, sizeof(meta), "%.1f %s", recipes[i].servings, plugin_->text("servings"));
      else
        meta[0] = 0;
      ui::set_text(cards_[i].meta, meta);
    }

    char count_text[80];
    if (plugin_->total_recipes_ > 0) {
      snprintf(count_text, sizeof(count_text), plugin_->text("result_count"),
               static_cast<unsigned>(plugin_->total_recipes_));
    } else {
      snprintf(count_text, sizeof(count_text), "%s", plugin_->text(plugin_->status().c_str()));
    }
    ui::set_text(status_label_, count_text);

    char page_text[64];
    snprintf(page_text, sizeof(page_text), plugin_->text("page_status"),
             static_cast<unsigned>(plugin_->current_page_), static_cast<unsigned>(plugin_->total_pages_));
    ui::set_text(page_status_, page_text);
    const bool can_go_back = plugin_->current_page_ > 1;
    const bool can_go_forward = plugin_->current_page_ < plugin_->total_pages_;
    lv_obj_set_style_border_color(previous_, ui::color(can_go_back ? st::CARD_BORDER_COLOR : st::LIST_STATUS_COLOR), 0);
    lv_obj_set_style_line_color(previous_icon_, ui::color(can_go_back ? st::LIST_TITLE_COLOR : st::LIST_STATUS_COLOR), 0);
    lv_obj_set_style_border_color(next_, ui::color(can_go_forward ? st::CARD_BORDER_COLOR : st::LIST_STATUS_COLOR), 0);
    lv_obj_set_style_line_color(next_icon_, ui::color(can_go_forward ? st::LIST_TITLE_COLOR : st::LIST_STATUS_COLOR), 0);

    const size_t rows = (recipes.size() + st::CARD_COLUMNS - 1) / st::CARD_COLUMNS;
    const int gap = ui::px(st::CARD_GAP_PX);
    const int content_height = rows == 0 ? 0 :
        static_cast<int>(rows) * card_height_ + static_cast<int>(rows - 1) * gap;
    lv_obj_set_height(content_, content_height);
    lv_obj_update_layout(content_);
  }

  static constexpr size_t MAX_VISIBLE_RECIPES = 20;
  static constexpr int FOOTER_HEIGHT_PX = 56;
  MealieRecipeBrowser *plugin_;
  int width_ = 0;
  int height_ = 0;
  int tile_ = -1;
  int list_top_ = 0;
  int card_width_ = 0;
  int card_height_ = 0;
  int footer_y_ = 0;
  int footer_height_ = 0;
  lv_obj_t *title_ = nullptr;
  lv_obj_t *search_placeholder_ = nullptr;
  lv_obj_t *status_label_ = nullptr;
  lv_obj_t *previous_ = nullptr;
  lv_obj_t *previous_icon_ = nullptr;
  lv_obj_t *page_status_ = nullptr;
  lv_obj_t *next_ = nullptr;
  lv_obj_t *next_icon_ = nullptr;
  int previous_x_ = 0;
  int next_x_ = 0;
  lv_point_precise_t previous_points_[3] = {{31, 18}, {21, 28}, {31, 38}};
  lv_point_precise_t next_points_[3] = {{21, 18}, {31, 28}, {21, 38}};
  lv_obj_t *list_ = nullptr;
  lv_obj_t *content_ = nullptr;
  lv_obj_t *parent_ = nullptr;
  RecipeCard cards_[MAX_VISIBLE_RECIPES];
};

class RecipeDetailCard : public tessera::Card {
 public:
  explicit RecipeDetailCard(MealieRecipeBrowser *plugin) : plugin_(plugin) {}
  ~RecipeDetailCard() override {
    if (plugin_->open_card_ == this) plugin_->open_card_ = nullptr;
  }

  void open(const tessera::CardContext &c) override {
    parent_ = c.parent;
    width_ = c.width;
    height_ = c.height;
    plugin_->open_card_ = this;
    chunk_ = 0;
    step_count_ = 0;
    ingredients_text_.clear();
    instructions_text_.clear();
    pending_item_text_.clear();
    pending_kind_.clear();
    pending_index_ = 0;

    meta_ = ui::label(parent_, st::DETAIL_META_FONT, st::DETAIL_META_COLOR);
    lv_obj_set_pos(meta_, 0, 0);
    lv_obj_set_size(meta_, width_, ui::line_height(st::DETAIL_META_FONT));
    ui::set_text(meta_, plugin_->text("detail_loading"));

    const int top = ui::line_height(st::DETAIL_META_FONT) + ui::px(st::DETAIL_META_GAP_PX);
    const int gap = ui::px(st::DETAIL_COLUMN_GAP_PX);
    const int col = (width_ - gap) / 2;

    ingredients_title_ = ui::label(parent_, st::DETAIL_HEADING_FONT, st::DETAIL_HEADING_COLOR);
    lv_obj_set_pos(ingredients_title_, 0, top);
    lv_obj_set_size(ingredients_title_, col, ui::line_height(st::DETAIL_HEADING_FONT));
    ui::set_text(ingredients_title_, plugin_->text("ingredients"));

    instructions_title_ = ui::label(parent_, st::DETAIL_HEADING_FONT, st::DETAIL_HEADING_COLOR);
    lv_obj_set_pos(instructions_title_, col + gap, top);
    lv_obj_set_size(instructions_title_, col, ui::line_height(st::DETAIL_HEADING_FONT));
    ui::set_text(instructions_title_, plugin_->text("instructions"));

    const int body_y = top + ui::line_height(st::DETAIL_HEADING_FONT) +
                       ui::px(st::DETAIL_HEADING_GAP_PX);
    const int body_h = height_ - body_y;
    ingredients_ = ui::label(parent_, st::DETAIL_TEXT_FONT, st::DETAIL_TEXT_COLOR);
    lv_obj_set_pos(ingredients_, 0, body_y);
    lv_obj_set_size(ingredients_, col, body_h);
    lv_label_set_long_mode(ingredients_, LV_LABEL_LONG_WRAP);

    instructions_ = ui::label(parent_, st::DETAIL_TEXT_FONT, st::DETAIL_TEXT_COLOR);
    lv_obj_set_pos(instructions_, col + gap, body_y);
    lv_obj_set_size(instructions_, col, body_h);
    lv_label_set_long_mode(instructions_, LV_LABEL_LONG_WRAP);

    if (!plugin_->load_recipe(plugin_->selected_recipe_id_))
      ui::set_text(meta_, plugin_->text("detail_failed"));
  }

  void answer(JsonObjectConst m) {
    if ((m["re"] | 0u) != plugin_->detail_request_id_) return;
    if (!(m["ok"] | false)) {
      ui::set_text(meta_, plugin_->text("detail_failed"));
      return;
    }

    JsonObjectConst r = m["result"].as<JsonObjectConst>();
    if (r.isNull()) {
      ui::set_text(meta_, plugin_->text("detail_failed"));
      return;
    }

    const uint32_t seconds = r["time"] | 0u;
    const uint32_t minutes = (seconds + 59) / 60;
    const float servings = r["serv"] | 0.0f;
    char meta[96];
    meta[0] = 0;
    if (minutes > 0 && servings > 0)
      snprintf(meta, sizeof(meta), "%lu %s  ·  %.1f %s",
               static_cast<unsigned long>(minutes), plugin_->text("minutes"), servings, plugin_->text("servings"));
    else if (minutes > 0)
      snprintf(meta, sizeof(meta), "%lu %s", static_cast<unsigned long>(minutes), plugin_->text("minutes"));
    else if (servings > 0)
      snprintf(meta, sizeof(meta), "%.1f %s", servings, plugin_->text("servings"));
    ui::set_text(meta_, meta);

    JsonArrayConst parts = r["parts"].as<JsonArrayConst>();
    for (JsonObjectConst part : parts) {
      const char *kind = part["kind"] | "";
      const unsigned index = part["index"] | 0u;
      const char *fragment = part["text"] | "";
      if (!pending_kind_.empty() &&
          (pending_kind_ != kind || pending_index_ != index)) {
        ESP_LOGW(TAG, "Recipe fragment sequence changed before item completion");
        pending_item_text_.clear();
      }
      pending_kind_ = kind;
      pending_index_ = index;
      pending_item_text_ += printable(fragment);

      if (!(part["last"] | false)) continue;

      if (pending_kind_ == "i") {
        if (!ingredients_text_.empty()) ingredients_text_ += st::INGREDIENT_SEPARATOR;
        ingredients_text_ += st::INGREDIENT_BULLET;
        ingredients_text_ += pending_item_text_;
      } else if (pending_kind_ == "s") {
        if (!instructions_text_.empty()) instructions_text_ += st::STEP_SEPARATOR;
        char number[16];
        snprintf(number, sizeof(number), "%u. ", static_cast<unsigned>(++step_count_));
        instructions_text_ += number;
        instructions_text_ += pending_item_text_;
      }
      pending_item_text_.clear();
      pending_kind_.clear();
      pending_index_ = 0;
    }

    // Compatibility with earlier bridge responses that exposed i0..i5 and
    // s0..s2 instead of the newer "parts" array.
    if (parts.isNull() || parts.size() == 0) {
      for (unsigned i = 0; i < 6; ++i) {
        char key[8];
        snprintf(key, sizeof(key), "i%u", i);
        const char *line = r[key] | "";
        if (!*line) continue;
        if (!ingredients_text_.empty()) ingredients_text_ += st::INGREDIENT_SEPARATOR;
        ingredients_text_ += st::INGREDIENT_BULLET;
        ingredients_text_ += printable(line);
      }
      for (unsigned i = 0; i < 3; ++i) {
        char key[8];
        snprintf(key, sizeof(key), "s%u", i);
        const char *line = r[key] | "";
        if (!*line) continue;
        if (!instructions_text_.empty()) instructions_text_ += st::STEP_SEPARATOR;
        char number[16];
        snprintf(number, sizeof(number), "%u. ", static_cast<unsigned>(++step_count_));
        instructions_text_ += number;
        instructions_text_ += printable(line);
      }
    }

    ui::set_text(ingredients_, ingredients_text_.empty() ? plugin_->text("no_ingredients") : ingredients_text_);
    ui::set_text(instructions_, instructions_text_.empty() ? plugin_->text("no_instructions") : instructions_text_);

    if (r["more"] | false) {
      ++chunk_;
      if (!plugin_->load_recipe_chunk(chunk_))
        ui::set_text(meta_, plugin_->text("detail_failed"));
    }
  }

  void on_theme() override {
    ui::set_color(meta_, st::DETAIL_META_COLOR);
    ui::set_color(ingredients_title_, st::DETAIL_HEADING_COLOR);
    ui::set_color(instructions_title_, st::DETAIL_HEADING_COLOR);
    ui::set_color(ingredients_, st::DETAIL_TEXT_COLOR);
    ui::set_color(instructions_, st::DETAIL_TEXT_COLOR);
  }

 private:
  MealieRecipeBrowser *plugin_;
  lv_obj_t *parent_ = nullptr;
  lv_obj_t *meta_ = nullptr;
  lv_obj_t *ingredients_title_ = nullptr;
  lv_obj_t *instructions_title_ = nullptr;
  lv_obj_t *ingredients_ = nullptr;
  lv_obj_t *instructions_ = nullptr;
  std::string ingredients_text_;
  std::string instructions_text_;
  std::string pending_item_text_;
  std::string pending_kind_;
  unsigned pending_index_ = 0;
  unsigned chunk_ = 0;
  unsigned step_count_ = 0;
  int width_ = 0;
  int height_ = 0;
};

void MealieRecipeBrowser::setup() {
  add_tile("browser", [this]() { return new RecipeBrowserTile(this); });
  add_card("recipe", [this]() { return new RecipeDetailCard(this); });
}

bool MealieRecipeBrowser::load_recipes() {
  current_page_ = 1;
  return load_page(1);
}

bool MealieRecipeBrowser::ensure_loaded() {
  if (status_ == "loading") return true;  // a load is already running
  if (!recipes_.empty() && millis() - loaded_at_ < RECIPE_REFRESH_MS) return true;  // keep what is shown
  return load_page(recipes_.empty() ? 1 : current_page_);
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
  // A reload that brought nothing leaves the list on the glass as it is.
  if (!fresh.empty()) {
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
  detail_request_id_ = tessera::send(this, request.as<JsonObjectConst>());
  return detail_request_id_ != 0;
}

void MealieRecipeBrowser::on_message(JsonObjectConst message) {
  const uint32_t received_id = message["re"] | 0u;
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
