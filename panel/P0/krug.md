# Critic: Usability (Krug), R0

- Anchor used: Don't Make Me Think (Krug): the five-second test, "get rid of half the words", and the trunk test. A visitor should never have to decode the structure before acting.

- Observed:
  - Home 1280 and 375 (index-1280.png, index-375.png). What is it: "Homestead, 54 small sketches for hobby boards" is answered in the h1 and first line. Who is it for: "hobby boards" tells a maker, though it never says "ESP32/Arduino owner" in plain words in the sentence. First action: a yellow "Browse all 54 sketches" button is unmissable, with "How to start" beside it. At 375 the OLED picture sits above the h1, so the first screen is mostly art and the words start about 270px down. Still readable. Passes.
  - The hero paragraph is 45 words ("grouped by what they do: clocks and weather, web servers, RFID, email, mesh and games"). That list is the drawer list again.
  - Task 1, weather on an OLED: weather sketches are in three drawers. Weather has 2, Clocks has weather clocks (g-clocks-1280.png), Basics has "Basic HTTP weather OLED". The sketches table (sketches-1280.png) has no search, no filter, and no sort. I scanned about 55 rows by eye. "Does it work" is only a red or green badge plus a count, and the answer lives behind a closed disclosure inside a long card.
  - Task 2, what I need before uploading a Wi-Fi sketch: the Start page has it (secrets.h, steps) but each card only shows a "Wi-Fi" chip. Nothing says "needs secrets.h" on the card or in the table.
  - Drawers: 12 groups with sizes 5, 13, 9, 2 and so on. "Basics: LEDs, OLED, buttons" holds 13 and its blurb says it includes "a few Wi-Fi gadgets that grew out of" it. That is a junk drawer. Weather at 2 is a near-empty drawer while weather lives elsewhere.
  - Group pages: one tall card per sketch with description, chips, libraries, pins, disclosure, file path (g-clocks-1280.png). Basics is 13 of these. Long, and on a phone longer still (evidence admits it).
  - Table: columns Sketch, Group, Add-on parts, Wi-Fi, Review, Findings. The Group column wraps "Basics: LEDs, OLED, buttons" over three lines on every row, which is noise. The label "HAS DEFECTS" wraps to two lines. Sketch names are links and clearly clickable.
  - Review page: the page says "18 sketches contained a real-looking home Wi-Fi password and several contained live API keys". The evidence file says the page states 27 and seven. The conductor's prompt and the page disagree. I cannot say which is right.
  - Findings disclosure: "4 review findings" in blue bold reads as a link, which is honest because it expands. The count of "bug findings" on the group header is jargon-light but fine.

- Findings:
  - F1 [defect] No way to find a sketch by what it does or shows. Weather is split over three drawers and the table has no filter or search.
  - F2 [defect] "Basics" is a junk drawer (13 items, Wi-Fi gadgets inside) and "Weather" holds 2. Twelve drawers with such uneven sizes make the visitor guess where a thing lives.
  - F3 [defect] Table repeats the long group name on every row and wraps badges; the one column a visitor wants (does it work, needs Wi-Fi/secrets) is the least readable.
  - F4 [defect] Group pages are long uniform cards; no summary row to scan, so Basics is a scroll chore, worst at 375.
  - F5 [claim] Review page secret counts (18, "several") do not match the claim in the evidence file (27, seven). One of them is wrong.
  - F6 [premise] Hero art above the h1 at 375 delays the words; acceptable but the conductor chose it. Strangeness that is the point is my blind spot.
  - F7 [defect] Wi-Fi sketches do not say "needs secrets.h" where the visitor chooses them.

- Verdict: OBJECT

- Requested change:
  - F1: add a filter or search box above the table (by text, Wi-Fi yes/no, review status), and a "Shows weather" or "OLED" cue. Or move all weather sketches into Weather.
  - F2: re-cut so no drawer is a leftover. Split Basics (LEDs and buttons, display text) and move its Wi-Fi gadgets to the Wi-Fi drawer. Fold Weather in with Clocks or fill it. Fewer than 12 is fine.
  - F3: short group labels in the table, no wrapping, and make Review text one line.
  - F4: add a compact list at the top of each group page, one line per sketch, linking to its card. Cap card height.
  - F5: verify against git history and make the page and evidence agree.
  - F7: change the Wi-Fi chip to "Wi-Fi + secrets.h", linking to Start.
