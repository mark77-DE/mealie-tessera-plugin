# Mealie recipe data contract

## Purpose

This document describes the compact data returned to Tessera by the Home Assistant Mealie Tessera Bridge. Mealie's data remains the source of truth; Tessera receives only the fields needed by its current view.

## Principles

- Tessera talks to Home Assistant through native `call_service` commands, never directly to Mealie.
- Mealie URL, IP address, token and authenticated client remain in Home Assistant.
- The Bridge exposes read-only response services.
- Recipe summaries are requested in pages of four.
- The browser can collect up to 24 summaries for one display page.
- Recipe details are requested only after a recipe is opened.
- Search and category filters are repeated on every page request.

## Home Assistant service contract

| Service | Input | Response |
|---|---|---|
| `mealie_tessera_bridge.get_recipes` | `page`, optional `search`, optional `category` | `items[]`, `page`, `per_page`, `total`, `total_pages` |
| `mealie_tessera_bridge.get_categories` | none | `items[]`: `id`, `name` |
| `mealie_tessera_bridge.get_recipe` | `slug`, `chunk`, optional `servings` | `time`, `serv`, `base_serv`, `parts[]`, `more` |

## Recipe summary

Each summary item contains:

| Field | Meaning |
|---|---|
| `id` | Mealie recipe slug |
| `name` | Recipe name |
| `seconds` | Total time in seconds |
| `servings` | Number of servings |

The service returns no more than four summaries per page. Pagination metadata describes the current filtered result set.

## Filter semantics

- `search` is optional.
- `category` is an optional Mealie category ID.
- Both may be supplied together.
- Tessera repeats active filters on every page request.
- A filter change resets the display page to 1 and clears the old result buffer.

## Recipe details

Recipe details are returned in chunks. Each fragment contains:

- `kind`: `i` ingredient, `g` ingredient-group heading, `s` instruction, or `h` instruction heading
- `index`: original ingredient or instruction index
- `text`: UTF-8-safe display text fragment
- `last`: whether this fragment completes the entry

The detail response also includes:

- `time`: total time in seconds
- `serv`: currently selected serving count
- `base_serv`: original serving count from Mealie
- `more`: whether another detail chunk is available

When `servings` is supplied, the Bridge recalculates structured numeric ingredient quantities using `target servings / base servings`. It formats fractional quantities and retains the original unit and ingredient. Ingredients without a usable parsed quantity plus a unit or food are returned as their original display text. A request never writes changes back to Mealie.

## Tessera transport limits

Tessera's Home Assistant command response is bounded to about 3 KB and text values are limited to 48 bytes. Keep each response compact. Recipe summaries are intentionally split into four-item pages.
