import { getData } from '$lib/server/data.js';

export function load() {
  const { data } = getData();
  const fw = data.firewood;
  const maxv = Math.max(...fw.items.map((i) => i.heat_mbtu_per_cord));
  const bars = fw.items
    .slice()
    .sort((a, b) => b.heat_mbtu_per_cord - a.heat_mbtu_per_cord || a.name.localeCompare(b.name))
    .map((i) => ({ name: i.name, value: i.heat_mbtu_per_cord, pct: (i.heat_mbtu_per_cord / maxv * 100).toFixed(1), smoke: i.smoke, sparks: i.sparks.toLowerCase() }));
  return { fw: { description: fw.description, sources: fw.sources, items: fw.items.map(({ name, source, quote }) => ({ name, source, quote })) }, nFirewood: fw.items.length, maxv, bars, sealers: data.sealers.items };
}
