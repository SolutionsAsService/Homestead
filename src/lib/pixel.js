// The 5 x 7 pixel font and the drawings made from it: the OLED board, the cabinet drawers and the section plates.
import FONT from './font.json';

export const C = { PCB: '#1E6B4A', PCB_DARK: '#154E36', SILK: '#F6F2E6', PANEL: '#0B0E0C', PIX_Y: '#FFC247', PIX_B: '#5BC8FF', GOLD: '#D9A441', HERO: '#103D2B', WOOD: '#5A3A1E' };
export const SECTIONS = {
  code: ['Code', '#1F5FA8'], wood: ['Wood', '#8A5200'], garden: ['Garden', '#1E6B4A'], soil: ['Soil', '#6B3FA0'], coop: ['Coop', '#B3261E'], kitchen: ['Kitchen', '#0E7490']
};
export const UNITS = { code: 'sketches', wood: 'entries', garden: 'entries', soil: 'materials', coop: 'figures', kitchen: 'entries' };

// put text on a bitmap (a Map of "x,y" -> colour key), returns nothing
export function put(bm, text, x, y, scale, colour) {
  for (const ch of text) {
    const g = FONT[ch];
    g.forEach((row, r) => [...row].forEach((v, c) => {
      if (v === 'X') for (let dy = 0; dy < scale; dy++) for (let dx = 0; dx < scale; dx++) bm.set(`${x + c * scale + dx},${y + r * scale + dy}`, colour);
    }));
    x += 6 * scale;
  }
}

// svg path data per colour for the cells of a bitmap, each cell s x s at (ox + x*s, oy + y*s)
export function paths(bm, s, ox = 0, oy = 0, inset = 0) {
  const out = { y: [], b: [] };
  const keys = [...bm.keys()].map((k) => k.split(',').map(Number)).sort((a, b) => a[1] - b[1] || a[0] - b[0]);
  for (const [x, y] of keys) {
    const c = bm.get(`${x},${y}`);
    const w = +(s - inset * 2).toFixed(2);
    out[c].push(`M${+(ox + x * s + inset).toFixed(2)} ${+(oy + y * s + inset).toFixed(2)}h${w}v${w}h-${w}z`);
  }
  return { amber: out.y.join(''), blue: out.b.join('') };
}

export function oledBitmap(count) {
  const bm = new Map();
  put(bm, 'HOMESTEAD', 11, 2, 2, 'y');
  put(bm, `${count} SKETCHES`, 11, 21, 1, 'b');
  put(bm, 'ESP32', 88, 21, 1, 'b');
  return bm;
}

export function board(count) {
  const S = 4, sx = 64, sy = 62;
  const bm = oledBitmap(count);
  for (const k of bm.keys()) { const [x, y] = k.split(',').map(Number); if (x < 0 || x >= 128 || y < 0 || y >= 32) throw new Error('pixel off the screen ' + k); }
  return { S, sx, sy, ...paths(bm, S, sx, sy, 0.3) };
}

export function cabinetDrawers(counts) {
  const S = 3;
  return Object.entries(SECTIONS).map(([key, [label, hue]], i) => {
    const y = 44 + i * 102;
    const bm = new Map();
    put(bm, label.toUpperCase(), 2, 2, 1, 'y');
    const n = String(counts[key]);
    put(bm, n, 83 - 4 - (6 * n.length - 1), 2, 1, 'b');
    return { key, label, hue, y, count: counts[key], unit: UNITS[key], ...paths(bm, S, 66, y + 29) };
  });
}

export function plate(label, count) {
  const S = 4, bm = new Map();
  put(bm, label.toUpperCase(), 2, 2, 1, 'y');
  const n = String(count);
  const w = 6 * label.length + 6 * n.length + 10;
  put(bm, n, w - 2 - (6 * n.length - 1), 2, 1, 'b');
  return { w: w * S, h: 11 * S, ...paths(bm, S) };
}
