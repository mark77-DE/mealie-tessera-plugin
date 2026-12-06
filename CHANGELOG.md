## 0.5.64 - 2026-12-06
- Fix clipped second line of two-line recipe names; names are limited to two lines with an ellipsis.
- Fix touch areas of the Kochmodus switch and the portion buttons in the recipe detail header (vertical offset was missing).
- Keep step rows with a timer at least as tall as the timer button so it no longer touches the step separator.

## 0.5.63 - 2026-12-06
- Pass the overview and selected recipe titles in the documented fifth `open_card` argument; leave the entity argument empty so Tessera no longer falls back to the Kochmodus tile name.

## 0.5.62 - 2026-12-06
- Set the native overview title to “Mealie Rezepte” and the detail title to the selected recipe name.
- Remove the duplicate in-card headings so each screen title appears only in Tessera's native header.

## 0.5.61 - 2026-12-05
- Reduce the gap below the browser header so all five recipe rows fit above the footer without covering the page indicator.

## 0.5.60 - 2026-12-05
- Fix recipe browser header geometry: title and category selector no longer overlap.
- Move the recipe grid below the full header row to prevent collision with the first row of cards.


## 0.5.59 - 2026-12-05
- Remove native card titles from Tessera's framed header and render screen/recipe titles inside the card content instead.
- Keep native back navigation while avoiding the title/back-button overlap reported by preview validation.


## 0.5.58 - 2026-12-05
- Add subtle horizontal separators between preparation steps, aligned 10 design pixels beyond the vertical divider and 10 pixels before the right edge; timer buttons remain within each step section.

## 0.5.57 - 2026-12-05
- Show each instruction timer's recognized duration directly on its button (for example, “5 Min.” or “1 Std. 30 Min.”).
- Widen timer buttons slightly to keep longer durations readable.

## 0.5.56 - 2026-12-05
- Choose the Alexa speaker by its searchable Home Assistant entity name instead of entering a device ID.
- Trigger timers through the bridge's native Home Assistant action.

## 0.5.55 - 2026-12-05
- Start Alexa timers from individual instruction steps, preferring structured Mealie durations and falling back to explicit times in step text.
- Configure the Alexa device ID in the plugin options. The preview includes a sample timer-enabled step.

## 0.5.53 - 2026-12-04
- Align the category-filter touch hitbox with its 40 px visual top offset.
- Remove the plugin version suffix from the native “Mealie Recipes” card title.

## 0.5.52 - 2026-12-04
- Center the page indicator and recipe count vertically between the navigation buttons.
- Move the category filter down by 40 design pixels and the recipe grid down by another 40.

## 0.5.51 - 2026-12-04
- Move the recipe grid 25 design pixels farther down to create more breathing room below the category filter.

## 0.5.50 - 2026-12-04
- Replace servings in recipe cards with preparation time on the left and total duration on the right; support durations spanning multiple days.
- Move the metadata row down to 62 design pixels for the 105 px cards.

## 0.5.49 - 2026-12-04
- Change box height

## 0.5.48 - 2026-12-04
- Change the recipe overview to four columns while keeping 20 recipes per page and the existing 80 px card height.

## 0.5.47 - 2026-12-04
- Hide excluded categories from the category filter list as well (requires Bridge 0.2.11 or newer).

## 0.5.46 - 2026-12-04
- Apply changed tile exclusions immediately and refresh the recipe list.
- Clear the overview when the active filters produce no recipes, without discarding the previous list on request failures.

## 0.5.45 - 2026-12-04
- Add a multi-value category exclusion list to the Tessera tile editor.
- Pass exclusions to the Bridge and filter them before pagination so page sizes and totals stay correct.

## 0.5.44 - 2026-12-04
- Widen the cooking-mode label so the full word “Kochmodus” is visible on the recipe detail card.

## 0.5.43 - 2026-12-04
- Add a Home Assistant-backed cooking-mode toggle to the recipe detail card.
- Read the selected HA switch state so automation-driven changes are reflected on the display.
- Bind the browser tile to the bridge's switch entity in the Tessera editor.

## 0.5.42
- Display category filters in a four-column grid.
- Increase category buttons from 40 to 60 design pixels (+50%) and use the same geometry for touch hit testing.

## 0.5.41
- Resize category box

## 0.5.40
- Use neutral, theme-aware recipe cards in both light and dark modes; reserve the accent colour for active category selection and checked ingredients.
- Refine card and control outlines and refresh recipe-card surfaces when the theme changes.
- Extend the ingredient/instruction divider to 4 px from the bottom edge.

## 0.5.39
- thicker devider.

## 0.5.38
- Lower the category-filter label slightly within its box.
- Move the page indicator and recipe count farther down in the footer.

## 0.5.37
- Put the plugin version in Tessera's native card title and remove the duplicate in-card title.
- Move the category filter to the upper-left and vertically center its label.


## 0.5.36
- Show the installed plugin version beside the recipe-browser title.
- Move the result count below the centered page indicator; use singular/plural wording and enlarge the category controls with dark text.


## 0.5.34
- Add the required English category-card translation and category-picker strings.

## 0.5.33
- Add a dynamic Mealie category picker with an “All recipes” option.
- Pass the selected category ID to every paged recipe-list request.

## 0.5.32
- Show only the available previous/next navigation arrow on the recipe overview: no previous arrow on the first page, no next arrow on the last page, and no arrows when there is only one page.
- Apply the same availability checks to the corresponding touch hit areas.

## 0.5.31
- Add a subtle one-pixel divider between the ingredients and preparation columns in the recipe detail view.
- Keep the divider aligned within the existing column gap and update its colour with the active theme.

