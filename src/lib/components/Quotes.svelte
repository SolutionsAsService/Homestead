<script>
  let { items } = $props();
</script>

<details class="issues">
  <summary>Show the source line behind every row</summary>
  <div class="tablewrap"><table class="all"><thead><tr><th scope="col">Row</th><th scope="col">Source</th><th scope="col">Quoted from the page</th></tr></thead><tbody>{#each items as i}<tr><th scope="row">{i.name}</th><td>{i.source}</td><td>{i.quote}</td></tr>{/each}</tbody></table></div>
</details>
