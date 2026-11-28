"""Build the Homestead front end into site/ from the repository's own sketches. Python 3, standard library only.

    python3 _src/build.py

Needs PyYAML for the data pages (python3 -m pip install pyyaml). Reads: every .ino in the repo, data/**/*.yaml (sourced reference tables), _src/data/groups.json (the groups and their one-line purpose), _src/review/*.json (the
per-sketch purpose, hardware and review findings), data/woodshop/sealers.yaml. Writes: site/*.html, site/sitemap.xml,
robots.txt, llms.txt, favicon.svg. Fails (exit 1) on: a sketch with no catalog entry or a catalog entry with no sketch, a
palette pair under 30 CIE76 apart or a contrast under its floor, a broken link or anchor, a duplicate id, bad JSON-LD, a relative
og:image, a missing or disagreeing Shadw/Vercel file, and a committed secret pattern in any sketch.
"""
import colorsys
import html
import json
import math
import pathlib
import re
import sys
from itertools import combinations

import yaml

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from font import G as FONT

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "_src"
OUT = ROOT / "site"
NAME = "Homestead"
REPO = "Homestead"
DOMAIN = f"https://{REPO.lower()}.shadw.app/"
GH = "https://github.com/SolutionsAsService/Homestead"
e = html.escape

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


# ---------- data

def load_data():
    """The sourced reference tables: data/<section>/<name>.yaml."""
    d = {}
    for name, path in (("sealers", "woodshop/sealers.yaml"), ("firewood", "woodshop/firewood.yaml"), ("compost", "soil/compost.yaml"), ("vegetables", "garden/vegetables.yaml"), ("chickens", "coop/chickens.yaml")):
        d[name] = yaml.safe_load((ROOT / "data" / path).read_text(encoding="utf-8"))
    d["sealers"] = {"items": d["sealers"]["natural_wood_sealers"]}
    return d


def load_groups():
    return json.loads((SRC / "data" / "groups.json").read_text(encoding="utf-8"))


def load_review():
    out = {}
    for f in sorted((SRC / "review").glob("*.json")):
        for it in json.loads(f.read_text(encoding="utf-8")):
            p = ROOT / it["path"]
            nlines = len(p.read_text(encoding="utf-8", errors="replace").splitlines()) if p.exists() else 0
            for i in it.get("issues", []):
                if not isinstance(i.get("line"), int) or i["line"] > nlines + 40:   # the reviewers' line numbers are pre-fix; far past the end is a mistake
                    i["line"] = None
            out[it["path"]] = it
    return out


# left out of the site on purpose: its message text is abusive and it sends automatically, so it should not be advertised or run
EXCLUDED = {"ESP/Email/SMTP-bot-2/SMTP-bot-2.ino"}


def sketches_on_disk():
    return sorted(str(p.relative_to(ROOT)) for p in ROOT.rglob("*.ino") if ".git" not in p.parts and "site" not in p.parts)


def group_of(path, groups, needs_wifi=False):
    parent = str(pathlib.Path(path).parent.parent)  # the folder above the sketch's own folder
    for g in groups:
        ps = g["path"] if isinstance(g["path"], list) else [g["path"]]
        if parent in ps:
            # Wi-Fi gadgets that sit loose in ESP/basic belong with the clocks, weather and markets sketches
            if g["id"] == "basics" and needs_wifi:
                return "clocks"
            return g["id"]
    return None


# ---------- the OLED on its board: the one drawing

def put(bitmap, text, x, y, scale, colour):
    for ch in text:
        g = FONT[ch]
        for r, row in enumerate(g):
            for c, v in enumerate(row):
                if v == "X":
                    for dy in range(scale):
                        for dx in range(scale):
                            bitmap[(x + c * scale + dx, y + r * scale + dy)] = colour
        x += 6 * scale
    return x


def oled_bitmap(count):
    bm = {}
    put(bm, "HOMESTEAD", 11, 2, 2, "y")
    put(bm, f"{count} SKETCHES", 11, 21, 1, "b")
    put(bm, "ESP32", 88, 21, 1, "b")
    return bm


def board(count):
    S = 4                      # screen pixel size in drawing units
    bm = oled_bitmap(count)
    sx, sy = 64, 62
    lit = {"y": [], "b": []}
    for (px, py), c in sorted(bm.items()):
        assert 0 <= px < 128 and 0 <= py < 32, (px, py)
        lit[c].append(f'M{sx + px * S + .3:.1f} {sy + py * S + .3:.1f}h{S - .6:.1f}v{S - .6:.1f}h-{S - .6:.1f}z')
    pins = ""
    for i, lab_ in enumerate(("GND", "VCC", "SCL", "SDA")):
        cx = 232 + i * 58
        pins += f'<circle cx="{cx}" cy="290" r="13" fill="{GOLD}"/><circle cx="{cx}" cy="290" r="5" fill="{PCB_DARK}"/><text class="b-silk" x="{cx}" y="324" text-anchor="middle">{lab_}</text>'
    holes = "".join(f'<circle cx="{x}" cy="{y}" r="11" fill="{HERO}"/><circle cx="{x}" cy="{y}" r="11" fill="none" stroke="{GOLD}" stroke-width="4"/>' for x, y in ((32, 30), (608, 30), (32, 330), (608, 330)))
    desc = (f"A small yellow-and-blue OLED module on a green circuit board, drawn flat. The screen is 128 by 32 pixels and shows HOMESTEAD in large amber letters and {count} SKETCHES and ESP32 in blue. "
            "Four gold pins are labelled GND, VCC, SCL and SDA, and the board says SSD1306, I2C address 0x3C.")
    return (f'<svg class="board" viewBox="0 0 640 360" role="img" aria-label="{e(desc)}">'
            f'<rect x="0" y="0" width="640" height="360" rx="26" fill="{PCB}"/>'
            f'<rect x="50" y="46" width="540" height="164" rx="8" fill="{PCB_DARK}"/>'
            f'<rect x="{sx - 6}" y="{sy - 6}" width="{128 * S + 12}" height="{32 * S + 12}" rx="4" fill="{PANEL}"/>'
            f'<path d="{"".join(lit["y"])}" fill="{PIX_Y}"/><path d="{"".join(lit["b"])}" fill="{PIX_B}"/>'
            f'{holes}{pins}'
            f'<text class="b-silk" x="64" y="250">SSD1306 · I2C 0x3C</text>'
            f'<text class="b-silk" x="64" y="276">128 x 32</text></svg>')


