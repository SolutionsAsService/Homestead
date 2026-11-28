import { getData } from '$lib/server/data.js';

const mini = (d) => ({ description: d.description, note: d.note, sources: d.sources, items: d.items.map(({ name, source, quote }) => ({ name, source, quote })) });

export function load() {
  const { data } = getData();
  const temps = data.safeTemps.items.map((i) => ({ food: i.food, type: i.type, temp: i.internal_temperature, note: i.note, f: parseInt(i.internal_temperature, 10) || 0 }));
  const groups = [];
  for (const i of data.storage.items) {
    let g = groups.find((x) => x.name === i.category);
    if (!g) groups.push((g = { name: i.category, rows: [] }));
    g.rows.push({ name: i.name, fridge: i.refrigerator_40f, freezer: i.freezer_0f });
  }
  return { temps, groups, tempDs: mini(data.safeTemps), storeDs: mini(data.storage), nTemps: temps.length, nStore: data.storage.items.length };
}
