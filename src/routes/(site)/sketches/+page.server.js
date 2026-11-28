import { getData } from '$lib/server/data.js';

export function load() {
  const { groups, cat, totalOnDisk } = getData();
  const gt = Object.fromEntries(groups.map((g) => [g.id, g.short ?? g.title]));
  const rows = cat
    .map((s) => ({ id: s.id, path: s.path, title: s.title, group: s.group, groupLabel: gt[s.group], parts: (s.hardware ?? []).filter((h) => !['ESP32', 'Arduino'].includes(h)).join(', ') || 'none', wifi: s.needs_wifi ? (s.uses_secrets ? 'yes + secrets.h' : 'yes') : 'no', status: s.status, findings: (s.issues ?? []).length }))
    .sort((a, b) => a.groupLabel.localeCompare(b.groupLabel) || a.title.localeCompare(b.title));
  return { rows, count: cat.length, totalOnDisk };
}
