<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import { link, CHANGES } from '$lib/site.js';
  let { data } = $props();
  const s = $derived(data.sev);
  const pl = (n) => (n !== 1 ? 's' : '');
</script>

<Meta name="review" title="What the code review of the Homestead sketches found" description="A by-reading review of all {data.count} sketches: {s.bug} bug findings, {s.risk} risks, what was changed in the repository, and the secrets that need rotating." crumb="Review" />
<Band kicker="Review" h1="What the review found" plain="All {data.count} sketches were read in full. This was a review by reading: nothing was compiled or run on a board, so a finding is a reason to look, not a proven fault." />
<section class="wrap block prose">
  <h2 id="totals">Totals</h2>
  <ul class="plain"><li><strong>{s.bug}</strong> bug finding{pl(s.bug)}: something that looks wrong enough to stop the sketch working.</li><li><strong>{s.risk}</strong> risk finding{pl(s.risk)}: it works but can fail, hang or misbehave.</li><li><strong>{s.style}</strong> style finding{pl(s.style)}.</li></ul>
  <p>{data.nfixed} of these findings were fixed in a second pass over every sketch; they are marked "Fixed in this change" on the group pages, and each card lists what changed. The status labels show the code as it now stands after a second read. None of the fixes was compiled or run on a board, so the riskiest edits (rewritten loops, new HTTPS calls, changed pins and POST routes) are the first thing to check when you compile.</p>
  <p>{data.statuses['works as far as reading shows'] ?? 0} sketches read fine, {data.statuses['has defects'] ?? 0} have defects and {data.statuses.unclear ?? 0} were unclear.</p>
  <h2 id="secrets">Secrets that were committed</h2>
  <p>Before this change, 27 sketches contained a real-looking home Wi-Fi password and seven contained what look like live API keys (OpenWeatherMap in six sketches, Finnhub in one; counted from the commit before the change). They are removed from the files now, but <strong>a removed secret is still in the git history</strong>. Change the Wi-Fi password, revoke and reissue both API keys, and change the email app password if you ever put a real one in an email sketch; none of the values is repeated here.</p>
  <h2 id="changed">What was changed in the repository</h2>
  <ul class="plain">{#each CHANGES as c}<li>{c}</li>{/each}</ul>
  <h2 id="bugs">The bug findings</h2>
  <ul class="plain bugs">
    {#each data.bugs as b}
      <li><a href="{link(b.path)}{b.line ? '#L' + b.line : ''}">{b.title}{b.line ? ', line ' + b.line : ''}</a>:{#if b.fixed} <strong>(fixed)</strong>{/if} {b.what} <span class="fix"><strong>Fix:</strong> {b.fix}</span></li>
    {:else}
      <li>None.</li>
    {/each}
  </ul>
</section>
