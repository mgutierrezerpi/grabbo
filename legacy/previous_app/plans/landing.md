# Grabbo Landing Page — Plan

## Status (2026-04-19)

Full v1 landing page designed in `components/brand/grabbo-logo.pen` alongside the chosen logo lockup. Structure is modeled on greggs.com but rewritten for Grabbo's subscription + QR redemption model. All copy and pricing use USD.

## Logo direction locked

**Bitten orange triangle + lowercase `grabbo` wordmark.** All other mark explorations (letter-in-badge, tag+bite, takeaway-bag, voucher, sandwich-wedge etc.) were deleted from the `.pen` file. The triangle reads as "sandwich wedge with a bite taken" without being literal food illustration, holds up at 16px, and works as a single 2-color silhouette (orange + background-matched bite).

## Section list (top to bottom)

1. **Top nav** — logo, 6 nav links (Deals, Menu, Find a store, Subscription, App, News), "Sign in", primary CTA "Subscribe — free".
2. **Hero** — cream bg. Headline "Real meals. Tiny prices. Every day." (orange accent on the middle line). Sub copy about $1/mo + QR + stores. Two CTAs ("Start your free month" primary, "See deals near me" outline). Trust line. Right side: a QR-pass card floating over a big rotated bitten triangle.
3. **Subscription promo** — white bg, 2-col. Left: headline "$1 a month. $0 for your first." with orange accent, benefit bullets, CTA. Right: cream pricing card with Monthly/Annual toggle, `$0 then $1/mo`, 3 orange checkmark features.
4. **Categories grid** — light grey bg. "Grab what you're craving" headline + "See all deals" pill button. 6 white cards in a row: Breakfast, Coffee & drinks, Sandwiches, Salads & bowls, Sweet treats, Hot food. Each has a cream square with orange Lucide icon + name + "N deals · from $X.XX".
5. **How it works** — brand blue bg. Centered "Three taps to cheaper meals" headline + sub. Three white step cards: Subscribe → Show QR → Save at counter, each with an orange circled number.
6. **News** — white bg. "Fresh off the Grabbo" + "View all →". Three article cards with decorative coloured placeholder art (bitten-triangle motif reused), meta (date · read time), headline, "Read more →".
7. **Final CTA** — cream bg. "Start saving on lunch. Today, for free." headline. Inline email form (placeholder + blue "Start free month" button). Trust line. Right side: huge rotated orange bitten triangle.
8. **Footer** — ink bg. Brand column (logo + tagline + social icons) + 3 link columns (GRABBO, COMPANY, SUPPORT). Divider. Bottom bar: "© 2026 Grabbo Inc. · All prices in USD." + terms links.

## Design system locked into the .pen variables

Colors (brand): `brand-blue #0066CC`, `brand-orange #FF6A13`, `brand-cream #FFF8F0`, `brand-grey #F4F4F4`, `brand-white #FFFFFF`, `brand-ink #0B1424`. Also kept: `brand-blue-deep`, `brand-blue-safe`, `brand-orange-safe`, `brand-orange-soft` as alternates.

Type: Inter Black (900) for display/wordmark, Inter Semibold (700/800) for UI, Inter Medium (500/600) for body.

Accent system: orange reserved for price emphasis, CTAs-for-free-actions, icon accents, and the single-word highlight in each 2-3-line headline ("Tiny prices", "$0 for your first", "Today, for free").

## Known trade-offs / next passes

- **Placeholder images only.** News and hero use decorative colored shapes; real product photography would replace them. Strong recommendation: shoot (or stock-license) real food-in-environment photography for hero and news cards before launch.
- **No responsive frames.** Designed at 1440 desktop only. Tablet (~768) and mobile (~375) variants will need separate artboards — should swap the 6-col category grid to 2-col, stack the hero + subscription 2-cols, and collapse the footer grid.
- **Wordmark is set in Inter Black.** Still the best "real brand" candidate has a custom-drawn `grabbo` wordmark with slightly tightened `bb` spacing and a subtle curve mod on the `g`. Not needed for launch but worth a second pass before print.
- **No FAQ section.** Greggs's live page has one; we skipped it for narrative focus (hero → subscription → categories → how-it-works → news → CTA → footer). If conversion data says visitors bounce with questions, add a compact FAQ between news and the final CTA.
- **Newsletter signup lives inside the final CTA panel** (email input + "Start free month"). No dedicated newsletter strip. That keeps the page from having two competing email fields.
- **`.pen` is still in-memory.** Save with Cmd+S to `components/brand/grabbo-logo.pen` to persist.

## Files created in this pass

- `plans/context.md` — product scope
- `plans/logo.md` — logo plan + status
- `plans/landing.md` — this file
- `components/brand/grabbo-logo.pen` — all design work (to be saved)
