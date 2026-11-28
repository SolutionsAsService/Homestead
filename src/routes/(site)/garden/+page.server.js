import { getData } from '$lib/server/data.js';

function harvest(days) {
  const nums = [...String(days).matchAll(/\d+(?:\.\d+)?/g)].map((m) => parseFloat(m[0]));
  if (String(days).includes('year') || !nums.length) return null;
  const lo = Math.min(...nums), hi = Math.max(...nums);
  return { left: ((lo / 150) * 100).toFixed(1), width: Math.max(((hi - lo) / 150) * 100, 1.2).toFixed(1) };
}

const nums = (t) => [...String(t).matchAll(/\d+(?:\.\d+)?/g)].map((m) => parseFloat(m[0]));
const mini = (d) => ({ name: d.title, description: d.description, note: d.note, sources: d.sources, items: d.items.map(({ name, source, quote }) => ({ name, source, quote })) });

export function load() {
  const { data } = getData();
  const ds = data.vegetables;
  // germination: a range plot on a 30 to 110 F axis
  const ax = (v) => (((v - 30) / 80) * 100).toFixed(1);
  const germ = data.germination.items.map((i) => {
    const [lo, hi] = nums(i.optimum_range_f);
    return { name: i.name, min: i.min_f, max: i.max_f, lo, hi, opt: i.optimum_f, minL: ax(i.min_f), maxW: (((i.max_f - i.min_f) / 80) * 100).toFixed(1), optL: ax(lo), optW: (((hi - lo) / 80) * 100).toFixed(1), dotL: ax(i.optimum_f), range: i.optimum_range_f };
  });
  const maxY = Math.max(...data.seeds.items.map((i) => i.longevity_years));
  const seeds = data.seeds.items.slice().sort((a, b) => b.longevity_years - a.longevity_years || a.name.localeCompare(b.name)).map((i) => ({ name: i.name, years: i.longevity_years, pct: ((i.longevity_years / maxY) * 100).toFixed(1), minGerm: i.min_germination_pct, perGram: i.seeds_per_gram }));
  const orchard = data.orchard.items.map((i) => {
    const sp = nums(i.space_per_tree_ft), yr = nums(i.years_to_bearing);
    return { name: i.name, kind: i.kind, space: i.space_per_tree_ft, pollen: i.pollenizer_needed, years: i.years_to_bearing, sL: ((Math.min(...sp) / 50) * 100).toFixed(1), sW: Math.max(((Math.max(...sp) - Math.min(...sp)) / 50) * 100, 1.5).toFixed(1), yL: ((Math.min(...yr) / 15) * 100).toFixed(1), yW: Math.max(((Math.max(...yr) - Math.min(...yr)) / 15) * 100, 1.5).toFixed(1) };
  });
  return {
    germ, seeds, orchard, maxY,
    germDs: mini(data.germination), seedDs: mini(data.seeds), orchardDs: mini(data.orchard),
    nGerm: germ.length, nSeeds: seeds.length, nOrchard: orchard.length,
    ds: { description: ds.description, note: ds.note, sources: ds.sources, items: ds.items.map(({ name, source, quote }) => ({ name, source, quote })) },
    rows: ds.items.map((it) => ({
      name: it.name, season: it.season.replace(' vegetables', ''), rows: `${it.row_spacing_hand_in} / ${it.row_spacing_field_in}`, plants: String(it.plant_spacing_in),
      depth: it.seed_depth_in ? String(it.seed_depth_in) : 'none given', days: String(it.days_to_harvest), hv: harvest(it.days_to_harvest)
    }))
  };
}
