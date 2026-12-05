# Mealie Recipe Browser for Tessera

Browse recipes from a Mealie instance on a Tessera touch display. The plugin uses Tessera's native Home Assistant command channel and the **Mealie Tessera Bridge** custom integration. It never connects to Mealie directly.

## Architecture

- Mealie connection and credentials remain in Home Assistant's official Mealie integration.
- The Mealie Tessera Bridge exposes read-only Home Assistant response services.
- Tessera calls those services through its native Home Assistant connection.
- No Mealie URL, IP address, API token, bridge key, or network permission is configured in the plugin.

## Setup

1. Set up the official Mealie integration in Home Assistant.
2. Install and configure [Mealie Tessera Bridge](https://github.com/mark77-DE/mealie-tessera-bridge), linking it to the existing Mealie config entry.
3. Install this plugin in Tessera.
4. Add the Recipe Browser tile to the Tessera layout.
5. In the tile's entity setting, select the Bridge switch **Kochmodus**. This links live HA state changes to the recipe detail card.
6. In **Alexa speaker**, select the Echo by its Home Assistant media-player name. The Bridge resolves its device ID internally; no ID needs to be copied.

## Data

- Recipe summaries are retrieved in pages of four.
- Up to 24 recipes can be shown on the overview.
- Search and category filters are passed to Home Assistant.
- Categories can be excluded per tile in the Tessera editor; exclusions are applied before pagination.
- Categories are loaded dynamically from Mealie.
- Recipe details are requested only after selecting a recipe.
- The detail card includes a Home Assistant-backed Kochmodus toggle; automations can turn it off after a timer or at a fixed time.

## Development status

The plugin is developed on the `mealie-tessera-filter` branch. The preview uses fixture responses for recipe services; the Kochmodus switch and its live entity binding still need verification on a connected Home Assistant instance and a physical display.