def favicon():
    bm = {}
    put(bm, "H", 1, 1, 1, "y")
    cells = "".join(f'M{x} {y}h1v1h-1z' for (x, y) in sorted(bm))
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><rect width="16" height="16" rx="3" fill="{PCB}"/>'
            f'<rect x="1" y="3" width="14" height="10" rx="1" fill="{PANEL}"/><path transform="translate(4 3)" d="{cells}" fill="{PIX_Y}"/></svg>')


# ---------- layout

def link(path):
    return f"{GH}/blob/main/{path}"


def layout(name, title, description, body, crumb=None):
    url = DOMAIN if name == "index" else DOMAIN + name
    nav_items = [("index", "Home"), ("code", "Code"), ("wood", "Wood"), ("garden", "Garden"), ("soil", "Soil"), ("coop", "Coop")]
    section = "code" if name in ("code", "sketches", "start", "review") or name.startswith("g-") else name
    nav = "".join(f'<li><a href="{i}.html"{" aria-current=\"page\"" if i == section else ""}>{l}</a></li>' for i, l in nav_items)
    hue = SECTIONS[section][1] if section in SECTIONS else PCB
    graph = [{"@type": "WebSite", "@id": DOMAIN + "#site", "url": DOMAIN, "name": NAME, "inLanguage": "en"},
             {"@type": "WebPage", "@id": url + "#page", "url": url, "name": title, "description": description, "isPartOf": {"@id": DOMAIN + "#site"}}]
    if crumb:
        graph.append({"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "Home", "item": DOMAIN}, {"@type": "ListItem", "position": 2, "name": crumb, "item": url}]})
    ld = json.dumps({"@context": "https://schema.org", "@graph": graph}, ensure_ascii=False)
    meta = "" if name == "404" else f"""<link rel="canonical" href="{url}">
<meta property="og:type" content="website">
<meta property="og:site_name" content="{NAME}">
<meta property="og:title" content="{e(title)}">
<meta property="og:description" content="{e(description)}">
<meta property="og:url" content="{url}">
<meta property="og:image" content="{DOMAIN}og.png">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta property="og:image:alt" content="A wooden parts cabinet with five coloured drawers labelled CODE, WOOD, GARDEN, SOIL and COOP in pixel letters.">
<meta name="twitter:card" content="summary_large_image">
<script type="application/ld+json">{ld}</script>"""
    robots = "noindex" if name == "404" else "index, follow, max-image-preview:large"
    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{e(title)}</title>
<meta name="description" content="{e(description)}">
<meta name="robots" content="{robots}">
<meta name="theme-color" content="{PCB}">
<meta name="color-scheme" content="light">
<link rel="icon" href="favicon.svg" type="image/svg+xml">
{meta}
<link rel="stylesheet" href="css/site.css">
</head>
<body style="--hue:{hue}">
<a class="skip" href="#main">Skip to the content</a>
<header class="top">
  <div class="wrap top-in">
    <a class="brand" href="index.html" aria-label="{NAME}, home"><span class="chip" aria-hidden="true"></span><span>{NAME}</span></a>
    <nav aria-label="Main"><ul class="nav">{nav}</ul></nav>
  </div>
</header>
<main id="main">
{body}
</main>
<footer class="foot">
  <div class="wrap">
    <p class="stamp"><strong>Hobby project, not advice.</strong> The sketches are unsupported and this review compiled and ran none of them. The numbers on the Wood, Garden, Soil and Coop pages are copied from the extension pages named under each table and apply to their region: check them against your own conditions before relying on them.</p>
    <p class="fine"><a href="{GH}">Source on GitHub</a> · MIT licence · <a href="code.html">Code</a> · <a href="start.html">How to start</a> · <a href="review.html">What the review found</a></p>
  </div>
</footer>
</body>
</html>
"""


def plate(label, count):
    """The drawer's label plate in the pixel font, repeated on the section's own pages."""
    S = 4
    bm = {}
    put(bm, label.upper(), 2, 2, 1, "y")
    n = str(count)
    w = 6 * len(label) + 6 * len(n) + 10
    put(bm, n, w - 2 - (6 * len(n) - 1), 2, 1, "b")
    px = {"y": [], "b": []}
    for (gx, gy), c in sorted(bm.items()):
        px[c].append(f"M{gx * S} {gy * S}h{S}v{S}h-{S}z")
    return (f'<svg class="plate" viewBox="0 0 {w * S} {11 * S}" aria-hidden="true" focusable="false"><rect width="{w * S}" height="{11 * S}" rx="6" fill="{PANEL}"/>'
            f'<path d="{"".join(px["y"])}" fill="{PIX_Y}"/><path d="{"".join(px["b"])}" fill="{PIX_B}"/></svg>')


def band(kicker, h1, plain, pl=None):
    return f'<div class="band"><header class="page-head wrap">{plate(*pl) if pl else ""}<p class="kicker">{kicker}</p><h1>{h1}</h1><p class="plain">{plain}</p></header></div>'


STATUS = {"works as far as reading shows": ("No defect seen", "ok"), "has defects": ("Defects found", "bad"), "unclear": ("Unclear", "unk")}


def chips(items):
    return "".join(f'<li>{e(i)}</li>' for i in items)


def sketch_card(s):
    label, cls = STATUS.get(s.get("status"), ("Unclear", "unk"))
    issues = s.get("issues", [])
    if label == "Defects found" and any(i.get("fixed") for i in issues):
        label = "Defects found, some fixed"
    det = ""
    if issues:
        rows = "".join(f'<li class="iss iss-{e(i["severity"])}"><span class="sev">{e(i["severity"])}</span> <span class="ln">{"line " + str(i["line"]) if i["line"] else "line not located"}</span>{' <span class="fixed">Fixed in this change</span>' if i.get("fixed") else ""} {e(i["what"])} <span class="fix"><strong>Fix:</strong> {e(i["fix"])}</span></li>' for i in issues)
        det = f'<details class="issues"><summary>{len(issues)} review finding{"s" if len(issues) != 1 else ""}</summary><ul>{rows}</ul></details>'
    wifi = ('<a class="tag tag-link" href="start.html#secrets">Wi-Fi + secrets.h</a>' if s.get("uses_secrets") else '<span class="tag">Wi-Fi</span>') if s.get("needs_wifi") else ""
    pins = f'<p class="pins"><strong>Pins:</strong> {e(s["pins"])}</p>' if s.get("pins") else ""
    sid = re.sub(r"[^a-z0-9]+", "-", pathlib.Path(s["path"]).stem.lower()).strip("-")
    return (f'<li class="sk" id="{sid}"><div class="sk-head"><h3>{e(s["title"])}</h3><span class="badge badge-{cls}">{label}</span>{wifi}</div>'
            f'<p class="purpose">{e(s["purpose"])}</p>'
            f'<ul class="chips" aria-label="Hardware">{chips(s.get("hardware", []))}</ul>'
            f'<p class="libs"><strong>Libraries:</strong> {e(", ".join(s.get("libraries", [])) or "none")}</p>{pins}'
            f'{det}<p class="src"><a href="{link(s["path"])}">{e(s["path"])}</a></p></li>')


def page_code(groups, cat, count):
    by = {g["id"]: [s for s in cat if s["group"] == g["id"]] for g in groups}
    drawers = ""
    for g in groups:
        ss = by[g["id"]]
        hw = {}
        for s in ss:
            for h in s.get("hardware", []):
                if h not in ("ESP32", "Arduino"):
                    hw[h] = hw.get(h, 0) + 1
        top = [h for h, _ in sorted(hw.items(), key=lambda t: (-t[1], t[0]))[:3]]
        wifi = sum(1 for s in ss if s.get("needs_wifi"))
        drawers += (f'<li><a class="drawer" href="g-{g["id"]}.html"><span class="d-n">{len(ss)}</span><span class="d-t">{e(g["title"])}</span>'
                    f'<span class="d-b">{e(g["blurb"])}</span><span class="d-m">{"Wi-Fi: " + str(wifi) + " · " if wifi else ""}{e(", ".join(top)) if top else "No add-on parts"}</span></a></li>')
    body = f"""<section class="hero">
  <div class="wrap hero-grid">
    <div class="hero-text">
      <p class="kicker">Code · ESP32 and Arduino sketches</p>
      <h1>The sketches</h1>
      <p class="lead">{count} small sketches for hobby boards, grouped by what they do: clocks and weather, web servers, RFID, email, mesh and games, almost all of them drawing on one small OLED. Each one is listed here with what it does, what it needs and what a review found.</p>
      <p class="strap"><strong>Unsupported, uncompiled hobby sketches:</strong> read before you flash.</p>
      <p class="cta"><a class="btn" href="sketches.html">Browse all {count} sketches</a> <a class="btn btn-ghost" href="start.html">How to start</a></p>
    </div>
    <figure class="board-fig">{board(count)}<figcaption>Drawn flat from the part most sketches drive: a 128 x 32 SSD1306 OLED at I2C address 0x3C. The words on the screen are the pixels the page counts.</figcaption></figure>
  </div>
</section>
<section class="wrap block" aria-labelledby="g-h">
  <h2 id="g-h">{WORDS[len(groups)].capitalize()} groups</h2>
  <ul class="drawers">{drawers}</ul>
</section>
<section class="wrap block" aria-labelledby="o-h">
  <h2 id="o-h">Beyond the code</h2>
  <p>Homestead 2.0 also keeps sourced reference tables for <a href="wood.html">the wood pile</a>, <a href="garden.html">the garden</a>, <a href="soil.html">compost</a> and <a href="coop.html">the coop</a>; start from the <a href="index.html">home page</a>.</p>
</section>"""
    return layout("code", "Homestead code: ESP32 and Arduino sketches, what each one does", f"{count} hobby sketches for ESP32 and Arduino boards, grouped and explained: clocks, weather, web servers, RFID, email, mesh and games, with what each needs and what a code review found.", body)


def page_sketches(groups, cat, count):
    rows = ""
    gt = {g["id"]: g.get("short", g["title"]) for g in groups}
    for s in sorted(cat, key=lambda s: (gt[s["group"]], s["title"])):
        label, cls = STATUS.get(s.get("status"), ("Unclear", "unk"))
        sid = re.sub(r"[^a-z0-9]+", "-", pathlib.Path(s["path"]).stem.lower()).strip("-")
        rows += (f'<tr><th scope="row"><a href="g-{s["group"]}.html#{sid}">{e(s["title"])}</a></th><td>{e(gt[s["group"]])}</td><td>{e(", ".join(h for h in s.get("hardware", []) if h not in ("ESP32", "Arduino")) or "none")}</td>'
                 f'<td>{("yes + secrets.h" if s.get("uses_secrets") else "yes") if s.get("needs_wifi") else "no"}</td><td><span class="badge badge-{cls}">{label}</span></td><td>{len(s.get("issues", []))}</td></tr>')
    body = f"""{band("Sketches", f"All {count} sketches", "54 of the repository's 55 sketches in one table (one email sketch is left out on purpose; see Start). Status is a by-reading review of the code as it was before the fixes: nothing was compiled or run. Open a group for what each one does, its pins and the review findings.")}
<section class="wrap block">
  <div class="filter"><label for="q">Filter</label> <input id="q" type="search" placeholder="weather, OLED, RFID, email..." autocomplete="off"> <button id="wf" type="button" class="tog" aria-pressed="false">Wi-Fi sketches only</button> <span id="shown" aria-live="polite"></span></div>
  <div class="tablewrap"><table class="all" id="t"><thead><tr><th scope="col">Sketch</th><th scope="col">Group</th><th scope="col">Add-on parts</th><th scope="col">Wi-Fi</th><th scope="col">Review</th><th scope="col">Findings</th></tr></thead><tbody>{rows}</tbody></table></div>
  <script>
  (function(){{var q=document.getElementById('q'),w=document.getElementById('wf'),rows=[].slice.call(document.querySelectorAll('#t tbody tr')),out=document.getElementById('shown');
  function go(){{var t=q.value.toLowerCase().trim(),n=0;rows.forEach(function(r){{var ok=(!t||r.textContent.toLowerCase().indexOf(t)>-1)&&(w.getAttribute('aria-pressed')!=='true'||r.cells[3].textContent.indexOf('yes')===0);r.hidden=!ok;if(ok)n++}});out.textContent=n+' of '+rows.length+' shown'}}
  q.addEventListener('input',go);w.addEventListener('click',function(){{w.setAttribute('aria-pressed',w.getAttribute('aria-pressed')==='true'?'false':'true');go()}});go()}})();
  </script>
</section>"""
    return layout("sketches", f"All {count} Homestead sketches in one table", f"A table of every Homestead sketch: group, add-on parts, whether it needs Wi-Fi, its review status and how many findings.", body, crumb="Sketches")


def page_group(g, cat, groups):
    ss = sorted([s for s in cat if s["group"] == g["id"]], key=lambda s: s["title"])
    n = len(ss)
    bugs = sum(1 for s in ss for i in s.get("issues", []) if i["severity"] == "bug")
    cards = "".join(sketch_card(s) for s in ss)
    def _sid(s_):
        return re.sub(r"[^a-z0-9]+", "-", pathlib.Path(s_["path"]).stem.lower()).strip("-")
    quick = "".join(f'<li><a href="#{_sid(s_)}">{e(s_["title"])}</a>{" <span class=\"mini\">Wi-Fi</span>" if s_.get("needs_wifi") else ""}</li>' for s_ in ss)
    others = "".join(f'<li><a href="g-{o["id"]}.html">{e(o["title"])}</a></li>' for o in groups if o["id"] != g["id"])
    extra = ""
    if g["id"] == "rfid":
        extra = f'<p class="note">The wiring guide for this group is <a href="{GH}/blob/main/ESP/RFID/readme.md">ESP/RFID/readme.md</a>.</p>'
    body = f"""{band("Group", e(g["title"]), e(g["blurb"]))}
<section class="wrap block">
  <p class="count"><strong>{n}</strong> sketch{"es" if n != 1 else ""} · <strong>{bugs}</strong> bug finding{"s" if bugs != 1 else ""} from the review</p>
  <p class="note">Status and findings come from a read-through by reviewers, who were AI assistants, of the code as it was before fixes; the repository owner's checks covered 13 findings. Treat each as a lead, not a proven fault. Line numbers refer to the code as it was reviewed, before the fixes, so they can be a few lines off now, and a few findings could not be tied to a line. Nothing was compiled or run.</p>
  {extra}
  <nav class="quick" aria-label="Sketches in this group"><ul>{quick}</ul></nav>
  <ul class="sks">{cards}</ul>
  <nav class="other" aria-label="Other groups"><h2>Other groups</h2><ul>{others}</ul></nav>
</section>"""
    return layout(f"g-{g['id']}", f"{g['title']}: {n} Homestead sketches", f"{g['blurb']} {n} sketches with what each does, what it needs and the review findings.", body, crumb=g["title"])


def page_start(cat, count):
    libs = {}
    for s in cat:
        for l in s.get("libraries", []):
            libs[l] = libs.get(l, 0) + 1
    common = [l for l, _ in sorted(libs.items(), key=lambda t: (-t[1], t[0])) if l not in ("Wire", "SPI", "WiFi", "time", "Arduino", "math", "pgmspace")][:12]
    needs_secrets = sum(1 for s in cat if s.get("uses_secrets"))
    body = f"""{band("Start", "How to start", "From a clone to a sketch running on a board, in five steps. Nothing here needs more than a board, a USB cable and the Arduino IDE.")}
<section class="wrap block prose">
  <h2 id="clone">1. Get the sketches</h2>
  <p>Clone the repository: <code>git clone {GH}.git</code>. Every sketch sits in a folder with the same name, which is what the Arduino IDE needs to open it.</p>
  <h2 id="board">2. Pick a board and the libraries</h2>
  <p>Most sketches are written for an ESP32 and a 128 x 32 SSD1306 OLED at I2C address 0x3C on GPIO 21 (SDA) and 22 (SCL). Install the ESP32 board package, then the libraries a sketch lists. The libraries used most are: {e(", ".join(common))}.</p>
  <h2 id="secrets">3. Add your own Wi-Fi and keys</h2>
  <p>{needs_secrets} sketches read their Wi-Fi name, password and API keys from a file called <code>secrets.h</code> that is not in the repository. Run <code>python3 scripts/setup_secrets.py</code>: it copies <code>secrets.example.h</code> into each sketch folder that needs it, and you fill in your own values. The file is ignored by git so it cannot be committed by accident. For email sketches use an app password, not your normal one.</p>
  <h2 id="read">4. Read the sketch and its findings</h2>
  <p>Open the sketch's group page here: each card gives what it does, the pins it uses and the review findings. A sketch marked "Has defects" has at least one finding that may stop it working or make it unsafe to leave running.</p>
  <h2 id="upload">5. Upload, then watch the serial monitor</h2>
  <p>Set the serial monitor to 115200 baud (the rate the sketches use) and watch the first lines: a failed Wi-Fi join or a missing display is reported there.</p>
  <p class="note">{len(sketches_on_disk())} sketches are in the repository and {count} are listed on this site: one email sketch is left out on purpose because its message text is abusive and it sends automatically. It should not be run.</p>
  <p class="note">None of the {count} sketches has an automated test, and the review was done by reading, not by compiling or running them. Say so in a pull request if you change one.</p>
</section>"""
    return layout("start", "How to start with the Homestead sketches", "Clone, pick a board and libraries, add your own Wi-Fi and API keys in an ignored secrets.h, read the sketch's findings, upload.", body, crumb="Start")


def page_review(cat, count, changes):
    sev = {"bug": 0, "risk": 0, "style": 0}
    nfixed = 0
    for s in cat:
        for i in s.get("issues", []):
            sev[i["severity"]] = sev.get(i["severity"], 0) + 1
            nfixed += bool(i.get("fixed"))
    bugs = [(s, i) for s in cat for i in s.get("issues", []) if i["severity"] == "bug"]
    bugs.sort(key=lambda t: t[0]["path"])
    rows = "".join(f'<li><a href="{link(s["path"])}{"#L" + str(i["line"]) if i["line"] else ""}">{e(s["title"])}{", line " + str(i["line"]) if i["line"] else ""}</a>:{" <strong>(fixed)</strong>" if i.get("fixed") else ""} {e(i["what"])} <span class="fix"><strong>Fix:</strong> {e(i["fix"])}</span></li>' for s, i in bugs)
    ch = "".join(f"<li>{e(c)}</li>" for c in changes)
    statuses = {}
    for s in cat:
        statuses[s.get("status")] = statuses.get(s.get("status"), 0) + 1
    body = f"""{band("Review", "What the review found", f"All {count} sketches were read in full. This was a review by reading: nothing was compiled or run on a board, so a finding is a reason to look, not a proven fault.")}
<section class="wrap block prose">
  <h2 id="totals">Totals</h2>
  <ul class="plain"><li><strong>{sev['bug']}</strong> bug finding{"s" if sev['bug'] != 1 else ""}: something that looks wrong enough to stop the sketch working.</li><li><strong>{sev['risk']}</strong> risk finding{"s" if sev['risk'] != 1 else ""}: it works but can fail, hang or misbehave.</li><li><strong>{sev['style']}</strong> style finding{"s" if sev['style'] != 1 else ""}.</li></ul>
  <p>{nfixed} of these findings were fixed in the same change that added this site; they are marked "Fixed in this change" on the group pages, and the status labels describe the sketches as reviewed, before those fixes. None of the fixes was compiled or run on a board.</p>
  <p>{statuses.get("works as far as reading shows", 0)} sketches read fine, {statuses.get("has defects", 0)} have defects and {statuses.get("unclear", 0)} were unclear.</p>
  <h2 id="secrets">Secrets that were committed</h2>
  <p>Before this change, 27 sketches contained a real-looking home Wi-Fi password and seven contained what look like live API keys (OpenWeatherMap in six sketches, Finnhub in one; counted from the commit before the change). They are removed from the files now, but <strong>a removed secret is still in the git history</strong>. Change the Wi-Fi password, revoke and reissue both API keys, and change the email app password if you ever put a real one in an email sketch; none of the values is repeated here.</p>
  <h2 id="changed">What was changed in the repository</h2>
  <ul class="plain">{ch}</ul>
  <h2 id="bugs">The bug findings</h2>
  <ul class="plain bugs">{rows or "<li>None.</li>"}</ul>
</section>"""
    return layout("review", "What the code review of the Homestead sketches found", f"A by-reading review of all {count} sketches: {sev['bug']} bug findings, {sev['risk']} risks, what was changed in the repository, and the secrets that need rotating.", body, crumb="Review")


# ---------- the cabinet: the 2.0 splash

def cabinet(counts):
    """Five coloured drawers in a wooden parts cabinet; each label is a pixel-font plate like the OLED, and each drawer links to its section."""
    S = 3
    drawers = ""
    units = {"code": "sketches", "wood": "entries", "garden": "crops", "soil": "materials", "coop": "figures"}
    for i, (key, (label, hue)) in enumerate(SECTIONS.items()):
        y = 44 + i * 102
        bm = {}
        put(bm, label.upper(), 2, 2, 1, "y")
        n = str(counts[key])
        put(bm, n, 83 - 4 - (6 * len(n) - 1), 2, 1, "b")
        px = {"y": [], "b": []}
        for (gx, gy), c in sorted(bm.items()):
            px[c].append(f"M{66 + gx * S:.1f} {y + 29 + gy * S:.1f}h{S}v{S}h-{S}z")
        drawers += (f'<a href="{key}.html" aria-label="{label}: {counts[key]} {units[key]}" class="dr">'
                    f'<rect x="40" y="{y}" width="560" height="92" rx="6" fill="{hue}"/>'
                    f'<rect x="60" y="{y + 22}" width="250" height="48" rx="3" fill="{PANEL}"/>'
                    f'<path d="{"".join(px["y"])}" fill="{PIX_Y}"/><path d="{"".join(px["b"])}" fill="{PIX_B}"/>'
                    f'<text class="dr-t" x="330" y="{y + 54}">{units[key]}</text>'
                    f'<rect x="470" y="{y + 38}" width="100" height="16" rx="8" fill="{GOLD}"/></a>')
    desc = ("A wooden parts cabinet with five drawers, drawn flat: CODE, WOOD, GARDEN, SOIL and COOP in pixel letters on black plates, each with its count, and a gold handle. "
            + ", ".join(f"{SECTIONS[k][0]} has {counts[k]} {units[k]}" for k in SECTIONS) + ". Each drawer is a link to that section.")
    return (f'<svg class="cabinet" viewBox="0 0 640 570" role="group" aria-label="{e(desc)}">'
            f'<rect x="12" y="12" width="616" height="546" rx="14" fill="{WOODCOL}"/>'
            f'{drawers}</svg>')


def counts_of(cat, data):
    return {"code": len(cat), "wood": len(data["sealers"]["items"]) + len(data["firewood"]["items"]), "garden": len(data["vegetables"]["items"]),
            "soil": len(data["compost"]["items"]), "coop": len(data["chickens"]["items"])}


def page_home(cat, data):
    c = counts_of(cat, data)
    blurbs = {
        "code": f"{c['code']} ESP32 and Arduino sketches: what each does, what it needs, what a code review found.",
        "wood": f"{len(data['sealers']['items'])} natural wood finishes compared, and the heat value of {len(data['firewood']['items'])} firewood species.",
        "garden": f"{c['garden']} vegetables: row and plant spacing, seed depth and days to harvest, from a Missouri guide.",
        "soil": f"{c['soil']} compost materials and their carbon-to-nitrogen ratios, from two sources that differ.",
        "coop": f"{c['coop']} housing figures for backyard chickens, from Maryland and Oregon State, side by side.",
    }
    cards = "".join(f'<li><a class="drawer" href="{k}.html" style="--hue:{SECTIONS[k][1]}"><span class="d-n">{c[k]}</span><span class="d-t">{SECTIONS[k][0]}</span><span class="d-b">{e(blurbs[k])}</span></a></li>' for k in SECTIONS)
    body = f"""<section class="hero">
  <div class="wrap hero-grid">
    <div class="hero-text">
      <p class="kicker">Homestead 2.0</p>
      <h1>Homestead</h1>
      <p class="lead">Small tools and sourced numbers for running a homestead: code for the workshop's boards, and reference tables for the wood pile, the garden, the compost and the coop.</p>
      <p class="strap"><strong>Not advice:</strong> every table names its source and its region. Check a number against your own conditions.</p>
      <p class="cta"><a class="btn" href="wood.html">Open a drawer</a> <a class="btn btn-ghost" href="code.html">The sketches</a></p>
    </div>
    <figure class="board-fig">{cabinet(c)}<figcaption>A parts cabinet, drawn flat. The labels use the same pixel letters as the small OLED the sketches drive, and each drawer is a link. The number on a plate is its entry count.</figcaption></figure>
  </div>
</section>
<section class="wrap block" aria-labelledby="d-h">
  <h2 id="d-h">Five drawers</h2>
  <ul class="drawers">{cards}</ul>
</section>"""
    return layout("index", "Homestead 2.0: code, wood, garden, soil and coop, with sources", "A homestead reference: ESP32 and Arduino sketches reviewed by reading, natural wood finishes, firewood heat values, vegetable spacing, compost carbon-to-nitrogen ratios and chicken housing figures, each from a named source.", body)


# ---------- the data pages

def src_block(ds):
    rows = "".join(f'<li><a href="{e(x["url"])}">{e(x["title"])}</a>, {e(x["publisher"])}, fetched {x["fetched"]}</li>' for x in ds["sources"])
    return f'<h2 id="source">Where the numbers come from</h2><ul class="plain">{rows}</ul>'


def quotes_block(items, label_key="name"):
    rows = "".join(f'<tr><th scope="row">{e(str(i[label_key]))}</th><td>{e(i["source"])}</td><td>{e(i["quote"])}</td></tr>' for i in items)
    return f'<details class="issues"><summary>Show the source line behind every row</summary><div class="tablewrap"><table class="all"><thead><tr><th scope="col">Row</th><th scope="col">Source</th><th scope="col">Quoted from the page</th></tr></thead><tbody>{rows}</tbody></table></div></details>'


def bar_rows(items, key, unit, maxv):
    out = ""
    for it in sorted(items, key=lambda i: (-i[key], i["name"])):
        pct = it[key] / maxv * 100
        out += (f'<li class="bar"><span class="b-name">{e(it["name"])}</span><span class="b-track"><span class="b-fill" style="width:{pct:.1f}%"></span></span>'
                f'<span class="b-val">{it[key]}</span><span class="b-x">{e(it["smoke"])} smoke · {e(it["sparks"].lower())} sparks</span></li>')
    return out


def page_wood(data):
    fw, se = data["firewood"], data["sealers"]["items"]
    maxv = max(i["heat_mbtu_per_cord"] for i in fw["items"])
    bars = bar_rows(fw["items"], "heat_mbtu_per_cord", "million BTU", maxv)
    cards = ""
    for it in se:
        cards += (f'<li class="seal"><h3>{e(it["name"])}</h3><p class="origin">{e(it["origin"])}</p>'
                  f'<dl><dt>Applied by</dt><dd>{e(", ".join(it["application_methods"]))}</dd><dt>Drying</dt><dd>{e(it["drying_time"])}</dd><dt>Coats</dt><dd>{e(str(it["total_coats"]))}</dd></dl>'
                  f'<div class="pc"><div><h4>Benefits</h4><ul>{chips(it["benefits"])}</ul></div><div><h4>Drawbacks</h4><ul>{chips(it["drawbacks"])}</ul></div></div></li>')
    body = f"""{band("Wood", "The wood pile and the finish", "What to burn and what to seal with: firewood heat value by species, and six natural finishes compared.", ("WOOD", len(fw["items"]) + len(se)))}
<section class="wrap block prose" style="max-width:1200px">
  <h2 id="firewood">Firewood heat value</h2>
  <p>{e(fw["description"])}</p>
  <ul class="bars" aria-label="Million BTU per cord, seasoned wood">{bars}</ul>
  <p class="note">Bars start at zero and are drawn to scale; the longest is {maxv} million BTU per cord. A cord is 128 cubic feet of stacked wood. The source's own cautions: buy seasoned wood, and a cord of seasoned green ash (the tree species) has the heat of about 200 gallons of propane.</p>
  {quotes_block(fw["items"])}
  {src_block(fw)}
  <h2 id="sealers">Natural wood sealers</h2>
  <p>{len(se)} finishes from the repository's own data sheet (<a class="src" href="{GH}/blob/main/data/woodshop/sealers.yaml">data/woodshop/sealers.yaml</a>). The sheet was written by the repository's owner and cites no source, so its drying times and coat counts are rules of thumb: check the maker's label.</p>
  <ul class="seals">{cards}</ul>
</section>"""
    return layout("wood", "Wood: firewood heat values and natural finishes · Homestead", f"Heat value of {len(fw['items'])} firewood species in million BTU per cord, and {len(se)} natural wood finishes compared by drying time, coats, benefits and drawbacks.", body, crumb="Wood")


def cn_range(it):
    nums = [float(x) for x in re.findall(r"\d+(?:\.\d+)?", it["cn_ratio"].replace(":1", " "))]
    return min(nums), max(nums)


def page_soil(data):
    ds = data["compost"]
    items = ds["items"]
    lo_ax, hi_ax = 10, 1000   # log axis from 10:1 to 1000:1
    pos = lambda v: (math.log10(v) - math.log10(lo_ax)) / (math.log10(hi_ax) - math.log10(lo_ax)) * 100
    rows = ""
    for it in sorted(items, key=lambda i: (cn_range(i)[0], i["name"])):
        a, b = cn_range(it)
        left, right = pos(a), pos(b)
        mark = f'<span class="c-dot" style="left:{left:.2f}%"></span>' if a == b else f'<span class="c-span" style="left:{left:.2f}%;width:{max(right - left, .6):.2f}%"></span>'
        rows += (f'<li class="cn"><span class="b-name">{e(it["name"])}</span><span class="c-track" aria-hidden="true"><span class="c-goal"></span>{mark}</span>'
                 f'<span class="b-val">{e(it["cn_ratio"])}</span><span class="b-x">{"Cornell" if it["source"] == "s1" else "Illinois"}</span></li>')
    goal = pos(30)
    ticks = "".join(f'<span class="c-tick" style="left:{pos(v):.2f}%">{v}</span>' for v in (10, 30, 100, 300, 1000))
    body = f"""{band("Soil", "Compost: what to mix", "Carbon-to-nitrogen ratios of common compost ingredients from two sources that do not agree, shown on a log scale around the ratio both call good, about 30 to 1.", ("SOIL", len(items)))}
<section class="wrap block prose" style="max-width:1200px">
  <p>{e(ds["description"])}</p>
  <div class="cn-axis" aria-hidden="true"><span class="b-name"></span><span class="c-track c-axis">{ticks}<span class="c-goal" style="left:{goal:.2f}%"></span></span><span class="b-val"></span><span class="b-x"></span></div>
  <ul class="cns" aria-label="Carbon to nitrogen ratio by material, log scale">{rows}</ul>
  <p class="note">The scale is logarithmic (10, 30, 100, 300, 1000 to 1), because the ratios run from 15 to 625. The vertical line is 30 to 1. A dot is a single figure; a bar is a range. {e(ds["note"])} Cornell groups grass clippings, sewage sludge, food wastes and cow and horse manure as high-nitrogen materials, and leaves, bark, paper and wood as high-carbon ones; blend the two so the mix lands near the line.</p>
  {quotes_block(items)}
  {src_block(ds)}
</section>"""
    return layout("soil", "Soil: compost carbon-to-nitrogen ratios from two sources · Homestead", f"{len(items)} compost materials and their carbon-to-nitrogen ratios, from Cornell and the University of Illinois, shown on a log scale around 30 to 1.", body, crumb="Soil")


def harvest_bar(days):
    """A strip from 0 to 150 days with the harvest window marked; perennials (years) get none."""
    nums = [float(x) for x in re.findall(r"\d+(?:\.\d+)?", str(days))]
    if "year" in str(days) or not nums:
        return ""
    lo, hi = min(nums), max(nums)
    return f'<span class="hv" aria-hidden="true"><span class="hv-w" style="left:{lo / 150 * 100:.1f}%;width:{max((hi - lo) / 150 * 100, 1.2):.1f}%"></span></span>'


def page_garden(data):
    ds = data["vegetables"]
    items = ds["items"]
    rows = ""
    for it in items:
        rows += (f'<tr><th scope="row">{e(it["name"])}</th><td>{e(it["season"].replace(" vegetables", ""))}</td><td>{e(str(it["row_spacing_hand_in"]))} / {e(str(it["row_spacing_field_in"]))}</td><td>{e(str(it["plant_spacing_in"]))}</td>'
                 f'<td>{e(str(it["seed_depth_in"])) if it["seed_depth_in"] else "none given"}</td><td>{e(str(it["days_to_harvest"]))}{harvest_bar(it["days_to_harvest"])}</td></tr>')
    body = f"""{band("Garden", "Vegetable spacing and days to harvest", f"{len(items)} crops: how far apart to plant, how deep to sow and how long until harvest, from one Missouri Extension guide.", ("GARDEN", len(items)))}
<section class="wrap block prose" style="max-width:1200px">
  <p>{e(ds["description"])}</p>
  <div class="filter"><label for="q">Filter</label> <input id="q" type="search" placeholder="bean, cool-season, tomato..." autocomplete="off"> <span id="shown" aria-live="polite"></span></div>
  <div class="tablewrap"><table class="all" id="t"><thead><tr><th scope="col">Crop</th><th scope="col">Season</th><th scope="col">Between rows, in (hand / field)</th><th scope="col">Between plants, in</th><th scope="col">Seed depth, in</th><th scope="col">Days to harvest (strip: 0 to 150 days)</th></tr></thead><tbody>{rows}</tbody></table></div>
  <script>
  (function(){{var q=document.getElementById('q'),rows=[].slice.call(document.querySelectorAll('#t tbody tr')),out=document.getElementById('shown');
  function go(){{var t=q.value.toLowerCase().trim(),n=0;rows.forEach(function(r){{var ok=!t||r.textContent.toLowerCase().indexOf(t)>-1;r.hidden=!ok;if(ok)n++}});out.textContent=n+' of '+rows.length+' shown'}}
  q.addEventListener('input',go);go()}})();
  </script>
  <p class="note">{e(ds["note"])} "none given" means the source prints no seed depth (these are normally planted as started plants). The days strip is drawn for 43 of the 45 rows: asparagus (3 years) and rhubarb (2 years) are perennials counted in years, so they get none. A single figure is drawn as a thin tick; a range as a bar.</p>
  {quotes_block(items)}
  {src_block(ds)}
</section>"""
    return layout("garden", "Garden: vegetable spacing and days to harvest · Homestead", f"{len(items)} vegetables with row spacing, plant spacing, seed depth and days to harvest, from a University of Missouri Extension guide.", body, crumb="Garden")


def page_coop(data):
    ds = data["chickens"]
    items = ds["items"]
    label = {"s1": "Maryland", "s2": "Oregon State"}
    sq = [(i["name"], float(m.group(1)), label[i["source"]]) for i in items if "floor space" in i["name"].lower() and "outdoor" not in i["name"].lower() for m in [re.match(r"(?:at least )?(\d+(?:\.\d+)?)", i["value"])] if m]
    squares = "".join(f'<li class="sqf"><span class="sq" style="width:{math.sqrt(a) * 40:.0f}px;height:{math.sqrt(a) * 40:.0f}px"></span><span class="sq-t"><strong>{"at least " if src == "Oregon State" else ""}{a:g} sq ft</strong> {e(nm)} <em>{src}</em></span></li>' for nm, a, src in sorted(sq, key=lambda t: t[1]))
    rows = "".join(f'<tr><th scope="row">{e(i["name"])}</th><td>{e(i["value"])}</td><td>{label[i["source"]]}</td></tr>' for i in sorted(items, key=lambda i: (i["name"].split(",")[0], i["source"])))
    body = f"""{band("Coop", "Housing backyard chickens", f"{len(items)} figures from two extension sources, side by side where they cover the same thing, because they do not always agree.", ("COOP", len(items)))}
<section class="wrap block prose" style="max-width:1200px">
  <p>{e(ds["description"])}</p>
  <h2 id="floor">Coop floor space per bird, to scale</h2>
  <ul class="sqs" aria-label="Floor space per bird as squares drawn to scale">{squares}</ul>
  <p class="note">Each square's area is the figure, at one foot = 40 pixels. Oregon State's 8 to 10 sq ft is for birds with no outdoor access and is in the table, not drawn.</p>
  <h2 id="all">Every figure</h2>
  <div class="tablewrap"><table class="all"><thead><tr><th scope="col">Requirement</th><th scope="col">Figure</th><th scope="col">Source</th></tr></thead><tbody>{rows}</tbody></table></div>
  <p class="note">{e(ds["note"])} Maryland and Oregon State differ on coop floor space for a laying hen (1.5 sq ft inside plus a run, against at least 3 sq ft with run access); the questions they answer are slightly different, so the table shows both and does not pick one.</p>
  {quotes_block(items)}
  {src_block(ds)}
</section>"""
    return layout("coop", "Coop: backyard chicken housing figures from two sources · Homestead", f"{len(items)} housing figures for backyard chickens from University of Maryland Extension and Oregon State University Extension.", body, crumb="Coop")



def page_404():
    body = '<section class="wrap prose"><p class="kicker">404</p><h1>No such page</h1><p>That page does not exist. <a href="index.html">Back to the home page.</a></p></section>'
    return layout("404", "Not found · Homestead", "That page does not exist.", body)


# ---------- checks

def check_pages(pages):
    bad = []
    names = set(pages)
    for n, s in pages.items():
        for href in re.findall(r'href="([^"#]+?)(?:#([^"]*))?"', s):
            t = href[0]
            if t.startswith(("http", "mailto:")) or t.endswith((".css", ".svg", ".txt", ".xml", ".png")):
                continue
            if t.replace(".html", "") not in names:
                bad.append(f"{n}: link to missing page {t}")
        for frag in re.findall(r'href="#([^"]+)"', s):
            if f'id="{frag}"' not in s:
                bad.append(f"{n}: missing #{frag}")
        for tp, fr in re.findall(r'href="([a-z0-9-]+)\.html#([^"]+)"', s):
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


CHANGES = [
    "Every sketch now lives in a folder with its own name, because the Arduino IDE treats a folder as one sketch and cannot open several .ino files side by side; the file Joystick-Sand,ino was renamed Joystick-Sand.ino.",
    "Wi-Fi passwords, API keys and email credentials moved out of the sketches into an ignored secrets.h, with secrets.example.h and scripts/setup_secrets.py to create it.",
    "Pasted citation markers such as :contentReference[oaicite:13] were removed from comments.",
    "A .gitignore, a CLAUDE.md and this site were added.",
]


def main():
    groups = load_groups()
    review = load_review()
    disk = [p for p in sketches_on_disk() if p not in EXCLUDED]
    bad = []
    missing = [p for p in disk if p not in review]
    extra = [p for p in review if p not in disk]
    bad += [f"no catalog entry for {p}" for p in missing] + [f"catalog entry without a sketch: {p}" for p in extra]
    cat = []
    for p in disk:
        if p not in review:
            continue
        s = dict(review[p])
        s["group"] = group_of(p, groups, bool(s.get("needs_wifi")))
        if s["group"] is None:
            bad.append(f"{p}: in no group")
            continue
        s["uses_secrets"] = '#include "secrets.h"' in (ROOT / p).read_text(encoding="utf-8", errors="replace")
        cat.append(s)
    rows, pbad = palette_report()
    bad += pbad + check_secrets()
    if bad:
        sys.exit("problems:\n  " + "\n  ".join(bad))
    count = len(cat)
    data = load_data()
    pages = {"index": page_home(cat, data), "code": page_code(groups, cat, count), "sketches": page_sketches(groups, cat, count), "wood": page_wood(data), "garden": page_garden(data), "soil": page_soil(data), "coop": page_coop(data), "start": page_start(cat, count), "review": page_review(cat, count, CHANGES), "404": page_404()}
    for g in groups:
        pages[f"g-{g['id']}"] = page_group(g, cat, groups)
    OUT.mkdir(exist_ok=True)
    for old in OUT.glob("*.html"):   # a page that no longer exists must not linger
        if old.stem not in pages:
            old.unlink()
    for n in pages:
        pages[n] = re.sub(r"(?<=[A-Za-z])'(?=[a-z])", "’", pages[n])
        (OUT / f"{n}.html").write_text(pages[n], encoding="utf-8")
    (OUT / "favicon.svg").write_text(favicon(), encoding="utf-8")
    listed = [n for n in pages if n != "404"]
    (OUT / "sitemap.xml").write_text('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' + "\n".join(f"  <url><loc>{DOMAIN if n == 'index' else DOMAIN + n}</loc></url>" for n in listed) + "\n</urlset>\n", encoding="utf-8")
    (OUT / "robots.txt").write_text(f"User-agent: *\nAllow: /\n\nSitemap: {DOMAIN}sitemap.xml\n", encoding="utf-8")
    llms = [f"# {NAME}", "", f"> {count} ESP32 and Arduino hobby sketches, grouped and explained, with a by-reading code review. Not every sketch has been compiled or run.", ""]
    for n in listed:
        t = html.unescape(re.search(r"<title>(.*?)</title>", pages[n]).group(1))
        d = html.unescape(re.search(r'<meta name="description" content="(.*?)">', pages[n]).group(1))
        llms.append(f"- [{t}]({DOMAIN if n == 'index' else DOMAIN + n}): {d}")
    (OUT / "llms.txt").write_text("\n".join(llms) + "\n", encoding="utf-8")
    bad = check_pages(pages) + check_shadw()
    if not (OUT / "og.png").exists():
        bad.append("site/og.png missing (run _src/og_card.py)")
    if bad:
        sys.exit("problems:\n  " + "\n  ".join(bad))
    print(f"built {len(pages)} pages into site/; {count} sketches; palette min dE {min(r[2] for r in rows):.1f}; links, ids, JSON-LD, contrast, secrets and Shadw files checked")


if __name__ == "__main__":
    main()
