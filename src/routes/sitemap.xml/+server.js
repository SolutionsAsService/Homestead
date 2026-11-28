import { getData } from '$lib/server/data.js';
import { DOMAIN } from '$lib/site.js';

export const prerender = true;

export function GET() {
  const { groups } = getData();
  const names = ['', 'code', 'sketches', 'wood', 'garden', 'soil', 'coop', 'kitchen', 'start', 'review', ...groups.map((g) => 'g-' + g.id)];
  const body = '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' + names.map((n) => `  <url><loc>${DOMAIN}${n}</loc></url>`).join('\n') + '\n</urlset>\n';
  return new Response(body, { headers: { 'content-type': 'application/xml' } });
}
