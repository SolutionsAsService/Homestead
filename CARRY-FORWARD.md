# Homestead: carried forward

| Fact | How it was found | Used for |
|---|---|---|
| Reviewer agents' line numbers are unreliable (8 of 178 cited lines past the end of the file) and go stale after any fix; show "line not located" and say they are pre-fix. | Cairo R0 | Review data |
| "Fixed" marks must be checked against the file: one fix was claimed and not made. | Cairo R0 | Review data |
| A status badge for unrun code must not say "Reads fine"; it says what was done (reading). | Debord R0 | Labels |
| A catalogue of twelve uneven drawers is a junk drawer; cut groups by what a visitor looks for (needs Wi-Fi, shows weather), not by folder. | Krug R0 | Groups |
| Committed secrets (a Wi-Fi password in 27 sketches, 7 API keys) remain in git history after removal; rotate. | git grep on the pre-change commit | Secrets |
| One folder per sketch: the Arduino IDE cannot open several .ino files in one folder. | Arduino build rules | Layout |
