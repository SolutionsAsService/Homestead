import { getData } from '$lib/server/data.js';
import { DOMAIN } from '$lib/site.js';

export const prerender = true;

export function GET() {
  const { cat, groups } = getData();
  const lines = [
    '# Homestead', '',
    `> Homestead 2.0: ${cat.length} ESP32 and Arduino hobby sketches reviewed by reading (none compiled or run), plus sourced reference tables for firewood, wood finishes, vegetables, compost and chickens. Each table names its source and region.`, '',
    `- [Home](${DOMAIN}): the five drawers: code, wood, garden, soil and coop.`,
    `- [Code](${DOMAIN}code): ${cat.length} sketches in ${groups.length} groups.`,
    `- [All sketches](${DOMAIN}sketches): one filterable table.`,
    `- [Wood](${DOMAIN}wood): firewood heat values and six natural finishes.`,
    `- [Garden](${DOMAIN}garden): vegetable spacing, depth and days to harvest.`,
    `- [Soil](${DOMAIN}soil): compost carbon-to-nitrogen ratios from two sources.`,
    `- [Coop](${DOMAIN}coop): backyard chicken housing figures from two sources.`,
    `- [Kitchen](${DOMAIN}kitchen): safe cooking temperatures and refrigerator and freezer storage times.`,
    `- [Start](${DOMAIN}start) and [Review](${DOMAIN}review): how to use the sketches and what the read-through found.`
  ];
  return new Response(lines.join('\n') + '\n', { headers: { 'content-type': 'text/plain' } });
}
