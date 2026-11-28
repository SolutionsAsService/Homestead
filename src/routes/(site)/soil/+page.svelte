<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import Quotes from '$lib/components/Quotes.svelte';
  import Sources from '$lib/components/Sources.svelte';
  let { data } = $props();
</script>

<Meta name="soil" title="Soil: compost carbon-to-nitrogen ratios from two sources · Homestead" description="{data.n} compost materials and their carbon-to-nitrogen ratios, from Cornell and the University of Illinois, shown on a log scale around 30 to 1." crumb="Soil" />
<Band kicker="Soil" h1="Compost: what to mix" plain="Carbon-to-nitrogen ratios of common compost ingredients from two sources that do not agree, shown on a log scale around the ratio both call good, about 30 to 1." pl={['SOIL', data.n]} />
<section class="wrap block prose" style="max-width:1200px">
  <p>{data.ds.description}</p>
  <div class="cn-axis" aria-hidden="true"><span class="b-name"></span><span class="c-track c-axis">{#each data.ticks as t}<span class="c-tick" style="left:{t.left}%">{t.v}</span>{/each}<span class="c-goal" style="left:{data.goal}%"></span></span><span class="b-val"></span><span class="b-x"></span></div>
  <ul class="cns" aria-label="Carbon to nitrogen ratio by material, log scale">
    {#each data.rows as r}<li class="cn"><span class="b-name">{r.name}</span><span class="c-track" aria-hidden="true"><span class="c-goal"></span>{#if r.dot}<span class="c-dot" style="left:{r.left}%"></span>{:else}<span class="c-span" style="left:{r.left}%;width:{r.width}%"></span>{/if}</span><span class="b-val">{r.ratio}</span><span class="b-x">{r.src}</span></li>{/each}
  </ul>
  <p class="note">The scale is logarithmic (10, 30, 100, 300, 1000 to 1), because the ratios run from 15 to 625. The vertical line is 30 to 1. A dot is a single figure; a bar is a range. {data.ds.note} Cornell groups grass clippings, sewage sludge, food wastes and cow and horse manure as high-nitrogen materials, and leaves, bark, paper and wood as high-carbon ones; blend the two so the mix lands near the line.</p>
  <Quotes items={data.ds.items} />
  <Sources ds={data.ds} />
</section>
