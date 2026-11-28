<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import Quotes from '$lib/components/Quotes.svelte';
  import Sources from '$lib/components/Sources.svelte';
  import { GH } from '$lib/site.js';
  let { data } = $props();
  const nS = $derived(data.sealers.length);
</script>

<Meta name="wood" title="Wood: firewood heat values and natural finishes · Homestead" description="Heat value of {data.nFirewood} firewood species in million BTU per cord, and {nS} natural wood finishes compared by drying time, coats, benefits and drawbacks." crumb="Wood" />
<Band kicker="Wood" h1="The wood pile and the finish" plain="What to burn and what to seal with: firewood heat value by species, and six natural finishes compared." pl={['WOOD', data.nFirewood + nS]} />
<section class="wrap block prose" style="max-width:1200px">
  <h2 id="firewood">Firewood heat value</h2>
  <p>{data.fw.description}</p>
  <ul class="bars" aria-label="Million BTU per cord, seasoned wood">
    {#each data.bars as b}<li class="bar"><span class="b-name">{b.name}</span><span class="b-track"><span class="b-fill" style="width:{b.pct}%"></span></span><span class="b-val">{b.value}</span><span class="b-x">{b.smoke} smoke · {b.sparks} sparks</span></li>{/each}
  </ul>
  <p class="note">Bars start at zero and are drawn to scale; the longest is {data.maxv} million BTU per cord. A cord is 128 cubic feet of stacked wood. The source's own cautions: buy seasoned wood, and a cord of seasoned green ash (the tree species) has the heat of about 200 gallons of propane.</p>
  <Quotes items={data.fw.items} />
  <Sources ds={data.fw} />
  <h2 id="sealers">Natural wood sealers</h2>
  <p>{nS} finishes from the repository's own data sheet (<a class="src" href="{GH}/blob/main/data/woodshop/sealers.yaml">data/woodshop/sealers.yaml</a>). The sheet was written by the repository's owner and cites no source, so its drying times and coat counts are rules of thumb: check the maker's label.</p>
  <ul class="seals">
    {#each data.sealers as it}
      <li class="seal"><h3>{it.name}</h3><p class="origin">{it.origin}</p>
        <dl><dt>Applied by</dt><dd>{it.application_methods.join(', ')}</dd><dt>Drying</dt><dd>{it.drying_time}</dd><dt>Coats</dt><dd>{String(it.total_coats)}</dd></dl>
        <div class="pc"><div><h4>Benefits</h4><ul>{#each it.benefits as x}<li>{x}</li>{/each}</ul></div><div><h4>Drawbacks</h4><ul>{#each it.drawbacks as x}<li>{x}</li>{/each}</ul></div></div>
      </li>
    {/each}
  </ul>
</section>
