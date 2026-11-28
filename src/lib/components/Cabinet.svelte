<script>
  import { cabinetDrawers, C } from '$lib/pixel.js';
  let { counts } = $props();
  const drawers = $derived(cabinetDrawers(counts));
  const desc = $derived(
    'A wooden parts cabinet with six drawers, drawn flat: CODE, WOOD, GARDEN, SOIL, COOP and KITCHEN in pixel letters on black plates, each with its count, and a gold handle. ' +
      drawers.map((d) => `${d.label} has ${d.count} ${d.unit}`).join(', ') + '. Each drawer is a link to that section.'
  );
</script>

<svg class="cabinet" viewBox="0 0 640 672" role="group" aria-label={desc}>
  <rect x="12" y="12" width="616" height="648" rx="14" fill={C.WOOD} />
  {#each drawers as d (d.key)}
    <a href="/{d.key}" aria-label="{d.label}: {d.count} {d.unit}" class="dr">
      <rect x="40" y={d.y} width="560" height="92" rx="6" fill={d.hue} />
      <rect x="60" y={d.y + 22} width="250" height="48" rx="3" fill={C.PANEL} />
      <path d={d.amber} fill={C.PIX_Y} /><path d={d.blue} fill={C.PIX_B} />
      <text class="dr-t" x="330" y={d.y + 54}>{d.unit}</text>
      <rect x="470" y={d.y + 38} width="100" height="16" rx="8" fill={C.GOLD} />
    </a>
  {/each}
</svg>
