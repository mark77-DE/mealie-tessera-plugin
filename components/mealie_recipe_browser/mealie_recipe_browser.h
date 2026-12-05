#pragma once
#include <string>
#include <vector>
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::mealie_recipe_browser {
class RecipeDetailCard;
struct RecipeSummary {
  std::string id;  // Mealie recipe slug, used by the HA detail service.
  std::string name;
  uint32_t prep_seconds = 0;
  uint32_t total_seconds = 0;
  float servings = 0;
};
struct CategorySummary {
  std::string id;  // Mealie category ID, passed to the HA recipe-list service.
  std::string name;
};
class MealieRecipeBrowser : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  bool load_recipes();
  bool load_categories();
  void select_category(const std::string &id, const std::string &name);
  const std::vector<CategorySummary> &categories() const { return categories_; }
  // Called whenever the tile is created again (page change, card closed): keeps the list and the page that are
  // shown and fetches only when nothing is there yet or the list is older than RECIPE_REFRESH_MS.
  bool ensure_loaded();
  bool load_page(size_t page);
  bool load_recipe(const std::string &slug);
  bool load_recipe_chunk(size_t chunk);
  const std::vector<RecipeSummary> &recipes() const { return recipes_; }
  const std::string &status() const { return status_; }
  void on_message(JsonObjectConst message) override;
  void on_interval(uint32_t now_ms) override;
 private:
  friend class RecipeDetailCard;
  friend class RecipeBrowserCard;
  friend class CategoryBrowserCard;
  friend class RecipeBrowserTile;
  static constexpr size_t MEALIE_PAGES_PER_VIEW = 5;
  static constexpr size_t MAX_RECIPES = 20;
  static constexpr uint32_t RECIPE_REFRESH_MS = 5 * 60 * 1000;
  std::string status_ = "not_loaded";
  std::string categories_status_ = "not_loaded";
  std::string active_category_id_;
  std::string active_category_name_;
  std::vector<CategorySummary> categories_;
  std::vector<std::string> excluded_categories_;
  uint32_t category_request_id_ = 0;
  std::string selected_recipe_id_;
  std::string selected_recipe_name_;
  std::string cooking_mode_entity_;
  std::string alexa_speaker_entity_;
  bool cooking_mode_available_ = false;
  bool cooking_mode_on_ = false;
  float selected_servings_ = 0.0f;
  float base_servings_ = 0.0f;
  // What was ticked off in the recipe card (0 ingredients, 1 steps); kept while the same recipe is opened again.
  std::string done_slug_;
  std::vector<bool> done_[2];
  std::vector<RecipeSummary> recipes_;
  std::vector<RecipeSummary> recipe_page_items_[MEALIE_PAGES_PER_VIEW];
  uint32_t recipe_request_ids_[MEALIE_PAGES_PER_VIEW]{};
  bool recipe_page_received_[MEALIE_PAGES_PER_VIEW]{};
  size_t recipe_pages_received_ = 0;
  size_t recipe_page_failures_ = 0;
  size_t next_mealie_page_index_ = 0;
  uint32_t loaded_at_ = 0;
  uint32_t request_started_ms_ = 0;
  void send_next_recipe_page();
  void publish_recipe_pages();
  size_t current_page_ = 1;
  size_t total_pages_ = 1;
  size_t total_recipes_ = 0;
  uint32_t detail_request_id_ = 0;
  RecipeDetailCard *open_card_ = nullptr;
};
}  // namespace esphome::mealie_recipe_browser
