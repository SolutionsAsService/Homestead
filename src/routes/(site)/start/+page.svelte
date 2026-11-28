<script>
  import Meta from '$lib/components/Meta.svelte';
  import Band from '$lib/components/Band.svelte';
  import { GH } from '$lib/site.js';
  let { data } = $props();
</script>

<Meta name="start" title="How to start with the Homestead sketches" description="Clone, pick a board and libraries, add your own Wi-Fi and API keys in an ignored secrets.h, read the sketch's findings, upload." crumb="Start" />
<Band kicker="Start" h1="How to start" plain="From a clone to a sketch running on a board, in five steps. Nothing here needs more than a board, a USB cable and the Arduino IDE." />
<section class="wrap block prose">
  <h2 id="clone">1. Get the sketches</h2>
  <p>Clone the repository: <code>git clone {GH}.git</code>. Every sketch sits in a folder with the same name, which is what the Arduino IDE needs to open it.</p>
  <h2 id="board">2. Pick a board and the libraries</h2>
  <p>Most sketches are written for an ESP32 and a 128 x 32 SSD1306 OLED at I2C address 0x3C on GPIO 21 (SDA) and 22 (SCL). Install the ESP32 board package, then the libraries a sketch lists. The libraries used most are: {data.common.join(', ')}.</p>
  <h2 id="secrets">3. Add your own Wi-Fi and keys</h2>
  <p>{data.needsSecrets} sketches read their Wi-Fi name, password and API keys from a file called <code>secrets.h</code> that is not in the repository. Run <code>python3 tools/setup_secrets.py</code>: it copies <code>sketches/secrets.example.h</code> into each sketch folder that needs it, and you fill in your own values. The file is ignored by git so it cannot be committed by accident. For email sketches use an app password, not your normal one.</p>
  <h2 id="read">4. Read the sketch and its findings</h2>
  <p>Open the sketch's group page here: each card gives what it does, the pins it uses and the review findings. A sketch marked "Has defects" has at least one finding that may stop it working or make it unsafe to leave running.</p>
  <h2 id="upload">5. Upload, then watch the serial monitor</h2>
  <p>Set the serial monitor to 115200 baud (the rate the sketches use) and watch the first lines: a failed Wi-Fi join or a missing display is reported there.</p>
  <p class="note">{data.totalOnDisk} sketches are in the repository and {data.count} are listed on this site: one email sketch is left out on purpose because its message text is abusive and it sends automatically. It should not be run.</p>
  <p class="note">None of the {data.count} sketches has an automated test, and the review was done by reading, not by compiling or running them. Say so in a pull request if you change one.</p>
</section>
