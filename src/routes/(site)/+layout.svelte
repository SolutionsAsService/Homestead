<script>
  import { page } from '$app/state';
  import { NAME, GH } from '$lib/site.js';
  import { SECTIONS } from '$lib/pixel.js';
  let { children } = $props();
  const nav = [['index', 'Home', '/'], ['code', 'Code', '/code'], ['wood', 'Wood', '/wood'], ['garden', 'Garden', '/garden'], ['soil', 'Soil', '/soil'], ['coop', 'Coop', '/coop'], ['kitchen', 'Kitchen', '/kitchen']];
  const slug = $derived(page.url.pathname.replace(/^\//, '') || 'index');
  const section = $derived(['code', 'sketches', 'start', 'review'].includes(slug) || slug.startsWith('g-') ? 'code' : slug);
  const hue = $derived(SECTIONS[section]?.[1] ?? '#1E6B4A');
</script>

<div style="display: contents; --hue: {hue}">
  <a class="skip" href="#main">Skip to the content</a>
  <header class="top">
    <div class="wrap top-in">
      <a class="brand" href="/" aria-label="{NAME}, home"><span class="chip" aria-hidden="true"></span><span>{NAME}</span></a>
      <nav aria-label="Main">
        <ul class="nav">{#each nav as [id, label, href]}<li><a {href} aria-current={id === section ? 'page' : undefined}>{label}</a></li>{/each}</ul>
      </nav>
    </div>
  </header>
  <main id="main">{@render children()}</main>
  <footer class="foot">
    <div class="wrap">
      <p class="stamp"><strong>Hobby project, not advice.</strong> The sketches are unsupported and this review compiled and ran none of them. The numbers on the Wood, Garden, Soil and Coop pages are copied from the extension pages named under each table and apply to their region: check them against your own conditions before relying on them.</p>
      <p class="fine"><a href={GH}>Source on GitHub</a> · MIT licence · <a href="/code">Code</a> · <a href="/start">How to start</a> · <a href="/review">What the review found</a></p>
    </div>
  </footer>
</div>
