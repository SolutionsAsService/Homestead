<script>
  import Cabinet from '$lib/components/Cabinet.svelte';
  let { data } = $props();
</script>

<svelte:head>
  <title>Homestead social card</title>
  <meta name="robots" content="noindex" />
  <style>
    body { margin: 0; width: 1200px; height: 630px; background: #103D2B; color: #fff; font: 400 30px/1.3 system-ui, Arial, sans-serif; position: relative; overflow: hidden; }
    .t { position: absolute; left: 64px; top: 150px; width: 520px; } h1 { margin: 0; font: 900 92px/1 system-ui, Arial, sans-serif; } p { margin: 22px 0 0; font-size: 30px; color: #F6F2E6; }
    .k { font: 800 22px system-ui; letter-spacing: .12em; text-transform: uppercase; color: #FFC247; margin: 0 0 14px; } .c { position: absolute; right: 48px; top: 40px; width: 520px; }
    .dr-t { font: 800 22px system-ui, Arial, sans-serif; fill: #fff; }
  </style>
</svelte:head>
<div class="t"><p class="k">A homestead reference</p><h1>Homestead 2.0</h1><p>Code, wood, garden, soil and coop, with sources.</p></div>
<div class="c"><Cabinet counts={data.counts} /></div>
