import { getData } from '$lib/server/data.js';

export function load() {
  const { cat, totalOnDisk } = getData();
  const libs = {};
  for (const s of cat) for (const l of s.libraries ?? []) libs[l] = (libs[l] ?? 0) + 1;
  const skip = new Set(['Wire', 'SPI', 'WiFi', 'time', 'Arduino', 'math', 'pgmspace']);
  const common = Object.entries(libs).filter(([l]) => !skip.has(l)).sort((a, b) => b[1] - a[1] || a[0].localeCompare(b[0])).slice(0, 12).map((t) => t[0]);
  return { common, needsSecrets: cat.filter((s) => s.uses_secrets).length, count: cat.length, totalOnDisk };
}
