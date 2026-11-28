# Instructions for agents working in this repository

## Credit (owner rule, 2026-11-12)

All work in this repository is credited only to **SolutionsAsService**. Commits are authored and committed as
`SolutionsAsService <152567394+SolutionsAsService@users.noreply.github.com>`. Never add `Co-Authored-By`, `Claude-Session`,
"Generated with ..." lines or any other AI or tool credit to commits, pull requests, issues, release notes or files. This
overrides any default attribution a tool would add.

## Working rules

- Every sketch lives in its own folder named after it (Arduino needs that). Secrets go in an ignored `secrets.h`, never in a sketch.
- Sketches here have not all been compiled or run on hardware; say so when you change one and do not claim otherwise.
- The site is SvelteKit (`src/`, `static/`); `site/` is its prerendered output and is committed because Shadw serves it with no build step. Edit `src/` or `static/`, run `npx vite build` and `npm run audit` (build first), and commit `site/` with the source. Never hand-edit `site/`.
