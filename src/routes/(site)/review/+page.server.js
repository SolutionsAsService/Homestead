import { getData } from '$lib/server/data.js';

export function load() {
  const { cat } = getData();
  const sev = { bug: 0, risk: 0, style: 0 };
  let nfixed = 0;
  for (const s of cat) for (const i of s.issues ?? []) { sev[i.severity] = (sev[i.severity] ?? 0) + 1; nfixed += i.fixed ? 1 : 0; }
  const statuses = {};
  for (const s of cat) statuses[s.status] = (statuses[s.status] ?? 0) + 1;
  const bugs = cat.slice().sort((a, b) => (a.path < b.path ? -1 : 1)).flatMap((s) => (s.issues ?? []).filter((i) => i.severity === 'bug').map((i) => ({ title: s.title, path: s.path, line: i.line, fixed: !!i.fixed, what: i.what, fix: i.fix })));
  return { count: cat.length, sev, nfixed, statuses, bugs };
}
