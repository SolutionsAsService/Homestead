# Critic: Provocateur (Debord), R0, claims check

- Anchor used: The Society of the Spectacle, thesis 10 ("everything that was directly lived has moved away into a representation"): a green-board splash and a tidy badge can stand in for code nobody ran.
- Observed: all 12 pages' text (site/*.html), index/start/review/sealers shots, build.py STATUS map.

Findings
- F1 [claim] Sketches page says "Every sketch in the repository in one table"; the repository holds 55, the table 54. Start page tells the truth, this line does not.
- F2 [claim] Badge "Reads fine" is the reviewers' "works as far as reading shows" (build.py:273). Reading cannot show that code works. NTP daily task scheduler is "Reads fine" with 4 findings; 20 rows say it. Overclaims.
- F3 [claim] Footer on every page: "not every sketch has been compiled or run". That implies some were; Start and Review say none was. The footer understates.
- F4 [claim] Group-page status labels describe pre-fix code (Review page says so; the group pages do not). Email Bot's compile error is "Fixed in this change", yet the badge reads "Has defects" for code now different from what was judged.
- F5 [claim] "Read in full" and the finding text rest on three agents; the evidence says the conductor checked only 13. Presented as a finding, not as a lead.
- F6 [claim, fine] Secrets paragraph is honest: history retains them, keys not repeated, rotate advice. The "27 / seven" counts are from the pre-change commit and I did not recount them. 29 (Start) vs 30 (Review) differ; the omitted sketch plausibly explains it, but say so.
- F7 [claim, fine] Omission sentence is honest and sufficient: it names the count, the reason, "should not be run". Sealers disclaimer is sufficient: says no source, check the label.
- F8 [premise] A visitor could mistake it for a tested library or supported project: the splash, "Browse", "How to start" read as product. The footer and the review page temper it, but only at the foot of the page.

Verdict: OBJECT

Requested change
- F1: "54 of the repository's 55 sketches".
- F2: relabel "Not run; reads plausible", or add to the legend "reading only".
- F3: "none has been compiled or run".
- F4: show "Has defects (before fixes)" on fixed cards.
- F5: label findings "reviewer leads, 13 checked".
- F8: put a one-line "unsupported, uncompiled" strap under the splash.
