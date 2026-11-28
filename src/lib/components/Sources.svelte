<script>
  let { ds } = $props();
</script>

<h2 id="source">Where the numbers come from</h2>
<ul class="plain">{#each ds.sources as x}<li><a href={x.url}>{x.title}</a>, {x.publisher}, fetched {x.fetched}</li>{/each}</ul>
