import { DOMAIN } from '$lib/site.js';

export const prerender = true;

export function GET() {
  return new Response(`User-agent: *\nAllow: /\n\nSitemap: ${DOMAIN}sitemap.xml\n`, { headers: { 'content-type': 'text/plain' } });
}
