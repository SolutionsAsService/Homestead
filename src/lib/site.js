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
  'A .gitignore, a CLAUDE.md and this site were added.'
];
