"""Audit the built site (site/*.html) and the palette: python3 _src/audit.py   (run `npx vite build` first).

Fails (exit 1) on: a palette pair under 30 CIE76 apart or a contrast under its floor, a broken link or anchor, a dead href="#", a
duplicate id, bad JSON-LD, a relative og:image, a missing or disagreeing Shadw/Vercel file, and a committed secret pattern in any sketch.
Standard library only.
"""
import colorsys
import html
import json
import math
import pathlib
import re
import sys
from itertools import combinations

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "site"
REPO = "Homestead"
DOMAIN = f"https://{REPO.lower()}.shadw.app/"
EXCLUDED = {"ESP/Email/SMTP-bot-2/SMTP-bot-2.ino"}


def sketches_on_disk():
    return sorted(str(p.relative_to(ROOT)) for p in ROOT.rglob("*.ino") if not ({".git", "node_modules", "site", "static", ".svelte-kit"} & set(p.parts)))


# palette: a warm workshop page, a green circuit board, and the two colours of a yellow-and-blue OLED
GROUND, CARD = "#F3EEE2", "#FFFFFF"
INK, MUTED = "#1B1F1A", "#55584E"
PCB, PCB_DARK, SILK = "#1E6B4A", "#154E36", "#F6F2E6"
GREEN, AMBER, RUST, BLUE = "#1E6B4A", "#8A5200", "#B3261E", "#1F5FA8"
HERO = "#103D2B"   # the bench the board sits on
PANEL, PIX_Y, PIX_B, GOLD = "#0B0E0C", "#FFC247", "#5BC8FF", "#D9A441"
WORDS = "no one two three four five six seven eight nine ten eleven twelve".split()
VIOLET = "#6B3FA0"
HUES = {"green": GREEN, "amber": AMBER, "rust": RUST, "blue": BLUE, "violet": VIOLET}
WOODCOL = "#5A3A1E"   # the cabinet
# one hue per section of the homestead
SECTIONS = {"code": ("Code", BLUE), "wood": ("Wood", AMBER), "garden": ("Garden", GREEN), "soil": ("Soil", VIOLET), "coop": ("Coop", RUST)}


# ---------- colour maths

def rgb(h):
    h = h.lstrip("#")
    return [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]


def lum(h):
    f = lambda c: c / 12.92 if c <= .03928 else ((c + .055) / 1.055) ** 2.4
    r, g, b = rgb(h)
    return .2126 * f(r) + .7152 * f(g) + .0722 * f(b)


def contrast(a, b):
    la, lb = sorted([lum(a), lum(b)], reverse=True)
    return (la + .05) / (lb + .05)


def lab(h):
    r, g, b = [(c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4) for c in rgb(h)]
    x, y, z = (.4124 * r + .3576 * g + .1805 * b) / .95047, .2126 * r + .7152 * g + .0722 * b, (.0193 * r + .1192 * g + .9505 * b) / 1.08883
    f = lambda t: t ** (1 / 3) if t > .008856 else 7.787 * t + 16 / 116
    return 116 * f(y) - 16, 500 * (f(x) - f(y)), 200 * (f(y) - f(z))


def delta_e(a, b):
    return math.dist(lab(a), lab(b))


def palette_report():
    rows, bad = [], []
    for (an, ah), (bn, bh) in combinations(HUES.items(), 2):
        d = delta_e(ah, bh)
        rows.append((an, bn, d))
        if d < 30:
            bad.append(f"dE {an} / {bn} = {d:.1f} < 30")
    for n, h in HUES.items():
        if contrast("#FFFFFF", h) < 4.5:
            bad.append(f"white text on the {n} drawer = {contrast('#FFFFFF', h):.2f} < 4.5")
    for sn, sv in (("ground", GROUND), ("card", CARD)):
        for n, h in list(HUES.items()) + [("ink", INK), ("muted", MUTED)]:
            if contrast(h if n in HUES else (INK if n == "ink" else MUTED), sv) < 4.5:
                bad.append(f"{n} on {sn} < 4.5")
    for n, h in (("silkscreen", SILK),):
        if contrast(h, PCB) < 4.5:
            bad.append(f"{n} on the circuit board = {contrast(h, PCB):.2f} < 4.5")
    for n, h in (("silkscreen", SILK), ("white", "#FFFFFF"), ("amber pixel colour used for the kicker", PIX_Y)):
        if contrast(h, HERO) < 4.5:
            bad.append(f"{n} on the hero = {contrast(h, HERO):.2f} < 4.5")
    if contrast(SILK, PCB_DARK) < 4.5:
        bad.append("silkscreen on dark board < 4.5")
    for n, h in (("amber pixels", PIX_Y), ("blue pixels", PIX_B)):
        if contrast(h, PANEL) < 7:
            bad.append(f"{n} on the screen < 7")
    return rows, bad


