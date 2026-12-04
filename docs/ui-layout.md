# Layout and spacing of the Mealie recipe browser

This document explains the layout constants in `components/mealie_recipe_browser/mealie_style.h`.
The plugin targets the 1280 × 800 GUITION JC8012P4A1. Tessera scales design pixels through
`ui::px()` for supported display variants.

## Coordinate system and outer spacing

- The tile's content origin is the upper-left corner of the plugin tile. The native card title is simply “Mealie-Rezepte”; the plugin version remains internal.
- The title starts at the left edge. The search placeholder shares its row and starts at 58% of
  the tile width.
- `LIST_STATUS_GAP_PX` is the vertical gap between the title row and the recipe count/status.
- `CATEGORY_TOP_OFFSET_PX` moves the category filter down from the top edge; it is currently 40 design pixels. Touch hit testing uses the same top offset and button height.
- `LIST_TOP_GAP_PX` controls the additional space before the first recipe row; it is currently 83 design pixels.
- The recipe grid uses the available tile width; it has no extra outer left/right margin.

## Recipe grid

The list displays up to **20 recipes** in four columns and five complete rows. This avoids an
incomplete final row. Cards are currently 105 design pixels high to leave room for longer recipe
names and the two time values. Check long German recipe names in the official preview.

- `CARD_COLUMNS`: number of columns.
- `CARD_GAP_PX`: horizontal and vertical gap between neighboring cards.
- `CARD_HEIGHT_PX`: fixed card height.
- `CARD_PADDING_PX`: inset from the card border to the text. Name and metadata start at this inset.
- `CARD_RADIUS_PX`, `CARD_BORDER_WIDTH`, `CARD_BG_COLOR`, `CARD_BORDER_COLOR`: card appearance.
- `CARD_NAME_HEIGHT_PX`: reserved height for the recipe name, which can wrap to two lines.
- `CARD_META_Y_PX`: vertical position of the metadata row, measured from the card's top edge.
- `CARD_META_COLUMN_GAP_PX`: gap between preparation time on the left and total duration on the right.
- `CARD_META_HEIGHT_PX`: height reserved for the two time values. The total duration supports days.

The name and metadata coordinates are relative to the card's inner content area, after the border
and padding. Increasing `CARD_PADDING_PX` moves both text lines farther from the left and right
card edges; it does not change the width of the grid columns.

## Footer navigation

The footer is reserved at the bottom of the tile.

- `FOOTER_HEIGHT_PX` in the C++ tile controls the footer's total height.
- `NAV_BUTTON_SIZE_PX` sets the square buttons' width and height.
- `NAV_BUTTON_INSET_PX` sets their distance from the left and right edge.
- `NAV_BUTTON_RADIUS_PX` controls the corner radius; the border and background reuse the recipe-card theme.
- The chevrons are drawn from LVGL line segments, not font characters, so they do not depend on glyph coverage.
- Only taps inside the visible square button bounds change pages; the middle footer area is not a navigation target.
- The page indicator and recipe count are centered together vertically between the navigation buttons.
- On page 1, the previous arrow is disabled and muted. On the last page, the next arrow is disabled
  and muted. Disabled arrows do not trigger page changes.

## Detail view

The recipe detail card uses two columns. `DETAIL_COLUMN_GAP_PX` is the horizontal space between
ingredients and instructions. `DETAIL_META_GAP_PX` separates preparation metadata from the
column headings, and `DETAIL_HEADING_GAP_PX` separates headings from their text.

## Category filter

- `CATEGORY_COLUMNS` sets the number of category columns; the current layout uses four.
- `CATEGORY_BUTTON_HEIGHT_PX` sets each category button's height; the current 60 design pixels are 50% taller than the former 40-pixel buttons.
- The category grid and tap hit testing share the same column count, row height and gap so visible buttons match their touch areas.

## Recipe overview navigation

- The overview hides the previous arrow on the first page and the next arrow on the last page. If there is only one page, both arrows are hidden. Tap handling follows the same availability checks.

## Kochmodus in der Rezeptdetailansicht

- The browser tile declares the `switch` domain. Select the Bridge entity **Kochmodus** as the tile's entity in the Tessera editor.
- The recipe detail card draws a compact toggle beside the portion controls. `COOKING_MODE_*` in `mealie_style.h` controls its dimensions and semantic colours.
- The card reads the actual Home Assistant state. `tessera::wish()` calls `switch.turn_on` or `switch.turn_off`; the bound tile feeds state changes from Home Assistant back into the open card.
- If no switch is selected or HA reports `unknown`/`unavailable`, the control shows `HA fehlt` and does not send an action.

## Detail column separator and buttons

- `DETAIL_DIVIDER_WIDTH_PX`, `DETAIL_DIVIDER_COLOR` and `DETAIL_DIVIDER_BOTTOM_INSET_PX` control the subtle vertical line between ingredients and instructions. It is centered in `DETAIL_COLUMN_GAP_PX` and ends above the card's lower edge.
- `PORTION_BUTTON_SIZE_PX` and `PORTION_BUTTON_GAP_PX` control the servings +/- buttons.
- `PAGER_BUTTON_PX` and `PAGER_GAP_PX` control the previous/next buttons and their spacing in each detail column.
- The detail buttons reuse `NAV_BUTTON_RADIUS_PX` and `CARD_BORDER_WIDTH` for a consistent appearance.

## Changing the layout safely

1. Change the relevant constant in `mealie_style.h`.
2. Keep measurements in design pixels (the `_PX` suffix) and apply them with `ui::px()`.
3. Check both one-line and two-line recipe names. Keep the metadata below the wrapped name.
4. Check the first and last pages for disabled-arrow styling and touch areas.
5. Run the official Tessera preview for the JC8012P4A1 target and inspect the rendered screen.


## Detail pagination buttons

- `PAGER_BUTTON_PX` controls the square previous/next buttons in both the ingredients and instructions columns.
- The current 72 design-pixel size is 50% larger than the previous 48-pixel size. The page content area is reduced accordingly so the buttons remain inside the card.
- The chevrons are scaled with the button size and remain centered. Pager taps are logged with column, direction, coordinates and current page.
