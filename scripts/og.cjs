// Regenerate static/og.png (1200 x 630) from the /og-card page of the built site.
//   npx vite build && (npx vite preview --port 4601 &) && node scripts/og.cjs && npx vite build
// Needs Playwright (a global install with NODE_PATH=$(npm root -g), or npm i -D playwright).
const { chromium } = require('playwright');

(async () => {
  const b = await chromium.launch();
  const p = await b.newPage({ viewport: { width: 1200, height: 630 } });
  await p.goto('http://127.0.0.1:4601/og-card');
  await p.screenshot({ path: 'static/og.png' });
  await b.close();
  console.log('wrote static/og.png');
})();
