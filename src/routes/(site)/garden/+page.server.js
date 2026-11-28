import { getData } from '$lib/server/data.js';

function harvest(days) {
  const nums = [...String(days).matchAll(/\d+(?:\.\d+)?/g)].map((m) => parseFloat(m[0]));
  if (String(days).includes('year') || !nums.length) return null;
  const lo = Math.min(...nums), hi = Math.max(...nums);
  return { left: ((lo / 150) * 100).toFixed(1), width: Math.max(((hi - lo) / 150) * 100, 1.2).toFixed(1) };
}

export function load() {
  const { data } = getData();
  const ds = data.vegetables;
  return {
    ds: { description: ds.description, note: ds.note, sources: ds.sources, items: ds.items.map(({ name, source, quote }) => ({ name, source, quote })) },
    rows: ds.items.map((it) => ({
      name: it.name, season: it.season.replace(' vegetables', ''), rows: `${it.row_spacing_hand_in} / ${it.row_spacing_field_in}`, plants: String(it.plant_spacing_in),
      depth: it.seed_depth_in ? String(it.seed_depth_in) : 'none given', days: String(it.days_to_harvest), hv: harvest(it.days_to_harvest)
    }))
  };
}
