"""Scrape greggs.com with Scrapling's DynamicFetcher, running in-page JS to
pull the visual tokens we need to faithfully rebuild the landing.

Outputs a JSON blob at /tmp/grabbo-refs/greggs-tokens.json.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

from scrapling import DynamicFetcher

OUT_DIR = Path("/tmp/grabbo-refs")
OUT_DIR.mkdir(parents=True, exist_ok=True)
OUT_FILE = OUT_DIR / "greggs-tokens.json"

# In-page JavaScript. Returns a plain object; scrapling/playwright JSON-serializes the result.
JS = r"""
() => {
  const rootStyle = getComputedStyle(document.documentElement);
  const tailwindColorVars = [
    "--color-brand-primary-blue", "--color-brand-primary-yellow",
    "--color-brand-primary-orange", "--color-brand-primary-red",
    "--color-brand-primary-grey", "--color-brand-primary-white",
    "--color-brand-secondary-blue", "--color-brand-secondary-yellow"
  ];
  const vars = Object.fromEntries(
    tailwindColorVars.map(k => [k, rootStyle.getPropertyValue(k).trim()])
  );

  const fonts = [...document.fonts].map(f =>
    `${f.family} | weight=${f.weight} style=${f.style} status=${f.status}`
  );

  const pick = el => {
    if (!el) return null;
    const s = getComputedStyle(el);
    return {
      tag: el.tagName,
      text: (el.innerText || "").trim().slice(0, 160),
      font: s.fontFamily,
      size: s.fontSize,
      weight: s.fontWeight,
      style: s.fontStyle,
      lineHeight: s.lineHeight,
      letterSpacing: s.letterSpacing,
      color: s.color,
      background: s.backgroundColor,
      textStroke: s.webkitTextStroke || null,
      textFillColor: s.webkitTextFillColor || null,
      className: el.className || null
    };
  };

  const headings = [...document.querySelectorAll("h1, h2, h3")]
    .slice(0, 20)
    .map(pick);

  const hollowSpans = [...document.querySelectorAll("[class*='hollow']")]
    .slice(0, 10)
    .map(pick);

  const sections = [...document.querySelectorAll("section, [data-component]")]
    .slice(0, 25)
    .map(s => {
      const st = getComputedStyle(s);
      return {
        component: s.dataset.component || s.tagName,
        className: (s.className || "").slice(0, 120),
        background: st.backgroundColor,
        padding: st.padding,
        width: s.getBoundingClientRect().width,
        height: s.getBoundingClientRect().height
      };
    });

  const buttons = [...document.querySelectorAll("a.Button, button, [class*='btn'], [class*='Button']")]
    .slice(0, 10)
    .map(b => {
      const s = getComputedStyle(b);
      return {
        text: (b.innerText || "").trim().slice(0, 40),
        bg: s.backgroundColor,
        color: s.color,
        borderRadius: s.borderRadius,
        padding: s.padding,
        fontSize: s.fontSize,
        fontWeight: s.fontWeight
      };
    });

  const navItems = [...document.querySelectorAll("header a, header button")]
    .slice(0, 15)
    .map(a => ({
      text: (a.innerText || "").trim(),
      href: a.getAttribute("href")
    }))
    .filter(x => x.text);

  const images = [...document.querySelectorAll("img")]
    .filter(i => i.naturalWidth > 80 && i.naturalHeight > 80)
    .slice(0, 20)
    .map(i => ({
      alt: i.alt || "",
      src: (i.currentSrc || i.src || "").slice(0, 200),
      w: i.naturalWidth,
      h: i.naturalHeight,
      display: getComputedStyle(i).display
    }));

  return {
    title: document.title,
    bodyFont: getComputedStyle(document.body).fontFamily,
    bodyBg: getComputedStyle(document.body).backgroundColor,
    tailwindVars: vars,
    fonts,
    navItems,
    headings,
    hollowSpans,
    sections,
    buttons,
    images
  };
}
"""


def main() -> int:
    def page_action(page):
        # Let the dynamic content settle, then run our JS.
        page.wait_for_load_state("networkidle", timeout=45_000)
        # Scroll to bottom so lazy sections and images hydrate.
        page.evaluate(
            "async () => { for (let y = 0; y < document.body.scrollHeight; y += 600) {"
            " window.scrollTo(0, y); await new Promise(r => setTimeout(r, 120)); } "
            " window.scrollTo(0, 0); }"
        )
        page.wait_for_load_state("networkidle", timeout=30_000)
        result = page.evaluate(JS)
        # Stash on the page so we can grab it from the outer scope via data attr,
        # but simpler: write to a file from here directly.
        OUT_FILE.write_text(json.dumps(result, indent=2, ensure_ascii=False))
        return page

    DynamicFetcher.fetch(
        "https://www.greggs.com/",
        headless=True,
        network_idle=True,
        load_dom=True,
        timeout=60_000,
        wait=1_500,
        page_action=page_action,
        real_chrome=False,
    )

    print(f"Wrote {OUT_FILE}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
