<script>
  import { STATUS, link } from '$lib/site.js';
  let { s } = $props();
  const st = $derived(STATUS[s.status] ?? ['Unclear', 'unk']);
  const issues = $derived(s.issues ?? []);
  const label = $derived(st[0] === 'Defects found' && issues.some((i) => i.fixed) ? 'Defects found, some fixed' : st[0]);
</script>

<li class="sk" id={s.id}>
  <div class="sk-head">
    <h3>{s.title}</h3><span class="badge badge-{st[1]}">{label}</span>
    {#if s.needs_wifi}{#if s.uses_secrets}<a class="tag tag-link" href="/start#secrets">Wi-Fi + secrets.h</a>{:else}<span class="tag">Wi-Fi</span>{/if}{/if}
  </div>
  <p class="purpose">{s.purpose}</p>
  {#if s.changes?.length}
    <details class="issues"><summary>What changed in this sketch ({s.changes.length})</summary><ul class="chg">{#each s.changes as c}<li>{c}</li>{/each}</ul></details>
  {/if}
  <ul class="chips" aria-label="Hardware">{#each s.hardware ?? [] as h}<li>{h}</li>{/each}</ul>
  <p class="libs"><strong>Libraries:</strong> {(s.libraries ?? []).join(', ') || 'none'}</p>
  {#if s.pins}<p class="pins"><strong>Pins:</strong> {s.pins}</p>{/if}
  {#if issues.length}
    <details class="issues">
      <summary>{issues.length} review finding{issues.length !== 1 ? 's' : ''}</summary>
      <ul>
        {#each issues as i}
          <li class="iss iss-{i.severity}"><span class="sev">{i.severity}</span> <span class="ln">{i.line ? 'line ' + i.line : 'line not located'}</span>{#if i.fixed} <span class="fixed">Fixed in this change</span>{/if} {i.what} <span class="fix"><strong>Fix:</strong> {i.fix}</span></li>
        {/each}
      </ul>
    </details>
  {/if}
  <p class="src"><a href={link(s.path)}>{s.path}</a></p>
</li>
