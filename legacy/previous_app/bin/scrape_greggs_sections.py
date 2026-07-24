"""Section-level scrape of greggs.com. For each top-level section under <main>
(plus nav + footer) we capture layout, typography and child-component counts so
we can rebuild a structurally-matched Grabbo landing.

The output at /tmp/grabbo-refs/greggs-sections.json is a JSON array where each
entry describes one section block. It's deliberately *tokens only* — no prose
copy is written into the plan files the project consumes. We look at this JSON
to decide anatomy (columns, grids, paddings, type scale), not to copy words.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

from scrapling import DynamicFetcher

OUT = Path("/tmp/grabbo-refs/greggs-sections.json")
OUT.parent.mkdir(parents=True, exist_ok=True)

JS = r"""
() => {
  const px = s => parseFloat(s) || 0;
  const rect = el => { const r = el.getBoundingClientRect(); return { w: Math.round(r.width), h: Math.round(r.height) }; };
  const styleOf = el => getComputedStyle(el);

  const text = el => {
    const s = styleOf(el);
    return {
      tag: el.tagName,
      font: s.fontFamily,
      size: s.fontSize,
      weight: s.fontWeight,
      style: s.fontStyle,
      lineHeight: s.lineHeight,
      letterSpacing: s.letterSpacing,
      color: s.color,
      textAlign: s.textAlign,
      transform: s.textTransform
    };
  };

  const pickBox = el => {
    const s = styleOf(el);
    const r = rect(el);
    return {
      bg: s.backgroundColor,
      padding: s.padding,
      margin: s.margin,
      width: r.w,
      height: r.h,
      display: s.display,
      gridCols: s.gridTemplateColumns,
      gridRows: s.gridTemplateRows,
      gap: s.gap,
      flexDirection: s.flexDirection,
      justifyContent: s.justifyContent,
      alignItems: s.alignItems,
      borderRadius: s.borderRadius
    };
  };

  // Greggs wraps everything in main > div.page > [section, section, ...].
  // Walk one level deeper if we see that pattern so we get real sections.
  const main = document.querySelector("main") || document.body;
  const sections = [];
  if (document.querySelector("header")) sections.push({ role: "header", el: document.querySelector("header") });
  const firstChild = main.firstElementChild;
  const sectionHost = (firstChild && main.children.length === 1 && firstChild.children.length > 2)
    ? firstChild : main;
  for (const el of sectionHost.children) sections.push({ role: "main-child", el });
  if (document.querySelector("footer")) sections.push({ role: "footer", el: document.querySelector("footer") });

  return sections.slice(0, 30).map(({ role, el }) => {
    const info = {
      role,
      component: el.dataset?.component || null,
      tag: el.tagName,
      className: (el.className && typeof el.className === "string") ? el.className.slice(0, 180) : null,
      box: pickBox(el),
      childCount: el.children.length,
      headings: [...el.querySelectorAll("h1, h2, h3")]
        .slice(0, 6)
        .map(h => ({
          tag: h.tagName,
          text: (h.innerText || "").trim().slice(0, 120),
          style: text(h),
          spans: [...h.querySelectorAll("span")].slice(0, 4).map(sp => ({
            className: sp.className || null,
            text: (sp.innerText || "").trim().slice(0, 80),
            style: text(sp)
          }))
        })),
      links: [...el.querySelectorAll("a")].slice(0, 20).map(a => ({
        text: (a.innerText || "").trim().slice(0, 40),
        href: a.getAttribute("href") || null
      })).filter(x => x.text),
      buttons: [...el.querySelectorAll("button, a.Button, a[class*='btn'], [role='button']")]
        .slice(0, 6)
        .map(b => {
          const s = styleOf(b);
          return {
            text: (b.innerText || "").trim().slice(0, 40),
            bg: s.backgroundColor,
            color: s.color,
            radius: s.borderRadius,
            padding: s.padding,
            fontSize: s.fontSize,
            fontWeight: s.fontWeight
          };
        }),
      imageCount: el.querySelectorAll("img, picture").length,
      imageSamples: [...el.querySelectorAll("img, picture img")]
        .filter(i => i.naturalWidth > 100)
        .slice(0, 4)
        .map(i => ({ alt: i.alt || "", w: i.naturalWidth, h: i.naturalHeight, ratio: +(i.naturalWidth / Math.max(1, i.naturalHeight)).toFixed(2) })),
      cards: [...el.querySelectorAll("article, [class*='Card'], li")].slice(0, 12).map(c => {
        const s = styleOf(c);
        const r = rect(c);
        return {
          tag: c.tagName,
          className: (typeof c.className === "string") ? c.className.slice(0, 100) : null,
          bg: s.backgroundColor,
          radius: s.borderRadius,
          w: r.w,
          h: r.h
        };
      }).filter(c => c.w > 50 && c.h > 50).slice(0, 8)
    };
    return info;
  });
}
"""


def main() -> int:
    def page_action(page):
        page.wait_for_load_state("networkidle", timeout=45_000)
        # Scroll the full page so lazy content hydrates.
        page.evaluate(
            "async () => { for (let y = 0; y < document.body.scrollHeight; y += 600) {"
            " window.scrollTo(0, y); await new Promise(r => setTimeout(r, 150)); }"
            " window.scrollTo(0, 0); }"
        )
        page.wait_for_load_state("networkidle", timeout=30_000)
        data = page.evaluate(JS)
        OUT.write_text(json.dumps(data, indent=2, ensure_ascii=False))
        return page

    DynamicFetcher.fetch(
        "https://www.greggs.com/",
        headless=True,
        network_idle=True,
        load_dom=True,
        timeout=60_000,
        wait=2_000,
        page_action=page_action,
    )
    print(f"Wrote {OUT}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
