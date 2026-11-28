# Homestead 2.0

Small tools and sourced numbers for running a homestead: code for the workshop's boards, and reference tables for the wood pile, the garden, the compost and the coop. Browse it in the `site/` folder (published at homestead.shadw.app once deployed).

| Drawer | What is in it | Where |
|---|---|---|
| Code | 55 ESP32 and Arduino sketches (54 listed on the site), one folder each, reviewed by reading | `ESP/`, `Joystick-and-Matrix/` |
| Wood | 18 firewood species by heat value (SDSU Extension) and 6 natural finishes compared (the repository owner's own sheet, unsourced) | `data/woodshop/` |
| Garden | 45 vegetables: row and plant spacing, seed depth, days to harvest (University of Missouri Extension) | `data/garden/` |
| Soil | 26 compost materials and their C:N ratios from two sources that differ (Cornell, University of Illinois Extension) | `data/soil/` |
| Coop | 17 backyard chicken housing figures from two sources that differ (University of Maryland, Oregon State) | `data/coop/` |

## Data

Each YAML file lists its sources and gives every figure a verbatim quote from the page it came from. `python3 scripts/fetch_datasets.py` rebuilds the four extension datasets by fetching those pages and fails if a quoted line or name is not on the page (needs `pdftotext` for the Illinois PDF). The numbers apply to the region of their source. They are reference figures, not advice.

## Code

1. Clone, then run `python3 scripts/setup_secrets.py` and fill in the `secrets.h` files it creates (Wi-Fi and API keys never live in a sketch).
2. Install the ESP32 board package and the libraries a sketch lists, open its folder in the Arduino IDE, upload, serial monitor at 115200 baud.

Not every sketch has been compiled or run on hardware; the review in `site/review.html` was a read-through.

## Build the site

`python3 -m pip install pyyaml`, then `python3 _src/build.py` and `python3 _src/check_figures.py`.

MIT licence. See CONTRIBUTING.md.