## 0.5.30
- Enlarge the ingredients and preparation page-navigation buttons in the recipe detail view from 48 to 72 design pixels.
- Scale the chevrons proportionally and add tap diagnostics for navigation.

## 0.5.29 - 2026-12-02
- Add plus/minus serving controls to the recipe detail view.
- Recalculate structured ingredient quantities from the recipe's original serving count through the Mealie Tessera Bridge; leave unparsed free-text ingredients unchanged.


## 0.5.28 - 2026-12-01
- Clarify the style guide introduction and explain fonts, theme colours and design-pixel units.

## 0.5.27 - 2026-12-01
- Expand the style header comments to explain each formatting area and the exact effect of CARD_USE_ACCENT_BG.

## 0.5.26 - 2026-12-01
- Separate instruction group titles from their first preparation text and render them as bold, non-checkable subheadings.
- Keep numbering on preparation steps only, so the first text remains step 1 after its heading.

## 0.5.25 - 2026-12-01
- Guard theme updates against unused rows in the larger ingredient row pool.

## 0.5.24 - 2026-12-01
- Accept compact positional recipe fragments as well as the existing named-object format.
- Store preview fragments as compact tuples so all ingredients, group headings and preparation steps fit within the simulator's 3.2 KB answer limit.

## 0.5.23 - 2026-12-01
- Render ingredient-group headings as bold, non-checkable rows in the recipe detail view.
- Add Hackfüllung and Spinatfüllung group headings to the preview fixture and increase the ingredient row pool.

## 0.5.22 - 2026-11-30
- Add runtime diagnostics for recipe-detail chunks, fragment sizes, completed instruction steps and final ingredient/instruction counts.
- Keep preparation-fragment indexes stable within each original Mealie step so Tessera can reassemble the complete instructions.

## 0.5.21 - 2026-11-30
- Add long sample recipe in previey.yaml

## 0.5.20 - 2026-11-30
- Raise both navigation chevrons by one pixel for improved visual centering.

## 0.5.19 - 2026-11-30
- Reduce page-navigation buttons to 60 px high while keeping their width unchanged; keep them fully inside the footer to prevent bottom clipping.

## 0.5.18 - 2026-11-30
- Refresh the recipe-browser tile title colour when Tessera switches between light and dark themes.

## 0.5.17 - 2026-11-30
- Increase the recipe-browser page title to the headline font so it remains clearly legible in dark mode.

## 0.5.16 - 2026-11-29
- Enlarge visible page-navigation buttons to 3x the original width and 25% taller; center the arrows and align hit testing with the visible button areas.
- Log tap hits and misses in ingredient and instruction lists for touch diagnostics.

## 0.5.8 - 2026-11-29
- Reassemble full ingredient and instruction text from UTF-8-safe fragments within Tessera's 48-byte text-field limit.

## 0.5.7 - 2026-11-29
- Load every ingredient and instruction step in compact sequential chunks; preserve full item text.
- Read Mealie's actual `ingredients` and `instructions` response fields.


## 0.5.5 - 2026-11-29
- Add detailed tile-relative tap coordinates, footer bounds, navigation hitboxes and recipe-card geometry to runtime logs.
- Log explicit PREVIOUS, NEXT, FOOTER_MISS and RECIPE_MISS outcomes for touch diagnosis.

## 0.5.4 - 2026-11-28
- Correct the previous/next chevron directions.
- Use Tessera's documented tile-relative tap coordinates directly for recipe and navigation hit testing, avoiding screen-coordinate offsets.
- Add debug logging for valid, missed and matched recipe taps.

## 0.5.3 - 2026-11-28
- Replace unsupported arrow characters with clearly outlined square navigation buttons and vector-drawn chevrons.
- Restrict page changes to the visible square touch targets.
- Keep the total recipe count stable while another page loads; remove transient partial-load counters.

## 0.5.2 - 2026-11-28
- Display up to 20 recipes per Tessera page and fetch five Mealie pages per view.
- Tighten recipe card metadata spacing and improve footer pagination arrows.
- Document layout measurements and spacing in `docs/ui-layout.md` and `mealie_style.h`.

## 0.5.1 - 2026-11-28
- Add diagnostics for Home Assistant recipe-service requests and responses.
- Keep partial recipe results visible while additional pages load.
- Include hidden preview diagnostics in CI artifacts.


## 0.5.0 - 2026-11-28
- Replace direct Mealie HTTP access with native Home Assistant response services.
- Remove the Mealie API token input, server URL and Tessera network permission.
- Use the Home Assistant Mealie integration through the Mealie Tessera Bridge.
- Add native command fixtures for the 24-recipe preview.

## 0.4.7 - 2026-11-27
- Prepare the direct-fetch implementation that is superseded by the native Home Assistant transport in 0.5.0.

## 0.4.6 - 2026-11-27
- Fetch recipe summaries in five-item pages, combining up to 24 results.
- Add recipe detail loading by slug and a three-column, eight-row full-screen grid.

## 0.4.5 - 2026-11-27
- Read the recipe list from Mealie's raw response instead of unsupported array mappings.

## 0.4.4 - 2026-11-26
- Map Mealie recipe responses to compact fields to stay within the Tessera plugin response limit.

## 0.4.3 - 2026-11-22
- Enable large Tessera touch displays and add automated preview builds.

## 0.4.2 - 2026-11-22
- Correct the supported 10.1-inch Guition JC8012P4A1 V3 board.
- Add representative recipe search and detail responses for the preview bench.

## 0.4.1 - 2026-11-19
- Open a recipe from the results and view its ingredients and preparation steps.
- Show total time and servings in the recipe detail view.

## 0.4.0 - 2026-11-18
- First installable plugin skeleton and recipe search.
- Show recipe names, total time and servings.
