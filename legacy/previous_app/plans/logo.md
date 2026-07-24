# Grabbo Logo — Plan

## Goal

Design a Grabbo logo using the Pencil MCP, visually inspired by the Greggs brand language (chunky wordmark, blue-dominant, orange as accent, high legibility on signage and app icons). Deliver a primary lockup plus the variants we'll actually need across surfaces.

## Why Greggs-inspired

Greggs' identity works for exactly the category we're in: bakery/meal-deal, high-street, price-driven, trusted. The cues worth borrowing:

- **Chunky, rounded sans-serif wordmark** — friendly, readable at small sizes on a storefront or phone.
- **Dominant blue** with **orange reserved for price/CTA accents** — never 50/50; blue leads.
- **Simple geometric mark** that reads at 16px (app icon) and 2m (shop window).
- **Lots of white/negative space** — signals trust and keeps the price badge loud.

We are *not* cloning Greggs — same category cues, distinct mark.

## Palette decision

Three palettes provided. Recommended default: **Palette 3 — Modern Fast-Selling Retail** (`#0066CC` / `#FF6A13` / `#F4F4F4`). Rationale:

- Grabbo is digital-first (mobile + web) with in-store redemption, not a traditional bakery — the "modern retail / digital menu" register fits better than the classic or premium feel.
- Electric blue + bright orange survives compression on phone screens and small app icons better than the deeper blues in Palettes 1/2.
- Light grey (not cream) aligns with the rest of the product UI which will lean neutral/modern.

Keep Palettes 1 and 2 as alternates to A/B once the wordmark is locked. Use ratio: **65% blue / 25% light grey / 10% orange**. Orange is reserved for the price badge and primary CTA — not for the wordmark itself.

## Logo system (what we're designing)

1. **Primary horizontal lockup** — `[mark] grabbo` on light grey/white background. This is the default across web nav, email signatures, etc.
2. **Stacked lockup** — mark above wordmark, for square-ish placements (splash screens, social avatars when mark+wordmark is needed).
3. **Icon-only mark** — app icon, favicon, in-store scanner tile. Must read at 16px and in a circle crop.
4. **Wordmark-only** — for cases where the mark is redundant (e.g. top of a receipt email).
5. **Inverse variants** — each of the above on blue background with white/cream text, for hero sections and loyalty-card backs.
6. **Monochrome variant** — single-color (black and single-color white) for print, partner co-branding, greyscale POS receipts.

## Mark concept direction (to explore, not commit to)

Three directions to prototype in parallel, then pick one:

- **A. "Grab" gesture** — an abstract hand/pinch mark forming a `g` shape. Literal to the name, high recognition.
- **B. Price-tag / bag mark** — stylized shopping bag or tag with the `g` integrated, referencing meal-deal and takeaway.
- **C. Pure letter mark** — a bold `g` (or `G`) in a rounded container (squircle/circle badge), most Greggs-adjacent and safest for small-size legibility.

Default bet if time is short: **C**, because it maximizes legibility at app-icon scale and avoids over-designing pre-launch. A and B become candidates for a later rebrand once we have traffic.

## Typography

- **Wordmark:** heavy/black weight rounded geometric sans. Candidates to test: Inter Black, Poppins Black, Satoshi Black, or a custom-tweaked wordmark. Slight letter-spacing tightening, all-lowercase (friendlier, Greggs uses mixed case but lowercase feels more "app-era").
- **Secondary (for price badge and tagline):** same family, lighter weight.

## Pencil MCP execution steps

