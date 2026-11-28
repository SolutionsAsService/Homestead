import { getData } from '$lib/server/data.js';

const pos = (v) => ((Math.log10(v) - 1) / 2) * 100;
const range = (it) => {
  const nums = [...it.cn_ratio.replace(/:1/g, ' ').matchAll(/\d+(?:\.\d+)?/g)].map((m) => parseFloat(m[0]));
  return [Math.min(...nums), Math.max(...nums)];
};

export function load() {
  const { data } = getData();
  const ds = data.compost;
  const rows = ds.items
    .slice()
    .sort((a, b) => range(a)[0] - range(b)[0] || a.name.localeCompare(b.name))
    .map((it) => {
      const [a, b] = range(it);
      const left = pos(a), right = pos(b);
      return { name: it.name, ratio: it.cn_ratio, src: it.source === 's1' ? 'Cornell' : 'Illinois', dot: a === b, left: left.toFixed(2), width: Math.max(right - left, 0.6).toFixed(2) };
    });
  return {
    ds: { description: ds.description, note: ds.note, sources: ds.sources, items: ds.items.map(({ name, source, quote }) => ({ name, source, quote })) },
    n: ds.items.length,
    rows,
    goal: pos(30).toFixed(2),
    ticks: [10, 30, 100, 300, 1000].map((v) => ({ v, left: pos(v).toFixed(2) }))
  };
}
