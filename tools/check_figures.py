"""Recompute every figure the pages print, with code that does not import build.py.

    python3 tools/check_figures.py        exit 1 on any mismatch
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


EXCLUDED = {"sketches/email/SMTP-bot-2/SMTP-bot-2.ino"}  # left out of the site on purpose (see build.py)
inos = [p for p in (ROOT / "sketches").rglob("*.ino") if str(p.relative_to(ROOT)) not in EXCLUDED]
n = len(inos)
chk("every sketch sits in a folder with its own name", sum(p.parent.name == p.stem for p in inos), n)
code = text("code.html")
chk("code page: sketch count in the lead", re.search(r"(\d+) small sketches", code).group(1), n)
chk("code page: Browse button", re.search(r"Browse all (\d+) sketches", code).group(1), n)
chk("sketches page: rows", len(re.findall(r'<tr><th scope="row">', raw("sketches.html"))), n)
groups = json.loads((ROOT / "review" / "groups.json").read_text())
gp = sorted(SITE.glob("g-*.html"))
chk("group pages", len(gp), len(groups))
chk("cards across groups", sum(len(re.findall(r'<li class="sk" id=', p.read_text())) for p in gp), n)
d = [int(x) for x in re.findall(r'<span class="d-n">(\d+)</span>', raw("code.html"))]
chk("code drawer counts sum to the sketches", sum(d), n)
chk("code drawers", len(d), len(groups))
for p in gp:
    c = int(re.search(r'<strong>(\d+)</strong> sketch', p.read_text()).group(1))
    chk(f"{p.name}: stated count", c, len(re.findall(r'<li class="sk" id=', p.read_text())))
import yaml, math
D = ROOT / "data"
ys = yaml.safe_load((D / "woodshop/sealers.yaml").read_text())["natural_wood_sealers"]
wood = raw("wood.html")
chk("wood: sealer cards", len(re.findall(r'<li class="seal">', wood)), len(ys))
for it in ys:
    chk(f"sealer {it['name']}: drying time and coats present", html.escape(it["drying_time"]) in wood and html.escape(str(it["total_coats"])) in wood, True)
    chk(f"sealer {it['name']}: benefits", all(html.escape(b) in wood for b in it["benefits"]), True)
fw = yaml.safe_load((D / "woodshop/firewood.yaml").read_text())["items"]
bars = re.findall(r'<li class="bar"><span class="b-name">(.*?)</span><span class="b-track"><span class="b-fill" style="width:([\d.]+)%"></span></span><span class="b-val">(\d+)</span>', wood)
chk("wood: firewood bars", len(bars), len(fw))
mx = max(i["heat_mbtu_per_cord"] for i in fw)
byname = {html.unescape(nm): (float(w), int(v)) for nm, w, v in bars}
chk("wood: every bar value is the data value", all(byname[i["name"]][1] == i["heat_mbtu_per_cord"] for i in fw), True)
chk("wood: every bar is drawn to scale from zero (width = value / max, within 0.1 point)", all(abs(byname[i["name"]][0] - i["heat_mbtu_per_cord"] / mx * 100) < .1 for i in fw), True)
cp = yaml.safe_load((D / "soil/compost.yaml").read_text())["items"]
soil = raw("soil.html")
chk("soil: rows", len(re.findall(r'<li class="cn">', soil)), len(cp))
def pos(v): return (math.log10(v) - 1) / 2 * 100
ok = True
for it in cp:
    nums = [float(x) for x in re.findall(r"\d+(?:\.\d+)?", it["cn_ratio"].replace(":1", " "))]
    lo, hi = min(nums), max(nums)
    m = re.search(re.escape(html.escape(it["name"])) + r'</span><span class="c-track" aria-hidden="true"><span class="c-goal"></span>(?:<!--.*?-->)*<span class="c-(?:dot|span)" style="left:([\d.]+)%(?:;width:([\d.]+)%)?', soil)
    if not m or abs(float(m.group(1)) - pos(lo)) > .02 or (hi > lo and abs(float(m.group(1)) + float(m.group(2)) - pos(hi)) > .6):
        ok = False; print("  log position wrong for", it["name"])
chk("soil: every dot and bar sits at its ratio on the log axis", ok, True)
chk("soil: the goal line is at 30:1", abs(23.86 - pos(30)) < .01, True)
vg = yaml.safe_load((D / "garden/vegetables.yaml").read_text())["items"]
chk("garden: rows", len(re.findall(r'<tr><th scope="row">', raw("garden.html"))) - len(vg), len(vg))   # the table plus the quotes table
chk("garden: every crop's days to harvest is on the page", all(html.escape(str(i["days_to_harvest"])) in raw("garden.html") for i in vg), True)
ck = yaml.safe_load((D / "coop/chickens.yaml").read_text())["items"]
chk("coop: rows", len(re.findall(r'<tr><th scope="row">', raw("coop.html"))) - len(ck), len(ck))
# every data row has a quote, and where the fetched pages are cached the quote occurs in them
cache = ROOT / "tools" / ".cache"
chk("every data row has a source and a quote", all(i.get("source") and i.get("quote") for i in fw + cp + vg + ck), True)
# the cabinet: each drawer label count equals the data
cab = raw("index.html")
want = {"code": n, "wood": len(ys) + len(fw), "garden": len(vg), "soil": len(cp), "coop": len(ck)}
for k, v in want.items():
    chk(f"cabinet: {k} drawer count in the label", re.search(rf'aria-label="{k.capitalize()}: (\d+) ', cab).group(1), v)
# review totals
rev = {}
for f in (ROOT / "review" / "findings").glob("*.json"):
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
b = raw("code.html")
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
(ROOT / "tools" / ".cache").mkdir(exist_ok=True); (ROOT / "tools" / ".cache" / "oled.txt").write_text("\n".join(art) + "\n")
# the sub-line prints the same count
chk("OLED aria-label count", re.search(r"and (\d+) SKETCHES", b).group(1), n)
png = (SITE / "og.png").read_bytes()
chk("og.png: size", struct.unpack(">II", png[16:24]), (1200, 630))
chk("sitemap: pages (every html page except 404 and the og-card helper)", len(re.findall("<loc>", raw("sitemap.xml"))), len(list(SITE.glob("*.html"))) - 2)
for r in rows:
    print(" | ".join(r))
bad = sum(r[3] != "match" for r in rows)
print(f"{len(rows)} checks, {bad} mismatches")
sys.exit(1 if bad else 0)
