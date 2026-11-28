import { getData } from '$lib/server/data.js';
import { error } from '@sveltejs/kit';

export function entries() {
  return getData().groups.map((g) => ({ id: g.id }));
}

export function load({ params }) {
  const { groups, cat } = getData();
  const g = groups.find((x) => x.id === params.id);
  if (!g) error(404, 'No such group');
  const ss = cat.filter((s) => s.group === g.id).sort((a, b) => a.title.localeCompare(b.title));
  return { g, ss, others: groups.filter((o) => o.id !== g.id).map((o) => ({ id: o.id, title: o.title })) };
}
