<script>
  import Meta from '$lib/components/Meta.svelte';
  import Board from '$lib/components/Board.svelte';
  import { WORDS, cap } from '$lib/site.js';
  let { data } = $props();
</script>

<Meta name="code" title="Homestead code: ESP32 and Arduino sketches, what each one does" description="{data.count} hobby sketches for ESP32 and Arduino boards, grouped and explained: clocks, weather, web servers, RFID, email, mesh and games, with what each needs and what a code review found." />

<section class="hero">
  <div class="wrap hero-grid">
    <div class="hero-text">
      <p class="kicker">Code · ESP32 and Arduino sketches</p>
      <h1>The sketches</h1>
      <p class="lead">{data.count} small sketches for hobby boards, grouped by what they do: clocks and weather, web servers, RFID, email, mesh and games, almost all of them drawing on one small OLED. Each one is listed here with what it does, what it needs and what a review found.</p>
      <p class="strap"><strong>Unsupported, uncompiled hobby sketches:</strong> read before you flash.</p>
      <p class="cta"><a class="btn" href="/sketches">Browse all {data.count} sketches</a> <a class="btn btn-ghost" href="/start">How to start</a></p>
    </div>
    <figure class="board-fig"><Board count={data.count} /><figcaption>Drawn flat from the part most sketches drive: a 128 x 32 SSD1306 OLED at I2C address 0x3C. The words on the screen are the pixels the page counts.</figcaption></figure>
  </div>
</section>
<section class="wrap block" aria-labelledby="g-h">
  <h2 id="g-h">{cap(WORDS[data.groups.length])} groups</h2>
  <ul class="drawers">
    {#each data.groups as g}
      <li><a class="drawer" href="/g-{g.id}"><span class="d-n">{g.n}</span><span class="d-t">{g.title}</span><span class="d-b">{g.blurb}</span><span class="d-m">{g.wifi ? 'Wi-Fi: ' + g.wifi + ' · ' : ''}{g.top.length ? g.top.join(', ') : 'No add-on parts'}</span></a></li>
    {/each}
  </ul>
</section>
<section class="wrap block" aria-labelledby="o-h">
  <h2 id="o-h">Beyond the code</h2>
  <p>Homestead 2.0 also keeps sourced reference tables for <a href="/wood">the wood pile</a>, <a href="/garden">the garden</a>, <a href="/soil">compost</a> and <a href="/coop">the coop</a>; start from the <a href="/">home page</a>.</p>
</section>
