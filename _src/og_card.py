"""Draw site/og.png (1200 x 630) from the same board drawing the site uses: python3 _src/og_card.py (needs Node + Playwright)."""
import json
import os
import pathlib
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import build

import yaml
cat = [p for p in build.sketches_on_disk() if p not in build.EXCLUDED]
data = build.load_data()
svg = build.cabinet(build.counts_of([0] * len(cat), data))
html = f"""<!doctype html><meta charset="utf-8"><style>
*{{box-sizing:border-box}}body{{margin:0;width:1200px;height:630px;background:{build.HERO};color:#fff;font:400 30px/1.3 system-ui,Arial,sans-serif;position:relative;overflow:hidden}}
.t{{position:absolute;left:64px;top:150px;width:520px}}h1{{margin:0;font:900 92px/1 system-ui,Arial,sans-serif}}
p{{margin:22px 0 0;font-size:30px;color:{build.SILK}}}.k{{font:800 22px system-ui;letter-spacing:.12em;text-transform:uppercase;color:{build.PIX_Y};margin:0 0 14px}}
.c{{position:absolute;right:48px;top:40px;width:520px}}.c svg{{width:520px;height:auto}}.b-silk{{font:700 20px ui-monospace,Menlo,monospace;fill:{build.SILK}}}
</style><div class="t"><p class="k">A homestead reference</p><h1>Homestead 2.0</h1><p>Code, wood, garden, soil and coop, with sources.</p></div><div class="c">{svg}</div>"""
tmp = pathlib.Path(__file__).resolve().parent / "og.html"
tmp.write_text(html, encoding="utf-8")
js = f"""const {{chromium}}=require('playwright');(async()=>{{const b=await chromium.launch();const p=await b.newPage({{viewport:{{width:1200,height:630}}}});await p.goto('file://{tmp}');await p.screenshot({{path:'{build.OUT}/og.png'}});await b.close()}})();"""
jp = pathlib.Path("/tmp/hs_og.cjs")
jp.write_text(js)
env = dict(os.environ)
env["NODE_PATH"] = subprocess.run(["npm", "root", "-g"], capture_output=True, text=True).stdout.strip()
subprocess.run(["node", str(jp)], check=True, env=env)
tmp.unlink()
print("wrote site/og.png")
