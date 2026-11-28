<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import Quotes from '$lib/components/Quotes.svelte';
  import Sources from '$lib/components/Sources.svelte';
  let { data } = $props();
</script>

<Meta name="coop" title="Coop: backyard chicken housing figures from two sources · Homestead" description="{data.n} housing figures for backyard chickens from University of Maryland Extension and Oregon State University Extension." crumb="Coop" />
<Band kicker="Coop" h1="Housing backyard chickens" plain="{data.n} figures from two extension sources, side by side where they cover the same thing, because they do not always agree." pl={['COOP', data.n]} />
<section class="wrap block prose" style="max-width:1200px">
  <p>{data.ds.description}</p>
  <h2 id="floor">Coop floor space per bird, to scale</h2>
  <ul class="sqs" aria-label="Floor space per bird as squares drawn to scale">
    {#each data.sq as s}<li class="sqf"><span class="sq" style="width:{s.px}px;height:{s.px}px"></span><span class="sq-t"><strong>{s.src === 'Oregon State' ? 'at least ' : ''}{s.area} sq ft</strong> {s.name} <em>{s.src}</em></span></li>{/each}
  </ul>
  <p class="note">Each square's area is the figure, at one foot = 40 pixels. Oregon State's 8 to 10 sq ft is for birds with no outdoor access and is in the table, not drawn.</p>
  <h2 id="all">Every figure</h2>
  <div class="tablewrap"><table class="all"><thead><tr><th scope="col">Requirement</th><th scope="col">Figure</th><th scope="col">Source</th></tr></thead><tbody>{#each data.rows as r}<tr><th scope="row">{r.name}</th><td>{r.value}</td><td>{r.src}</td></tr>{/each}</tbody></table></div>
  <p class="note">{data.ds.note} Maryland and Oregon State differ on coop floor space for a laying hen (1.5 sq ft inside plus a run, against at least 3 sq ft with run access); the questions they answer are slightly different, so the table shows both and does not pick one.</p>
  <Quotes items={data.ds.items} />
  <Sources ds={data.ds} />
</section>
