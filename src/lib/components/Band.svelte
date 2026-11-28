<script>
  import Plate from './Plate.svelte';
  let { kicker, h1, plain, pl = null } = $props();
</script>

<div class="band"><header class="page-head wrap">{#if pl}<Plate label={pl[0]} count={pl[1]} />{/if}<p class="kicker">{kicker}</p><h1>{h1}</h1><p class="plain">{plain}</p></header></div>