Plan for the Pencil MCP session (to be run when we're ready to design, not now):

1. `get_editor_state()` — see if there's already an active `.pen` file; if not, open a new one.
2. `open_document('new')` — create `grabbo-logo.pen` (or similar) if needed.
3. `get_guidelines(topic='landing-page')` — pull Pencil's design guidelines relevant to brand/marketing surfaces; also pull `tailwind` since we'll translate the palette into Tailwind tokens later.
4. `get_style_guide_tags` then `get_style_guide(tags=[...])` — pull a style guide tagged around "retail", "food", "modern", "bold" for inspiration references we can compare against before committing.
5. `set_variables` — register the brand tokens up-front so every artboard pulls from them:
   - `color.brand.blue = #0066CC`
   - `color.brand.orange = #FF6A13`
   - `color.brand.grey = #F4F4F4`
   - `color.brand.white = #FFFFFF`
   - `color.brand.blue.deep = #003F7D` (alternate)
   - Typography tokens for wordmark + body.
6. `batch_design` — lay out artboards in one pass:
   - Artboard 1: Primary horizontal lockup (light bg).
   - Artboard 2: Primary horizontal lockup (blue bg, inverse).
   - Artboard 3: Stacked lockup (light + blue).
   - Artboard 4: Icon-only mark, shown at 512 / 128 / 32 / 16 px.
   - Artboard 5: Wordmark-only (light + blue).
   - Artboard 6: Monochrome (black-on-white, white-on-black).
   - Artboard 7: "Strong sign formula" preview — MEAL DEAL / $4.99 / Save $2.10 (USD — all Grabbo prices are in USD) — to sanity-check the palette in the target usage.
7. Iterate on the mark (directions A/B/C above) as separate frames on one "exploration" artboard, then promote the winner into artboards 1–7.
8. `snapshot_layout` — capture before/after for review.
9. `get_screenshot` — export PNG previews to attach in the PR or Slack when sharing with stakeholders.

## Deliverables (end state)

- `grabbo-logo.pen` committed under `components/brand/` (or wherever the design assets live — TBD; if no folder exists, create `components/brand/`).
- Exported PNG + SVG for each variant at 1x/2x/3x.
- A short `components/brand/README.md` listing which file to use for which surface, plus the hex tokens, so engineers don't have to open the `.pen` file to wire things up.
- Tailwind token updates in `web/` once the mark is locked (separate follow-up task — not part of this plan).

## Status (2026-04-19)

**Logo direction locked: bitten orange triangle + lowercase `grabbo` wordmark.**

After two rounds of exploration (letter-mark, grab gesture, price-tag, takeaway-bag, voucher/ticket, sandwich variants), we converged on an orange triangle silhouette with a circular bite taken out of the right slope. Reads as "sandwich wedge with a bite" without being literal food illustration, holds legibility at 16 px, works as a 2-color mark (orange + background-matched bite).

All other mark explorations have been deleted from `components/brand/grabbo-logo.pen`; the only surviving lockup is the bitten-triangle horizontal lockup (light and brand-blue variants). The full design system (stacked, icon sizes, monochrome, USD sign preview) still needs to be regenerated for this direction — see "Follow-ups" below.

Brand variables registered in the `.pen` file: `brand-blue` `#0066CC`, `brand-orange` `#FF6A13`, `brand-grey` `#F4F4F4`, `brand-cream` `#FFF8F0`, `brand-white`, `brand-ink`, plus `brand-blue-deep/safe` and `brand-orange-safe/soft` as alternates. Palette 3 is the default working palette.

## Follow-ups (bitten-triangle system)

The bitten-triangle primary lockup exists; to complete the brand system we still need:

- Stacked lockup (mark over wordmark).
- Icon sizes at 16 / 32 / 128 / 256 px.
- Monochrome black-on-white and white-on-black.
- USD sign preview (MEAL DEAL / $4.99 / Save $2.10) with the bitten-triangle mark instead of the old letter-mark.
- Export SVG/PNG assets to ship into `web/` and `mobile/`.

## Open questions / decisions needed before starting

- **Name casing:** `grabbo` (lowercase, friendly, app-era) vs `Grabbo` vs `GRABBO` (shouty, Greggs-adjacent). Default recommendation: lowercase `grabbo`.
- **Mark direction:** A / B / C above — confirm before committing Pencil time, or accept "explore all three, pick after".
- **Palette:** confirm Palette 3 as default, or override.
- **Where logo source files live in the repo:** `components/brand/`? `assets/brand/`? A separate `design/` directory? Pick one before committing the `.pen` file.

## Non-goals for this pass

- Full brand guidelines document (typography scale, illustration style, motion, tone of voice). That's a later deliverable once the mark is stable.
- Merch / physical signage specifics beyond the sanity-check sign preview.
- Store partner co-branding rules.
