<script>
  import Meta from '$lib/components/Meta.svelte';
  import Cabinet from '$lib/components/Cabinet.svelte';
  import { SECTIONS } from '$lib/pixel.js';
  let { data } = $props();
  const c = $derived(data.counts);
  const blurbs = $derived({
    code: `${c.code} ESP32 and Arduino sketches: what each does, what it needs, what a code review found.`,
    wood: `${data.nSealers} natural wood finishes compared, and the heat value of ${data.nFirewood} firewood species.`,
    garden: `${c.garden} entries: vegetable spacing, germination soil temperatures, seed storage life and orchard tree spacing, each from an extension table.`,
    soil: `${c.soil} compost materials and their carbon-to-nitrogen ratios, from two sources that differ.`,
    coop: `${c.coop} housing figures for backyard chickens, from Maryland and Oregon State, side by side.`,
    kitchen: `${c.kitchen} entries: safe cooking temperatures and how long food keeps in the refrigerator and freezer.`
  });
</script>

<Meta name="index" title="Homestead 2.0: code, wood, garden, soil and coop, with sources" description="A homestead reference: ESP32 and Arduino sketches reviewed by reading, natural wood finishes, firewood heat values, vegetable spacing, compost carbon-to-nitrogen ratios and chicken housing figures, each from a named source." />

<section class="hero">
  <div class="wrap hero-grid">
    <div class="hero-text">
      <p class="kicker">Homestead 2.0</p>
      <h1>Homestead</h1>
      <p class="lead">Small tools and sourced numbers for running a homestead: code for the workshop's boards, and reference tables for the wood pile, the garden, the compost, the coop and the kitchen.</p>
      <p class="strap"><strong>Not advice:</strong> every table names its source and its region. Check a number against your own conditions.</p>
      <p class="cta"><a class="btn" href="/wood">Open a drawer</a> <a class="btn btn-ghost" href="/code">The sketches</a></p>
    </div>
    <figure class="board-fig"><Cabinet counts={c} /><figcaption>A parts cabinet, drawn flat. The labels use the same pixel letters as the small OLED the sketches drive, and each drawer is a link. The number on a plate is its entry count.</figcaption></figure>
  </div>
</section>
<section class="wrap block" aria-labelledby="d-h">
  <h2 id="d-h">Five drawers</h2>
  <ul class="drawers">
    {#each Object.entries(SECTIONS) as [k, [label, hue]]}
      <li><a class="drawer" href="/{k}" style="--hue:{hue}"><span class="d-n">{c[k]}</span><span class="d-t">{label}</span><span class="d-b">{blurbs[k]}</span></a></li>
    {/each}
  </ul>
</section>
