# Grabbo Landing — Build Plan

Source of structural/typographic tokens: in-browser CSS measurements scraped from greggs.com via `bin/scrape_greggs_sections.py` → `/tmp/grabbo-refs/greggs-sections.json`. This plan uses only factual tokens (sizes, grids, radii) — no copy or imagery from the reference. Grabbo keeps its own name, logo, palette, and Spanish content.

## Global tokens

- **Font:** Inter (primary). If/when bundled locally we can ship a Barlow-equivalent.
- **Palette:**
  - `--brand-blue: #00558F` (deep navy — matches the reference's `rgb(0, 85, 143)`)
  - `--brand-orange: #FF6A13` (Grabbo accent — used in every slot the reference fills with yellow)
  - `--brand-cream: #FFF3DE` (light warm panel)
  - `--brand-grey: #F4F4F4`
  - `--brand-ink: #0B1424` (text on light)
  - `--brand-white: #FFFFFF`
  - `--faded-blue: rgba(0, 85, 143, 0.35)` (used for the hollow/faded subhead we can't outline-stroke cross-browser cleanly)
- **Container:** content width 1200px, page gutter 20–48px responsive. Sections full-bleed; inner wraps use `.container`.
- **Radii:** buttons `10px`; cards `16–20px`.
- **Button anatomy** (matches reference):
  - Primary CTA — orange bg, ink text, 10px radius, 12×16 padding, 16px 900 weight.
  - Secondary — white bg with blue text and border, same geometry.
  - Nav links — transparent bg, blue text, 13–16px 700, uppercase, tracked.

## Typography scale

| Role | Size | Weight | Tracking | Color |
|---|---|---|---|---|
| Hero H1 (app promo banner) | 80px | 800 | normal | `--brand-blue` |
| Dual section H2 (line 1) | 64px | 900 | 1.6px | `--brand-blue` |
| Dual section H2 (line 2, faded) | 64px | 900 | 1.6px | `--faded-blue` |
| News card titles | 34px | 800 | normal | `--brand-blue` |
| Mini-labels (`CLICK+COLLECT`-equiv) | 16px | 900 | 0.8px | `--brand-blue` |
| Newsletter H2 | 80px | 800 | normal | `--brand-blue` |
| Footer H2 (social header) | 34px | 800 | normal | `--brand-blue` / on-cream |
| Footer column H3 | 12–14px | 800 | 1px | uppercase |
| Body | 15–17px | 500/600 | normal | `--text-body` |

## Section anatomy (top → bottom)

### 1. Top Nav (sticky)
- **Container:** sticky, 70px tall, `.container` padded; `border-bottom 1px line` on scroll.
- **Left:** logo lockup (SVG triangle with bite + "grabbo" word, weight 900, -0.6 tracking, 22–24px).
- **Middle:** 5–7 uppercase nav links, 13–14px 700 Barlow, 1px tracking, nowrap, 20–24px gap.
- **Right:** Entrar link + primary CTA pill (orange, 10px radius, 12×16 padding).

### 2. Hero — promo card split
- **Band:** full-bleed, cream background, ~64–96px vertical padding.
- **Grid:** 2 columns inside container — left ≈ 1.05fr (white rounded card), right ≈ 1fr (visual panel).
- **Left card:** white, 16px radius, 40px padding, 340–440px min-height. Contains H1 48px 900 (-1.4 tracking), short paragraph 15–17px, primary orange CTA.
- **Right panel:** solid brand-blue, 16px radius. Shows a plain price/headline block — label above, big 72px price, supporting note below.
- No tilted badges, no decorative triangles, no fake QR.

### 3. App promotion band
- **Band:** full-bleed, brand-blue, 64px vertical padding, white text.
- **Grid:** 2-col inside container. Left column: H2 44px 900 (-1.2 tracking), paragraph 15–17px on `#CBD7E6` (pale blue tint), white primary CTA (white bg + blue text, same 10px-radius recipe).
- **Right column:** a single inner visual panel (darker blue `#00447a`, 16px radius, 260px min-height) hosting one small info card (white, 12px radius, 20px padding, orange status dot left, bold label right).

### 4. Welcome paragraph
- **Band:** white, 48–64px vertical padding, 1px bottom border.
- Content: single centered paragraph, 18px 600, `--brand-blue`, max-width 820px, line-height 1.55.

### 5. Menu categories
- **Band:** white, 64px vertical padding.
- **Header:** `sec-head` — H2 "Nuestro menú" 36px 900 (-0.8 tracking) on the left; "Ver todo →" link on the right, 14px 700 blue.
- **Grid:** 6 columns, 16px gap. Each tile:
  - Background cream, 16px radius, 24×16 padding, min-height 160px.
  - Contents stacked centered: icon 32–40px (orange on cream), name 14px 800 `--brand-ink`, subtle hover lift.
  - Responsive: 6 → 3 at ≤1000px, 3 → 2 at ≤560px.

### 6. Ordering / usage 2-col
- **Band:** `--brand-grey` background, 64px vertical padding.
- **Header:** `sec-head` H2 "Cómo usar Grabbo" 36px 900.
- **Grid:** 2 columns, 20px gap, responsive to single column ≤720px. Each card:
  - White bg, 16px radius, 32px padding.
  - Kicker H3 uppercase blue 13px 900 with 1px tracking.
  - Bold lede 22px 900 ink.
  - Paragraph 15px body, max 420px.
  - Primary CTA (orange) at bottom.

### 7. News / novedades
- **Band:** white, 64px vertical padding.
- **Header:** H2 "Novedades" 36px 900 + "Ver todo →" on right.
- **Grid:** 3 columns, 24px gap, collapses to 1 column ≤900px. Each card:
  - Flat color placeholder (cream / pale blue / peach) with 16:10 aspect ratio, 16px radius.
  - Meta caption 11px 700, 0.8px tracking, uppercase, muted.
  - Title 18px 800 ink, -0.3 tracking, 1.3 line-height.
  - "Leer más →" link 14px 700 blue.

### 8. Newsletter strip
- **Band:** `--brand-cream`, 56px vertical padding, centered.
- H2 32px 900 blue (-0.6 tracking).
- Small paragraph 15px body, max-width 520px.
- Inline email input + orange CTA, 10px radius, pill-like form (input + button inside one rounded white container with a 1px border).

### 9. Footer
- **Band:** `--brand-ink` background, 56px top / 32px bottom padding.
- **Top row grid:** 1.4fr brand column + 3 × 1fr link columns, 48px gap.
  - Brand column: logo lockup, tagline 14px, max 280px.
  - Link columns: H3 uppercase 12px 800 1px tracking, list items 14px, hover to white.
- **Divider line:** `#1A2740`, 40px top margin.
- **Bottom row:** copyright on left ("© {year} Grabbo Inc. · Todos los precios en USD."), 4 social icons on right.

## Deliverables

- `app/views/landing/index.html.erb` — sections 1–9 using the partial `_icons.html.erb` for SVGs (logo mark, category icons, socials).
- `app/assets/stylesheets/landing.css` — brand tokens + per-section styles, no decorative ornaments.
- `public/icon.svg` — triangle-with-bite logo served as favicon.

## Not implementing (explicit non-goals)

- Reproducing reference copy, product names, or taglines (trademark / copyright).
- Downloading reference imagery (copyright). All image slots stay as flat color or solid panels; real product photography is a separate deliverable.
- The reference's logo or yellow CTA color.
- Barlow font self-hosting — using Inter 500–900 via Google Fonts for now; swap to a locally-bundled sans when we lock the final wordmark.
- The stroked `hollow-blue` text effect — Pencil can't render it and on the web we simulate with a low-alpha fill since `-webkit-text-stroke` quality varies by engine.
