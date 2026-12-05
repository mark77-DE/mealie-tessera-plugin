#pragma once
// STYLE GUIDE – zentrale Stelle für die optische Gestaltung des Mealie-Rezeptbrowsers.
// Hier Schriftarten, Text-/Flächenfarben, Abstände und Größen ändern. Die Darstellung selbst
// (Positionierung und Verhalten der Elemente) wird im C++-Code umgesetzt.
// Ausführlichere Layout-Hinweise: docs/ui-layout.md.
//
// SCHRIFTEN: VALUE (38) > HEADLINE (27) > BODY_LARGE (21) > TITLE (18, fett) > BODY (16).
// Die Werte sind Tessera-Basisgrößen und werden passend zum Display skaliert.
// Für größere/auffälligere Texte eine größere Font wählen; für kompaktere Texte eine kleinere.
//
// FARBEN: theme::Role sind semantische Tessera-Farbrollen mit jeweils passendem Hell-/Dunkelwert.
// Beispiele: INK = primärer Text, MUTED = zurückhaltender Text, CARD = Kartenfläche,
// ACCENT = Akzentfläche, ON_ACCENT = Text auf einer Akzentfläche, LINE = Rahmen.
// Rollen statt fest codierter RGB-Werte verwenden, damit beide Themes lesbar bleiben.
//
// GRÖSSEN: Alle Konstanten mit _PX sind Design-Pixel. Im C++-Code müssen sie über ui::px()
// umgerechnet werden; dadurch werden sie an die jeweilige Displaygröße angepasst.
// Prozentwerte (z. B. DETAIL_INGREDIENT_SHARE) sind keine Pixelwerte.
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::mealie_recipe_browser::style {

// ---------------------------------------------------------------------------------------------------------------
// Rezeptübersicht (Vollbild-Liste)
 // Schrift und Farbe des Seitentitels sowie der Status-/Trefferzeile.
 // LIST_TOP_GAP_PX: Abstand zwischen Kopfzeile (Titel/Filterbox) und erster Rezeptkarte.
 // Die Trefferanzahl steht zusammen mit der Seitenanzeige im unteren Navigationsbereich.
// ---------------------------------------------------------------------------------------------------------------
constexpr tessera::Font LIST_TITLE_FONT = tessera::Font::HEADLINE;
constexpr theme::Role LIST_TITLE_COLOR = theme::INK;
constexpr tessera::Font LIST_STATUS_FONT = tessera::Font::BODY;
constexpr theme::Role LIST_STATUS_COLOR = theme::MUTED;
constexpr int LIST_STATUS_GAP_PX = 6;  // gap from title baseline to the result/status line
constexpr int LIST_TOP_GAP_PX = 83;  // 40 px additional spacing before the recipe grid

// Category selection: neutral cards, with a restrained accent outline for the active category.
constexpr int CATEGORY_COLUMNS = 4;             // category selector grid columns
constexpr int CATEGORY_BUTTON_HEIGHT_PX = 60;   // 50% taller than the previous 40 px buttons
constexpr int CATEGORY_TOP_OFFSET_PX = 40;       // move the category filter down from the top edge
constexpr int CATEGORY_ACTIVE_BORDER_WIDTH = 2;
constexpr theme::Role CATEGORY_ACTIVE_BORDER_COLOR = theme::ACCENT;

// Rezeptkarten: bis zu 20 Rezepte in vier Spalten (fünf vollständige Reihen).
// CARD_USE_ACCENT_BG ist der zentrale Umschalter für das Farbschema der Rezeptkarten:
//
//   true  = Akzentdarstellung:
//           Kartenfläche = CARD_ACCENT_BG_COLOR (standardmäßig ACCENT)
//           Rezeptname   = CARD_ACCENT_NAME_COLOR (standardmäßig ON_ACCENT)
//           Zeit/Portion = CARD_ACCENT_META_COLOR (standardmäßig ON_ACCENT)
//
//   false = neutrale Darstellung:
//           Kartenfläche = CARD_BG_COLOR (standardmäßig CARD)
//           Rezeptname   = CARD_NAME_COLOR (standardmäßig INK)
//           Zeit/Portion = CARD_META_COLOR (standardmäßig MUTED)
//
// Wichtig: Die jeweils andere Farbgruppe wird nicht verwendet. Wenn CARD_USE_ACCENT_BG auf
// true steht, ändern CARD_BG_COLOR / CARD_NAME_COLOR / CARD_META_COLOR die Rezeptkarten nicht.
// Bei false haben CARD_ACCENT_BG_COLOR / CARD_ACCENT_NAME_COLOR / CARD_ACCENT_META_COLOR keinen Effekt.
// Der Schalter ändert nur die Farben, nicht Größe, Anordnung, Rahmen oder Touch-Verhalten.
constexpr bool CARD_USE_ACCENT_BG = false;  // false = neutral cards in both light and dark themes
constexpr theme::Role CARD_ACCENT_BG_COLOR = theme::ACCENT;       // Fläche bei CARD_USE_ACCENT_BG = true
constexpr theme::Role CARD_ACCENT_NAME_COLOR = theme::ON_ACCENT;  // Rezeptname auf der Akzentfläche
constexpr theme::Role CARD_ACCENT_META_COLOR = theme::ON_ACCENT;  // Zeit/Portionen auf der Akzentfläche
constexpr int CARD_COLUMNS = 4;                 // vier Spalten ergeben bei 20 Rezepten fünf vollständige Reihen
constexpr int CARD_GAP_PX = 8;                   // horizontaler und vertikaler Abstand zwischen Karten
constexpr int CARD_HEIGHT_PX = 105;                // Kartenhöhe; mehr Höhe schafft Platz für längere Namen
constexpr int CARD_RADIUS_PX = 12;                // Eckenradius: 0 = eckig, größere Werte = runder
constexpr int CARD_PADDING_PX = 6;                // Innenabstand zwischen Kartenrand und Text
constexpr int CARD_BORDER_WIDTH = 1;              // feiner, zurückhaltender Rahmen
constexpr theme::Role CARD_BG_COLOR = theme::CARD;       // neutrale Kartenfläche; aktiv nur bei Schalter = false
constexpr theme::Role CARD_BORDER_COLOR = theme::LINE;   // Rahmenfarbe
constexpr tessera::Font CARD_NAME_FONT = tessera::Font::BODY_LARGE; // Schriftgröße des Rezeptnamens
constexpr theme::Role CARD_NAME_COLOR = theme::INK;      // Name; aktiv nur bei Schalter = false
constexpr int CARD_NAME_HEIGHT_PX = 46;            // reservierte Texthöhe für den Namen (bis zu zwei Zeilen)
constexpr tessera::Font CARD_META_FONT = tessera::Font::BODY; // Schriftgröße für Zeit und Portionen
constexpr theme::Role CARD_META_COLOR = theme::MUTED;   // Metadaten; aktiv nur bei Schalter = false
constexpr int CARD_META_Y_PX = 62;                 // vertikale Position der Metadaten ab Kartenoberkante
constexpr int CARD_META_COLUMN_GAP_PX = 8;         // Abstand zwischen Zubereitungs- und Gesamtzeit
constexpr int CARD_META_HEIGHT_PX = 18;            // reservierte Texthöhe für die Zeitangaben

// Fußnavigation: quadratische Touchflächen; die Pfeile werden als Linien gezeichnet.
 // Größe und Einrückung beeinflussen auch die tatsächlich geprüften Touchbereiche.
constexpr int NAV_BUTTON_SIZE_PX = 60;   //56
constexpr int NAV_BUTTON_INSET_PX = 8;
constexpr int NAV_BUTTON_RADIUS_PX = 10;
constexpr int NAV_ICON_WIDTH_PX = 3;

// ---------------------------------------------------------------------------------------------------------------
// Rezeptdetailansicht (die äußere Titelleiste wird von Tessera erzeugt und ist hier nicht änderbar).
 // DETAIL_META_* steuert Zeit-/Portionszeile und deren Abstand zu den Spaltenüberschriften.
 // DETAIL_HEADING_* steuert Überschriften wie „Zutaten“ und „Zubereitung“.
 // DETAIL_TEXT_* steuert Zutaten und Zubereitungsschritte; DETAIL_DONE_COLOR markiert abgehakte Zutaten.
 // DETAIL_INGREDIENT_SHARE legt den prozentualen Breitenanteil der Zutaten-Spalte fest.
 // DETAIL_ROW_GAP_PX bestimmt den vertikalen Abstand zwischen den Einträgen.
// ---------------------------------------------------------------------------------------------------------------
constexpr tessera::Font DETAIL_META_FONT = tessera::Font::BODY_LARGE;     // time and servings, loading text
constexpr theme::Role DETAIL_META_COLOR = theme::MUTED;
constexpr int PORTION_BUTTON_SIZE_PX = 44;   // Touchfläche für Portionen +/-
constexpr int PORTION_BUTTON_GAP_PX = 6;
constexpr int PORTION_LABEL_WIDTH_PX = 150;  // Zahl und Beschriftung zwischen den Tasten

// HA-backed Kochmodus toggle beside the portion controls.
constexpr int COOKING_MODE_GROUP_WIDTH_PX = 236;
constexpr int COOKING_MODE_LABEL_WIDTH_PX = 112;
constexpr int COOKING_MODE_SWITCH_WIDTH_PX = 56;
constexpr int COOKING_MODE_SWITCH_HEIGHT_PX = 30;
constexpr int COOKING_MODE_STATUS_WIDTH_PX = 52;
constexpr int COOKING_MODE_GAP_PX = 8;
constexpr int COOKING_MODE_KNOB_SIZE_PX = 22;
constexpr int COOKING_MODE_KNOB_INSET_PX = 4;
constexpr tessera::Font COOKING_MODE_FONT = tessera::Font::BODY_LARGE;
constexpr theme::Role COOKING_MODE_TEXT_COLOR = theme::INK;
constexpr theme::Role COOKING_MODE_ACTIVE_COLOR = theme::ACCENT;
constexpr theme::Role COOKING_MODE_INACTIVE_COLOR = theme::LINE;
constexpr theme::Role COOKING_MODE_KNOB_COLOR = theme::CARD;
constexpr tessera::Font DETAIL_HEADING_FONT = tessera::Font::HEADLINE;    // "Zutaten" / "Zubereitung"
constexpr theme::Role DETAIL_HEADING_COLOR = theme::INK;
constexpr tessera::Font DETAIL_TEXT_FONT = tessera::Font::BODY_LARGE;     // ingredient lines and steps
constexpr theme::Role DETAIL_TEXT_COLOR = theme::INK;
constexpr theme::Role DETAIL_DONE_COLOR = theme::MUTED;                   // text of a ticked item (also struck through)
constexpr int DETAIL_META_GAP_PX = 16;      // meta line -> headings
constexpr int DETAIL_COLUMN_GAP_PX = 32;    // between the two columns
// Subtle vertical separator centered in the column gap; the bottom inset keeps it off the card edge.
constexpr int DETAIL_DIVIDER_WIDTH_PX = 4;
constexpr int DETAIL_DIVIDER_BOTTOM_INSET_PX = 4;
constexpr theme::Role DETAIL_DIVIDER_COLOR = theme::LINE;
constexpr int DETAIL_STEP_SEPARATOR_INSET_PX = 10; // inset from vertical divider/right edge
constexpr int DETAIL_STEP_SEPARATOR_HEIGHT_PX = 2;
constexpr theme::Role DETAIL_STEP_SEPARATOR_COLOR = theme::LINE;
constexpr int DETAIL_HEADING_GAP_PX = 10;   // heading -> first row
constexpr int DETAIL_INGREDIENT_SHARE = 40; // percent of the width for the ingredient column
constexpr int DETAIL_ROW_GAP_PX = 10;       // between two rows

// Zutaten-Checkboxen: CHECK_SIZE_PX = Kästchengröße, CHECK_GAP_PX = Abstand zum Zutatentext.
 // CHECK_*_COLOR steuert Rahmen, Häkchenfläche und Häkchenfarbe.
 // PORTION_BUTTON_* steuert Größe und Abstand der +/- Portions-Buttons.
 // PAGER_* steuert Größe, Abstand und Schrift der Seitennavigation je Spalte.
 // NAV_BUTTON_RADIUS_PX und CARD_BORDER_WIDTH werden von allen Detail-Buttons mitverwendet.
constexpr int CHECK_SIZE_PX = 32;
constexpr int CHECK_GAP_PX = 14;            // box -> text
constexpr int CHECK_RADIUS_PX = 8;
constexpr int CHECK_BORDER_WIDTH = 2;       // real pixels
constexpr theme::Role CHECK_BORDER_COLOR = theme::MUTED;
constexpr theme::Role CHECK_FILL_COLOR = theme::ACCENT;      // box of a ticked item
constexpr theme::Role CHECK_MARK_COLOR = theme::ON_ACCENT;   // the tick inside it

// A column with more rows than fit is shown in pages (a card cannot scroll)
constexpr int PAGER_BUTTON_PX = 72;  // 50 % larger touch target and visible button
constexpr int PAGER_GAP_PX = 8;             // rows -> pager
constexpr tessera::Font PAGER_FONT = tessera::Font::BODY_LARGE;

// Rows the card holds (objects are made once when the card opens). More items of a recipe are left out.
constexpr size_t DETAIL_MAX_INGREDIENTS = 32;
constexpr size_t DETAIL_MAX_STEPS = 14;

}  // namespace esphome::mealie_recipe_browser::style
