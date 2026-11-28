import adapter from '@sveltejs/adapter-static';

// The site is prerendered to plain files and committed in site/ (Shadw serves site/ with no build step).
export default {
  kit: {
    adapter: adapter({ pages: 'site', assets: 'site', fallback: undefined, precompress: false, strict: true }),
    prerender: { handleHttpError: 'fail', handleMissingId: 'fail' },
    paths: { relative: true },
    output: { bundleStrategy: 'single' }
  }
};
