export const NAME = 'Homestead';
export const DOMAIN = 'https://homestead.shadw.app/';
export const GH = 'https://github.com/SolutionsAsService/Homestead';
export const link = (p) => `${GH}/blob/main/${p}`;
export const WORDS = 'no one two three four five six seven eight nine ten eleven twelve'.split(' ');
export const cap = (s) => s[0].toUpperCase() + s.slice(1);
export const STATUS = {
  'works as far as reading shows': ['No defect seen', 'ok'],
  'has defects': ['Defects found', 'bad'],
  unclear: ['Unclear', 'unk']
};
export const CHANGES = [
  'Every sketch now lives in a folder with its own name, because the Arduino IDE treats a folder as one sketch and cannot open several .ino files side by side; the file Joystick-Sand,ino was renamed Joystick-Sand.ino.',
  'Wi-Fi passwords, API keys and email credentials moved out of the sketches into an ignored secrets.h, with sketches/secrets.example.h and tools/setup_secrets.py to create it.',
  'Pasted citation markers such as :contentReference[oaicite:13] were removed from comments.',
  'Every sketch was improved in a second pass: bounded Wi-Fi and HTTP waits, status and parse checks, millis() timers in place of blocking delays, HTTPS for API calls (certificate not verified), the Mountain-time zone string, debounce and calibration, and a header comment saying what it does, how it is wired and what to install.',
  'The sketches were regrouped into sketches/<group>/<name>/, the findings moved to review/, tools to tools/ and notes to docs/, and the site was rebuilt as SvelteKit.',
  'Reference tables for the garden, the soil, the coop and the kitchen were added as sourced YAML.',
  'A .gitignore, a CLAUDE.md and this site were added.'
];
