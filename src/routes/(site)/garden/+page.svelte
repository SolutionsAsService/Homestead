<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import Quotes from '$lib/components/Quotes.svelte';
  import Sources from '$lib/components/Sources.svelte';
  let { data } = $props();
  let q = $state('');
  const shown = $derived(data.rows.filter((r) => !q.trim() || `${r.name} ${r.season} ${r.rows} ${r.plants} ${r.depth} ${r.days}`.toLowerCase().includes(q.trim().toLowerCase())));
</script>

<Meta name="garden" title="Garden: vegetable spacing and days to harvest · Homestead" description="{data.rows.length} vegetables with row spacing, plant spacing, seed depth and days to harvest, from a University of Missouri Extension guide." crumb="Garden" />
<Band kicker="Garden" h1="Vegetable spacing and days to harvest" plain="{data.rows.length} crops: how far apart to plant, how deep to sow and how long until harvest, from one Missouri Extension guide." pl={['GARDEN', data.rows.length]} />
<section class="wrap block prose" style="max-width:1200px">
  <p>{data.ds.description}</p>
  <div class="filter"><label for="q">Filter</label> <input id="q" type="search" placeholder="bean, cool-season, tomato..." autocomplete="off" bind:value={q} /> <span id="shown" aria-live="polite">{shown.length} of {data.rows.length} shown</span></div>
  <div class="tablewrap"><table class="all" id="t"><thead><tr><th scope="col">Crop</th><th scope="col">Season</th><th scope="col">Between rows, in (hand / field)</th><th scope="col">Between plants, in</th><th scope="col">Seed depth, in</th><th scope="col">Days to harvest (strip: 0 to 150 days)</th></tr></thead>
    <tbody>{#each shown as r (r.name)}<tr><th scope="row">{r.name}</th><td>{r.season}</td><td>{r.rows}</td><td>{r.plants}</td><td>{r.depth}</td><td>{r.days}{#if r.hv}<span class="hv" aria-hidden="true"><span class="hv-w" style="left:{r.hv.left}%;width:{r.hv.width}%"></span></span>{/if}</td></tr>{/each}</tbody></table></div>
  <p class="note">{data.ds.note} "none given" means the source prints no seed depth (these are normally planted as started plants). The days strip is drawn for 43 of the 45 rows: asparagus (3 years) and rhubarb (2 years) are perennials counted in years, so they get none. A single figure is drawn as a thin tick; a range as a bar.</p>
  <Quotes items={data.ds.items} />
  <Sources ds={data.ds} />
</section>
