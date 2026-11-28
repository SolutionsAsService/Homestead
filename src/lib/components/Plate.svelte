<script>
  import { plate, C } from '$lib/pixel.js';
  let { label, count } = $props();
  const p = $derived(plate(label, count));
</script>

<svg class="plate" viewBox="0 0 {p.w} {p.h}" aria-hidden="true" focusable="false"><rect width={p.w} height={p.h} rx="6" fill={C.PANEL} /><path d={p.amber} fill={C.PIX_Y} /><path d={p.blue} fill={C.PIX_B} /></svg>
