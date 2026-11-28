<script>
  import { board, C } from '$lib/pixel.js';
  let { count } = $props();
  const b = $derived(board(count));
  const desc = $derived(
    `A small yellow-and-blue OLED module on a green circuit board, drawn flat. The screen is 128 by 32 pixels and shows HOMESTEAD in large amber letters and ${count} SKETCHES and ESP32 in blue. Four gold pins are labelled GND, VCC, SCL and SDA, and the board says SSD1306, I2C address 0x3C.`
  );
  const holes = [[32, 30], [608, 30], [32, 330], [608, 330]];
  const pins = ['GND', 'VCC', 'SCL', 'SDA'];
</script>

<svg class="board" viewBox="0 0 640 360" role="img" aria-label={desc}>
  <rect x="0" y="0" width="640" height="360" rx="26" fill={C.PCB} />
  <rect x="50" y="46" width="540" height="164" rx="8" fill={C.PCB_DARK} />
  <rect x={b.sx - 6} y={b.sy - 6} width={128 * b.S + 12} height={32 * b.S + 12} rx="4" fill={C.PANEL} />
  <path d={b.amber} fill={C.PIX_Y} /><path d={b.blue} fill={C.PIX_B} />
  {#each holes as [x, y]}
    <circle cx={x} cy={y} r="11" fill={C.HERO} /><circle cx={x} cy={y} r="11" fill="none" stroke={C.GOLD} stroke-width="4" />
  {/each}
  {#each pins as lab, i}
    <circle cx={232 + i * 58} cy="290" r="13" fill={C.GOLD} /><circle cx={232 + i * 58} cy="290" r="5" fill={C.PCB_DARK} />
    <text class="b-silk" x={232 + i * 58} y="324" text-anchor="middle">{lab}</text>
  {/each}
  <text class="b-silk" x="64" y="250">SSD1306 · I2C 0x3C</text>
  <text class="b-silk" x="64" y="276">128 x 32</text>
</svg>
