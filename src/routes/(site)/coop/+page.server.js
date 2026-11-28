import { getData } from '$lib/server/data.js';

const label = { s1: 'Maryland', s2: 'Oregon State' };

export function load() {
  const { data } = getData();
  const ds = data.chickens;
  const sq = ds.items
    .filter((i) => i.name.toLowerCase().includes('floor space') && !i.name.toLowerCase().includes('outdoor'))
    .map((i) => ({ i, m: i.value.match(/^(?:at least )?(\d+(?:\.\d+)?)/) }))
    .filter((t) => t.m)
    .map((t) => ({ name: t.i.name, area: parseFloat(t.m[1]), src: label[t.i.source], px: Math.round(Math.sqrt(parseFloat(t.m[1])) * 40) }))
    .sort((a, b) => a.area - b.area);
  const rows = ds.items
    .slice()
    .sort((a, b) => a.name.split(',')[0].localeCompare(b.name.split(',')[0]) || a.source.localeCompare(b.source))
    .map((i) => ({ name: i.name, value: i.value, src: label[i.source] }));
  return { ds: { description: ds.description, note: ds.note, sources: ds.sources, items: ds.items.map(({ name, source, quote }) => ({ name, source, quote })) }, n: ds.items.length, sq, rows };
}
