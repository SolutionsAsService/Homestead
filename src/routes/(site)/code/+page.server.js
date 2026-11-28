import { getData } from '$lib/server/data.js';

export function load() {
  const { groups, cat } = getData();
  return {
    count: cat.length,
    groups: groups.map((g) => {
      const ss = cat.filter((s) => s.group === g.id);
      const hw = {};
      for (const s of ss) for (const h of s.hardware ?? []) if (!['ESP32', 'Arduino'].includes(h)) hw[h] = (hw[h] ?? 0) + 1;
      const top = Object.entries(hw).sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0])).slice(0, 3).map((t) => t[0]);
      return { id: g.id, title: g.title, blurb: g.blurb, n: ss.length, wifi: ss.filter((s) => s.needs_wifi).length, top };
    })
  };
}
