<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import { STATUS } from '$lib/site.js';
  let { data } = $props();
  let q = $state('');
  let wifiOnly = $state(false);
  const shown = $derived(data.rows.filter((r) => (!q.trim() || `${r.title} ${r.groupLabel} ${r.parts} ${r.wifi}`.toLowerCase().includes(q.trim().toLowerCase())) && (!wifiOnly || r.wifi.startsWith('yes'))));
</script>

<Meta name="sketches" title="All {data.count} Homestead sketches in one table" description="A table of every Homestead sketch: group, add-on parts, whether it needs Wi-Fi, its review status and how many findings." crumb="Sketches" />
<Band kicker="Sketches" h1="All {data.count} sketches" plain="{data.count} of the repository's {data.totalOnDisk} sketches in one table (one email sketch is left out on purpose; see Start). Status is the result of two read-throughs, one before and one after the improvements: nothing was compiled or run. Open a group for what each one does, its pins and the review findings." />
<section class="wrap block">
  <div class="filter">
    <label for="q">Filter</label> <input id="q" type="search" placeholder="weather, OLED, RFID, email..." autocomplete="off" bind:value={q} />
    <button id="wf" type="button" class="tog" aria-pressed={wifiOnly} onclick={() => (wifiOnly = !wifiOnly)}>Wi-Fi sketches only</button>
    <span id="shown" aria-live="polite">{shown.length} of {data.rows.length} shown</span>
  </div>
  <div class="tablewrap">
    <table class="all" id="t">
      <thead><tr><th scope="col">Sketch</th><th scope="col">Group</th><th scope="col">Add-on parts</th><th scope="col">Wi-Fi</th><th scope="col">Review</th><th scope="col">Findings</th></tr></thead>
      <tbody>
        {#each shown as r (r.path)}
          <tr><th scope="row"><a href="/g-{r.group}#{r.id}">{r.title}</a></th><td>{r.groupLabel}</td><td>{r.parts}</td><td>{r.wifi}</td><td><span class="badge badge-{(STATUS[r.status] ?? ['', 'unk'])[1]}">{(STATUS[r.status] ?? ['Unclear'])[0]}</span></td><td>{r.findings}</td></tr>
        {/each}
      </tbody>
    </table>
  </div>
</section>
