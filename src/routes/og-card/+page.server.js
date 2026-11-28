import { getData } from '$lib/server/data.js';
export const prerender = true;
export function load() {
  const { cat, data } = getData();
  return { counts: { code: cat.length, wood: data.sealers.items.length + data.firewood.items.length, garden: data.vegetables.items.length + data.germination.items.length + data.seeds.items.length + data.orchard.items.length, soil: data.compost.items.length, coop: data.chickens.items.length, kitchen: data.safeTemps.items.length + data.storage.items.length } };
}
