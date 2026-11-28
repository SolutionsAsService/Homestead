// Build-time data for the site: the sketches on disk, the reviewers' findings, the groups, and the sourced YAML tables.
// Runs only while prerendering (Node); nothing here ships to the browser.
import fs from 'node:fs';
import path from 'node:path';
import { load as yamlLoad } from 'js-yaml';

const ROOT = process.cwd();
// left out of the site on purpose: its message text is abusive and it sends automatically
export const EXCLUDED = new Set(['ESP/Email/SMTP-bot-2/SMTP-bot-2.ino']);

function walk(dir, out = []) {
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    if (['.git', 'node_modules', '.svelte-kit', 'site', 'static', 'src', '_src'].includes(e.name)) continue;
    const p = path.join(dir, e.name);
    if (e.isDirectory()) walk(p, out);
    else if (e.name.endsWith('.ino')) out.push(path.relative(ROOT, p).split(path.sep).join('/'));
  }
  return out;
}

export function sketchesOnDisk() {
  return walk(ROOT).sort();
}

function groupOf(p, groups, needsWifi) {
  const parent = path.posix.dirname(path.posix.dirname(p));
  for (const g of groups) {
    const ps = Array.isArray(g.path) ? g.path : [g.path];
    if (ps.includes(parent)) return g.id === 'basics' && needsWifi ? 'clocks' : g.id;
  }
  return null;
}

let cache;
export function getData() {
  if (cache) return cache;
  const groups = JSON.parse(fs.readFileSync(path.join(ROOT, '_src/data/groups.json'), 'utf8'));
  const review = {};
  for (const f of fs.readdirSync(path.join(ROOT, '_src/review')).filter((f) => f.endsWith('.json')).sort()) {
    for (const it of JSON.parse(fs.readFileSync(path.join(ROOT, '_src/review', f), 'utf8'))) {
      const file = path.join(ROOT, it.path);
      const n = fs.existsSync(file) ? fs.readFileSync(file, 'utf8').split('\n').length : 0;
      for (const i of it.issues || []) if (!Number.isInteger(i.line) || i.line > n + 40) i.line = null;
      review[it.path] = it;
    }
  }
  const disk = sketchesOnDisk();
  const listed = disk.filter((p) => !EXCLUDED.has(p));
  const problems = [];
  for (const p of listed) if (!review[p]) problems.push(`no catalog entry for ${p}`);
  for (const p of Object.keys(review)) if (!listed.includes(p)) problems.push(`catalog entry without a listed sketch: ${p}`);
  const cat = [];
  for (const p of listed) {
    if (!review[p]) continue;
    const s = { ...review[p] };
    s.group = groupOf(p, groups, !!s.needs_wifi);
    if (!s.group) problems.push(`${p}: in no group`);
    s.uses_secrets = fs.readFileSync(path.join(ROOT, p), 'utf8').includes('#include "secrets.h"');
    s.id = path.posix.basename(p, '.ino').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '');
    cat.push(s);
  }
  if (problems.length) throw new Error('data problems:\n  ' + problems.join('\n  '));
  const y = (f) => yamlLoad(fs.readFileSync(path.join(ROOT, 'data', f), 'utf8'));
  const data = {
    sealers: { items: y('woodshop/sealers.yaml').natural_wood_sealers },
    firewood: y('woodshop/firewood.yaml'),
    compost: y('soil/compost.yaml'),
    vegetables: y('garden/vegetables.yaml'),
    chickens: y('coop/chickens.yaml')
  };
  // js-yaml turns 2026-11-28 into a Date: keep it as the printed text
  for (const k of ['firewood', 'compost', 'vegetables', 'chickens']) for (const s of data[k].sources) if (s.fetched instanceof Date) s.fetched = s.fetched.toISOString().slice(0, 10);
  cache = { groups, cat, data, totalOnDisk: disk.length };
  return cache;
}