def check_pages(pages):
    bad = []
    names = set(pages)
    for n, s in pages.items():
        for href in re.findall(r'href="([^"#]+?)(?:#([^"]*))?"', s):
            t = href[0]
            if t.startswith(("http", "mailto:")) or t.endswith((".css", ".svg", ".txt", ".xml", ".png", ".js")) or t.startswith("_app/") or t.startswith("/_app/"):
                continue
            t = t.lstrip("/") or "index"
            if t.replace(".html", "") not in names:
                bad.append(f"{n}: link to missing page {t}")
        for frag in re.findall(r'href="#([^"]+)"', s):
            if f'id="{frag}"' not in s:
                bad.append(f"{n}: missing #{frag}")
        for tp, fr in re.findall(r'href="/?([a-z0-9-]+)(?:\.html)?#([^"]+)"', s):
            if f'id="{fr}"' not in pages.get(tp, ""):
                bad.append(f"{n}: {tp}.html#{fr} missing")
        ids = re.findall(r' id="([^"]+)"', s)
        bad += [f"{n}: duplicate id {i}" for i in sorted(set(ids)) if ids.count(i) > 1]
        for block in re.findall(r'<script type="application/ld\+json">(.*?)</script>', s, re.S):
            json.loads(block)
        m = re.search(r'property="og:image" content="([^"]+)"', s)
        if m and not m.group(1).startswith(DOMAIN):
            bad.append(f"{n}: og:image not absolute on {DOMAIN}")
        if n != "404" and len(re.findall(r"<h1[ >]", s)) != 1:
            bad.append(f"{n}: needs exactly one h1")
        if 'href="#"' in s:
            bad.append(f"{n}: dead link href=#")
    return bad


SECRET_RES = [r'(?i)\b(apikey|api_key|appid|token)\b\s*[=:]\s*"[0-9a-f]{24,}"', r'"[0-9a-f]{32}"', r'(?i)password\s*=\s*"(?!your|REPLACE|\s*")[^"]{3,}"']


def check_secrets():
    bad = []
    for ino in sketches_on_disk():   # secrets are checked in every sketch, listed or not
        txt = (ROOT / ino).read_text(encoding="utf-8", errors="replace")
        for rx in SECRET_RES:
            if re.search(rx, txt):
                bad.append(f"{ino}: looks like a committed secret ({rx})")
    return bad


def check_shadw():
    bad = []
    want = {"framework": None, "installCommand": "", "buildCommand": "", "outputDirectory": "site", "cleanUrls": True, "fluid": True}
    try:
        j = json.loads((ROOT / "vercel.json").read_text())
        bad += [f"root vercel.json: {k} = {j.get(k)!r}, want {v!r}" for k, v in want.items() if j.get(k) != v]
    except Exception as ex:
        bad.append(f"root vercel.json: {ex}")
    try:
        j = json.loads((OUT / "vercel.json").read_text())
        if j.get("outputDirectory") != ".":
            bad.append("site/vercel.json outputDirectory must be '.'")
        bad += [f"site/vercel.json: {k} = {j.get(k)!r}" for k in ("framework", "installCommand", "buildCommand", "cleanUrls", "fluid") if j.get(k) != want[k]]
    except Exception as ex:
        bad.append(f"site/vercel.json: {ex}")
    try:
        fj = json.loads((ROOT / "fluid.json").read_text())
        if fj.get("project") != REPO.lower() or fj.get("static_dir") != "site" or fj.get("routes") != [{"pattern": "/", "target": "static"}]:
            bad.append(f"fluid.json disagrees: {fj}")
    except Exception as ex:
        bad.append(f"fluid.json: {ex}")
    ri = (ROOT / "index.html").read_text() if (ROOT / "index.html").exists() else ""
    if "site/" not in ri or "refresh" not in ri.lower():
        bad.append("root index.html must redirect to site/")
    vi = (ROOT / ".vercelignore").read_text() if (ROOT / ".vercelignore").exists() else ""
    if "/_src/" not in vi.split():
        bad.append(".vercelignore must anchor /_src/ at the root")
    return bad




def load_pages():
    pages = {}
    for f in sorted(OUT.glob("*.html")):
        pages[f.stem] = f.read_text(encoding="utf-8")
    return pages


def main():
    rows, bad = palette_report()
    pages = load_pages()
    bad += check_secrets() + check_pages(pages) + check_shadw()
    for need in ("og.png", "favicon.svg", "sitemap.xml", "robots.txt", "llms.txt", "vercel.json"):
        if not (OUT / need).exists():
            bad.append(f"site/{need} missing")
    if bad:
        sys.exit("problems:\n  " + "\n  ".join(bad))
    print(f"audited {len(pages)} pages; palette min dE {min(r[2] for r in rows):.1f}; links, ids, JSON-LD, contrast, secrets and Shadw files checked")


if __name__ == "__main__":
    main()
