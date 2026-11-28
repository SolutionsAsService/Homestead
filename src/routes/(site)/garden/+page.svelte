<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import Quotes from '$lib/components/Quotes.svelte';
  import Sources from '$lib/components/Sources.svelte';
  let { data } = $props();
  const total = $derived(data.rows.length + data.nGerm + data.nSeeds + data.nOrchard);
  let q = $state('');
  const shown = $derived(data.rows.filter((r) => !q.trim() || `${r.name} ${r.season} ${r.rows} ${r.plants} ${r.depth} ${r.days}`.toLowerCase().includes(q.trim().toLowerCase())));
</script>

<Meta name="garden" title="Garden: spacing, germination temperatures, seed life and orchard trees · Homestead" description="{total} entries from extension tables: vegetable row and plant spacing and days to harvest, soil temperatures for germination, how long seed keeps, and fruit and nut tree spacing and years to bearing." crumb="Garden" />
<Band kicker="Garden" h1="What to plant, when and how far apart" plain="{total} entries from four extension tables: vegetable spacing and days to harvest, the soil temperature seeds need, how long seed keeps, and fruit and nut tree spacing." pl={['GARDEN', total]} />
<section class="wrap block prose" style="max-width:1200px">
  <nav class="quick" aria-label="On this page"><ul><li><a href="#spacing">Spacing ({data.rows.length})</a></li><li><a href="#germination">Germination ({data.nGerm})</a></li><li><a href="#seeds">Seed life ({data.nSeeds})</a></li><li><a href="#orchard">Orchard ({data.nOrchard})</a></li></ul></nav>
  <h2 id="spacing">Vegetable spacing and days to harvest</h2>
  <p>{data.ds.description}</p>
  <div class="filter"><label for="q">Filter</label> <input id="q" type="search" placeholder="bean, cool-season, tomato..." autocomplete="off" bind:value={q} /> <span id="shown" aria-live="polite">{shown.length} of {data.rows.length} shown</span></div>
  <div class="tablewrap"><table class="all" id="t"><thead><tr><th scope="col">Crop</th><th scope="col">Season</th><th scope="col">Between rows, in (hand / field)</th><th scope="col">Between plants, in</th><th scope="col">Seed depth, in</th><th scope="col">Days to harvest (strip: 0 to 150 days)</th></tr></thead>
    <tbody>{#each shown as r (r.name)}<tr><th scope="row">{r.name}</th><td>{r.season}</td><td>{r.rows}</td><td>{r.plants}</td><td>{r.depth}</td><td>{r.days}{#if r.hv}<span class="hv" aria-hidden="true"><span class="hv-w" style="left:{r.hv.left}%;width:{r.hv.width}%"></span></span>{/if}</td></tr>{/each}</tbody></table></div>
  <p class="note">{data.ds.note} "none given" means the source prints no seed depth (these are normally planted as started plants). The days strip is drawn for 43 of the 45 rows: asparagus (3 years) and rhubarb (2 years) are perennials counted in years, so they get none. A single figure is drawn as a thin tick; a range as a bar.</p>
  <Quotes items={data.ds.items} />
  <Sources ds={data.ds} id="source-spacing" />

  <h2 id="germination">Soil temperature for germination</h2>
  <p>{data.germDs.description}</p>
  <div class="gt-axis" aria-hidden="true"><span class="b-name"></span><span class="c-track c-axis">{#each [30, 50, 70, 90, 110] as v}<span class="c-tick" style="left:{((v - 30) / 80 * 100).toFixed(1)}%">{v}°F</span>{/each}</span><span class="b-val"></span><span class="b-x"></span></div>
  <ul class="cns" aria-label="Soil temperature range for germination, degrees Fahrenheit">
    {#each data.germ as g}<li class="cn"><span class="b-name">{g.name}</span><span class="c-track" aria-hidden="true"><span class="g-all" style="left:{g.minL}%;width:{g.maxW}%"></span><span class="g-opt" style="left:{g.optL}%;width:{g.optW}%"></span><span class="c-dot" style="left:{g.dotL}%"></span></span><span class="b-val">{g.opt}°F</span><span class="b-x">min {g.min}, best {g.range}, max {g.max}</span></li>{/each}
  </ul>
  <p class="note">The pale bar runs from the minimum to the maximum soil temperature the source gives; the dark bar is its optimum range; the dot is its single optimum. {data.germDs.note}</p>
  <Quotes items={data.germDs.items} />
  <Sources ds={data.germDs} id="source-germination" />

  <h2 id="seeds">How long seed keeps</h2>
  <p>{data.seedDs.description}</p>
  <ul class="bars" aria-label="Relative longevity of vegetable seed, years">
    {#each data.seeds as s}<li class="bar"><span class="b-name">{s.name}</span><span class="b-track"><span class="b-fill" style="width:{s.pct}%"></span></span><span class="b-val">{s.years} y</span><span class="b-x">min germination {s.minGerm}%</span></li>{/each}
  </ul>
  <p class="note">Bars start at zero and are drawn to scale; the longest is {data.maxY} years. {data.seedDs.note}</p>
  <Quotes items={data.seedDs.items} />
  <Sources ds={data.seedDs} id="source-seeds" />

  <h2 id="orchard">Fruit and nut trees</h2>
  <p>{data.orchardDs.description}</p>
  <div class="tablewrap"><table class="all"><thead><tr><th scope="col">Tree</th><th scope="col">Space per tree, ft (strip: 0 to 50)</th><th scope="col">Another tree needed?</th><th scope="col">Years to bearing (strip: 0 to 15)</th></tr></thead>
    <tbody>{#each data.orchard as o}<tr><th scope="row">{o.name}</th><td>{o.space}<span class="hv" aria-hidden="true"><span class="hv-w" style="left:{o.sL}%;width:{o.sW}%"></span></span></td><td>{o.pollen}</td><td>{o.years}<span class="hv" aria-hidden="true"><span class="hv-w" style="left:{o.yL}%;width:{o.yW}%"></span></span></td></tr>{/each}</tbody></table></div>
  <p class="note">{data.orchardDs.note}</p>
  <Quotes items={data.orchardDs.items} />
  <Sources ds={data.orchardDs} id="source-orchard" />
</section>
