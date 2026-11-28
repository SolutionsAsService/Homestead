<script>
  import { NAME, DOMAIN } from '$lib/site.js';
  let { name, title, description, crumb = null, noindex = false } = $props();
  const url = $derived(name === 'index' ? DOMAIN : DOMAIN + name);
  const ld = $derived(
    JSON.stringify({
      '@context': 'https://schema.org',
      '@graph': [
        { '@type': 'WebSite', '@id': DOMAIN + '#site', url: DOMAIN, name: NAME, inLanguage: 'en' },
        { '@type': 'WebPage', '@id': url + '#page', url, name: title, description, isPartOf: { '@id': DOMAIN + '#site' } },
        ...(crumb
          ? [{ '@type': 'BreadcrumbList', itemListElement: [{ '@type': 'ListItem', position: 1, name: 'Home', item: DOMAIN }, { '@type': 'ListItem', position: 2, name: crumb, item: url }] }]
          : [])
      ]
    })
  );
</script>

<svelte:head>
  <title>{title}</title>
  <meta name="description" content={description} />
  <meta name="robots" content={noindex ? 'noindex' : 'index, follow, max-image-preview:large'} />
  <meta name="theme-color" content="#1E6B4A" />
  <link rel="stylesheet" href="css/site.css" />
  {#if !noindex}
    <link rel="canonical" href={url} />
    <meta property="og:type" content="website" />
    <meta property="og:site_name" content={NAME} />
    <meta property="og:title" content={title} />
    <meta property="og:description" content={description} />
    <meta property="og:url" content={url} />
    <meta property="og:image" content={DOMAIN + 'og.png'} />
    <meta property="og:image:width" content="1200" />
    <meta property="og:image:height" content="630" />
    <meta property="og:image:alt" content="A wooden parts cabinet with five coloured drawers labelled CODE, WOOD, GARDEN, SOIL and COOP in pixel letters." />
    <meta name="twitter:card" content="summary_large_image" />
    {@html `<script type="application/ld+json">${ld.replace(/</g, '\\u003c')}</script>`}
  {/if}
</svelte:head>
