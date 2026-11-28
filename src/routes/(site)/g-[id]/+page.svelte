<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import SketchCard from '$lib/components/SketchCard.svelte';
  import { GH } from '$lib/site.js';
  let { data } = $props();
  const n = $derived(data.ss.length);
  const bugs = $derived(data.ss.reduce((a, s) => a + (s.issues ?? []).filter((i) => i.severity === 'bug').length, 0));
</script>

<Meta name="g-{data.g.id}" title="{data.g.title}: {n} Homestead sketches" description="{data.g.blurb} {n} sketches with what each does, what it needs and the review findings." crumb={data.g.title} />
<Band kicker="Group" h1={data.g.title} plain={data.g.blurb} />
<section class="wrap block">
  <p class="count"><strong>{n}</strong> sketch{n !== 1 ? 'es' : ''} · <strong>{bugs}</strong> bug finding{bugs !== 1 ? 's' : ''} from the review</p>
  <p class="note">Status and findings come from a read-through by reviewers, who were AI assistants, of the code as it was before fixes; the repository owner's checks covered 13 findings. Treat each as a lead, not a proven fault. Line numbers refer to the code as it was reviewed, before the fixes, so they can be a few lines off now, and a few findings could not be tied to a line. Nothing was compiled or run.</p>
  {#if data.g.id === 'rfid'}<p class="note">The wiring guide for this group is <a href="{GH}/blob/main/sketches/rfid/README.md">sketches/rfid/README.md</a>.</p>{/if}
  <nav class="quick" aria-label="Sketches in this group"><ul>{#each data.ss as s}<li><a href="#{s.id}">{s.title}</a>{#if s.needs_wifi} <span class="mini">Wi-Fi</span>{/if}</li>{/each}</ul></nav>
  <ul class="sks">{#each data.ss as s (s.path)}<SketchCard {s} />{/each}</ul>
  <nav class="other" aria-label="Other groups"><h2>Other groups</h2><ul>{#each data.others as o}<li><a href="/g-{o.id}">{o.title}</a></li>{/each}</ul></nav>
</section>
