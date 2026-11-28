"""Recompute every figure the pages print, with code that does not import build.py.

    python3 _src/check_figures.py        exit 1 on any mismatch
"""
import html
import json
import pathlib
import re
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SITE = ROOT / "site"
raw = lambda p: (SITE / p).read_text(encoding="utf-8")
text = lambda p: html.unescape(re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", raw(p))))
rows = []


def chk(name, printed, actual):
    rows.append((name, str(printed), str(actual), "match" if str(printed) == str(actual) else "MISMATCH"))


EXCLUDED = {"ESP/Email/SMTP-bot-2/SMTP-bot-2.ino"}  # left out of the site on purpose (see build.py)
inos = [p for p in ROOT.rglob("*.ino") if ".git" not in p.parts and str(p.relative_to(ROOT)) not in EXCLUDED]
n = len(inos)
chk("every sketch sits in a folder with its own name", sum(p.parent.name == p.stem for p in inos), n)
chk("home: sketch count in the lead", re.search(r"(\d+) small sketches", text("index.html")).group(1), n)
chk("home: Browse button", re.search(r"Browse all (\d+) sketches", text("index.html")).group(1), n)
chk("sketches page: rows", len(re.findall(r'<tr><th scope="row">', raw("sketches.html"))), n)
groups = json.loads((ROOT / "_src" / "data" / "groups.json").read_text())
gp = sorted(SITE.glob("g-*.html"))
chk("group pages", len(gp), len(groups))
chk("cards across groups", sum(len(re.findall(r'<li class="sk" id=', p.read_text())) for p in gp), n)
d = [int(x) for x in re.findall(r'<span class="d-n">(\d+)</span>', raw("index.html"))]
chk("drawer counts sum to the sketches", sum(d), n)
chk("drawers", len(d), len(groups))
for p in gp:
    c = int(re.search(r'<strong>(\d+)</strong> sketch', p.read_text()).group(1))
    chk(f"{p.name}: stated count", c, len(re.findall(r'<li class="sk" id=', p.read_text())))
# the sealer sheet, parsed with PyYAML (build.py uses its own small reader)
import yaml
ys = yaml.safe_load((ROOT / "NaturalWoodSealers.yaml").read_text())["natural_wood_sealers"]
chk("sealers: count", len(re.findall(r'<li class="seal">', raw("sealers.html"))), len(ys))
for it in ys:
    pg = raw("sealers.html")
    chk(f"sealer {it['name']}: drying time and coats present", html.escape(it["drying_time"]) in pg and html.escape(str(it["total_coats"])) in pg, True)
    chk(f"sealer {it['name']}: benefits", all(html.escape(b) in pg for b in it["benefits"]), True)
# review totals
rev = {}
for f in (ROOT / "_src" / "review").glob("*.json"):
    for it in json.loads(f.read_text()):
        rev[it["path"]] = it
chk("review entries", len(rev), n)
sev = {"bug": 0, "risk": 0, "style": 0}
for it in rev.values():
    for i in it["issues"]:
        sev[i["severity"]] = sev.get(i["severity"], 0) + 1
t = text("review.html")
for k in ("bug", "risk", "style"):
    chk(f"review page: {k} findings", re.search(rf"(\d+) {k} finding", t).group(1), sev[k])
chk("every finding is shown on a group page", sum(len(re.findall(r'class="iss iss-', p.read_text())) for p in gp), sum(sev.values()))
# the OLED drawing: decode the lit pixels and check they fit the screen and carry the title
b = raw("index.html")
paths = re.findall(r'<path d="((?:M[\d. ]+h[\d.]+v[\d.]+h-[\d.]+z)+)" fill="#(FFC247|5BC8FF)"', b)
lit = {}
for dpath, col in paths:
    for x, y in re.findall(r"M([\d.]+) ([\d.]+)h", dpath):
        px, py = round((float(x) - 64 - .3) / 4), round((float(y) - 62 - .3) / 4)
        lit[(px, py)] = col
chk("OLED: every lit pixel is on the 128 x 32 screen", all(0 <= x < 128 and 0 <= y < 32 for x, y in lit), True)
chk("OLED: amber pixels only in the top half (the yellow band of the module)", all(y < 16 for (x, y), c in lit.items() if c == "FFC247"), True)
chk("OLED: blue pixels only in the bottom half", all(y >= 16 for (x, y), c in lit.items() if c == "5BC8FF"), True)
art = []
for y in range(32):
    art.append("".join("#" if (x, y) in lit else "." for x in range(128)))
(ROOT / "_src" / "oled.txt").write_text("\n".join(art) + "\n")
# the sub-line prints the same count
chk("OLED aria-label count", re.search(r"and (\d+) SKETCHES", b).group(1), n)
png = (SITE / "og.png").read_bytes()
chk("og.png: size", struct.unpack(">II", png[16:24]), (1200, 630))
chk("sitemap: pages", len(re.findall("<loc>", raw("sitemap.xml"))), len(list(SITE.glob("*.html"))) - 1)
for r in rows:
    print(" | ".join(r))
bad = sum(r[3] != "match" for r in rows)
print(f"{len(rows)} checks, {bad} mismatches")
sys.exit(1 if bad else 0)
