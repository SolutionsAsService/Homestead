<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import Quotes from '$lib/components/Quotes.svelte';
  import Sources from '$lib/components/Sources.svelte';
  let { data } = $props();
  const total = $derived(data.nTemps + data.nStore);
  let q = $state('');
  const shown = $derived(data.groups.map((g) => ({ ...g, rows: g.rows.filter((r) => !q.trim() || `${g.name} ${r.name} ${r.fridge} ${r.freezer}`.toLowerCase().includes(q.trim().toLowerCase())) })).filter((g) => g.rows.length));
  const count = $derived(shown.reduce((a, g) => a + g.rows.length, 0));
</script>

<Meta name="kitchen" title="Kitchen: safe cooking temperatures and food storage times · Homestead" description="{data.nTemps} safe minimum internal cooking temperatures from Cornell Cooperative Extension and {data.nStore} refrigerator and freezer storage times from University of Minnesota Extension." crumb="Kitchen" />
<Band kicker="Kitchen" h1="Cook it safe, keep it right" plain="{total} entries from two extension charts: the lowest internal temperature that is safe for each food, and how long food keeps in the refrigerator and the freezer." pl={['KITCHEN', total]} />
<section class="wrap block prose" style="max-width:1200px">
  <nav class="quick" aria-label="On this page"><ul><li><a href="#temps">Safe temperatures ({data.nTemps})</a></li><li><a href="#storage">Storage times ({data.nStore})</a></li></ul></nav>
  <h2 id="temps">Safe minimum internal temperatures</h2>
  <p>{data.tempDs.description}</p>
  <div class="tablewrap"><table class="all"><thead><tr><th scope="col">Food</th><th scope="col">Type</th><th scope="col">Cook to</th></tr></thead>
    <tbody>{#each data.temps as t}<tr><th scope="row">{t.food}</th><td>{t.type}</td><td class="big"><strong>{t.temp}</strong>{#if t.note}<span class="sub">{t.note}</span>{/if}</td></tr>{/each}</tbody></table></div>
  <p class="note">{data.tempDs.note}</p>
  <Quotes items={data.tempDs.items} />
  <Sources ds={data.tempDs} id="source-temps" />

  <h2 id="storage">Refrigerator and freezer storage times</h2>
  <p>{data.storeDs.description}</p>
  <div class="filter"><label for="q">Filter</label> <input id="q" type="search" placeholder="eggs, bacon, leftovers..." autocomplete="off" bind:value={q} /> <span id="shown" aria-live="polite">{count} of {data.nStore} shown</span></div>
  {#each shown as g (g.name)}
    <h3 class="gh">{g.name}</h3>
    <div class="tablewrap"><table class="all"><thead><tr><th scope="col">Product</th><th scope="col">Refrigerator, 40°F</th><th scope="col">Freezer, 0°F</th></tr></thead>
      <tbody>{#each g.rows as r (r.name)}<tr><th scope="row">{r.name}</th><td>{r.fridge}</td><td>{r.freezer}</td></tr>{/each}</tbody></table></div>
  {/each}
  <p class="note">{data.storeDs.note}</p>
  <Quotes items={data.storeDs.items} />
  <Sources ds={data.storeDs} id="source-storage" />
</section>
