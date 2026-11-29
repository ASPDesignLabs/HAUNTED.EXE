/* The world editor's side passages, drawn (docs/PLAN-side.md, step 9): a second kind of map, its own three columns shown in place of
 * the crypt's while a passage is open. The header, the store, the questions and PLAY are the editor's own (editor.html hands them over
 * in SideUI.init); the passage's logic is SideCore's (side.js). */
(function () {
'use strict';
const SC = window.SideCore;
const SideUI = window.SideUI = {};
let E = null, $ = null, esc = null;
const T = { map: null, id: null, hist: [], fut: [], dirty: false, savedAt: null, example: false, zoom: 24, tool: { kind: 'select' }, sel: null,
            tab: 'inspect', checks: [], hl: null, grid: true, drag: null, hover: null };
SideUI.active = () => !!T.map;
SideUI.isSide = body => !!body && (body.kind === 'side' || (body.map && body.map.kind === 'side'));

/* ---- the tiles and things, as the editor draws them: 16 x 16, after the game's draft art ---- */
function rng(seed) { let s = seed >>> 0 || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; }
function tileCanvas(draw) { const c = document.createElement('canvas'); c.width = c.height = 16; const g = c.getContext('2d'); draw(g, rng(draw.toString().length * 31 + 7)); return c; }
function speckle(g, r, cols, wts) { for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { const v = r(); let k = 0, a = wts[0]; while (v > a && k < wts.length - 1) a += wts[++k]; g.fillStyle = cols[k]; g.fillRect(x, y, 1, 1); } }
const STONE = ['#55505e', '#645e6d', '#47424f', '#736c7c'], BACK = ['#2a2630', '#302b36', '#232028'], BRICK = ['#8a3a2c', '#9c4634', '#743024'];
function spikeTurn(way) {                         /* the spikes tile turned: 1 down, 2 left (out of a wall on the right), 3 right (2l) */
  return tileCanvas((g, r) => {
    speckle(g, r, BACK, [0.7, 0.15, 0.15]);
    for (let s = 0; s < 4; s++) { const cx = s * 4 + 2; for (let y = 6; y < 16; y++) { const h = ((y - 6) * 2 / 9) | 0;
      for (let x = cx - h - 1; x <= cx + h; x++) { g.fillStyle = x < cx ? '#b8bcc4' : '#6a6e76'; const X = way === 1 ? x : way === 2 ? y : 15 - y, Y = way === 1 ? 15 - y : x; g.fillRect(X, Y, 1, 1); } } }
  });
}
const TILE = {
  '#': tileCanvas((g, r) => { speckle(g, r, STONE, [0.6, 0.2, 0.2]); g.fillStyle = '#2b2830'; g.fillRect(0, 7, 16, 1); g.fillRect(0, 15, 16, 1); g.fillRect(7, 0, 1, 7); g.fillRect(3, 8, 1, 7); g.fillRect(12, 8, 1, 7); g.fillStyle = '#8a8394'; g.fillRect(0, 0, 7, 1); g.fillRect(8, 0, 8, 1); g.fillRect(0, 8, 3, 1); g.fillRect(4, 8, 8, 1); }),
  '%': tileCanvas((g, r) => { speckle(g, r, BRICK, [0.6, 0.2, 0.2]); g.fillStyle = '#5c4a3c'; for (let y = 3; y < 16; y += 4) g.fillRect(0, y, 16, 1); for (let y = 0; y < 16; y += 4) for (let x = ((y / 4) & 1) * 4; x < 16; x += 8) g.fillRect(x + 7, y, 1, 3); }),
  ',': tileCanvas((g, r) => { speckle(g, r, BACK, [0.7, 0.15, 0.15]); g.fillStyle = '#1a171e'; g.fillRect(0, 7, 16, 1); g.fillRect(0, 15, 16, 1); g.fillRect(9, 0, 1, 7); g.fillRect(2, 8, 1, 7); }),
  '.': tileCanvas((g, r) => { speckle(g, r, ['#0e0c12', '#121016', '#0b0a0e'], [0.7, 0.15, 0.15]); }),
  '=': tileCanvas((g, r) => { speckle(g, r, BACK, [0.7, 0.15, 0.15]); g.fillStyle = '#8a5530'; g.fillRect(0, 1, 16, 5); g.fillStyle = '#b07040'; g.fillRect(0, 1, 16, 1); g.fillStyle = '#4d2e18'; g.fillRect(0, 5, 16, 1); g.fillStyle = '#7a7f88'; g.fillRect(2, 6, 3, 3); g.fillRect(11, 6, 3, 3); }),
  v: spikeTurn(1), '<': spikeTurn(2), '>': spikeTurn(3),      /* spikes every way (2l): the floor's turned */
  '*': tileCanvas((g, r) => { speckle(g, r, BACK, [0.7, 0.15, 0.15]); g.fillStyle = '#5a5e66'; g.fillRect(3, 3, 10, 10); g.fillStyle = '#8a8f99'; g.fillRect(3, 3, 10, 1); g.fillRect(3, 3, 1, 10);
    g.fillStyle = '#b8bcc4'; [5, 10].forEach(p => { g.fillRect(p - 1, 2, 3, 1); g.fillRect(p, 0, 1, 2); g.fillRect(p - 1, 13, 3, 1); g.fillRect(p, 14, 1, 2); g.fillRect(2, p - 1, 1, 3); g.fillRect(0, p, 2, 1); g.fillRect(13, p - 1, 1, 3); g.fillRect(14, p, 2, 1); }); g.fillStyle = '#d2473b'; g.fillRect(5, 0, 1, 1); }),
  '^': tileCanvas((g, r) => { speckle(g, r, BACK, [0.7, 0.15, 0.15]); for (let s = 0; s < 4; s++) { const cx = s * 4 + 2; for (let y = 6; y < 16; y++) { const h = ((y - 6) * 2 / 9) | 0; g.fillStyle = '#b8bcc4'; g.fillRect(cx - h - 1, y, h + 1, 1); g.fillStyle = '#6a6e76'; g.fillRect(cx, y, h + 1, 1); } } g.fillStyle = '#d2473b'; g.fillRect(6, 7, 1, 2); }),
  '~': tileCanvas((g, r) => { speckle(g, r, ['#3d6a26', '#4a7a2e', '#335a20'], [0.6, 0.2, 0.2]); g.fillStyle = '#9fd06a'; for (let x = 0; x < 16; x++) g.fillRect(x, 2 + Math.round(Math.sin(x * 0.8)), 1, 1); g.fillStyle = '#c6f2a8'; g.fillRect(4, 9, 1, 1); g.fillRect(11, 12, 1, 1); }),
  /* the kit's two letters (27 November): wet slate, a cobweb over the back wall */
  S: tileCanvas((g, r) => { speckle(g, r, ['#3a3946', '#43424f', '#33323d'], [0.6, 0.2, 0.2]); g.fillStyle = '#1e1d24'; for (let y = 3; y < 16; y += 4) g.fillRect(0, y, 16, 1); g.fillStyle = '#9fc7d8'; g.fillRect(0, 0, 16, 1); [[3, 1], [9, 5], [5, 9], [12, 13]].forEach(([x, y]) => g.fillRect(x, y, 2, 1)); }),
  W: tileCanvas((g, r) => { speckle(g, r, BACK, [0.7, 0.15, 0.15]); g.strokeStyle = 'rgba(232,222,196,0.85)'; g.lineWidth = 0.7; g.beginPath(); for (let a = 0; a < 8; a++) { const an = a * Math.PI / 4 + 0.3; g.moveTo(8, 8); g.lineTo(8 + Math.cos(an) * 9, 8 + Math.sin(an) * 9); } g.stroke(); g.beginPath(); g.arc(8, 8, 3, 0, 7); g.moveTo(14, 8); g.arc(8, 8, 6, 0, 7); g.stroke(); }),
};
function icon(draw) { const c = document.createElement('canvas'); c.width = c.height = 16; const g = c.getContext('2d'); draw(g); return c; }
const ICON = {
  door: icon(g => { g.fillStyle = '#8a8394'; g.fillRect(2, 2, 12, 14); g.fillStyle = '#1a171e'; g.fillRect(4, 4, 8, 12); g.fillStyle = '#c88a3a'; g.fillRect(6, 8, 4, 8); }),
  goal: icon(g => { g.fillStyle = '#e9c24c'; g.fillRect(2, 2, 12, 14); g.fillStyle = '#1a171e'; g.fillRect(4, 4, 8, 12); g.fillStyle = '#ffd34d'; g.fillRect(6, 8, 4, 8); }),
  plat: icon(g => { g.fillStyle = '#7a7f88'; g.fillRect(1, 8, 14, 5); g.fillStyle = '#b8bcc4'; g.fillRect(1, 8, 14, 1); g.fillStyle = '#4a4e56'; g.fillRect(3, 0, 1, 8); g.fillRect(12, 0, 1, 8); }),
  fall: icon(g => { g.fillStyle = '#9c8466'; g.fillRect(1, 1, 14, 14); g.fillStyle = '#c4ab8a'; g.fillRect(1, 1, 14, 2); g.fillStyle = '#4d3d2f'; [[5, 3], [6, 5], [7, 7], [8, 8], [9, 10]].forEach(([x, y]) => g.fillRect(x, y, 1, 2)); }),
  flow: icon(g => { g.fillStyle = '#4a7a2e'; g.fillRect(0, 6, 16, 10); g.fillStyle = '#9fd06a'; g.fillRect(0, 6, 16, 2); g.fillStyle = '#c6f2a8'; g.fillRect(3, 2, 1, 3); g.fillRect(8, 0, 1, 5); g.fillRect(12, 3, 1, 2); }),
  mob: icon(g => { g.fillStyle = '#d8d0bd'; g.beginPath(); g.arc(8, 7, 5, 0, 7); g.fill(); g.fillRect(5, 10, 6, 4); g.fillStyle = '#17141b'; g.fillRect(5, 6, 2, 2); g.fillRect(9, 6, 2, 2); g.fillRect(7, 12, 1, 2); }),
  gold: icon(g => { g.fillStyle = '#e9c24c'; g.beginPath(); g.arc(8, 9, 5, 0, 7); g.fill(); g.fillStyle = '#fff1a6'; g.fillRect(6, 6, 2, 2); }),
  key0: null, key1: null, key2: null,
  life: icon(g => { g.fillStyle = '#9c4634'; g.fillRect(3, 11, 10, 4); g.fillStyle = '#ffd34d'; g.fillRect(7, 3, 2, 8); g.fillStyle = '#f39a2a'; g.fillRect(6, 6, 4, 5); }),
  switch: icon(g => { g.fillStyle = '#7a7f88'; g.fillRect(3, 12, 10, 4); g.strokeStyle = '#9a6236'; g.lineWidth = 2; g.beginPath(); g.moveTo(8, 12); g.lineTo(4, 3); g.stroke(); g.fillStyle = '#d2473b'; g.fillRect(2, 1, 4, 4); }),
  torch: icon(g => { g.fillStyle = '#6a6e76'; g.fillRect(7, 8, 2, 8); g.fillRect(5, 8, 6, 1); g.fillStyle = '#f39a2a'; g.fillRect(6, 3, 4, 5); g.fillStyle = '#ffd34d'; g.fillRect(7, 1, 2, 5); }),
  select: icon(g => { g.fillStyle = '#d8d0bd'; g.beginPath(); g.moveTo(3, 1); g.lineTo(3, 13); g.lineTo(6, 10); g.lineTo(9, 15); g.lineTo(11, 14); g.lineTo(8, 9); g.lineTo(12, 9); g.closePath(); g.fill(); }),
  erase: icon(g => { g.strokeStyle = '#d2473b'; g.lineWidth = 3; g.beginPath(); g.moveTo(3, 3); g.lineTo(13, 13); g.moveTo(13, 3); g.lineTo(3, 13); g.stroke(); }),
};
['#e9c24c', '#c9ccd4', '#d2473b'].forEach((c, k) => { ICON['key' + k] = icon(g => { g.fillStyle = c; g.beginPath(); g.arc(5, 8, 3.5, 0, 7); g.fill(); g.fillRect(8, 7, 7, 2); g.fillRect(12, 9, 2, 3); g.fillStyle = '#17141b'; g.beginPath(); g.arc(5, 8, 1.5, 0, 7); g.fill(); }); });
/* 26 November: the ledge laid by a trigger, and the three powerups (placeholders, as the game's sd_draw_power) */
ICON.snow = icon(g => { g.fillStyle = '#1b2a48'; g.fillRect(1, 1, 14, 14); g.fillStyle = '#e8f4ff'; [[3, 3], [9, 2], [6, 7], [12, 8], [4, 12], [10, 13]].forEach(([x, y]) => g.fillRect(x, y, 2, 2)); });
ICON.tree = icon(g => { g.fillStyle = '#2f5a2a'; g.beginPath(); g.moveTo(8, 1); g.lineTo(14, 13); g.lineTo(2, 13); g.closePath(); g.fill(); g.fillStyle = '#e2d3a8'; g.fillRect(6, 13, 4, 3); g.fillStyle = '#ffd34d'; [[8, 3], [5, 10], [11, 10], [8, 7]].forEach(([x, y]) => g.fillRect(x, y, 1, 2)); });
ICON.ledge = icon(g => { g.fillStyle = '#8a8f99'; g.fillRect(0, 6, 16, 3); g.fillStyle = '#c4c8d0'; g.fillRect(0, 6, 16, 1); g.fillStyle = '#4a4e56'; g.fillRect(2, 9, 2, 2); g.fillRect(12, 9, 2, 2); });
ICON.power_RAPID = icon(g => { g.fillStyle = '#3a6fb0'; g.beginPath(); g.arc(8, 8, 7, 0, 7); g.fill(); g.fillStyle = '#c8f6ff'; g.beginPath(); g.moveTo(9, 2); g.lineTo(4, 9); g.lineTo(8, 9); g.lineTo(7, 14); g.lineTo(12, 7); g.lineTo(8, 7); g.closePath(); g.fill(); });
ICON.power_MIGHT = icon(g => { g.fillStyle = '#9c2a22'; g.beginPath(); g.arc(8, 8, 7, 0, 7); g.fill(); g.fillStyle = '#ffd34d'; g.fillRect(7, 3, 2, 8); g.fillRect(5, 9, 6, 2); g.fillRect(7, 11, 2, 3); });
ICON.power_WARD = icon(g => { g.fillStyle = '#c9ccd4'; g.beginPath(); g.moveTo(3, 2); g.lineTo(13, 2); g.lineTo(13, 8); g.lineTo(8, 15); g.lineTo(3, 8); g.closePath(); g.fill(); g.fillStyle = '#5a5e66'; g.fillRect(7, 4, 2, 8); g.fillRect(5, 6, 6, 2); });
/* the builder's kit (27 November): after the game's draft tiles */
ICON.chain = icon(g => { for (let y = 0; y < 16; y += 4) { g.fillStyle = '#9a9ea8'; if ((y / 4) & 1) g.fillRect(7, y, 2, 4); else { g.fillRect(5, y, 2, 4); g.fillRect(9, y, 2, 4); g.fillRect(5, y, 6, 1); g.fillRect(5, y + 3, 6, 1); } } });
ICON.spring = icon(g => { g.fillStyle = '#7a5530'; g.fillRect(1, 14, 14, 2); g.fillStyle = '#c4a070'; g.fillRect(2, 6, 12, 2); g.strokeStyle = '#e6dcc4'; g.lineWidth = 1; for (let k = 0; k < 3; k++) { g.beginPath(); g.moveTo(3, 9 + k * 2); g.quadraticCurveTo(8, 7 + k * 2, 13, 9 + k * 2); g.stroke(); } });
ICON.crack = icon(g => { g.fillStyle = '#645e6d'; g.fillRect(0, 0, 16, 16); g.fillStyle = '#2b2830'; g.fillRect(0, 7, 16, 1); g.fillRect(7, 0, 1, 7); g.fillStyle = '#121016'; [[2, 0], [3, 2], [5, 4], [7, 6], [8, 8], [10, 10], [12, 12], [13, 14], [9, 4], [11, 2]].forEach(([x, y]) => g.fillRect(x, y, 2, 2)); });
['A', 'B'].forEach(set => { ICON['stone' + set] = icon(g => { g.fillStyle = '#736c7c'; g.fillRect(0, 0, 16, 16); g.fillStyle = '#a49cb0'; g.fillRect(0, 0, 16, 1); g.fillRect(0, 0, 1, 16); g.fillStyle = '#3a3640'; g.fillRect(0, 15, 16, 1); g.fillRect(15, 0, 1, 16);
  g.fillStyle = set === 'A' ? '#e9c24c' : '#b77ae8'; g.beginPath(); g.moveTo(8, 4); g.quadraticCurveTo(12, 5, 12, 11); g.lineTo(4, 11); g.quadraticCurveTo(4, 5, 8, 4); g.fill(); g.fillRect(7, 11, 2, 2); }); });
ICON.bell = icon(g => { g.fillStyle = '#6a6e76'; g.fillRect(3, 0, 10, 1); g.fillRect(7, 1, 2, 2); g.fillStyle = '#d6a440'; g.beginPath(); g.moveTo(8, 3); g.quadraticCurveTo(14, 4, 14, 13); g.lineTo(2, 13); g.quadraticCurveTo(2, 4, 8, 3); g.fill(); g.fillStyle = '#8a6420'; g.fillRect(2, 12, 12, 1); g.fillStyle = '#4a4e56'; g.fillRect(7, 14, 2, 2); });
ICON.ghost = icon(g => { g.fillStyle = 'rgba(160,215,230,0.75)'; g.fillRect(0, 0, 16, 16); g.fillStyle = 'rgba(230,250,255,0.9)'; g.fillRect(0, 0, 16, 1); g.fillRect(0, 0, 1, 16); g.fillStyle = 'rgba(14,12,18,0.7)'; for (let k = 0; k < 14; k++) g.fillRect((k * 7) % 15 + 1, (k * 5) % 15 + 1, 1, 1); });
ICON.press = icon(g => { g.fillStyle = '#6a6e76'; g.fillRect(3, 0, 1, 6); g.fillRect(12, 0, 1, 6); g.fillStyle = '#736c7c'; g.fillRect(0, 6, 16, 10); g.fillStyle = '#9a9ea8'; g.fillRect(0, 6, 16, 2); g.fillRect(0, 11, 16, 1); g.fillStyle = '#2b2830'; g.fillRect(0, 15, 16, 1); });
ICON.tomb = icon(g => { g.fillStyle = '#8a8394'; g.fillRect(0, 3, 16, 3); g.fillStyle = '#645e6d'; g.fillRect(1, 6, 14, 10); g.fillStyle = '#3a3640'; g.fillRect(7, 8, 2, 6); g.fillRect(5, 10, 6, 2); });
ICON.belt = icon(g => { g.fillStyle = '#e6dcc4'; g.fillRect(0, 0, 16, 4); g.fillStyle = '#8a8070'; for (let x = 7; x < 16; x += 8) g.fillRect(x, 0, 1, 4); g.fillStyle = '#4a4e56'; g.fillRect(0, 4, 16, 12); g.fillStyle = '#9a9ea8'; g.beginPath(); g.arc(4, 10, 3, 0, 7); g.arc(12, 10, 3, 0, 7); g.fill(); });
/* small things that move (docs/PLAN-vermin.md) */
ICON.rat = icon(g => { g.fillStyle = '#7a6a5c'; g.fillRect(3, 10, 9, 4); g.fillRect(10, 9, 3, 3); g.fillStyle = '#c4a090'; g.fillRect(12, 8, 1, 2); g.fillStyle = '#ffd34d'; g.fillRect(12, 10, 1, 1); g.strokeStyle = '#c4a090'; g.beginPath(); g.moveTo(3, 12); g.lineTo(0, 10); g.stroke(); g.fillStyle = '#4a3e36'; g.fillRect(4, 14, 1, 1); g.fillRect(10, 14, 1, 1); });
ICON.ling = icon(g => { g.fillStyle = '#3a3040'; g.fillRect(6, 9, 5, 4); g.fillStyle = '#d2473b'; g.fillRect(9, 10, 1, 1); g.fillRect(10, 10, 1, 1); g.strokeStyle = '#5a4e66'; g.beginPath(); [[6, 10, 3, 8], [6, 12, 2, 14], [11, 10, 14, 8], [11, 12, 14, 14]].forEach(([a, b, c, d]) => { g.moveTo(a, b); g.lineTo(c, d); }); g.stroke(); });
ICON.hopper = icon(g => { g.fillStyle = '#e6dcc4'; g.beginPath(); g.arc(8, 7, 5, 0, 7); g.fill(); g.fillRect(5, 10, 6, 3); g.fillStyle = '#17141b'; g.fillRect(5, 6, 2, 2); g.fillRect(9, 6, 2, 2); g.fillStyle = '#ffd34d'; g.fillRect(5, 6, 1, 1); g.fillRect(9, 6, 1, 1); g.strokeStyle = '#b8bcc4'; g.setLineDash([1, 1]); g.beginPath(); g.arc(8, 15, 7, Math.PI, 0); g.stroke(); });
ICON.leech = icon(g => { g.fillStyle = '#4a7a2e'; g.fillRect(0, 11, 16, 5); g.fillStyle = '#9fd06a'; g.fillRect(0, 11, 16, 1); g.fillStyle = '#6a8a3a'; g.beginPath(); g.ellipse(8, 7, 3, 5, 0.3, 0, 7); g.fill(); g.fillStyle = '#d2473b'; g.fillRect(8, 3, 2, 1); });
ICON.crab = icon(g => { g.fillStyle = '#e9c24c'; g.beginPath(); g.arc(8, 9, 5, 0, 7); g.fill(); g.fillStyle = '#fff1a6'; g.fillRect(6, 6, 2, 2); g.strokeStyle = '#b07a2a'; g.beginPath(); [[4, 12, 1, 15], [5, 13, 3, 16], [12, 12, 15, 15], [11, 13, 13, 16]].forEach(([a, b, c, d]) => { g.moveTo(a, b); g.lineTo(c, d); }); g.stroke(); g.fillStyle = '#17141b'; g.fillRect(6, 4, 1, 1); g.fillRect(9, 4, 1, 1); });
const MOB_ICON = { MOB_HOPPER: 'hopper', MOB_LEECH: 'leech', MOB_CRAB: 'crab' };
/* things to dodge (29 November; the game's side_dodge.c), after its draft drawing */
ICON.spout = icon(g => { g.fillStyle = '#736c7c'; g.beginPath(); g.arc(8, 8, 7, 0, 7); g.fill(); g.fillStyle = '#9a9ea8'; g.beginPath(); g.arc(7, 7, 5, Math.PI, 1.5 * Math.PI); g.lineTo(7, 7); g.fill(); g.fillStyle = '#17141b'; g.beginPath(); g.arc(11, 8, 2.5, 0, 7); g.fill(); g.fillStyle = '#f39a2a'; g.fillRect(10, 7, 2, 2); });
ICON.spoutaim = icon(g => { g.drawImage(ICON.spout, 0, 0); g.strokeStyle = '#d2473b'; g.lineWidth = 1; g.beginPath(); g.arc(8, 8, 7.5, 0, 7); g.stroke(); g.fillStyle = '#d2473b'; g.fillRect(7, 0, 2, 3); g.fillRect(7, 13, 2, 3); g.fillRect(0, 7, 3, 2); });
ICON.leap = icon(g => { g.fillStyle = '#4a7a2e'; g.fillRect(0, 12, 16, 4); g.fillStyle = '#9fd06a'; g.fillRect(0, 12, 16, 1); g.fillStyle = '#f39a2a'; g.beginPath(); g.arc(8, 5, 3.5, 0, 7); g.fill(); g.fillStyle = '#ffd34d'; g.fillRect(7, 3, 2, 3); g.fillStyle = 'rgba(243,154,42,0.6)'; g.fillRect(7, 9, 2, 3); });
ICON.wheel = icon(g => { g.fillStyle = '#f39a2a'; [[8, 8], [11, 5], [14, 2], [5, 11], [2, 14]].forEach(([x, y]) => { g.beginPath(); g.arc(x, y, 1.8, 0, 7); g.fill(); }); g.fillStyle = '#5a5e66'; g.beginPath(); g.arc(8, 8, 2.5, 0, 7); g.fill(); g.fillStyle = '#b8bcc4'; g.fillRect(7, 7, 1, 1); });
ICON.jut = icon(g => { g.fillStyle = '#645e6d'; g.fillRect(0, 13, 16, 3); g.fillStyle = '#17141b'; [2, 7, 12].forEach(x => g.fillRect(x, 13, 2, 1)); g.fillStyle = '#b8bcc4'; [3, 8, 13].forEach(x => { g.beginPath(); g.moveTo(x - 2, 13); g.lineTo(x, 4); g.lineTo(x + 2, 13); g.fill(); }); g.fillStyle = '#d2473b'; g.fillRect(8, 4, 1, 1); });
ICON.flame = icon(g => { g.fillStyle = '#4a4e56'; g.fillRect(0, 3, 3, 10); g.fillStyle = '#7a7f88'; g.fillRect(3, 6, 4, 4); g.fillStyle = '#f39a2a'; g.beginPath(); g.moveTo(7, 6); g.lineTo(16, 4); g.lineTo(16, 12); g.lineTo(7, 10); g.fill(); g.fillStyle = '#ffd34d'; g.fillRect(7, 7, 6, 2); });
ICON.bellows = icon(g => { g.fillStyle = '#8a5530'; g.beginPath(); g.moveTo(1, 2); g.lineTo(11, 7); g.lineTo(11, 9); g.lineTo(1, 14); g.fill(); g.fillStyle = '#c4906a'; g.beginPath(); g.moveTo(3, 4); g.lineTo(10, 8); g.lineTo(3, 12); g.fill(); g.fillStyle = '#7a4a2a'; [4, 6, 8].forEach(x => g.fillRect(x, 5 + (x - 4) / 2, 1, 6 - (x - 4))); g.fillStyle = '#e9c24c'; g.fillRect(11, 7, 5, 2); });
const DODGE = ['spout', 'leap', 'wheel', 'jut', 'flame', 'bellows'];
const GOLD_NAMES = { IT_COINS: 'Coins', IT_CHALICE: 'Chalice', IT_GEMS: 'Gems', IT_CROWN: 'Crown', IT_CHEST: 'Chest' };
ICON.gate = icon(g => { g.fillStyle = '#6a6e76'; g.fillRect(0, 1, 16, 2); for (let x = 1; x < 16; x += 4) { g.fillStyle = '#b8bcc4'; g.fillRect(x, 1, 1, 14); g.fillStyle = '#5a5e66'; g.fillRect(x + 1, 1, 1, 14); } g.fillStyle = '#8a8f99'; g.fillRect(0, 8, 16, 1); });
ICON.plate = icon(g => { g.fillStyle = '#736c7c'; g.fillRect(2, 11, 12, 3); g.fillStyle = '#a49cb0'; g.fillRect(2, 11, 12, 1); g.fillStyle = '#e9c24c'; g.fillRect(6, 9, 4, 1); });
ICON.zone = icon(g => { g.strokeStyle = '#c79bf0'; g.setLineDash([2, 2]); g.strokeRect(1.5, 1.5, 13, 13); g.fillStyle = '#c79bf0'; g.fillRect(7, 6, 2, 4); });
ICON.current = icon(g => { g.fillStyle = 'rgba(95,166,194,0.7)'; g.fillRect(0, 3, 16, 10); g.fillStyle = '#c8f6ff'; [[2, 6], [8, 9], [5, 11]].forEach(([x, y]) => g.fillRect(x, y, 5, 1)); g.fillRect(12, 5, 1, 3); g.fillRect(13, 6, 1, 1); });
ICON.pcurrent = icon(g => { g.fillStyle = 'rgba(121,193,90,0.8)'; g.fillRect(0, 3, 16, 10); g.fillStyle = '#c6f2a8'; [[2, 6], [8, 9], [5, 11]].forEach(([x, y]) => g.fillRect(x, y, 5, 1)); });
const FAM_COL = { fall: '#c4ab8a', line: '#f39a2a', creep: '#79c15a', cloud: '#c79bf0' };
['fall', 'line', 'creep', 'cloud'].forEach(f => { ICON['haz_' + f] = icon(g => { g.fillStyle = FAM_COL[f]; g.beginPath(); g.moveTo(8, 1); g.lineTo(15, 14); g.lineTo(1, 14); g.closePath(); g.fill(); g.fillStyle = '#17141b'; g.fillRect(7, 5, 2, 5); g.fillRect(7, 11, 2, 2); }); });
const PROTO = {
  door: { k: 'door', link: 0, goal: false }, goal: { k: 'door', link: 1, goal: true },
  plat: { k: 'plat', w: 3, dx: 1, dy: 0, dist: 6, speed: 2, loop: false, wait: 0.5, at: 0 },
  lift: { k: 'plat', w: 2, dx: 0, dy: -1, dist: 6, speed: 1.5, loop: false, wait: 1, at: 0 },
  fall: { k: 'fall', delay: SC.FALL_DELAY, back: SC.FALL_BACK }, flow: { k: 'flow', w: 4, h: 1, on: 3, off: 5, at: 0 },
  torch: { k: 'torch' }, mob: { k: 'mob', kind: 'ANY', rank: -1 }, life: { k: 'life' }, switch: { k: 'switch', thing: -1, toggle: false, timer: 0 }, tswitch: { k: 'switch', thing: -1, toggle: false, timer: 8 },
  ledge: { k: 'ledge', w: 3, stopped: true }, power: { k: 'power', kind: 'RAPID', secs: 10 },
  gate: { k: 'gate', w: 1, h: 2, open: false }, plate: { k: 'plate' }, zone: { k: 'zone', w: 2, h: 2 }, snow: { k: 'snow', w: 4, h: 4, sky: false }, snowsky: { k: 'snow', w: 4, h: 3, sky: true }, tree: { k: 'tree', yew: false }, treeyew: { k: 'tree', yew: true },
  current: { k: 'current', w: 4, h: 1, dx: 1, dy: 0, speed: 3 }, pcurrent: { k: 'current', w: 4, h: 1, dx: 1, dy: 0, speed: 3, poison: true },
  chain: { k: 'chain', h: 5 }, spring: { k: 'spring' }, crack: { k: 'crack', w: 1, h: 3 }, stoneA: { k: 'stone', w: 1, h: 3, set: 'A' }, stoneB: { k: 'stone', w: 3, h: 1, set: 'B' },
  bell: { k: 'bell', clock: 0 }, ghost: { k: 'ghost', w: 3, h: 1, on: 2.5, off: 1.5, at: 0 }, press: { k: 'press', w: 2, h: 5, clock: 3, at: 0 }, tomb: { k: 'tomb' },
  belt: { k: 'belt', w: 5, dir: 1, speed: 2 },
  rat: { k: 'vermin', what: 'RAT' }, ling: { k: 'vermin', what: 'LING' }, hopper: { k: 'mob', kind: 'MOB_HOPPER', rank: -1, span: 0 },
  leech: { k: 'mob', kind: 'MOB_LEECH', rank: -1 }, crab: { k: 'mob', kind: 'MOB_CRAB', rank: -1, gold: 'IT_COINS', cells: [] },
  spout: { k: 'spout', way: 'E', aim: 0, clock: 2, at: 0, speed: 7, warn: 0.5 }, spoutaim: { k: 'spout', way: 'S', aim: 8, clock: 2, at: 0, speed: 7, warn: 0.5 },
  leap: { k: 'leap', rise: 4, clock: 2.5, at: 0, warn: 0.6 }, wheel: { k: 'wheel', len: 3, secs: 4, ccw: false, at: 0 },
  jutN: { k: 'jut', n: 3, way: 'N', out: 1, inn: 1.5, at: 0, step: null, warn: 0.4 }, jutS: { k: 'jut', n: 2, way: 'S', out: 1, inn: 0, at: 0, step: 0.35, warn: 0.4 },
  jutE: { k: 'jut', n: 3, way: 'E', out: 1, inn: 1, at: 0, step: null, warn: 0.4 },
  flame: { k: 'flame', way: 'E', len: 4, on: 1.5, off: 2, at: 0, warn: 0.6 }, bellows: { k: 'bellows', way: 'E', force: 6, reach: 6, width: 1, on: 0, off: 0, at: 0 },
};
const KIT = ['chain', 'spring', 'crack', 'stone', 'bell', 'ghost', 'press', 'tomb', 'belt'];

/* ---- the tools (the owner, 29 November): six categories, each a pop-out; families of one tool whose form changes when a placed one is
 * clicked again (or R before placing); a pick from the map; a bank of nine ---- */
function rotIcon(base, a) { return icon(x => { x.translate(8, 8); x.rotate(a); x.drawImage(base, -8, -8); }); }
function arrowIcon(base, dx, dy) { return icon(x => { x.drawImage(base, 0, 0); x.strokeStyle = '#e9c24c'; x.fillStyle = '#e9c24c'; x.lineWidth = 2; x.beginPath(); x.moveTo(8 - dx * 5, 13 - dy * 5); x.lineTo(8 + dx * 5, 13 + dy * 5); x.stroke(); x.fillRect(8 + dx * 6 - 2, 13 + dy * 6 - 2, 4, 4); }); }
const WAY_ANG = { E: 0, NE: -Math.PI / 4, N: -Math.PI / 2, NW: -3 * Math.PI / 4, W: Math.PI, SW: 3 * Math.PI / 4, S: Math.PI / 2, SE: Math.PI / 4 };
const SPIKE_SAYS = { '^': 'Spikes up from a floor: harm to what stands in them.', v: 'Spikes down from a roof: paint them under stone; harm to a head that rises into them.',
  '<': 'Spikes pointing left, out of a wall on their right: paint them beside the wall.', '>': 'Spikes pointing right, out of a wall on their left: paint them beside the wall.',
  '*': 'A spiked block: stone, solid, with points on every side; harm from whichever side it is touched.' };
const way8 = (k, p, base, extra) => SC.WAYS8.map(w => ({ label: SC.WAY_NAMES[w], set: Object.assign({ way: w }, extra || {}), icon: () => rotIcon(base(), WAY_ANG[w]) }));
const FAMS = {      /* forms: label, icon (made once), set (what a click on a placed one changes), extra (only when laid), p (its PROTO), is (it matches) */
  spikes: { label: 'Spikes', tile: true, forms: ['^', 'v', '<', '>', '*'].map(ch => ({ label: SC.TILE_NAMES[ch], ch, icon: () => TILE[ch], hint: SPIKE_SAYS[ch] })) },
  jut: { label: 'Spikes that jut', k: 'jut', p: 'jutN', forms: [['N', 'from the floor', 0, {}], ['S', 'from a roof', Math.PI, { inn: 0, step: 0.35 }], ['W', 'out of a wall, pointing left', -Math.PI / 2, { inn: 1 }], ['E', 'out of a wall, pointing right', Math.PI / 2, { inn: 1 }]]
    .map(([w, l, a, ex]) => ({ label: l, set: { way: w }, extra: ex, icon: () => rotIcon(ICON.jut, a) })) },
  spout: { label: 'Fire spout', k: 'spout', p: 'spout', forms: [...way8('spout', 'spout', () => ICON.spout, { aim: 0 }).map(f => Object.assign(f, { is: t => !(+t.aim > 0) && t.way === f.set.way })),
    { label: 'aimed at the caster', set: { aim: 8 }, is: t => +t.aim > 0, icon: () => ICON.spoutaim }] },
  flame: { label: 'Flamethrower', k: 'flame', p: 'flame', forms: SC.WAYS4.map(w => ({ label: SC.WAY_NAMES[w], set: { way: w }, icon: () => rotIcon(ICON.flame, WAY_ANG[w]) })) },
  bellows: { label: 'Bellows', k: 'bellows', p: 'bellows', forms: way8('bellows', 'bellows', () => ICON.bellows) },
  door: { label: 'Doorway', k: 'door', forms: [{ label: 'a doorway', p: 'door', set: { goal: false }, icon: () => ICON.door }, { label: 'the goal', p: 'goal', set: { goal: true }, icon: () => ICON.goal }] },
  plat: { label: 'Platform', k: 'plat', forms: [{ label: 'back and forth', p: 'plat', set: { dx: 1, dy: 0 }, is: t => t.dy === 0, icon: () => arrowIcon(ICON.plat, 1, 0) }, { label: 'a lift, up and down', p: 'lift', set: { dx: 0, dy: -1 }, is: t => t.dy !== 0, icon: () => arrowIcon(ICON.plat, 0, -1) }] },
  belt: { label: 'Bone-mill belt', k: 'belt', p: 'belt', forms: [{ label: 'running east', set: { dir: 1 }, icon: () => arrowIcon(ICON.belt, 1, 0) }, { label: 'running west', set: { dir: -1 }, icon: () => arrowIcon(ICON.belt, -1, 0) }] },
  current: { label: 'Water', k: 'current', forms: [{ label: 'water', p: 'current', set: { poison: false }, is: t => !t.poison, icon: () => ICON.current }, { label: 'poisoned', p: 'pcurrent', set: { poison: true }, is: t => !!t.poison, icon: () => ICON.pcurrent }] },
  switch: { label: 'Switch', k: 'switch', forms: [{ label: 'thrown by hand', p: 'switch', set: { timer: 0 }, is: t => !(+t.timer > 0), icon: () => ICON.switch }, { label: 'timed: goes back by itself', p: 'tswitch', set: { timer: 8 }, is: t => +t.timer > 0, icon: () => arrowIcon(ICON.switch, 1, 0) }] },
  stone: { label: 'Bell stones', k: 'stone', forms: [{ label: 'set A, standing', p: 'stoneA', set: { set: 'A' }, icon: () => ICON.stoneA }, { label: 'set B, sunk', p: 'stoneB', set: { set: 'B' }, icon: () => ICON.stoneB }] },
  gold: { label: 'Gold', k: 'gold', p: 'gold', forms: SC.GOLD.map(it => ({ label: GOLD_NAMES[it].toLowerCase(), set: { it }, icon: () => ICON.gold })) },
  key: { label: 'Key', k: 'key', p: 'key', forms: [0, 2, 1].map(c => ({ label: SC.KEYS[c].toLowerCase(), set: { c }, icon: () => ICON['key' + c] })) },
  power: { label: 'Powerup', k: 'power', p: 'power', forms: SC.POWERS.map(k => ({ label: SC.POWER_NAMES[k].toLowerCase(), set: { kind: k }, icon: () => ICON['power_' + k] })) },
  vermin: { label: 'Vermin', k: 'vermin', forms: [{ label: 'a rat', p: 'rat', set: { what: 'RAT' }, icon: () => ICON.rat }, { label: 'a spiderling', p: 'ling', set: { what: 'LING' }, icon: () => ICON.ling }] },
  snow: { label: 'Snow', k: 'snow', forms: [{ label: 'falling over the wall', p: 'snow', set: { sky: false }, icon: () => ICON.snow }, { label: 'from an open sky', p: 'snowsky', set: { sky: true }, icon: () => ICON.snow }] },
  tree: { label: 'Christmas tree', k: 'tree', forms: [{ label: 'the Ossuary Fir', p: 'tree', set: { yew: false }, icon: () => ICON.tree }, { label: 'the Mourning Yew', p: 'treeyew', set: { yew: true }, icon: () => ICON.tree }] },
};
Object.values(FAMS).forEach(F => F.forms.forEach(f => { f.ic = f.icon(); }));
const famIndex = (F, t) => Math.max(0, F.forms.findIndex(f => (f.is ? f.is(t) : Object.entries(f.set).every(([k, v]) => t[k] === v))));
const REG = {}, REG_ORDER = [];   /* every tool: id, its category and heading, label, icon, hint, the tool it arms; a family's id is fam:<name> */
const CATS = [['build', 'BUILDING'], ['damage', 'DAMAGE'], ['logic', 'LOGIC'], ['collect', 'COLLECTABLES'], ['creatures', 'CREATURES'], ['dress', 'DRESSING']];
function regTool(cat, sub, id, label, ic, tool, hint) { REG[id] = { id, cat, sub, label, ic, tool, hint }; REG_ORDER.push(id); }
function regFam(cat, sub, name, hint) { const F = FAMS[name]; REG['fam:' + name] = { id: 'fam:' + name, cat, sub, label: F.label, fam: name, ic: F.forms[0].ic, hint }; REG_ORDER.push('fam:' + name); }
function regAll() {
  if (REG_ORDER.length) return;
  const tile = (cat, sub, ch, hint) => regTool(cat, sub, 'tile:' + ch, SC.TILE_NAMES[ch], TILE[ch], { kind: 'tile', ch }, (hint || 'Paint ' + SC.TILE_NAMES[ch].toLowerCase() + '.') + ' Shift and drag for a box of it.');
  const th = (cat, sub, p, label, ic, hint) => regTool(cat, sub, 'p:' + p, label, ic, { kind: 'thing', p }, hint);
  ['#', '%', ',', '.', '='].forEach(ch => tile('build', 'Tiles', ch));
  tile('build', 'Tiles', 'S', 'Paint wet slate: a floor slow to start on and slow to stop (TUNING: slate).');
  tile('build', 'Tiles', 'W', 'Paint cobweb: it slows the caster and what flies through it (TUNING: web); fire burns it away.');
  Object.keys(SC.GRADES).forEach(gr => { const G = SC.GRADES[gr]; regTool('build', 'Slopes', 'slope:' + gr, G.name, slopeIcon(gr), { kind: 'slope', g: gr },
    `${G.name}: ${G.says} Click stone, brick or slate to cut it; click it again for the grade's next piece, and after its last, uncut. Drag left to right to lay a ramp piece by piece.`); });
  regTool('build', 'Slopes', 'slope:none', 'Uncut', ICON.erase, { kind: 'slope', g: null }, 'Click a cut tile to make it whole again.');
  regFam('damage', 'Spikes and poison', 'spikes', 'Spikes as tiles: click painted spikes again to turn them (up, down, left, right, the spiked block).');
  tile('damage', 'Spikes and poison', '~', 'Paint standing poison: it bites while stood in.');
  regFam('damage', 'Spikes and poison', 'jut', SC.DODGE_SAYS.jut + ' Click a placed one again to turn it.');
  th('damage', 'Spikes and poison', 'flow', 'Poison flow', ICON.flow, 'A box the poison fills and drains on a clock. Click its top left tile.');
  th('damage', 'Spikes and poison', 'press', 'Press', ICON.press, SC.KIT_SAYS.press + ' Click the top left tile of its slot.');
  regFam('damage', 'Fire', 'spout', SC.DODGE_SAYS.spout + ' Click a placed one again to turn it, and past the eight ways, to aim it.');
  th('damage', 'Fire', 'leap', 'Leaping fireball', ICON.leap, SC.DODGE_SAYS.leap);
  th('damage', 'Fire', 'wheel', 'Fire wheel', ICON.wheel, SC.DODGE_SAYS.wheel + ' Click its hub.');
  regFam('damage', 'Fire', 'flame', SC.DODGE_SAYS.flame + ' Click a placed one again to turn it.');
  const runs = (E.DATA.hazards && E.DATA.hazards.fixed) || [], RUNS = ['THE CRYPTS', 'THE CATACOMBS', 'THE HOLLOWS', 'THE DEEP'];
  runs.forEach((fixed, r) => [...fixed, ...(E.DATA.hazards.arise[r] || []), E.DATA.hazards.sapper[r]].filter(k => k && SC.HAZ_FAMILY[k]).forEach(k => {
    if (!REG['haz:' + k]) regTool('damage', "The crypt's traps: " + RUNS[r].toLowerCase(), 'haz:' + k, SC.HAZ_NAMES[k] || k, ICON['haz_' + SC.HAZ_FAMILY[k]], { kind: 'thing', p: 'haz', hz: k },
      `${SC.HAZ_NAMES[k]}: ${SC.FAMILY_SAYS[SC.HAZ_FAMILY[k]]}. Click a tile for it, then paint its cells.`); }));
  regFam('logic', 'Ways', 'door', 'Click the tile a doorway stands on its foot in; it is two tiles high. Up goes through it. Click a placed one again for the goal.');
  regFam('logic', 'Ways', 'plat', 'A platform that carries what stands on it; its way, distance and speed are in CHOSEN. Click a placed one again to make it a lift.');
  th('logic', 'Ways', 'ledge', 'Switched ledge', ICON.ledge, 'A ledge a trigger lays and takes up: OFF at the start leaves it out till an ON.');
  th('logic', 'Ways', 'fall', 'Falling block', ICON.fall, 'It shakes when stood on, falls, and comes back.');
  th('logic', 'Ways', 'chain', 'Hanging chain', ICON.chain, SC.KIT_SAYS.chain + ' Click its top tile.');
  th('logic', 'Ways', 'spring', 'Springboard', ICON.spring, SC.KIT_SAYS.spring);
  regFam('logic', 'Ways', 'belt', SC.KIT_SAYS.belt + ' Click its left end, in the floor row; click a placed one again to turn it about.');
  regFam('logic', 'Ways', 'current', 'Water running through a box: it carries what is loose and pushes the caster. Click a placed one again to poison it.');
  regFam('logic', 'Ways', 'bellows', SC.DODGE_SAYS.bellows + ' Click a placed one again to turn it.');
  regFam('logic', 'Controls', 'switch', "Thrown with Up; a trigger can listen to it, and it can fire the crypt's own triggers. Click a placed one again for a timed one.");
  th('logic', 'Controls', 'plate', 'Pressure plate', ICON.plate, 'Pressed while the caster, or something loose, stands on it. Bind it in TRIGGERS.');
  th('logic', 'Controls', 'zone', 'Unseen zone', ICON.zone, 'A box never seen: pressed while the caster is in it. Bind it in TRIGGERS.');
  th('logic', 'Controls', 'gate', 'Gate', ICON.gate, 'Bars across a box, shut till a trigger opens them. Its size is in CHOSEN.');
  th('logic', 'Controls', 'bell', 'Bell', ICON.bell, SC.KIT_SAYS.bell);
  regFam('logic', 'Controls', 'stone', SC.KIT_SAYS.stone + ' Click a placed one again for the other set.');
  th('logic', 'Controls', 'ghost', 'Ghost stone', ICON.ghost, SC.KIT_SAYS.ghost);
  th('logic', 'Controls', 'crack', 'Cracked masonry', ICON.crack, SC.KIT_SAYS.crack);
  th('logic', 'Controls', 'tomb', 'Sarcophagus', ICON.tomb, SC.KIT_SAYS.tomb + ' Click the left of the two tiles it stands in.');
  regFam('collect', 'Collectables', 'gold', "Gold, as the crypt's. Click a placed one again for the next kind.");
  regFam('collect', 'Collectables', 'key', "The crypt's own key: it opens that colour's doors there. Click a placed one again for the next colour.");
  th('collect', 'Collectables', 'life', 'A life', ICON.life, 'A life, never more than three.');
  regFam('collect', 'Collectables', 'power', 'Taken in passing: quickened hands, might or a ward, for its seconds. Click a placed one again for the next.');
  th('creatures', 'Creatures', 'mob', 'Creature', ICON.mob, "One of the dead: the run's own unless you name it.");
  th('creatures', 'Creatures', 'hopper', 'Skull hopper', ICON.hopper, 'A loose skull bounding in arcs either side of where it is set (its span), turning at walls and edges.');
  th('creatures', 'Creatures', 'leech', 'Bile leech', ICON.leech, 'Lives under standing poison: set it in the poison. It bubbles, then leaps to meet the caster passing over.');
  th('creatures', 'Creatures', 'crab', 'Coin crab', ICON.crab, 'A coin till the caster comes near; then it runs the way you paint. Click where it lies, then paint its way.');
  regFam('creatures', 'Creatures', 'vermin', 'Vermin: a rat runs its floor; a spiderling keeps to the stone round every corner and drops from a roof. Click a placed one again for the other.');
  th('dress', 'Dressing', 'torch', 'Torch', ICON.torch, 'A light on the back wall.');
  regFam('dress', 'Dressing', 'snow', 'Snow in a box, in any month: over the back wall, or from an open sky. Click a placed one again for the other.');
  regFam('dress', 'Dressing', 'tree', "A tree on the back wall, candlelit, only while Christmas is on; never in the way. Click a placed one again for the other.");
}
/* what a registry entry, at a form, arms: a tool, with its family and form, and what was picked (tpl) */
function toolOf(id, f, tpl) {
  const R = REG[id]; if (!R) return null;
  if (!R.fam) return Object.assign(JSON.parse(JSON.stringify(R.tool)), { reg: id }, tpl ? { tpl } : {});
  const F = FAMS[R.fam], fm = F.forms[((f | 0) % F.forms.length + F.forms.length) % F.forms.length];
  if (F.tile) return { kind: 'tile', ch: fm.ch, reg: id, fam: R.fam, f: F.forms.indexOf(fm) };
  return { kind: 'thing', p: fm.p || F.p, set: fm.set, extra: fm.extra, reg: id, fam: R.fam, f: F.forms.indexOf(fm), tpl };
}
function toolLook(tl) {                                  /* the icon, label and form of what is in hand */
  if (tl && tl.kind === 'paint') return { ic: ICON.pick, label: 'Painting its cells', form: '' };
  if (!tl || !tl.reg || !REG[tl.reg]) return { ic: tl && tl.kind === 'erase' ? ICON.erase : tl && tl.kind === 'pick' ? ICON.pick : ICON.select, label: tl && tl.kind === 'erase' ? 'Erase' : tl && tl.kind === 'pick' ? 'Pick from the map' : 'Select', form: '' };
  const R = REG[tl.reg];
  if (R.fam) { const fm = FAMS[R.fam].forms[tl.f | 0]; return { ic: fm.ic, label: R.label, form: fm.label, n: FAMS[R.fam].forms.length }; }
  return { ic: R.ic, label: R.label, form: '' };
}
function arm(id, f, tpl, quiet) {
  regAll();
  const tl = toolOf(id, f, tpl); if (!tl) return;
  const R = REG[id], fm = R.fam ? FAMS[R.fam].forms[tl.f] : null;
  setTool(tl, null, (fm && fm.hint ? fm.hint + ' ' : '') + (R.hint || '') + (tpl ? ' (Picked: laid with the settings of the one it was taken from.)' : ''));
  if (!quiet) closePops();
}
function cycleHand(d) { const tl = T.tool; if (!tl || !tl.fam) return; arm(tl.reg, (tl.f | 0) + (d || 1), tl.tpl, true); }
function famOf(t) { for (const name in FAMS) { const F = FAMS[name]; if (!F.tile && F.k === t.k) return name; } return null; }
function regOfThing(t) {                                  /* the registry entry and form a placed thing came from */
  const fam = famOf(t); if (fam) return { id: 'fam:' + fam, f: famIndex(FAMS[fam], t) };
  if (t.k === 'haz') return { id: 'haz:' + t.kind, f: 0 };
  if (t.k === 'mob') return { id: t.kind === 'MOB_HOPPER' ? 'p:hopper' : t.kind === 'MOB_LEECH' ? 'p:leech' : t.kind === 'MOB_CRAB' ? 'p:crab' : 'p:mob', f: 0 };
  return REG['p:' + t.k] ? { id: 'p:' + t.k, f: 0 } : null;
}
function pickAt(x, y) {
  regAll();
  const t = hit(x, y);
  if (t) {
    const r = regOfThing(t); if (!r || !REG[r.id]) { E.toast('NOTHING TO PICK THERE'); return; }
    const tpl = JSON.parse(JSON.stringify(t)); ['id', 'x', 'y', 'tag', 'cells', 'path'].forEach(k => delete tpl[k]);
    arm(r.id, r.f, tpl); E.toast('IN HAND: ' + REG[r.id].label.toUpperCase()); return;
  }
  const ch = T.map.grid[y * T.map.w + x], cut = slopeAt(x, y);
  if (cut && cut.g && REG['slope:' + cut.g]) { arm('slope:' + cut.g); E.toast('IN HAND: ' + REG['slope:' + cut.g].label.toUpperCase()); return; }
  const fi = FAMS.spikes.forms.findIndex(f => f.ch === ch);
  if (fi >= 0) arm('fam:spikes', fi); else if (REG['tile:' + ch]) arm('tile:' + ch); else return;
  E.toast('IN HAND: ' + (SC.TILE_NAMES[ch] || ch).toUpperCase());
}
/* the bank: nine slots kept in this browser, each an entry, its form and anything picked with it */
function bankLoad() { try { const b = JSON.parse(localStorage.getItem('cme.sbank') || '[]'); return Array.from({ length: 9 }, (_, i) => (b[i] && REG[b[i].id] ? b[i] : null)); } catch (e) { return Array(9).fill(null); } }
function bankSave() { try { localStorage.setItem('cme.sbank', JSON.stringify(T.bank)); } catch (e) {} }
function bankPut(slot, v) { if (!v || !REG[v.id]) return; const i = slot != null ? slot : T.bank.findIndex(b => !b); if (i < 0) { E.toast('THE BANK IS FULL: RIGHT-CLICK A SLOT TO EMPTY IT'); return; } T.bank[i] = v; bankSave(); drawBank(); E.toast('BANKED IN ' + (i + 1)); }
function bankOfHand() { const tl = T.tool; return tl && tl.reg ? { id: tl.reg, f: tl.f | 0, tpl: tl.tpl || undefined } : null; }
function drawBank() {
  const host = $('sdBank'); if (!host) return;
  host.innerHTML = '';
  T.bank.forEach((b, i) => {
    const btn = document.createElement('button'); btn.type = 'button';
    const look = b ? toolLook(toolOf(b.id, b.f, b.tpl)) : null;
    btn.title = b ? `${i + 1}: ${look.label}${look.form ? ', ' + look.form : ''}${b.tpl ? ' (picked)' : ''}` : `${i + 1}: empty`;
    btn.innerHTML = `<span class="k">${i + 1}</span>`;
    if (b) { const c = document.createElement('canvas'); c.width = c.height = 16; c.getContext('2d').drawImage(look.ic, 0, 0); btn.appendChild(c); }
    const hand = T.tool && b && T.tool.reg === b.id && (T.tool.f | 0) === (b.f | 0); btn.setAttribute('aria-pressed', String(!!hand));
    btn.addEventListener('click', () => { if (b) arm(b.id, b.f, b.tpl); });
    btn.addEventListener('contextmenu', e => { e.preventDefault(); T.bank[i] = null; bankSave(); drawBank(); });
    btn.addEventListener('dragover', e => { e.preventDefault(); btn.classList.add('drop'); });
    btn.addEventListener('dragleave', () => btn.classList.remove('drop'));
    btn.addEventListener('drop', e => { e.preventDefault(); btn.classList.remove('drop'); try { bankPut(i, JSON.parse(e.dataTransfer.getData('text/plain'))); } catch (er) {} });
    host.appendChild(btn);
  });
}
function drawHand() {
  const host = $('sdHand'); if (!host) return;
  const look = toolLook(T.tool);
  host.innerHTML = '';
  const c = document.createElement('canvas'); c.width = c.height = 16; c.getContext('2d').drawImage(look.ic, 0, 0); host.appendChild(c);
  const d = document.createElement('div'); d.innerHTML = `${esc(look.label)}<small>${look.form ? esc(look.form) + (look.n > 1 ? ` (R: the next of ${look.n})` : '') : T.tool && T.tool.tpl ? 'as picked' : 'in hand'}${look.form && T.tool.tpl ? ', as picked' : ''}</small>`; host.appendChild(d);
}
function closePops() { document.querySelectorAll('#sdMain .sdpop').forEach(p => { p.hidden = true; }); document.querySelectorAll('#sdCats .btn').forEach(b => b.setAttribute('aria-expanded', 'false')); }
function openPop(cat, btn) {
  const pop = $('sdPop_' + cat), was = !pop.hidden;
  closePops(); if (was) return;
  const r = btn.getBoundingClientRect(), left = $('sdLeft').getBoundingClientRect();
  pop.style.left = (left.right + 6) + 'px'; pop.style.top = Math.max(8, Math.min(r.top, window.innerHeight - 260)) + 'px';
  pop.style.maxHeight = (window.innerHeight - Math.max(8, Math.min(r.top, window.innerHeight - 260)) - 16) + 'px';
  pop.hidden = false; btn.setAttribute('aria-expanded', 'true');
}
function buildTools() {
  regAll();
  const mode = (label, ic, tool, hint) => { const b = document.createElement('button'); b.className = 'tool'; b.type = 'button'; b.setAttribute('aria-pressed', 'false');
    const c = document.createElement('canvas'); c.width = c.height = 16; c.getContext('2d').drawImage(ic, 0, 0); b.appendChild(c); b.appendChild(document.createTextNode(label));
    b.addEventListener('click', () => { setTool(tool, b, hint); closePops(); }); $('sdMode').appendChild(b); return b; };
  T.selectBtn = mode('Select', ICON.select, { kind: 'select' }, 'Choose a thing to change it; drag it to move it. Choose nothing for the passage itself.');
  mode('Erase', ICON.erase, { kind: 'erase' }, 'Click a thing to take it away.');
  T.pickBtn = mode('Pick', ICON.pick, { kind: 'pick' }, 'Click a tile or a thing on the map: the tool that lays it, with its settings, is in hand. Or Alt-click, or the middle button, with any tool.');
  CATS.forEach(([cat, name]) => {
    const b = document.createElement('button'); b.className = 'btn'; b.type = 'button'; b.textContent = name; b.setAttribute('aria-expanded', 'false');
    b.addEventListener('click', () => openPop(cat, b)); $('sdCats').appendChild(b);
    const pop = document.createElement('div'); pop.className = 'slab sdpop'; pop.id = 'sdPop_' + cat; pop.hidden = true; pop.setAttribute('role', 'dialog'); pop.setAttribute('aria-label', name);
    let sub = null, grid = null;
    REG_ORDER.filter(id => REG[id].cat === cat).forEach(id => {
      const R = REG[id];
      if (R.sub !== sub) {
        sub = R.sub;
        let host = pop;                                  /* the crypt's traps, many: folded away under one heading */
        if (/^The crypt's traps/.test(sub)) {
          let det = pop.querySelector('details.sdtraps');
          if (!det) { det = document.createElement('details'); det.className = 'sdtraps'; det.innerHTML = "<summary>THE CRYPT'S TRAPS, BY RUN</summary>"; pop.appendChild(det); }
          host = det;
        }
        const h = document.createElement('h3'); h.textContent = sub.replace(/^The crypt's traps: /, '').toUpperCase(); host.appendChild(h);
        grid = document.createElement('div'); grid.className = 'tools'; host.appendChild(grid);
        if (sub === 'Slopes') { const row = document.createElement('div'); row.className = 'row'; row.innerHTML = '<label><input type="checkbox" id="sdSlLeft"> Rising leftward</label><label><input type="checkbox" id="sdSlCeil"> Hanging from a roof</label>'; pop.insertBefore(row, grid.nextSibling); }
      }
      const btn = document.createElement('button'); btn.className = 'tool'; btn.type = 'button'; btn.setAttribute('aria-pressed', 'false'); btn.dataset.reg = id; btn.draggable = true;
      const c = document.createElement('canvas'); c.width = c.height = 16; c.getContext('2d').drawImage(R.ic, 0, 0); btn.appendChild(c);
      btn.appendChild(document.createTextNode(R.label));
      if (R.fam) { const sm = document.createElement('small'); sm.textContent = 'x' + FAMS[R.fam].forms.length; btn.appendChild(sm); }
      btn.title = R.hint + ' Right-click to bank it.';
      btn.addEventListener('click', () => arm(id, T.tool && T.tool.reg === id ? T.tool.f : 0));
      btn.addEventListener('contextmenu', e => { e.preventDefault(); bankPut(null, { id, f: T.tool && T.tool.reg === id ? T.tool.f | 0 : 0 }); });
      btn.addEventListener('dragstart', e => { e.dataTransfer.setData('text/plain', JSON.stringify({ id, f: T.tool && T.tool.reg === id ? T.tool.f | 0 : 0 })); });
      grid.appendChild(btn);
    });
    $('sdMain').appendChild(pop);
  });
  document.addEventListener('pointerdown', e => { if (!e.target.closest || (!e.target.closest('.sdpop') && !e.target.closest('#sdCats'))) closePops(); }, true);
  $('sdBankHand').addEventListener('click', () => { const v = bankOfHand(); if (!v) { E.toast('NOTHING IN HAND TO BANK'); return; } bankPut(null, v); });
  T.bank = bankLoad(); drawBank(); drawHand();
}
ICON.pick = icon(g => { g.strokeStyle = '#d8d0bd'; g.lineWidth = 2; g.beginPath(); g.moveTo(3, 13); g.lineTo(10, 6); g.stroke(); g.fillStyle = '#e9c24c'; g.fillRect(9, 2, 5, 5); g.fillStyle = '#17141b'; g.fillRect(2, 12, 3, 3); });

/* ---- history ---- */
const snap = () => JSON.stringify(T.map);
function change(fn, quiet) {
  const before = snap();
  fn();
  if (snap() === before) return;
  T.hist.push(before); if (T.hist.length > 200) T.hist.shift(); T.fut = [];
  T.dirty = true; refresh(quiet); draft();
  if (T.pv) { const t = T.map.things.find(o => o.id === T.pv.id); if (t && t.k === 'haz') previewStart(t); else previewStop(); }   /* PREVIEW follows what is set */
}
function undo() { if (!T.hist.length) return; T.fut.push(snap()); T.map = JSON.parse(T.hist.pop()); T.sel = null; T.dirty = true; refresh(); E.toast('UNDONE'); }
function redo() { if (!T.fut.length) return; T.hist.push(snap()); T.map = JSON.parse(T.fut.pop()); T.sel = null; T.dirty = true; refresh(); E.toast('REDONE'); }
const pack = m => ({ ...m, grid: m.grid.join('') });
const unpack = p => ({ ...p, grid: typeof p.grid === 'string' ? p.grid.split('') : p.grid });
function draft() { try { localStorage.setItem('cme.sdraft', JSON.stringify({ id: T.id, map: pack(T.map), t: Date.now() })); } catch (e) {} }

/* ---- the columns ---- */
let cv = null, g = null;
function build() {
  const st = document.createElement('style');                    /* the page's .main is a grid, which [hidden] alone does not hide */
  st.textContent = '#app > .main[hidden] { display: none; } #sdMain h2 { margin-bottom: 2px; }'
    + ' .sdcats { display: grid; grid-template-columns: 1fr 1fr; gap: 4px; } .sdcats .btn { font-size: 11px; padding: 6px 4px; } .sdcats .btn[aria-expanded=true] { color: var(--gold); border-color: var(--slab-lo) var(--slab-hi) var(--slab-hi) var(--slab-lo); background: var(--well); }'
    + ' .sdbank { display: grid; grid-template-columns: repeat(3, 1fr); gap: 4px; } .sdbank button { position: relative; min-height: 46px; background: var(--well); border: 2px solid var(--slab-lo); cursor: pointer; padding: 2px; color: var(--bone); }'
    + ' .sdbank button canvas, .sdhand canvas { width: 28px; height: 28px; image-rendering: pixelated; } .sdbank button .k { position: absolute; left: 3px; top: 0; font-size: 14px; color: var(--dim); }'
    + ' .sdbank button[aria-pressed=true] { border-color: var(--gold); } .sdbank button.drop { border-color: var(--green); }'
    + ' .sdhand { display: flex; gap: 8px; align-items: center; padding: 4px 6px; background: var(--well); min-height: 40px; font-size: 18px; } .sdhand small { color: var(--dim); display: block; font-size: 15px; }'
    + ' .sdpop { position: fixed; z-index: 40; width: min(470px, calc(100vw - 40px)); overflow: auto; padding: 10px 12px; display: flex; flex-direction: column; gap: 8px; box-shadow: 0 6px 24px rgba(0,0,0,0.6); }'
    + ' .sdpop[hidden] { display: none; } .sdpop h3 { margin-top: 2px; } .sdpop .tool small { color: var(--dim); font-size: 14px; margin-left: 2px; }';
  document.head.appendChild(st);
  const main = document.createElement('div');
  main.className = 'main'; main.id = 'sdMain'; main.hidden = true;
  main.innerHTML = `
    <aside class="col left slab" aria-label="Side passage tools" id="sdLeft">
      <h2>A SIDE PASSAGE</h2>
      <div class="tools" id="sdMode"></div>
      <div class="sdhand" id="sdHand" title="What is in hand. R: its next form. I: pick from the map (or Alt-click, or the middle button)."></div>
      <div class="sdcats" id="sdCats"></div>
      <h3 style="margin-top:4px">THE BANK</h3>
      <div class="sdbank" id="sdBank"></div>
      <p class="note" style="font-size:16px;margin:0">Keys 1 to 9 take from the bank. Right-click a tool to bank it, or drag it to a slot; right-click a slot to empty it.</p>
      <button class="btn" id="sdBankHand" type="button">BANK WHAT IS IN HAND</button>
    </aside>
    <section class="mapwrap slab" aria-label="Side passage">
      <div class="maptools">
        <button class="btn" id="sdUndo" title="Undo (Ctrl+Z)">UNDO</button>
        <button class="btn" id="sdRedo" title="Redo (Ctrl+Y)">REDO</button>
        <button class="btn" id="sdGrid" aria-pressed="true" title="Show the tile grid">GRID</button>
        <button class="btn" id="sdBehind" aria-pressed="false" title="What is behind: the background and the layers (their rows marked on the map)">BEHIND</button>
        <span class="sep"></span>
        <button class="btn" id="sdZoomOut" title="Zoom out (-)">-</button>
        <span class="num" id="sdZoom">24 PX</span>
        <button class="btn" id="sdZoomIn" title="Zoom in (+)">+</button>
      </div>
      <div class="scroller well" id="sdScroll"><canvas id="sdMap"></canvas></div>
    </section>
    <aside class="col right slab" aria-label="Side passage details">
      <div class="tabs" role="tablist">
        <button class="tab" role="tab" data-sdtab="inspect" aria-selected="true">CHOSEN</button>
        <button class="tab" role="tab" data-sdtab="trigs" aria-selected="false">TRIGGERS</button>
        <button class="tab" role="tab" data-sdtab="tune" aria-selected="false">TUNING</button>
        <button class="tab" role="tab" data-sdtab="checks" aria-selected="false">CHECKS <span class="n" id="sdCheckN"></span></button>
      </div>
      <div class="pane" id="sdPane"></div>
    </aside>`;
  $('app').insertBefore(main, $('status'));
  cv = $('sdMap'); g = cv.getContext('2d');
  buildTools();
  $('sdUndo').addEventListener('click', undo); $('sdRedo').addEventListener('click', redo);
  $('sdGrid').addEventListener('click', e => { T.grid = !T.grid; e.target.setAttribute('aria-pressed', String(T.grid)); draw(); });
  $('sdBehind').addEventListener('click', e => { T.marks = !T.marks; e.target.setAttribute('aria-pressed', String(T.marks));
    if (T.marks) { T.sel = null; setTab('inspect'); const h = $('pBehind'); if (h) h.scrollIntoView({ block: 'start' }); } draw(); });
  $('sdScroll').addEventListener('scroll', () => { if (T.marks && !T.rafS) T.rafS = requestAnimationFrame(() => { T.rafS = 0; draw(); }); });
  $('sdZoomIn').addEventListener('click', () => zoom(1)); $('sdZoomOut').addEventListener('click', () => zoom(-1));
  document.querySelectorAll('[data-sdtab]').forEach(b => b.addEventListener('click', () => setTab(b.dataset.sdtab)));
  cv.addEventListener('pointerdown', down); cv.addEventListener('pointermove', move); cv.addEventListener('pointerup', up); cv.addEventListener('pointercancel', up);
  cv.addEventListener('pointerleave', () => { T.hover = null; draw(); });
}
function setTool(tool, btn, hint) {
  T.tool = tool;
  document.querySelectorAll('#sdMain .tool').forEach(b => b.setAttribute('aria-pressed', String(btn ? b === btn : !!(tool.reg && b.dataset.reg === tool.reg))));
  $('sHint').textContent = hint || '';
  cv.style.cursor = tool.kind === 'select' ? 'default' : tool.kind === 'pick' ? 'copy' : 'crosshair';
  if (tool.fam) {                                  /* a family's button shows the form in hand */
    const c = document.querySelector(`#sdMain .tool[data-reg="${tool.reg}"] canvas`);
    if (c) { const x = c.getContext('2d'); x.clearRect(0, 0, 16, 16); x.drawImage(FAMS[tool.fam].forms[tool.f | 0].ic, 0, 0); }
  }
  drawHand(); drawBank();
}
const ZOOMS = [8, 12, 16, 20, 24, 32, 40, 48];
function zoom(d) { const i = Math.max(0, Math.min(ZOOMS.length - 1, ZOOMS.indexOf(T.zoom) + d)); T.zoom = ZOOMS[i]; $('sdZoom').textContent = T.zoom + ' PX'; draw(); }

/* ---- drawing ---- */
function bounds(t) {                              /* the tiles a thing covers: x, y, w, h */
  switch (t.k) {
  case 'door': return [t.x, t.y - 1, 1, 2];
  case 'plat': case 'ledge': case 'belt': return [t.x, t.y, t.w, 1];
  case 'flow': case 'gate': case 'zone': case 'current': case 'crack': case 'stone': case 'ghost': case 'press': case 'snow': return [t.x, t.y, t.w, t.h];
  case 'chain': return [t.x, t.y, 1, t.h];
  case 'tomb': return [t.x, t.y, 2, 1];
  case 'jut': return t.way === 'N' || t.way === 'S' ? [t.x, t.y, t.n, 1] : [t.x, t.y, 1, t.n];
  default: return [t.x, t.y, 1, 1];
  }
}
function draw() {
  if (!T.map) return;
  const m = T.map, z = T.zoom, W = m.w * z, H = m.h * z;
  if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; cv.style.width = W + 'px'; cv.style.height = H + 'px'; }
  g.imageSmoothingEnabled = false;
  for (let y = 0; y < m.h; y++) for (let x = 0; x < m.w; x++) g.drawImage(TILE[m.grid[y * m.w + x]] || TILE['.'], x * z, y * z, z, z);
  (m.cuts || []).forEach(c => {                    /* slopes (2k): what is cut away shows the back wall; the face a pale line */
    if (!SC.CUTTABLE.has(m.grid[c.y * m.w + c.x])) return;
    for (let u = 0; u < 16; u++) {
      const h = Math.max(0, Math.min(16, c.l + (c.r - c.l) * (u + 0.5) / 16)), o0 = c.ceil ? h : 0, o1 = c.ceil ? 16 : 16 - h;
      if (o1 > o0) g.drawImage(TILE[','], u, o0, 1, o1 - o0, c.x * z + u * z / 16, c.y * z + o0 * z / 16, z / 16 + 0.5, (o1 - o0) * z / 16);
    }
    g.strokeStyle = c.ceil ? '#2b2830' : '#9fd06a'; g.lineWidth = Math.max(1, z / 12); g.beginPath();
    for (let u = 0; u <= 16; u += 1) { const h = Math.max(0, Math.min(16, c.l + (c.r - c.l) * u / 16)), yy = c.ceil ? h : 16 - h; if (u === 0) g.moveTo(c.x * z, c.y * z + yy * z / 16); else g.lineTo(c.x * z + u * z / 16, c.y * z + yy * z / 16); }
    g.stroke();
  });
  const tint = { OSSUARY: 'rgba(216,208,189,0.10)', CAVERN: 'rgba(160,110,70,0.16)', SKY: 'rgba(40,70,170,0.28)' }[m.back];   /* the background chosen (2n) */
  if (tint) { g.fillStyle = tint; for (let y = 0; y < m.h; y++) for (let x = 0; x < m.w; x++) if (m.grid[y * m.w + x] === '.') g.fillRect(x * z, y * z, z, z); }
  if (T.grid && z >= 12) {
    g.strokeStyle = 'rgba(216,208,189,0.08)'; g.lineWidth = 1; g.beginPath();
    for (let x = 0; x <= m.w; x++) { g.moveTo(x * z + 0.5, 0); g.lineTo(x * z + 0.5, H); }
    for (let y = 0; y <= m.h; y++) { g.moveTo(0, y * z + 0.5); g.lineTo(W, y * z + 0.5); }
    g.stroke();
  }
  m.things.forEach(t => {                          /* the flows first: under all else */
    if (t.k !== 'flow') return;
    g.fillStyle = 'rgba(121,193,90,0.35)'; g.fillRect(t.x * z, t.y * z, t.w * z, t.h * z);
    g.setLineDash([4, 3]); g.strokeStyle = '#9fd06a'; g.lineWidth = 2; g.strokeRect(t.x * z + 1, t.y * z + 1, t.w * z - 2, t.h * z - 2); g.setLineDash([]);
    if (z >= 16) { g.fillStyle = '#c6f2a8'; g.font = Math.max(10, z * 0.5) + 'px VT323, monospace'; g.fillText(`${t.on}s / ${t.off}s`, t.x * z + 3, t.y * z + z * 0.7); }
  });
  m.things.forEach(t => {                          /* water, zones, gates, and the traps' cells */
    const x = t.x * z, y = t.y * z;
    if (t.k === 'current') {
      g.fillStyle = t.poison ? 'rgba(121,193,90,0.4)' : 'rgba(95,166,194,0.4)'; g.fillRect(x, y, t.w * z, t.h * z);
      g.strokeStyle = t.poison ? '#c6f2a8' : '#c8f6ff'; g.lineWidth = 2; g.beginPath();
      const cx = x + t.w * z / 2, cy = y + t.h * z / 2, L = Math.min(t.w, t.h) * z * 0.35 + z * 0.3;
      g.moveTo(cx - t.dx * L, cy - t.dy * L); g.lineTo(cx + t.dx * L, cy + t.dy * L); g.stroke();
      g.fillStyle = g.strokeStyle; g.fillRect(cx + t.dx * L - 3, cy + t.dy * L - 3, 6, 6);
      if (t.stopped) { g.fillStyle = '#d8d0bd'; g.font = Math.max(10, z * 0.45) + 'px VT323, monospace'; g.fillText('OFF', x + 3, y + z * 0.6); }
    } else if (t.k === 'snow') {
      g.fillStyle = t.sky ? 'rgba(20,36,80,0.55)' : 'rgba(200,225,255,0.12)'; g.fillRect(x, y, t.w * z, t.h * z);
      g.fillStyle = '#e8f4ff'; for (let j = 0; j < t.w * t.h * 3; j++) { const u = (j * 37 % 97) / 97, v = (j * 61 % 89) / 89; g.fillRect(x + u * t.w * z, y + v * t.h * z, 2, 2); }
      g.setLineDash([2, 3]); g.strokeStyle = '#c8e6ff'; g.lineWidth = 1; g.strokeRect(x + 1, y + 1, t.w * z - 2, t.h * z - 2); g.setLineDash([]);
    } else if (t.k === 'zone') {
      g.setLineDash([5, 3]); g.strokeStyle = '#c79bf0'; g.lineWidth = 2; g.strokeRect(x + 1, y + 1, t.w * z - 2, t.h * z - 2); g.setLineDash([]);
    } else if (t.k === 'gate') {
      g.globalAlpha = t.open ? 0.35 : 1; for (let k = 0; k < t.w; k++) for (let j = 0; j < t.h; j++) g.drawImage(ICON.gate, x + k * z, y + j * z, z, z); g.globalAlpha = 1;
    } else if (t.k === 'haz') {
      const col = FAM_COL[SC.HAZ_FAMILY[t.kind]] || '#d2473b';
      (t.cells || []).forEach(([cx, cy], i) => {
        g.fillStyle = col; g.globalAlpha = 0.45; g.fillRect(cx * z, cy * z, z, z); g.globalAlpha = 1;
        if (z >= 16) { g.fillStyle = '#17141b'; g.font = Math.max(9, z * 0.42) + 'px VT323, monospace'; g.fillText(String(i + 1), cx * z + 2, cy * z + z * 0.5); }
      });
      if (t.enter) { g.setLineDash([4, 3]); g.strokeStyle = '#e89a3a'; g.lineWidth = 1.5; g.strokeRect(t.enter.x0 * z + 1, t.enter.y0 * z + 1, (t.enter.x1 - t.enter.x0 + 1) * z - 2, (t.enter.y1 - t.enter.y0 + 1) * z - 2); g.setLineDash([]); }
      g.drawImage(ICON['haz_' + (SC.HAZ_FAMILY[t.kind] || 'fall')], x, y, z * 0.8, z * 0.8);
      drawFxMarks(t, z);
    }
    if (t.tag && z >= 16 && ['gate', 'plate', 'zone', 'current', 'switch', 'haz', 'fall'].includes(t.k)) { g.fillStyle = '#e9c24c'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(t.tag, x + 2, y + (t.k === 'plate' || t.k === 'switch' ? -2 : t.h ? t.h * z - 3 : z - 2)); }
  });
  const ts = selected();                           /* a chosen source's triggers: lines to what they move */
  if (ts && ts.tag) (m.trigs || []).forEach(gr => {
    const src = m.things.find(o => o.tag === gr.src); if (!src) return;
    if (src !== ts && !gr.acts.some(a => a.tag === ts.tag)) return;
    gr.acts.forEach(a => { const o = a.tag && m.things.find(q => q.tag === a.tag); if (!o) return;
      g.strokeStyle = '#e9c24c'; g.setLineDash([6, 4]); g.lineWidth = 2; g.beginPath(); g.moveTo((src.x + 0.5) * z, (src.y + 0.5) * z); g.lineTo((o.x + 0.5) * z, (o.y + 0.5) * z); g.stroke(); g.setLineDash([]); });
  });
  m.things.forEach(t => {
    const [bx, by, bw, bh] = bounds(t);
    if (['flow', 'current', 'zone', 'gate', 'haz', 'snow'].includes(t.k)) return;
    if (t.k === 'door') {
      g.drawImage(t.goal ? ICON.goal : ICON.door, bx * z, by * z, z, 2 * z);
      g.fillStyle = t.goal ? '#e9c24c' : '#d8d0bd'; g.font = Math.max(10, z * 0.55) + 'px Silkscreen, monospace'; g.fillText(String(t.link), bx * z + 2, by * z + z * 0.6);
      return;
    }
    if (t.k === 'plat') {
      const n = Math.hypot(t.dx, t.dy) || 1, ex = t.x + t.dx / n * t.dist, ey = t.y + t.dy / n * t.dist;
      g.globalAlpha = 0.35; for (let k = 0; k < t.w; k++) g.drawImage(ICON.plat, (ex + k) * z, ey * z, z, z); g.globalAlpha = 1;
      g.strokeStyle = '#b8bcc4'; g.setLineDash([3, 3]); g.lineWidth = 1; g.beginPath(); g.moveTo((t.x + t.w / 2) * z, (t.y + 0.6) * z); g.lineTo((ex + t.w / 2) * z, (ey + 0.6) * z); g.stroke(); g.setLineDash([]);
      for (let k = 0; k < t.w; k++) g.drawImage(ICON.plat, (t.x + k) * z, t.y * z, z, z);
      return;
    }
    if (t.k === 'ledge') {
      g.globalAlpha = t.stopped ? 0.35 : 1; for (let k = 0; k < t.w; k++) g.drawImage(ICON.ledge, (t.x + k) * z, t.y * z, z, z); g.globalAlpha = 1;
      if (t.stopped && z >= 12) { g.setLineDash([3, 3]); g.strokeStyle = '#c4c8d0'; g.lineWidth = 1; g.strokeRect(t.x * z + 0.5, t.y * z + 0.5, t.w * z - 1, z - 1); g.setLineDash([]); }
      if (z >= 16) { g.fillStyle = '#e9c24c'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText((t.stopped ? 'OFF ' : '') + (t.tag || ''), t.x * z + 2, t.y * z - 2); }
      return;
    }
    if (KIT.includes(t.k)) { drawKit(t, z); return; }
    if (DODGE.includes(t.k)) { drawDodge(t, z); return; }
    if (t.k === 'power') { g.drawImage(ICON['power_' + t.kind] || ICON.power_RAPID, bx * z, by * z, z, z); if (z >= 16) { g.fillStyle = '#d8d0bd'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(t.secs + 's', bx * z + 1, by * z + z - 1); } return; }
    if (t.k === 'fall' && t.stopped) g.globalAlpha = 0.35;
    if (t.k === 'mob' && t.kind === 'MOB_CRAB' && (t.cells || []).length) {   /* a coin crab's way: a gold thread, its tiles numbered */
      g.strokeStyle = '#e9c24c'; g.setLineDash([4, 3]); g.lineWidth = 1.5; g.beginPath(); g.moveTo((t.x + 0.5) * z, (t.y + 0.5) * z);
      t.cells.forEach(([cx, cy]) => g.lineTo((cx + 0.5) * z, (cy + 0.5) * z)); g.stroke(); g.setLineDash([]);
      t.cells.forEach(([cx, cy], i) => { g.strokeRect(cx * z + 2.5, cy * z + 2.5, z - 5, z - 5);
        if (z >= 16) { g.fillStyle = '#e9c24c'; g.font = Math.max(9, z * 0.42) + 'px VT323, monospace'; g.fillText(String(i + 1), cx * z + 3, cy * z + z * 0.55); } });
    }
    if (t.k === 'mob' && t.kind === 'MOB_HOPPER') {                 /* its span: the ends it turns at */
      const s = +t.span > 0 ? +t.span : SC.SPAN_OWN; g.strokeStyle = '#b8bcc4'; g.setLineDash([2, 3]); g.lineWidth = 1;
      g.beginPath(); g.moveTo((t.x - s + 0.5) * z, (t.y + 1) * z); g.lineTo((t.x - s + 0.5) * z, (t.y - 1.5) * z); g.moveTo((t.x + s + 0.5) * z, (t.y + 1) * z); g.lineTo((t.x + s + 0.5) * z, (t.y - 1.5) * z);
      g.moveTo((t.x - s + 0.5) * z, (t.y - 1.5) * z); g.lineTo((t.x + s + 0.5) * z, (t.y - 1.5) * z); g.stroke(); g.setLineDash([]);
    }
    const ic = t.k === 'gold' ? ICON.gold : t.k === 'key' ? ICON['key' + t.c] : t.k === 'vermin' ? (t.what === 'LING' ? ICON.ling : ICON.rat) : t.k === 'mob' && MOB_ICON[t.kind] ? ICON[MOB_ICON[t.kind]] : ICON[t.k];
    if (ic) g.drawImage(ic, bx * z, by * z, z, z);
    g.globalAlpha = 1;
    if (t.k === 'fall' && t.stopped && z >= 16) { g.fillStyle = '#d8d0bd'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText('OFF', bx * z + 2, by * z + z * 0.6); }
    if (t.k === 'switch' && +t.timer > 0 && z >= 16) { g.fillStyle = '#e89a3a'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(t.timer + 's', bx * z + z * 0.55, by * z + z * 0.45); }
    if (t.loose && z >= 12) { g.strokeStyle = '#8fc6dc'; g.lineWidth = 1; g.beginPath(); g.moveTo(bx * z + z / 2, by * z + z); g.lineTo(bx * z + z / 2, by * z + z + z * 0.4); g.stroke(); }   /* loose: it will fall */
    if (t.k === 'mob' && z >= 16 && !MOB_ICON[t.kind]) { g.fillStyle = '#d2473b'; g.font = Math.max(10, z * 0.45) + 'px VT323, monospace'; g.fillText(t.kind === 'ANY' ? '?' : t.kind.slice(4, 6), bx * z + 1, by * z + z - 1); }
  });
  const onRow = {};
  if (T.marks) (m.layers || []).forEach((l, i) => {   /* BEHIND: each layer's row, and what it holds (those sharing a row stacked) */
    const yy = l.row * z, nth = onRow[l.row + (SC.HANGS.has(l.piece) ? 'h' : 's')] = (onRow[l.row + (SC.HANGS.has(l.piece) ? 'h' : 's')] || 0) + 1; g.strokeStyle = 'rgba(143,198,220,0.8)'; g.setLineDash([8, 5]); g.lineWidth = 1.5; g.beginPath(); g.moveTo(0, yy); g.lineTo(W, yy); g.stroke(); g.setLineDash([]);
    const sx = $('sdScroll').scrollLeft; g.fillStyle = '#8fc6dc'; g.font = Math.max(11, z * 0.45) + 'px VT323, monospace';
    g.fillText(`${i + 1} ${SC.PIECE_NAMES[l.piece].toUpperCase()} ${(+l.depth).toFixed(2)} ${SC.HANGS.has(l.piece) ? 'HANGING' : 'STANDING'}${l.front ? ' IN FRONT' : ''}`, sx + 6, yy + (SC.HANGS.has(l.piece) ? z * 0.6 + (nth - 1) * z * 0.5 : -4 - (nth - 1) * z * 0.5));
  });
  drawPreview(z);                                  /* PREVIEW (2e) */
  const hl = T.hl && T.hl.at;
  if (hl) { g.strokeStyle = '#d2473b'; g.lineWidth = 3; g.strokeRect(hl[0] * z - 2, hl[1] * z - 2, z + 4, z + 4); }
  const s = selected();
  if (s) { const [bx, by, bw, bh] = bounds(s); g.strokeStyle = '#e9c24c'; g.lineWidth = 2; g.strokeRect(bx * z + 1, by * z + 1, bw * z - 2, bh * z - 2); }
  if (T.drag && T.drag.rect) { const r = T.drag.rect; g.strokeStyle = '#e9c24c'; g.setLineDash([4, 3]); g.lineWidth = 2; g.strokeRect(Math.min(r.x0, r.x1) * z, Math.min(r.y0, r.y1) * z, (Math.abs(r.x1 - r.x0) + 1) * z, (Math.abs(r.y1 - r.y0) + 1) * z); g.setLineDash([]); }
  if (T.hover) { g.strokeStyle = 'rgba(233,194,76,0.6)'; g.lineWidth = 1; g.strokeRect(T.hover[0] * z + 0.5, T.hover[1] * z + 0.5, z - 1, z - 1); }
}

function drawKit(t, z) {                           /* the builder's kit, as it stands at the start */
  const x = t.x * z, y = t.y * z, lbl = (s, dx, dy, col) => { if (z < 16) return; g.fillStyle = col || '#e9c24c'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(s, x + (dx || 2), y + (dy == null ? -2 : dy)); };
  const tiled = (ic, w, h, a) => { g.globalAlpha = a == null ? 1 : a; for (let j = 0; j < h; j++) for (let k = 0; k < w; k++) g.drawImage(ic, x + k * z, y + j * z, z, z); g.globalAlpha = 1; };
  const dash = (w, h, col) => { g.setLineDash([4, 3]); g.strokeStyle = col; g.lineWidth = 1.5; g.strokeRect(x + 1, y + 1, w * z - 2, h * z - 2); g.setLineDash([]); };
  switch (t.k) {
  case 'chain': tiled(ICON.chain, 1, t.h, t.stopped ? 0.35 : 1); if (t.stopped) lbl('OFF'); break;
  case 'spring': tiled(ICON.spring, 1, 1, t.stopped ? 0.35 : 1); break;
  case 'crack': tiled(ICON.crack, t.w, t.h); break;
  case 'stone': tiled(t.set === 'B' ? ICON.stoneB : ICON.stoneA, t.w, t.h, t.set === 'B' ? 0.35 : 1); if (t.set === 'B') dash(t.w, t.h, '#b77ae8'); lbl(t.set === 'B' ? 'B: SUNK' : 'A', 2, z * 0.7, t.set === 'B' ? '#d8b6f6' : '#17141b'); break;
  case 'bell': tiled(ICON.bell, 1, 1); if (+t.clock > 0) lbl(t.clock + 's', 2, z - 1, '#d8d0bd'); break;
  case 'ghost': tiled(ICON.ghost, t.w, t.h, t.stopped && !(+t.on > 0) ? 0.3 : 0.8); if (+t.on > 0) lbl(`${t.on}s / ${t.off}s`, 2, z * 0.7, '#17141b'); break;
  case 'press': {
    dash(t.w, t.h, '#9a9ea8'); tiled(ICON.press, t.w, 1);
    g.strokeStyle = '#d2473b'; g.lineWidth = 2; g.beginPath(); const cx = x + t.w * z / 2; g.moveTo(cx, y + z * 1.2); g.lineTo(cx, y + t.h * z - z * 0.3); g.stroke();
    g.fillStyle = '#d2473b'; g.beginPath(); g.moveTo(cx - 5, y + t.h * z - z * 0.5); g.lineTo(cx + 5, y + t.h * z - z * 0.5); g.lineTo(cx, y + t.h * z - z * 0.1); g.fill();
    lbl(+t.clock > 0 ? t.clock + 's' : (t.stopped ? 'OFF' : 'TRIGGER'), 2, -2); break;
  }
  case 'tomb': g.drawImage(ICON.tomb, x, y, 2 * z, z); break;
  case 'belt': {
    tiled(ICON.belt, t.w, 1, t.stopped ? 0.45 : 1);
    g.strokeStyle = '#e9c24c'; g.lineWidth = 2; const yy = y - z * 0.3, x0 = x + z * 0.4, x1 = x + t.w * z - z * 0.4, tip = t.dir < 0 ? x0 : x1;
    g.beginPath(); g.moveTo(x0, yy); g.lineTo(x1, yy); g.stroke(); g.fillStyle = '#e9c24c'; g.beginPath(); g.moveTo(tip, yy - 4); g.lineTo(tip, yy + 4); g.lineTo(tip + (t.dir < 0 ? -6 : 6), yy); g.fill();
    lbl(t.speed + '/s' + (t.stopped ? ' OFF' : ''), 2, -z * 0.45); break;
  }
  }
  if (t.tag && z >= 16 && ['crack', 'bell', 'stone', 'ghost', 'press', 'belt', 'chain', 'spring'].includes(t.k)) { g.fillStyle = '#e9c24c'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(t.tag, x + 2, y + bounds(t)[3] * z + z * 0.45); }
}

const WAYV = { E: [1, 0], NE: [0.7071, -0.7071], N: [0, -1], NW: [-0.7071, -0.7071], W: [-1, 0], SW: [-0.7071, 0.7071], S: [0, 1], SE: [0.7071, 0.7071] };
function wayReach(t, far) {                        /* tiles along its way from its tile's edge before stone, as the game measures */
  const [ux, uy] = WAYV[t.way] || [1, 0], cx = t.x * 16 + 8 + ux * 8, cy = t.y * 16 + 8 + uy * 8;
  for (let d = 2; d <= far * 16; d += 2) if (SC.SOLID.has(SC.at(T.map, Math.floor((cx + ux * d) / 16), Math.floor((cy + uy * d) / 16)))) return (d - 2) / 16;
  return far;
}
function drawDodge(t, z) {                         /* things to dodge, as they stand at the start, with what they will reach */
  const x = t.x * z, y = t.y * z, cx = x + z / 2, cy = y + z / 2, a = t.stopped ? 0.45 : 1, [ux, uy] = WAYV[t.way] || [1, 0];
  const lbl = (s, dx, dy, col) => { if (z < 16) return; g.fillStyle = col || '#e9c24c'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(s, x + (dx == null ? 2 : dx), y + (dy == null ? -2 : dy)); };
  const arrow = (len, col) => { g.strokeStyle = col; g.lineWidth = 2; g.beginPath(); g.moveTo(cx, cy); g.lineTo(cx + ux * len * z, cy + uy * len * z); g.stroke();
    g.fillStyle = col; g.fillRect(cx + ux * len * z - 3, cy + uy * len * z - 3, 6, 6); };
  g.globalAlpha = a;
  switch (t.k) {
  case 'spout':
    if (+t.aim > 0) { g.strokeStyle = 'rgba(210,71,59,0.7)'; g.setLineDash([3, 3]); g.lineWidth = 1; g.beginPath(); g.arc(cx, cy, t.aim * z, 0, Math.PI * 2); g.stroke(); g.setLineDash([]); }
    else { g.setLineDash([4, 3]); arrow(Math.min(wayReach(t, 30), 30), '#f39a2a'); g.setLineDash([]); }
    g.drawImage(+t.aim > 0 ? ICON.spoutaim : ICON.spout, x, y, z, z);
    lbl(+t.clock > 0 ? t.clock + 's' : (t.stopped ? 'OFF' : 'TRIGGER')); break;
  case 'leap':
    g.strokeStyle = '#f39a2a'; g.setLineDash([2, 3]); g.lineWidth = 1.5; g.beginPath(); g.moveTo(cx, cy); g.lineTo(cx, cy - t.rise * z); g.stroke(); g.setLineDash([]);
    g.fillStyle = '#f39a2a'; g.beginPath(); g.arc(cx, cy - t.rise * z, Math.max(3, z * 0.2), 0, 7); g.fill();
    g.drawImage(ICON.leap, x, y, z, z); lbl(+t.clock > 0 ? t.clock + 's' : (t.stopped ? 'OFF' : 'TRIGGER'), null, z - 1, '#d8d0bd'); break;
  case 'wheel': {
    g.strokeStyle = 'rgba(243,154,42,0.6)'; g.setLineDash([3, 3]); g.lineWidth = 1; g.beginPath(); g.arc(cx, cy, t.len * z, 0, Math.PI * 2); g.stroke(); g.setLineDash([]);
    const an = (+t.at || 0) * Math.PI / 180; g.fillStyle = '#f39a2a';
    for (let k = 1; k <= t.len * 2; k++) { g.beginPath(); g.arc(cx + Math.cos(an) * k * z / 2, cy - Math.sin(an) * k * z / 2, Math.max(2, z * 0.18), 0, 7); g.fill(); }
    g.drawImage(ICON.wheel, x, y, z, z); lbl(`${t.ccw ? '\u21ba' : '\u21bb'} ${t.secs}s`); break;
  }
  case 'jut': {
    const tile = { N: '^', S: 'v', W: '<', E: '>' }[t.way] || '^', [bx, by, bw, bh] = bounds(t);
    g.globalAlpha = a * 0.6; for (let j = 0; j < bh; j++) for (let k = 0; k < bw; k++) g.drawImage(TILE[tile], (bx + k) * z, (by + j) * z, z, z); g.globalAlpha = a;
    g.setLineDash([4, 3]); g.strokeStyle = '#d2473b'; g.lineWidth = 1.5; g.strokeRect(bx * z + 1, by * z + 1, bw * z - 2, bh * z - 2); g.setLineDash([]);
    if (t.step != null) { const o = { N: [0, -2], S: [0, 1], W: [-2, 0], E: [1, 0] }[t.way], ex = t.way === 'W' ? bx - 2 : t.way === 'E' ? bx + bw : bx, ey = t.way === 'N' ? by - 2 : t.way === 'S' ? by + bh : by;
      g.strokeStyle = 'rgba(210,71,59,0.45)'; g.setLineDash([2, 3]); g.strokeRect(ex * z + 1, ey * z + 1, (o[0] ? 2 : bw) * z - 2, (o[1] ? 2 : bh) * z - 2); g.setLineDash([]); }
    lbl(t.step != null ? 'STEP ' + t.step + 's' : +t.inn > 0 ? `${t.out}s / ${t.inn}s` : (t.stopped ? 'OFF' : 'TRIGGER')); break;
  }
  case 'flame': {
    const len = Math.min(t.len, wayReach(t, t.len));
    g.fillStyle = 'rgba(255,170,60,0.55)'; g.fillRect(ux ? (ux > 0 ? x + z : x - len * z) : x + z * 0.2, uy ? (uy > 0 ? y + z : y - len * z) : y + z * 0.2, ux ? len * z : z * 0.6, uy ? len * z : z * 0.6);
    g.save(); g.translate(cx, cy); g.rotate(Math.atan2(uy, ux)); g.drawImage(ICON.flame, -z / 2, -z / 2, z, z); g.restore();
    lbl(+t.on > 0 ? `${t.on}s / ${t.off}s` : (t.stopped ? 'OFF' : 'ON')); break;
  }
  case 'bellows': {
    const len = wayReach(t, t.reach), hw = t.width / 2, px = -uy, py = ux, sx = cx + ux * z / 2, sy = cy + uy * z / 2;
    g.fillStyle = 'rgba(200,230,255,0.16)'; g.strokeStyle = 'rgba(200,230,255,0.6)'; g.setLineDash([4, 3]); g.lineWidth = 1; g.beginPath();
    g.moveTo(sx + px * hw * z, sy + py * hw * z); g.lineTo(sx + px * hw * z + ux * len * z, sy + py * hw * z + uy * len * z);
    g.lineTo(sx - px * hw * z + ux * len * z, sy - py * hw * z + uy * len * z); g.lineTo(sx - px * hw * z, sy - py * hw * z); g.closePath(); g.fill(); g.stroke(); g.setLineDash([]);
    for (let k = 1; k <= Math.min(3, Math.floor(len)); k++) { const ax = sx + ux * k * z * len / 3.5, ay = sy + uy * k * z * len / 3.5; g.strokeStyle = 'rgba(200,230,255,0.8)'; g.beginPath(); g.moveTo(ax - ux * 6 + px * 4, ay - uy * 6 + py * 4); g.lineTo(ax, ay); g.lineTo(ax - ux * 6 - px * 4, ay - uy * 6 - py * 4); g.stroke(); }
    g.save(); g.translate(cx, cy); g.rotate(Math.atan2(uy, ux)); g.drawImage(ICON.bellows, -z / 2, -z / 2, z, z); g.restore();
    lbl(`${t.force}/s` + (+t.on > 0 ? ` ${t.on}s / ${t.off}s` : t.stopped ? ' OFF' : '')); break;
  }
  }
  g.globalAlpha = 1;
  if (t.tag && z >= 16) { g.fillStyle = '#e9c24c'; g.font = Math.max(9, z * 0.4) + 'px VT323, monospace'; g.fillText(t.tag, x + 2, y + bounds(t)[3] * z + z * 0.45); }
}

/* ---- the pointer ---- */
function cell(e) { const r = cv.getBoundingClientRect(); return [Math.floor((e.clientX - r.left) / T.zoom), Math.floor((e.clientY - r.top) / T.zoom)]; }
const inMap = (x, y) => x >= 0 && y >= 0 && x < T.map.w && y < T.map.h;
function hit(x, y) {                               /* the thing on top at a tile: the last drawn first */
  for (let i = T.map.things.length - 1; i >= 0; i--) { const t = T.map.things[i], [bx, by, bw, bh] = bounds(t); if (x >= bx && y >= by && x < bx + bw && y < by + bh && !['flow', 'current', 'zone', 'snow'].includes(t.k)) return t; }
  for (let i = T.map.things.length - 1; i >= 0; i--) { const t = T.map.things[i], [bx, by, bw, bh] = bounds(t); if (x >= bx && y >= by && x < bx + bw && y < by + bh) return t; }
  return null;
}
const selected = () => T.sel == null ? null : T.map.things.find(t => t.id === T.sel) || null;
function paint(x, y) {
  if (!inMap(x, y)) return;
  T.map.grid[y * T.map.w + x] = T.tool.ch;
  if (!SC.CUTTABLE.has(T.tool.ch) && T.map.cuts) T.map.cuts = T.map.cuts.filter(c => c.x !== x || c.y !== y);   /* no longer stone: no cut (2k) */
}
/* slopes (2k): the tool's grade, its way and whether it hangs; a click cuts, again takes the next piece, after the last uncuts; a drag
 * lays the pieces in turn over the tiles it crosses */
function slopeIcon(g) {                           /* the grade's profile, rising rightward */
  const P = { G2: [[5, 16], [12, 0], [16, 0]], G45: [[0, 16], [16, 0]], G12: [[0, 16], [16, 8]], G14: [[0, 16], [16, 12]] }[g] || [[0, 16], [16, 0]];
  return icon(x => { x.fillStyle = '#8a8394'; x.beginPath(); x.moveTo(P[0][0], 16); P.forEach(([a, b]) => x.lineTo(a, b)); x.lineTo(16, 16); x.closePath(); x.fill();
    x.strokeStyle = '#9fd06a'; x.beginPath(); x.moveTo(P[0][0], P[0][1]); P.forEach(([a, b]) => x.lineTo(a, b)); x.stroke(); });
}
function slopeAt(x, y) { return (T.map.cuts || []).find(c => c.x === x && c.y === y); }
function slopeSet(x, y, cont) {
  if (!inMap(x, y)) return;
  const tl = T.tool, m = T.map;
  m.cuts = (m.cuts || []).filter(c => c.x !== x || c.y !== y);
  if (!tl.g) return;
  if (!SC.CUTTABLE.has(m.grid[y * m.w + x])) { E.toast('A SLOPE IS CUT FROM STONE, BRICK OR SLATE'); return; }
  const segs = SC.gradeSegs(tl.g, $('sdSlLeft').checked), ceil = $('sdSlCeil').checked;
  const k = cont != null ? cont : 0;
  if (k >= segs.length) return;                                   /* (past its last piece: left whole) */
  m.cuts.push({ x, y, l: segs[k][0], r: segs[k][1], ceil, g: tl.g, k });
}
function down(e) {
  if (!T.map || (e.button !== 0 && e.button !== 1)) return;
  if (e.button === 1) e.preventDefault();
  cv.setPointerCapture(e.pointerId);
  const [x, y] = cell(e);
  if (!inMap(x, y)) return;
  const tl = T.tool;
  if (e.button === 1 || e.altKey || tl.kind === 'pick') { pickAt(x, y); return; }   /* the pick: what lays this, in hand */
  if (tl.fam) {                                    /* a family's tool on one of its own: that one takes the next form */
    const F = FAMS[tl.fam];
    if (F.tile) {
      const ch = T.map.grid[y * T.map.w + x], fi = F.forms.findIndex(f => f.ch === ch);
      if (fi >= 0) { const nf = (fi + 1) % F.forms.length; change(() => { T.map.grid[y * T.map.w + x] = F.forms[nf].ch; }); arm(tl.reg, nf, null, true); return; }
    } else {
      const t = hit(x, y);
      if (t && t.k === F.k) {
        const nf = (famIndex(F, t) + 1) % F.forms.length;
        change(() => { Object.assign(t, JSON.parse(JSON.stringify(F.forms[nf].set)));
          if (t.k === 'jut') t.n = Math.max(1, Math.min(t.n, t.way === 'N' || t.way === 'S' ? T.map.w - t.x : T.map.h - t.y)); });
        T.sel = t.id; arm(tl.reg, nf, tl.tpl, true); setTab('inspect'); draw(); return;
      }
    }
  }
  if (tl.kind === 'tile') {
    if (e.shiftKey) { T.drag = { rect: { x0: x, y0: y, x1: x, y1: y } }; draw(); return; }
    T.drag = { paint: true, before: snap() }; paint(x, y); draw(); return;
  }
  if (tl.kind === 'slope') {                       /* a slope (2k): a fresh piece, or the next on a tile cut already in this grade */
    const was = slopeAt(x, y), next = was && was.g === tl.g && tl.g ? was.k + 1 : 0;
    change(() => slopeSet(x, y, next));
    T.drag = { slope: true, last: [x, y], k: next };
    return;
  }
  if (tl.kind === 'erase') { const t = hit(x, y); if (t) change(() => { T.map.things = T.map.things.filter(o => o !== t); if (T.sel === t.id) T.sel = null; }); return; }
  if (tl.kind === 'paint') {                       /* a trap's cells: each click adds one in order, or takes it off */
    const t = T.map.things.find(o => o.id === tl.id); if (!t) return;
    change(() => { const k = t.cells.findIndex(([cx, cy]) => cx === x && cy === y); if (k >= 0) t.cells.splice(k, 1); else t.cells.push([x, y]); }, true);
    return;
  }
  if (tl.kind === 'thing' && tl.p === 'haz') {
    change(() => { const o = SC.add(T.map, Object.assign({ k: 'haz', kind: tl.hz, zone: false, safe: false, clock: { every: 4, give: 1, first: 2 }, enter: null, harm: -1, chance: -1, warn: -1, stays: 6 },
      tl.tpl ? JSON.parse(JSON.stringify(tl.tpl)) : {}, { k: 'haz', kind: tl.hz, x, y, cells: [[x, y]], tag: SC.newTag(T.map, 'trap') })); if (o.enter && tl.tpl) o.enter = null; T.sel = o.id; });
    const back = { reg: tl.reg, f: tl.f, tpl: tl.tpl };
    T.tool = { kind: 'paint', id: T.sel, back }; document.querySelectorAll('#sdMain .tool').forEach(b => b.setAttribute('aria-pressed', 'false'));
    $('sHint').textContent = 'Painting its cells: click each, in the order it goes. Esc when done, and the trap is in hand again.'; setTab('inspect'); return;
  }
  if (tl.kind === 'thing') {
    if (tl.p === 'door' && y < 1) { E.toast('A DOORWAY STANDS TWO TILES HIGH: NOT ON THE TOP ROW'); return; }
    const proto = Object.assign(JSON.parse(JSON.stringify(PROTO[tl.p] || { k: tl.p })), tl.it ? { it: tl.it } : {}, tl.c != null ? { c: tl.c } : {}, tl.pw ? { kind: tl.pw } : {},
      JSON.parse(JSON.stringify(tl.extra || {})), JSON.parse(JSON.stringify(tl.set || {})), tl.tpl ? JSON.parse(JSON.stringify(tl.tpl)) : {});   /* a family's form; what was picked */
    if (proto.k === 'mob' && proto.kind === 'MOB_CRAB') proto.cells = [];
    if (proto.k === 'jut') proto.n = Math.max(1, Math.min(proto.n, proto.way === 'N' || proto.way === 'S' ? T.map.w - x : T.map.h - y));
    if (proto.k === 'door') { const used = new Set(T.map.things.filter(t => t.k === 'door').map(t => t.link)); let l = proto.goal ? proto.link : 0; while (used.has(l) && l < 15) l++; proto.link = l; }
    if (proto.k === 'flow') { proto.w = Math.min(proto.w, T.map.w - x); proto.h = Math.min(proto.h, T.map.h - y); }
    if (proto.k === 'plat' || proto.k === 'ledge') proto.w = Math.min(proto.w, T.map.w - x);
    if (['gate', 'zone', 'current', 'crack', 'stone', 'ghost', 'press', 'snow'].includes(proto.k)) { proto.w = Math.min(proto.w, T.map.w - x); proto.h = Math.min(proto.h, T.map.h - y); }
    if (proto.k === 'belt') proto.w = Math.min(proto.w, T.map.w - x);
    if (proto.k === 'chain') proto.h = Math.min(proto.h, T.map.h - y);
    if (proto.k === 'tomb' && x + 2 > T.map.w) { E.toast('A SARCOPHAGUS IS TWO TILES WIDE'); return; }
    if (['gate', 'plate', 'zone', 'current', 'switch', 'ledge', 'crack', 'bell', 'stone', 'ghost', 'press', 'belt', 'chain', 'spout', 'leap', 'wheel', 'jut', 'flame', 'bellows'].includes(proto.k)) proto.tag = SC.newTag(T.map, proto.k === 'current' ? 'water' : proto.k);
    change(() => { const o = SC.add(T.map, Object.assign(proto, { x, y })); T.sel = o.id; });
    if (proto.k === 'mob' && proto.kind === 'MOB_CRAB') {           /* a coin crab: straight on to painting its way */
      T.tool = { kind: 'paint', id: T.sel, back: { reg: tl.reg, f: tl.f, tpl: tl.tpl } }; document.querySelectorAll('#sdMain .tool').forEach(b => b.setAttribute('aria-pressed', 'false')); drawHand();
      $('sHint').textContent = 'Painting the coin crab\'s way: click each tile from beside it, in the order it runs; the last is where it runs to. Esc when done.'; setTab('inspect'); draw(); return;
    }
    setTab('inspect'); return;
  }
  const t = hit(x, y);
  T.sel = t ? t.id : null; T.hl = null;
  if (t) T.drag = { move: t.id, fx: x, fy: y, ox: t.x, oy: t.y, before: snap() };
  setTab('inspect'); draw();
}
function move(e) {
  if (!T.map) return;
  const [x, y] = cell(e);
  T.hover = inMap(x, y) ? [x, y] : null;
  $('sCell').textContent = T.hover ? `${x}, ${y}` : '-';
  $('sBlock').textContent = T.hover ? SC.TILE_NAMES[T.map.grid[y * T.map.w + x]] || '-' : '-';
  $('sLane').textContent = '-';
  const d = T.drag;
  if (d && d.paint && inMap(x, y)) paint(x, y);
  if (d && d.slope && inMap(x, y) && (x !== d.last[0] || y !== d.last[1]) && T.tool.g) {   /* the ramp's next piece */
    const segs = SC.gradeSegs(T.tool.g, $('sdSlLeft').checked);
    d.k = (d.k + 1) % segs.length; d.last = [x, y];
    change(() => slopeSet(x, y, d.k), true);
  }
  if (d && d.rect) { d.rect.x1 = Math.max(0, Math.min(T.map.w - 1, x)); d.rect.y1 = Math.max(0, Math.min(T.map.h - 1, y)); }
  if (d && d.move != null) {
    const t = T.map.things.find(o => o.id === d.move);
    if (t) { const [, , bw, bh] = bounds(t); t.x = Math.max(0, Math.min(T.map.w - bw, d.ox + x - d.fx)); t.y = Math.max(t.k === 'door' ? 1 : 0, Math.min(T.map.h - (t.k === 'door' ? 1 : bh), d.oy + y - d.fy)); }
  }
  draw();
}
function up() {
  const d = T.drag; T.drag = null;
  if (!d) return;
  if (d.rect) { const r = d.rect; change(() => { for (let y = Math.min(r.y0, r.y1); y <= Math.max(r.y0, r.y1); y++) for (let x = Math.min(r.x0, r.x1); x <= Math.max(r.x0, r.x1); x++) paint(x, y); }); return; }
  if (d.before && snap() !== d.before) { T.hist.push(d.before); T.fut = []; T.dirty = true; refresh(); draft(); }
}

/* ---- the tablet: what is chosen, or the passage; the checks ---- */
function setTab(t) { T.tab = t; document.querySelectorAll('[data-sdtab]').forEach(b => b.setAttribute('aria-selected', String(b.dataset.sdtab === t))); pane(); }
const opt = (v, label, cur) => `<option value="${esc(v)}"${String(v) === String(cur) ? ' selected' : ''}>${esc(label)}</option>`;
const numIn = (id, v, min, max, step) => `<input type="number" id="${id}" value="${v}" min="${min}" max="${max}" step="${step || 1}">`;
function pane() {
  if (!T.map) return;
  const p = $('sdPane');
  if (T.tab === 'trigs') { p.innerHTML = paneTrigs(); wireTrigs(); return; }
  if (T.tab === 'tune') { p.innerHTML = paneTune(); wireTune(p); return; }
  if (T.tab === 'checks') {
    p.innerHTML = T.checks.length ? `<div class="checks">${T.checks.map((c, i) => `<button class="check" data-ck="${i}" aria-pressed="${T.hl === c}"><span class="pip ${c.sev}">${c.sev === 'error' ? 'ERROR' : 'WARN'}</span><span>${esc(c.msg)}</span></button>`).join('')}</div>`
      : '<p class="note">Nothing found wrong. The game would read this passage as it stands.</p>';
    p.querySelectorAll('[data-ck]').forEach(b => b.addEventListener('click', () => { const c = T.checks[+b.dataset.ck]; T.hl = c; if (c.id != null) T.sel = c.id; draw(); pane(); if (c.at) scrollTo(c.at); }));
    return;
  }
  const t = selected();
  if (!t) { p.innerHTML = panePassage(); wirePassage(); return; }
  p.innerHTML = paneThing(t); wireThing(t);
}
function scrollTo([x, y]) { const s = $('sdScroll'); s.scrollTo({ left: x * T.zoom - s.clientWidth / 2, top: y * T.zoom - s.clientHeight / 2, behavior: 'smooth' }); }
function panePassage() {
  const m = T.map, n = k => m.things.filter(t => t.k === k).length;
  return `<h2>THE PASSAGE</h2>
    <div class="field"><label for="pNum">Number</label><select id="pNum">${[0, 1, 2, 3, 4, 5, 6, 7].map(k => opt(k, k === 0 ? '0: the test passage built in' : String(k), m.num)).join('')}</select></div>
    <p class="note">A crypt level's side doorways name a passage by this number and one of its links. In the game it is SIDE_TEXT[${m.num}].</p>
    <div class="field"><label for="pLevel">Played on</label>${numIn('pLevel', m.level, 1, 160)}</div>
    <p class="note">PLAY begins a new run on this level and goes straight in. Its creatures are that level's run's.</p>
    <h3>SIZE</h3>
    <div class="row"><label>Across</label>${numIn('pW', m.w, SC.LIM.minW, SC.LIM.maxW)}<label>Down</label>${numIn('pH', m.h, SC.LIM.minH, SC.LIM.maxH)}</div>
    <div class="row"><button class="btn" id="pResize">RESIZE, KEEP THE TOP</button><button class="btn" id="pResizeB">RESIZE, KEEP THE FOOT</button></div>
    <p class="note">${SC.LIM.minW} to ${SC.LIM.maxW} tiles across and ${SC.LIM.minH} to ${SC.LIM.maxH} down; the screen shows 20 by 9 and a half. What is cut off is gone.</p>
    <h3>IN IT</h3>
    <div class="kv"><span>Doorways</span><span>${n('door')}</span><span>Platforms</span><span>${n('plat')}</span><span>Falling blocks</span><span>${n('fall')}</span><span>Flows</span><span>${n('flow')}</span>
      <span>Creatures</span><span>${n('mob')}</span><span>Gold, keys, lives</span><span>${n('gold') + n('key') + n('life')}</span><span>Things in all</span><span>${m.things.length} of ${SC.LIM.things}</span></div>
    <p class="note">Below the foot is a drop: a fall there costs a life. Left and right of the map are stone.</p>
    ${paneBehind()}`;
}
function paneBehind() {                            /* what is behind (2n): the far layer, and the layers of pieces */
  const m = T.map, L = m.layers || [];
  return `<h3 id="pBehind">WHAT IS BEHIND</h3>
    <div class="field"><label for="pBack">Background</label><select id="pBack">${SC.BACKS.map(b => opt(b, SC.BACK_NAMES[b], m.back || 'FAR')).join('')}</select></div>
    <p class="note">Seen wherever the dark is painted, at half the play's pace; the back wall stands in front of it.</p>
    ${L.map((l, i) => `<div class="well" style="padding:6px;display:flex;flex-direction:column;gap:4px">
      <div class="row"><select data-lp="${i}">${SC.PIECES.map(p => opt(p, SC.PIECE_NAMES[p], l.piece)).join('')}</select><button class="btn warn" data-ldel="${i}" type="button">REMOVE</button></div>
      <div class="row"><label><input type="checkbox" data-lf="${i}"${l.front ? ' checked' : ''}> In front of the play: black, quicker than it</label></div>
      <div class="row"><label>${l.front ? 'Pace' : 'Depth'}</label><input type="range" data-ld="${i}" min="${l.front ? 1.05 : 0.05}" max="${l.front ? 3 : 0.95}" step="0.05" value="${l.depth}" style="flex:1"><span class="num">${(+l.depth).toFixed(2)}</span></div>
      <div class="row"><label>Row</label><input type="number" data-lr="${i}" min="0" max="${m.h}" value="${l.row}"><label>Every</label><input type="number" data-le="${i}" min="0" max="64" step="0.5" value="${l.every == null ? 0 : l.every}"><label>Shade</label><input type="number" data-ls="${i}" min="-1" max="9" value="${l.shade == null ? -1 : l.shade}"></div>
    </div>`).join('')}
    ${L.length < SC.MAX_LAYERS ? '<div class="row"><button class="btn" id="pAddLayer" type="button">ADD A LAYER</button></div>' : ''}
    <p class="note">Layers of pieces between the background and the back wall, behind all that is played, ${SC.MAX_LAYERS} at the most; or, ticked, before it, as black silhouettes going by quicker than the play (pace 1.05 to 3), thinned about the caster so it is never lost behind them. Depth: the share of the play's pace it scrolls at, 0.1 far and slow, 0.9 near. Row: arches, pillars and mist stand on its top edge (give the floor's row); chains, cobwebs and roots hang from it (give the first open row under the roof). Every: tiles from one piece to the next, 0 its own. Shade: 0 the lightest, 9 the darkest, -1 by its depth. BEHIND, above the map, marks their rows; PLAY shows them.</p>`;
}
function wirePassage() {
  const on = (id, ev, fn) => { const el = $(id); if (el) el.addEventListener(ev, fn); };
  on('pNum', 'change', e => change(() => { T.map.num = +e.target.value; }));
  on('pLevel', 'change', e => change(() => { T.map.level = Math.max(1, Math.min(160, +e.target.value || 1)); }));
  on('pResize', 'click', () => change(() => SC.resize(T.map, +$('pW').value, +$('pH').value, false)));
  on('pResizeB', 'click', () => change(() => SC.resize(T.map, +$('pW').value, +$('pH').value, true)));
  on('pBack', 'change', e => change(() => { T.map.back = e.target.value === 'FAR' ? undefined : e.target.value; }));
  on('pAddLayer', 'click', () => change(() => { const m = T.map; m.layers = m.layers || []; const fl = floorRow(m);
    m.layers.push({ piece: 'ARCHES', depth: Math.max(0.05, 0.5 - m.layers.length * 0.1), row: fl, every: null, shade: -1 }); T.marks = true; }));
  const L = () => T.map.layers || [];
  document.querySelectorAll('#sdPane [data-lp]').forEach(el => el.addEventListener('change', e => change(() => { const l = L()[+el.dataset.lp]; l.piece = e.target.value;
    if (SC.HANGS.has(l.piece) && l.row === floorRow(T.map)) l.row = roofRow(T.map); else if (!SC.HANGS.has(l.piece) && l.row === roofRow(T.map)) l.row = floorRow(T.map); })));
  document.querySelectorAll('#sdPane [data-ldel]').forEach(el => el.addEventListener('click', () => change(() => { L().splice(+el.dataset.ldel, 1); })));
  document.querySelectorAll('#sdPane [data-ld]').forEach(el => {
    el.addEventListener('input', e => { el.nextElementSibling.textContent = (+e.target.value).toFixed(2); });
    el.addEventListener('change', e => change(() => { const l = L()[+el.dataset.ld]; l.depth = l.front ? Math.max(1.05, Math.min(3, +e.target.value)) : Math.max(0.05, Math.min(0.95, +e.target.value)); })); });
  document.querySelectorAll('#sdPane [data-lf]').forEach(el => el.addEventListener('change', e => change(() => { const l = L()[+el.dataset.lf];
    l.front = e.target.checked || undefined; l.depth = l.front ? 1.5 : 0.5; })));
  document.querySelectorAll('#sdPane [data-lr]').forEach(el => el.addEventListener('change', e => change(() => { L()[+el.dataset.lr].row = Math.max(0, Math.min(T.map.h, +e.target.value | 0)); })));
  document.querySelectorAll('#sdPane [data-le]').forEach(el => el.addEventListener('change', e => change(() => { const v = +e.target.value; L()[+el.dataset.le].every = v > 0 ? Math.max(1, Math.min(64, v)) : null; })));
  document.querySelectorAll('#sdPane [data-ls]').forEach(el => el.addEventListener('change', e => change(() => { L()[+el.dataset.ls].shade = Math.max(-1, Math.min(9, +e.target.value | 0)); })));
}
function floorRow(m) {                             /* the commonest row with open air over stone: where pieces stand */
  const c = {}; for (let x = 0; x < m.w; x++) for (let y = m.h - 1; y > 0; y--) if (SC.SOLID.has(m.grid[y * m.w + x]) && !SC.SOLID.has(m.grid[(y - 1) * m.w + x])) { c[y] = (c[y] || 0) + 1; break; }
  const k = Object.keys(c).sort((a, b) => c[b] - c[a])[0]; return k == null ? m.h - 1 : +k;
}
function roofRow(m) {                              /* the commonest first open row under stone, from the top */
  const c = {}; for (let x = 0; x < m.w; x++) for (let y = 0; y < m.h - 1; y++) if (SC.SOLID.has(m.grid[y * m.w + x]) && !SC.SOLID.has(m.grid[(y + 1) * m.w + x])) { c[y + 1] = (c[y + 1] || 0) + 1; break; }
  const k = Object.keys(c).sort((a, b) => c[b] - c[a])[0]; return k == null ? 1 : +k;
}
function paneThing(t) {
  let h = `<h2>${esc(SC.label(t, E.DATA.kinds).toUpperCase())}</h2><div class="row"><label>x</label>${numIn('tX', t.x, 0, T.map.w - 1)}<label>y</label>${numIn('tY', t.y, 0, T.map.h - 1)}</div>`;
  switch (t.k) {
  case 'door':
    h += `<div class="field"><label for="tLink">Link</label>${numIn('tLink', t.link, 0, 15)}</div>
      <div class="row"><label><input type="checkbox" id="tGoal"${t.goal ? ' checked' : ''}> The goal</label></div>
      <p class="note">Up here goes out to the crypt doorway that names this passage (${T.map.num}) and link ${t.link}; coming in by that doorway puts you here. ${t.goal ? 'Leaving by the goal finishes the passage: a life back, never more than three.' : ''} Its y is the tile its foot is in.</p>`;
    break;
  case 'plat':
    h += `<div class="field"><label for="tW">Wide</label>${numIn('tW', t.w, 1, 8)}</div>
      <div class="field"><label for="tWay">Way</label><select id="tWay">${[['1,0', 'east'], ['-1,0', 'west'], ['0,-1', 'up'], ['0,1', 'down'], ['1,-1', 'up and east'], ['-1,-1', 'up and west'], ['1,1', 'down and east'], ['-1,1', 'down and west']].map(([v, l]) => opt(v, l, t.dx + ',' + t.dy)).join('')}</select></div>
      <div class="field"><label for="tDist">Tiles</label>${numIn('tDist', t.dist, 0.5, 200, 0.5)}</div>
      <div class="field"><label for="tSpd">Speed</label>${numIn('tSpd', t.speed, 0.1, 20, 0.1)}</div>
      <div class="field"><label for="tWait">Wait</label>${numIn('tWait', t.wait, 0, 30, 0.1)}</div>
      <div class="field"><label for="tAt">Starts</label>${numIn('tAt', t.at, 0, 1, 0.05)}</div>
      <div class="row"><label><input type="checkbox" id="tLoop"${t.loop ? ' checked' : ''}> Round: back to its start at once</label></div>
      <p class="note">Speed in tiles a second; the wait in seconds at each end; starts at 0 (here) to 1 (the far end). Back and forth unless round. It carries whatever stands on it; it can be jumped up through.</p>`;
    break;
  case 'fall':
    h += `<div class="field"><label for="tDel">Shakes</label>${numIn('tDel', t.delay, 0, 10, 0.05)}</div><div class="field"><label for="tBack">Back after</label>${numIn('tBack', t.back, 0.5, 60, 0.5)}</div>
      <p class="note">Seconds: how long it shakes once stood on before it falls, and how long till it is back in its place.</p>`;
    break;
  case 'flow':
    h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <div class="field"><label for="tOn">Full</label>${numIn('tOn', t.on, 0.5, 60, 0.5)}</div><div class="field"><label for="tOff">Dry</label>${numIn('tOff', t.off, 0.5, 60, 0.5)}</div>
      <div class="field"><label for="tAt">Begins at</label>${numIn('tAt', t.at, 0, 120, 0.5)}</div>
      <p class="note">Seconds: the poison rises over half a second and stays full, then drains and stays dry. A tenth of the caster's health each half second in it, and half the pace. Begins at: where in its clock it is as the passage opens.</p>`;
    break;
  case 'mob':
    h += `<div class="field"><label for="tKind">Creature</label><select id="tKind">${opt('ANY', "the run's choice", t.kind)}${E.DATA.kinds.filter(k => !k.unique && k.id !== 'MOB_SAC').map(k => opt(k.id, k.name.toLowerCase(), t.kind)).join('')}</select></div>
      <div class="field"><label for="tRank">Rank</label><select id="tRank">${opt(-1, "the level's usual", t.rank)}${SC.RANKS.map(r => opt(r, r === 'RK_GILDED' ? 'gilded' : 'rank ' + r.slice(3), t.rank)).join('')}</select></div>
      ${t.kind === 'MOB_HOPPER' ? `<div class="field"><label for="tSpan">Span</label>${numIn('tSpan', +t.span || 0, 0, 30, 1)}</div><p class="note">Tiles it bounds either side of where it is set: 0 is its own, ${SC.SPAN_OWN}. It bounds two tiles at a time, two and a half high, and turns at a wall, an edge or the end of its span.</p>` : ''}
      ${t.kind === 'MOB_LEECH' ? '<p class="note">Set it in standing poison (~): it waits under the surface, nothing of it to strike, bubbles when the caster is near and above, and leaps to meet them at the top of its arc. Stranded on stone, it flops back.</p>' : ''}
      ${t.kind === 'MOB_CRAB' ? `<div class="field"><label for="tCg">Leaves</label><select id="tCg">${SC.GOLD.map(k => opt(k, `${GOLD_NAMES[k]} (${E.DATA.items[k]})`, t.gold || 'IT_COINS')).join('')}</select></div>
        <p class="note">A coin till the caster is within four tiles; then it runs its way, cell to cell, quicker than a walk, and waits at the end. Touched, or struck, it is a kill and its gold. Its way: ${(t.cells || []).length} tile${(t.cells || []).length === 1 ? '' : 's'}.</p>
        <div class="row"><button class="btn" id="tPaint" aria-pressed="${T.tool.kind === 'paint' && T.tool.id === t.id}">PAINT ITS WAY</button><button class="btn" id="tClear">CLEAR IT</button></div>` : ''}
      ${MOB_ICON[t.kind] ? '' : `<p class="note">Walkers keep to their floor and come at you; bats, spectres, shades, imps and the Lightless fly; skeletons and hunters throw. Their health and blows are the crypt's for the level. Until their own side art is drawn they show their bestiary pictures.</p>`}`;
    break;
  case 'gold': h += `<div class="field"><label for="tIt">Kind</label><select id="tIt">${SC.GOLD.map(k => opt(k, `${GOLD_NAMES[k]} (${E.DATA.items[k]})`, t.it)).join('')}</select></div>`; break;
  case 'key': h += `<div class="field"><label for="tC">Colour</label><select id="tC">${[0, 2, 1].map(k => opt(k, SC.KEYS[k].toLowerCase(), t.c)).join('')}</select></div><p class="note">The crypt's own key: taken out of the passage, it opens that colour's doors there.</p>`; break;
  case 'switch':
    h += `<div class="field"><label for="tTh">Crypt thing</label>${numIn('tTh', t.thing, -1, SC.LIM.evThings - 1)}</div>
      <div class="row"><label><input type="checkbox" id="tTog"${t.toggle ? ' checked' : ''}> Thrown back and forth</label></div>
      <div class="field"><label for="tTimer">Back after</label>${numIn('tTimer', t.timer || 0, 0, 120, 0.5)}</div>
      <p class="note">Seconds, 0 for never: thrown, it goes back by itself after them, and a metronome ticks the while, quickening and rising to the end. Its going back is a throw like any other: a trigger with FLIP, or ON at the throw and OFF at the going back, undoes what it did.</p>
      <p class="note">Up throws it. It fires the crypt level's triggers of the kind "Pulled or pressed" on the thing numbered here (its place in that level's export: a lever, say). -1 names none. A life lost puts it back.</p>`;
    break;
  case 'ledge': h += `<div class="field"><label for="tW">Wide</label>${numIn('tW', t.w, 1, T.map.w - t.x)}</div>
      <p class="note">A ledge, as the tile: stood on, jumped up through. A trigger's ON lays it and OFF takes it up; FLIP either. OFF at the start leaves it out till then.</p>`; break;
  case 'power': h += `<div class="field"><label for="tPw">Kind</label><select id="tPw">${SC.POWERS.map(k => opt(k, SC.POWER_NAMES[k].toLowerCase(), t.kind)).join('')}</select></div>
      <div class="field"><label for="tSecs">Lasts</label>${numIn('tSecs', t.secs, 0.5, 120, 0.5)}</div>
      <p class="note">Taken in passing, once. Quickened hands: casting twice as quick. Might: harm doubled, the caster glowing red. Ward: nothing harms the caster. Its time shows by the lives; another of the same kind starts it again.</p>`; break;
  case 'vermin':
    h += `<div class="field"><label for="tVm">What</label><select id="tVm">${SC.VERMIN.map(k => opt(k, SC.VERMIN_NAMES[k].slice(2).toLowerCase(), t.what)).join('')}</select></div>
      <p class="note">${t.what === 'LING' ? 'Follows the stone it is set against, round every corner; on a ceiling, it drops on the caster passing under. Set it on any face of stone.' : 'Runs its floor, turning at walls, edges and spikes.'} It bites for a little as it touches (a nudge), and dies to a spell, a flask or lightning. Not a creature: it is in no record. The dream is not taught it.</p>`;
    break;
  case 'life': h += '<p class="note">Picked up, a life, never more than three; with three already, five souls.</p>'; break;
  /* the builder's kit (27 November) */
  case 'chain': h += `<div class="field"><label for="tChainH">Long</label>${numIn('tChainH', t.h, 1, T.map.h - t.y)}</div><p class="note">${esc(SC.KIT_SAYS.chain)} Climbing pace: TUNING, climb.</p>`; break;
  case 'spring': h += `<p class="note">${esc(SC.KIT_SAYS.spring)}</p>`; break;
  case 'crack': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div><p class="note">${esc(SC.KIT_SAYS.crack)}</p>`; break;
  case 'stone': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <div class="field"><label for="tSet">Set</label><select id="tSet">${opt('A', 'A: standing at the start', t.set)}${opt('B', 'B: sunk at the start', t.set)}</select></div><p class="note">${esc(SC.KIT_SAYS.stone)}</p>`; break;
  case 'bell': h += `<div class="field"><label for="tBClk">Rings every</label>${numIn('tBClk', t.clock || 0, 0, 120, 0.5)}</div><p class="note">Seconds, 0 for never on its own. ${esc(SC.KIT_SAYS.bell)}</p>`; break;
  case 'ghost': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <div class="row"><label><input type="checkbox" id="tGClk"${+t.on > 0 ? ' checked' : ''}> On a clock</label></div>
      ${+t.on > 0 ? `<div class="field"><label for="tOn">Shows</label>${numIn('tOn', t.on, 0.5, 60, 0.5)}</div><div class="field"><label for="tOff">Gone</label>${numIn('tOff', t.off, 0.5, 60, 0.5)}</div><div class="field"><label for="tAt">Begins at</label>${numIn('tAt', t.at || 0, 0, 120, 0.5)}</div>` : ''}
      <p class="note">${esc(SC.KIT_SAYS.ghost)} With a clock, OFF at the start stops the clock till a trigger's ON; without one, OFF at the start hides it.</p>`; break;
  case 'press': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, 8)}<label>Down</label>${numIn('tFh', t.h, 2, T.map.h)}</div>
      <div class="field"><label for="tPClk">Every</label>${numIn('tPClk', t.clock || 0, 0, 120, 0.5)}</div>
      ${+t.clock > 0 ? `<div class="field"><label for="tAt">Begins at</label>${numIn('tAt', t.at || 0, 0, 120, 0.5)}</div>` : ''}
      <p class="note">Seconds between falls, 0 for none: then only a trigger's ON or FLIP brings it down, once each. ${esc(SC.KIT_SAYS.press)}</p>`; break;
  case 'tomb': h += `<p class="note">${esc(SC.KIT_SAYS.tomb)}</p>`; break;
  case 'belt': h += `<div class="field"><label for="tW">Long</label>${numIn('tW', t.w, 1, T.map.w - t.x)}</div>
      <div class="field"><label for="tBDir">Runs</label><select id="tBDir">${opt(1, 'east', t.dir)}${opt(-1, 'west', t.dir)}</select></div>
      <div class="field"><label for="tSpd">Speed</label>${numIn('tSpd', t.speed, 0.1, 20, 0.1)}</div>
      <p class="note">Tiles a second. It is floor: lay it in the floor's row. ${esc(SC.KIT_SAYS.belt)}</p>`; break;
  case 'torch': h += '<p class="note">Light on the back wall, and on all about it.</p>'; break;
  /* things to dodge (29 November) */
  case 'spout': case 'leap': case 'wheel': case 'jut': case 'flame': case 'bellows': {
    const ways = t.k === 'jut' || t.k === 'flame' ? SC.WAYS4 : SC.WAYS8, wsel = `<div class="field"><label for="dWay">${t.k === 'jut' ? 'Points' : 'Way'}</label><select id="dWay">${ways.map(w => opt(w, SC.WAY_NAMES[w], t.way)).join('')}</select></div>`;
    const warn = `<div class="field"><label for="dWarn">Warning s</label>${numIn('dWarn', t.warn, 0, 5, 0.05)}</div>`;
    if (t.k === 'spout') h += `${+t.aim > 0 ? '' : wsel}<div class="field"><label for="dAim">Aims, tiles</label>${numIn('dAim', t.aim || 0, 0, 30)}</div>
      <div class="field"><label for="dClk">Every</label>${numIn('dClk', t.clock || 0, 0, 120, 0.1)}</div>${+t.clock > 0 ? `<div class="field"><label for="dAt">Begins at</label>${numIn('dAt', t.at || 0, 0, 120, 0.1)}</div>` : ''}
      <div class="field"><label for="dSpd">Speed</label>${numIn('dSpd', t.speed, 1, 30, 0.5)}</div>${warn}
      <p class="note">Aims: 0 spits straight its way; more turns it to the caster within that many tiles, and it spits only with nothing between. Every: seconds between, 0 for none (then each trigger's ON or FLIP, once). Speed in tiles a second. The warning is its mouth's glow.</p>`;
    if (t.k === 'leap') h += `<div class="field"><label for="dRise">Leaps, tiles</label>${numIn('dRise', t.rise, 1, 16)}</div>
      <div class="field"><label for="dClk">Every</label>${numIn('dClk', t.clock || 0, 0, 120, 0.1)}</div>${+t.clock > 0 ? `<div class="field"><label for="dAt">Begins at</label>${numIn('dAt', t.at || 0, 0, 120, 0.1)}</div>` : ''}${warn}
      <p class="note">It rises from this tile's middle and falls back into it. Every 0: each trigger's ON or FLIP, once. The warning bubbles where it will come from.</p>`;
    if (t.k === 'wheel') h += `<div class="field"><label for="dLen">Bar, tiles</label>${numIn('dLen', t.len, 1, 8)}</div>
      <div class="field"><label for="dSecs">A turn in</label>${numIn('dSecs', t.secs, 0.5, 60, 0.1)}</div><div class="field"><label for="dAt">Starts at &deg;</label>${numIn('dAt', t.at || 0, 0, 359, 5)}</div>
      <div class="row"><label><input type="checkbox" id="dCcw"${t.ccw ? ' checked' : ''}> Against the clock</label></div>
      <p class="note">Two fireballs a tile along the bar, through stone as through air. The angle: 0 east, 90 up.</p>`;
    if (t.k === 'jut') h += `${wsel}<div class="field"><label for="dN">Tiles</label>${numIn('dN', t.n, 1, 16)}</div>
      <div class="row"><label><input type="checkbox" id="dJClk"${+t.inn > 0 ? ' checked' : ''}> On a clock</label><label><input type="checkbox" id="dStep"${t.step != null ? ' checked' : ''}> At a step</label></div>
      <div class="field"><label for="dOut">Out s</label>${numIn('dOut', t.out, 0.1, 120, 0.1)}</div>${+t.inn > 0 ? `<div class="field"><label for="dIn">In s</label>${numIn('dIn', t.inn, 0.2, 120, 0.1)}</div><div class="field"><label for="dAt">Begins at</label>${numIn('dAt', t.at || 0, 0, 120, 0.1)}</div>` : ''}
      ${t.step != null ? `<div class="field"><label for="dStepS">Rattle s</label>${numIn('dStepS', t.step, 0, 5, 0.05)}</div>` : warn}
      <p class="note">Up and down lie along a row, left and right down a column, each in the open tile beside the stone they come from. At a step: the caster within two tiles before their points sets them rattling, then out. Neither: a trigger's ON or FLIP sends them out once. TUNING: spikes.</p>`;
    if (t.k === 'flame') h += `${wsel}<div class="field"><label for="dLen">Reach, tiles</label>${numIn('dLen', t.len, 1, 16)}</div>
      <div class="row"><label><input type="checkbox" id="dFClk"${+t.on > 0 ? ' checked' : ''}> On a clock</label></div>
      ${+t.on > 0 ? `<div class="field"><label for="dOn">Lit s</label>${numIn('dOn', t.on, 0.2, 120, 0.1)}</div><div class="field"><label for="dOff">Out s</label>${numIn('dOff', t.off, 0.2, 120, 0.1)}</div><div class="field"><label for="dAt">Begins at</label>${numIn('dAt', t.at || 0, 0, 120, 0.1)}</div>` : ''}${warn}
      <p class="note">The flame stops short of stone. Without a clock it burns while on: OFF at the start keeps it out till a trigger's ON. The warning is its sputter.</p>`;
    if (t.k === 'bellows') h += `${wsel}<div class="field"><label for="dForce">Push /s</label>${numIn('dForce', t.force, 0.5, 20, 0.5)}</div>
      <div class="field"><label for="dReach">Reach</label>${numIn('dReach', t.reach, 1, 24)}</div><div class="field"><label for="dWidth">Wide</label>${numIn('dWidth', t.width, 1, 8)}</div>
      <div class="row"><label><input type="checkbox" id="dFClk"${+t.on > 0 ? ' checked' : ''}> On a clock</label></div>
      ${+t.on > 0 ? `<div class="field"><label for="dOn">Blows s</label>${numIn('dOn', t.on, 0.2, 120, 0.1)}</div><div class="field"><label for="dOff">Still s</label>${numIn('dOff', t.off, 0.2, 120, 0.1)}</div><div class="field"><label for="dAt">Begins at</label>${numIn('dAt', t.at || 0, 0, 120, 0.1)}</div>` : ''}
      <p class="note">Tiles a second at its mouth, half that at the end of its reach; the walk is 4.5. Upward, about ten hold the caster against its fall, more lift it. The gust is never seen; only the caster feels it.</p>`;
    h += `<p class="note">${esc(SC.DODGE_SAYS[t.k])} The dream is not taught it.</p>`;
    break;
  }
  case 'snow': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <div class="row"><label><input type="checkbox" id="tSky"${t.sky ? ' checked' : ''}> The wall broken away onto a night sky</label></div>
      <p class="note">Snow falling in the box, behind all that stands; in any month, Christmas or not. Click inside it with the tool off to choose it again.</p>`; break;
  case 'tree': h += `<div class="row"><label><input type="checkbox" id="tYew"${t.yew ? ' checked' : ''}> The Mourning Yew (else the Ossuary Fir)</label></div>
      <p class="note">A Christmas tree on the back wall, its candles lighting all about it; only while Christmas is on. Never in the way.</p>`; break;
  case 'gate': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <div class="row"><label><input type="checkbox" id="tOpen"${t.open ? ' checked' : ''}> Open at the start</label></div>
      <p class="note">Iron bars across the box, solid while shut; they rise from the foot as it opens. A trigger's ON opens it, OFF shuts it. Something loose rests on the bars.</p>`; break;
  case 'plate': h += '<p class="note">Pressed while the caster stands on it, or something loose lies on it. Bind it in TRIGGERS: HOLD for on-while-pressed.</p>'; break;
  case 'zone': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <p class="note">Never seen in the game. Pressed while the caster is anywhere in the box. Bind it in TRIGGERS.</p>`; break;
  case 'current': h += `<div class="row"><label>Across</label>${numIn('tFw', t.w, 1, T.map.w)}<label>Down</label>${numIn('tFh', t.h, 1, T.map.h)}</div>
      <div class="field"><label for="tWay">Runs</label><select id="tWay">${[['1,0', 'east'], ['-1,0', 'west'], ['0,-1', 'up'], ['0,1', 'down'], ['1,-1', 'up and east'], ['-1,-1', 'up and west'], ['1,1', 'down and east'], ['-1,1', 'down and west']].map(([v, l]) => opt(v, l, t.dx + ',' + t.dy)).join('')}</select></div>
      <div class="field"><label for="tSpd">Speed</label>${numIn('tSpd', t.speed, 0.1, 20, 0.1)}</div>
      <div class="row"><label><input type="checkbox" id="tPois"${t.poison ? ' checked' : ''}> Poisoned</label></div>
      <p class="note">Tiles a second. It carries whatever is loose (a key, gold, a life marked loose) its way and pushes the caster (TUNING: current). OFF at the start keeps it dry till a trigger's ON.</p>`; break;
  case 'haz': {
    const fam = SC.HAZ_FAMILY[t.kind];
    h += `<div class="field"><label for="tHz">Trap</label><select id="tHz">${Object.keys(SC.HAZ_FAMILY).map(k => opt(k, SC.HAZ_NAMES[k], t.kind)).join('')}</select></div>
      <p class="note">${esc(SC.FAMILY_SAYS[fam])}. ${t.kind === 'HZ_VOID' ? 'No spells while in it. ' : t.kind === 'HZ_SNARE' ? 'It may hold the caster a second. ' : ''}${(t.cells || []).length} cell${(t.cells || []).length === 1 ? '' : 's'}.</p>
      <div class="row"><button class="btn" id="tPaint" aria-pressed="${T.tool.kind === 'paint' && T.tool.id === t.id}">PAINT ITS CELLS</button><button class="btn" id="tClear">CLEAR THEM</button></div>
      ${fam === 'fall' || fam === 'line' ? `<div class="row"><label><input type="checkbox" id="tZone"${t.zone ? ' checked' : ''}> A zone: each time, one place in its cells, near the caster</label></div>` : ''}
      <h3>WHAT SETS IT OFF</h3>
      <div class="row"><label><input type="checkbox" id="tClk"${t.clock ? ' checked' : ''}> Its clock</label></div>
      ${t.clock ? `<div class="row"><label>Every</label>${numIn('tEv', t.clock.every, 0.5, 120, 0.5)}<label>give</label>${numIn('tGv', t.clock.give, 0, 60, 0.5)}<label>first</label>${numIn('tFi', t.clock.first, 0, 120, 0.5)}</div>` : ''}
      <div class="row"><label><input type="checkbox" id="tEnt"${t.enter ? ' checked' : ''}> A box walked into</label></div>
      ${t.enter ? `<div class="row"><label>From</label>${numIn('tE0', t.enter.x0, 0, T.map.w - 1)}${numIn('tE1', t.enter.y0, 0, T.map.h - 1)}<label>to</label>${numIn('tE2', t.enter.x1, 0, T.map.w - 1)}${numIn('tE3', t.enter.y1, 0, T.map.h - 1)}</div>` : ''}
      <p class="note">Neither: only a trigger's ON sets it off (a spread, till OFF). A trap OFF at the start does nothing till a trigger wakes it.</p>
      <h3>SETTINGS</h3>
      <div class="field"><label for="tHarm">Harm %</label>${numIn('tHarm', t.harm, -1, 100)}</div>
      <div class="field"><label for="tWarn">Warning s</label>${numIn('tWarn', t.warn, -1, 10, 0.1)}</div>
      ${fam === 'creep' || fam === 'cloud' ? `<div class="field"><label for="tStay">Stays s</label>${numIn('tStay', t.stays == null ? 6 : t.stays, 0.5, 60, 0.5)}</div>` : ''}
      ${t.kind === 'HZ_SNARE' ? `<div class="field"><label for="tCh">Holds %</label>${numIn('tCh', t.chance, -1, 100)}</div>` : ''}
      <div class="row"><label><input type="checkbox" id="tSafe"${t.safe ? ' checked' : ''}> May not kill (never below a quarter of health)</label></div>
      <p class="note">-1 for the game's own: harm a strike ${fam === 'fall' ? '30%' : fam === 'line' ? '25%' : '8% each bite'}; warning ${fam === 'fall' ? '1.2' : fam === 'line' ? '1.4' : fam === 'cloud' ? '1.0' : 'none'} s, never under 0.9.</p>
      ${fxPane(t)}`;
    break;
  }
  }
  if (['plat', 'flow', 'current', 'haz', 'press', 'belt', 'bell', 'spout', 'leap', 'wheel', 'jut', 'flame', 'bellows'].includes(t.k)) h += `<div class="row"><label><input type="checkbox" id="tStop"${t.stopped ? ' checked' : ''}> OFF at the start: still till a trigger's ON</label></div>`;
  if (['chain', 'spring', 'ghost'].includes(t.k)) h += `<div class="row"><label><input type="checkbox" id="tStop"${t.stopped ? ' checked' : ''}> OFF at the start: ${t.k === 'chain' ? 'hauled up' : t.k === 'spring' ? 'flat' : +t.on > 0 ? 'its clock stopped' : 'hidden'} till a trigger's ON</label></div>`;
  if (['ledge', 'fall'].includes(t.k)) h += `<div class="row"><label><input type="checkbox" id="tStop"${t.stopped ? ' checked' : ''}> OFF at the start: not there till a trigger's ON</label></div>`;
  if (['gold', 'key', 'life'].includes(t.k)) h += `<div class="row"><label><input type="checkbox" id="tLoose"${t.loose ? ' checked' : ''}> Loose: it falls, and water carries it</label></div>`;
  h += `<div class="field"><label for="tTag">Name</label><input type="text" id="tTag" maxlength="15" value="${esc(t.tag || '')}" placeholder="for the triggers"></div>`;
  return h + `<div class="row"><button class="btn" id="tDup">COPY</button><button class="btn warn" id="tDel">REMOVE</button></div>`;
}
/* 2e: the emitter of a trap that pours or drifts, or the censer's swing; PREVIEW runs it here on the map */
function fxPane(t) {
  if (!SC.FX_KINDS.has(t.kind)) return t.kind === 'HZ_ROCK' ? '<p class="note">A crack shows in the roof over each cell all the while; where it falls, rubble lies after (walked through).</p>' : '';
  const d = SC.FX_DEF[t.kind] || {}, e = t.emit || {}, own = (v, dv) => (v != null && v >= 0 ? v : dv == null ? -1 : dv), pv = T.pv && T.pv.id === t.id;
  let h = `<h3>${t.kind === 'HZ_CENSER' ? 'THE SWING' : 'THE EMITTER'}</h3><p class="note">${esc(SC.FX_SAYS[t.kind])}.</p>`;
  if (t.kind === 'HZ_CENSER') {
    const c = SC.censerGeom(t);
    h += `<div class="field"><label for="fLen">Chain</label>${numIn('fLen', t.len == null ? -1 : t.len, -1, 20, 0.5)}</div>
      <div class="field"><label for="fHang">Hang s</label>${numIn('fHang', own(t.hang, d.hang), 0, 30, 0.1)}</div>
      <div class="field"><label for="fSwing">Swing s</label>${numIn('fSwing', own(t.swing, d.swing), 0.2, 30, 0.05)}</div>
      <p class="note">Paint its two ends: the first cell and the second (PAINT ITS CELLS). Chain in tiles, -1 to reach its ends (now ${(c.r / 16).toFixed(1)}); three at the least, and the room clear along its arc (CHECKS says where it is not). Hang: still at each end; swing: a pass from one to the other. Crouched, the caster goes under a bowl at head height.</p>`;
  } else if (!SC.FX_EMITS.has(t.kind)) {
    h += t.kind === 'HZ_SNARE' ? `<p class="note">Holds %: CHANCE above (-1: always). Torn, it is spun again after STAYS seconds. The dream walks into it as a person might.</p>` : '';
    if (t.kind === 'HZ_SNARE') return h;
  } else {
    const rate = t.kind === 'HZ_VOTIVE' ? (e.rate != null && e.rate >= 0 ? e.rate : -1) : own(e.rate, d.rate);
    h += `<div class="field"><label for="fRate">Rate /s</label>${numIn('fRate', rate, -1, 400, 1)}</div>
      <div class="field"><label for="fSpd">Speed</label>${numIn('fSpd', own(e.speed, d.speed), 0, 20, 0.1)}</div>
      <div class="field"><label for="fSpr">Spread &deg;</label>${numIn('fSpr', own(e.spread, d.spread), 0, 180, 1)}</div>
      <div class="field"><label for="fLife">Life s</label>${numIn('fLife', own(e.life, d.life), 0.1, 30, 0.1)}</div>
      ${t.kind === 'HZ_RELIQ' ? `<div class="field"><label for="fRad">Reach</label>${numIn('fRad', own(t.radial, d.radial), 0.5, 8, 0.5)}</div>` : ''}
      <div class="row"><label><input type="checkbox" id="fDirOwn"${t.dir == null ? ' checked' : ''}> Its own way</label>${t.dir == null ? '' : numIn('fDir', t.dir, -180, 360, 5)}</div>
      <p class="note">Particles a second (${t.kind === 'HZ_VOTIVE' ? '-1: 18 for each cell painted on its side' : 'its own ' + d.rate}), tiles a second, degrees either side of its way, seconds each lasts. The way in degrees: 0 right, 90 up, -90 down; its own is ${t.kind === 'HZ_VOTIVE' ? 'out along the candle as it tips' : t.kind === 'HZ_RELIQ' ? 'all round' : 'out of its open side'}.${t.kind === 'HZ_RELIQ' ? ' Reach: tiles from it each way (1, three by three).' : ''}</p>`;
  }
  return h + `<div class="row"><button class="btn play" id="fPrev" aria-pressed="${pv}">${pv ? 'STOP' : 'PREVIEW'}</button><button class="btn" id="fReset">ITS OWN</button></div>
    <p class="note">PREVIEW runs it here on the map, round and round (a warning, its turn, a rest); PLAY tries it in the game.</p>`;
}
function wireFx(t) {
  const on = (id, ev, fn) => { const el = $(id); if (el) el.addEventListener(ev, fn); };
  const d = SC.FX_DEF[t.kind] || {}, em = () => (t.emit = t.emit || { rate: d.rate == null ? -1 : d.rate, speed: d.speed, spread: d.spread, life: d.life });
  const n = (id, f) => on(id, 'change', e => change(() => f(+e.target.value)));
  n('fLen', v => { t.len = v < 0 ? null : Math.min(20, v); }); n('fHang', v => { t.hang = Math.max(0, Math.min(30, v)); }); n('fSwing', v => { t.swing = Math.max(0.2, Math.min(30, v)); });
  n('fRate', v => { em().rate = v < 0 ? -1 : Math.min(400, v); }); n('fSpd', v => { em().speed = Math.max(0, Math.min(20, v)); });
  n('fSpr', v => { em().spread = Math.max(0, Math.min(180, v)); }); n('fLife', v => { em().life = Math.max(0.1, Math.min(30, v)); });
  n('fRad', v => { t.radial = Math.max(0.5, Math.min(8, v)); });
  on('fDirOwn', 'change', e => change(() => { t.dir = e.target.checked ? null : 0; })); n('fDir', v => { t.dir = v; });
  on('fReset', 'click', () => change(() => { t.emit = null; t.dir = null; t.radial = null; t.len = null; t.hang = null; t.swing = null; }));
  on('fPrev', 'click', () => { if (T.pv && T.pv.id === t.id) previewStop(); else previewStart(t); pane(); });
}
function previewStart(t) {
  previewStop();
  const pv = { id: t.id, sim: SC.fxSim(T.map, t, 11), last: performance.now(), raf: 0 };
  const tick = now => {
    if (T.pv !== pv) return;
    const dt = Math.min(0.1, (now - pv.last) / 1000); pv.last = now;
    for (let left = dt; left > 1e-6; left -= 1 / 120) pv.sim.step(Math.min(1 / 120, left));
    draw(); pv.raf = requestAnimationFrame(tick);
  };
  T.pv = pv; pv.raf = requestAnimationFrame(tick);
}
function previewStop() { if (T.pv) cancelAnimationFrame(T.pv.raf); T.pv = null; }
function drawPreview(z) {                          /* the particles, the chain and the bowl, in the editor's pixels */
  const S = T.pv && T.pv.sim; if (!S) return;
  const k = z / 16, C = { wax: p => p.heat > 0.6 ? '#ffd27a' : p.heat > 0.3 ? '#e89a3a' : '#cbbf9e', vapour: () => 'rgba(160,200,120,0.7)', rime: () => '#d8f4ff', haze: () => 'rgba(199,155,240,0.85)', smoke: () => 'rgba(190,186,196,0.6)',
    bile: () => '#79c15a', water: () => '#9fd6ec', gas: () => 'rgba(214,180,80,0.8)', tear: p => (p.rest ? '#b08ad8' : '#eef6ff'), spark: () => '#fff3a0' };
  S.parts.forEach(p => { g.fillStyle = (C[p.kind] || C.smoke)(p); const s = Math.max(1.5, (p.kind === 'wax' ? 2 : p.kind === 'vapour' ? 3 : 1.5) * k); g.fillRect(p.x * k - s / 2, p.y * k - s / 2, s, s); });
  if (S.cen) {
    g.strokeStyle = '#b8bcc4'; g.lineWidth = Math.max(1, k); g.beginPath(); S.links.forEach((l, i) => (i ? g.lineTo(l.x * k, l.y * k) : g.moveTo(l.x * k, l.y * k))); g.stroke();
    g.fillStyle = '#5c5a66'; g.beginPath(); g.ellipse(S.ball[0] * k, (S.ball[1] + 2.5) * k, 6 * k, 3.5 * k, 0, 0, Math.PI * 2); g.fill();
    g.fillStyle = '#f0742a'; g.fillRect((S.ball[0] - 4) * k, (S.ball[1] - 1) * k, 8 * k, Math.max(1, k));
  }
  if (S.bolt > 0) {                                /* the galvanic bolt, down into the first cell */
    const t = T.map.things.find(o => o.id === T.pv.id);
    if (t && (t.cells || []).length) { const [cx, cy] = t.cells[0]; g.strokeStyle = '#ffffff'; g.lineWidth = 2; g.beginPath(); g.moveTo((cx + 0.5) * z, (cy - 5) * z);
      for (let i = 1; i <= 8; i++) g.lineTo((cx + 0.5 + (Math.random() - 0.5) * 0.6) * z, (cy - 5 + i * 5.6 / 8) * z); g.stroke(); }
  }
  if (S.kind === 'wax') {                          /* the candle, as far over as it is */
    const t = T.map.things.find(o => o.id === T.pv.id); if (!t) return;
    const a = S.tip * (0.6 + 0.25 * Math.min(4, S.vn)) * S.vdir, bx = (t.x * 16 + 8) * k, by = (t.y * 16 + 10) * k;
    g.strokeStyle = '#e6dcc0'; g.lineWidth = 3 * k; g.beginPath(); g.moveTo(bx, by); g.lineTo(bx + Math.sin(a) * 9 * k, by - Math.cos(a) * 9 * k); g.stroke();
  }
}
function drawFxMarks(t, z) {                       /* what a trap that pours or swings will do, while not previewed */
  const k = z / 16;
  if (t.kind === 'HZ_CENSER') {
    const c = SC.censerGeom(t);
    g.strokeStyle = 'rgba(232,154,58,0.85)'; g.setLineDash([4, 3]); g.lineWidth = 1.5; g.beginPath();
    for (let a = c.a0; a <= c.a1 + 1e-6; a += 0.03) { const x = (c.px + c.r * Math.sin(a)) * k, y = (c.py + c.r * Math.cos(a)) * k; a === c.a0 ? g.moveTo(x, y) : g.lineTo(x, y); }
    g.stroke(); g.setLineDash([]);
    if (!(T.pv && T.pv.id === t.id)) { const [bx, by] = SC.censerAt(c, 0); g.strokeStyle = '#b8bcc4'; g.lineWidth = 1; g.beginPath(); g.moveTo(c.px * k, c.py * k); g.lineTo(bx * k, by * k); g.stroke(); }
  } else if (t.kind === 'HZ_RELIQ') {
    const r = (t.radial != null && t.radial >= 0 ? t.radial : 1) + 0.5;
    g.strokeStyle = 'rgba(199,155,240,0.8)'; g.setLineDash([3, 3]); g.lineWidth = 1.5; g.beginPath(); g.arc((t.x + 0.5) * z, (t.y + 1 - 10 / 16) * z, r * z, 0, Math.PI * 2); g.stroke(); g.setLineDash([]);
  } else if (t.kind === 'HZ_SLUICE') {          /* its surge's way */
    const sides = (t.cells || []).reduce((a, [x]) => (x < t.x ? [a[0] + 1, a[1]] : x > t.x ? [a[0], a[1] + 1] : a), [0, 0]), d = sides[1] >= sides[0] ? 1 : -1;
    g.strokeStyle = '#9fd6ec'; g.lineWidth = 2; g.beginPath(); g.moveTo((t.x + 0.5) * z, (t.y + 0.7) * z); g.lineTo((t.x + 0.5 + d * 2) * z, (t.y + 0.7) * z); g.stroke();
    g.fillStyle = '#9fd6ec'; g.fillRect((t.x + 0.5 + d * 2) * z - 3, (t.y + 0.7) * z - 3, 6, 6);
  } else if (t.kind === 'HZ_SNARE') {            /* the web over its cells */
    g.strokeStyle = 'rgba(216,208,189,0.7)'; g.lineWidth = 1;
    (t.cells || []).forEach(([cx, cy]) => { g.beginPath(); g.moveTo(cx * z, cy * z); g.lineTo((cx + 1) * z, (cy + 1) * z); g.moveTo((cx + 1) * z, cy * z); g.lineTo(cx * z, (cy + 1) * z); g.stroke(); });
  } else if (t.kind === 'HZ_VOTIVE') {
    const sides = (t.cells || []).reduce((a, [x]) => (x < t.x ? [a[0] + 1, a[1]] : x > t.x ? [a[0], a[1] + 1] : a), [0, 0]), d = sides[1] >= sides[0] ? 1 : -1;
    g.strokeStyle = '#f0742a'; g.lineWidth = 2; g.beginPath(); g.moveTo((t.x + 0.5) * z, (t.y + 0.3) * z); g.quadraticCurveTo((t.x + 0.5 + d) * z, (t.y + 0.1) * z, (t.x + 0.5 + d * 1.4) * z, (t.y + 1) * z); g.stroke();
  }
}
function wireThing(t) {
  const on = (id, ev, fn) => { const el = $(id); if (el) el.addEventListener(ev, fn); };
  const n = (id, f) => on(id, 'change', e => change(() => f(+e.target.value)));
  n('tX', v => { t.x = Math.max(0, Math.min(T.map.w - 1, v | 0)); }); n('tY', v => { t.y = Math.max(t.k === 'door' ? 1 : 0, Math.min(T.map.h - 1, v | 0)); });
  n('tLink', v => { t.link = Math.max(0, Math.min(15, v | 0)); }); on('tGoal', 'change', e => change(() => { t.goal = e.target.checked; }));
  n('tW', v => { t.w = Math.max(1, Math.min(t.k === 'ledge' || t.k === 'belt' ? T.map.w - t.x : 8, v | 0)); });
  n('tChainH', v => { t.h = Math.max(1, Math.min(T.map.h - t.y, v | 0)); });
  on('tSet', 'change', e => change(() => { t.set = e.target.value; }));
  n('tBClk', v => { t.clock = v > 0 ? Math.max(0.5, Math.min(120, v)) : 0; });
  on('tGClk', 'change', e => change(() => { if (e.target.checked) { t.on = 2.5; t.off = 1.5; } else { t.on = 0; t.off = 0; } }));
  n('tPClk', v => { t.clock = v > 0 ? Math.max(1.5, Math.min(120, v)) : 0; });
  on('tBDir', 'change', e => change(() => { t.dir = +e.target.value < 0 ? -1 : 1; }));
  on('tWay', 'change', e => change(() => { const [dx, dy] = e.target.value.split(',').map(Number); t.dx = dx; t.dy = dy; }));
  n('tDist', v => { t.dist = Math.max(0.5, v); }); n('tSpd', v => { t.speed = Math.max(0.1, v); }); n('tWait', v => { t.wait = Math.max(0, v); });
  n('tAt', v => { t.at = Math.max(0, t.k === 'plat' ? Math.min(1, v) : v); }); on('tLoop', 'change', e => change(() => { t.loop = e.target.checked; }));
  n('tDel', v => { t.delay = Math.max(0, v); }); n('tBack', v => { t.back = Math.max(0.5, v); });
  n('tFw', v => { t.w = Math.max(1, Math.min(t.k === 'press' ? 8 : T.map.w - t.x, v | 0)); }); n('tFh', v => { t.h = Math.max(t.k === 'press' ? 2 : 1, Math.min(T.map.h - t.y, v | 0)); });
  n('tOn', v => { t.on = Math.max(0.5, v); }); n('tOff', v => { t.off = Math.max(0.5, v); });
  on('tKind', 'change', e => change(() => { t.kind = e.target.value; if (t.kind === 'MOB_CRAB' && !t.cells) t.cells = []; }));
  n('tSpan', v => { t.span = Math.max(0, Math.min(30, v)); }); on('tCg', 'change', e => change(() => { t.gold = e.target.value; }));
  on('tVm', 'change', e => change(() => { t.what = e.target.value; }));
  on('tRank', 'change', e => change(() => { t.rank = e.target.value === '-1' ? -1 : e.target.value; }));
  on('tIt', 'change', e => change(() => { t.it = e.target.value; })); n('tC', v => { t.c = v; });
  n('tTh', v => { t.thing = Math.max(-1, Math.min(SC.LIM.evThings - 1, v | 0)); }); on('tTog', 'change', e => change(() => { t.toggle = e.target.checked; }));
  n('tTimer', v => { t.timer = Math.max(0, Math.min(120, v)); }); on('tPw', 'change', e => change(() => { t.kind = e.target.value; })); on('tSky', 'change', e => change(() => { t.sky = e.target.checked; })); on('tYew', 'change', e => change(() => { t.yew = e.target.checked; })); n('tSecs', v => { t.secs = Math.max(0.5, Math.min(120, v)); });
  on('tOpen', 'change', e => change(() => { t.open = e.target.checked; }));
  on('tPois', 'change', e => change(() => { t.poison = e.target.checked; }));
  on('tStop', 'change', e => change(() => { t.stopped = e.target.checked; }));
  on('tLoose', 'change', e => change(() => { t.loose = e.target.checked; }));
  on('tTag', 'change', e => change(() => { const v = e.target.value.trim().replace(/[^A-Za-z0-9_-]/g, '').slice(0, 15), was = t.tag;
    t.tag = v || undefined; (T.map.trigs || []).forEach(g => { if (g.src === was) g.src = v; g.acts.forEach(a => { if (a.tag === was) a.tag = v; }); }); }));
  on('tHz', 'change', e => change(() => { t.kind = e.target.value; }));
  on('tPaint', 'click', () => { if (T.tool.kind === 'paint') { setTool({ kind: 'select' }, T.selectBtn, ''); pane(); return; } T.tool = { kind: 'paint', id: t.id }; $('sHint').textContent = 'Painting its cells: click each, in the order it goes. Esc when done.'; pane(); });
  on('tClear', 'click', () => change(() => { t.cells = []; }));
  on('tZone', 'change', e => change(() => { t.zone = e.target.checked; }));
  on('tClk', 'change', e => change(() => { t.clock = e.target.checked ? { every: 4, give: 1, first: 2 } : null; }));
  n('tEv', v => { t.clock.every = Math.max(0.5, v); }); n('tGv', v => { t.clock.give = Math.max(0, v); }); n('tFi', v => { t.clock.first = Math.max(0, v); });
  on('tEnt', 'change', e => change(() => { t.enter = e.target.checked ? { x0: Math.max(0, t.x - 2), y0: Math.max(0, t.y - 2), x1: Math.min(T.map.w - 1, t.x + 2), y1: t.y } : null; }));
  ['tE0', 'tE1', 'tE2', 'tE3'].forEach((id, i) => n(id, v => { t.enter[['x0', 'y0', 'x1', 'y1'][i]] = v | 0; }));
  n('tHarm', v => { t.harm = Math.max(-1, Math.min(100, v | 0)); }); n('tWarn', v => { t.warn = v < 0 ? -1 : Math.min(10, v); });
  n('tStay', v => { t.stays = Math.max(0.5, v); }); n('tCh', v => { t.chance = Math.max(-1, Math.min(100, v | 0)); });
  on('tSafe', 'change', e => change(() => { t.safe = e.target.checked; }));
  on('dWay', 'change', e => change(() => { t.way = e.target.value; }));
  n('dAim', v => { t.aim = Math.max(0, Math.min(30, v | 0)); }); n('dClk', v => { t.clock = v > 0 ? Math.max(0.4, Math.min(120, v)) : 0; });
  n('dAt', v => { t.at = Math.max(0, Math.min(t.k === 'wheel' ? 359 : 120, v)); }); n('dSpd', v => { t.speed = Math.max(1, Math.min(30, v)); }); n('dWarn', v => { t.warn = Math.max(0, Math.min(5, v)); });
  n('dRise', v => { t.rise = Math.max(1, Math.min(16, v | 0)); }); n('dLen', v => { t.len = Math.max(1, Math.min(t.k === 'wheel' ? 8 : 16, v | 0)); }); n('dSecs', v => { t.secs = Math.max(0.5, Math.min(60, v)); });
  on('dCcw', 'change', e => change(() => { t.ccw = e.target.checked; }));
  n('dN', v => { t.n = Math.max(1, Math.min(16, (t.way === 'N' || t.way === 'S' ? T.map.w - t.x : T.map.h - t.y), v | 0)); });
  on('dJClk', 'change', e => change(() => { t.inn = e.target.checked ? 1.5 : 0; })); on('dStep', 'change', e => change(() => { t.step = e.target.checked ? 0.35 : null; }));
  n('dOut', v => { t.out = Math.max(0.1, Math.min(120, v)); }); n('dIn', v => { t.inn = Math.max(0.2, Math.min(120, v)); }); n('dStepS', v => { t.step = Math.max(0, Math.min(5, v)); });
  on('dFClk', 'change', e => change(() => { if (e.target.checked) { t.on = t.k === 'flame' ? 1.5 : 2; t.off = 2; } else { t.on = 0; t.off = 0; } }));
  n('dOn', v => { t.on = Math.max(0.2, Math.min(120, v)); }); n('dOff', v => { t.off = Math.max(0.2, Math.min(120, v)); });
  n('dForce', v => { t.force = Math.max(0.5, Math.min(20, v)); }); n('dReach', v => { t.reach = Math.max(1, Math.min(24, v | 0)); }); n('dWidth', v => { t.width = Math.max(1, Math.min(8, v | 0)); });
  on('tDup', 'click', () => change(() => { const o = SC.add(T.map, Object.assign(JSON.parse(JSON.stringify(t)), { x: Math.min(T.map.w - 1, t.x + 1) })); T.sel = o.id; }));
  on('tDel', 'click', () => removeSelected());
  if (t.k === 'haz') wireFx(t);
}
/* ---- TRIGGERS: what presses (a plate, a zone, a switch), how, and what it moves ---- */
const MODE_SAYS = { ONCE: 'the first press does it, for good', TOGGLE: 'each press does it, then undoes it', HOLD: 'done while pressed (a switch: while thrown), undone after', TIMED: 'done when pressed, undone so many seconds after it is let go' };
function paneTrigs() {
  const m = T.map, tr = m.trigs || (m.trigs = []);
  const srcs = m.things.filter(t => SC.SOURCES.includes(t.k) && t.tag), tgts = m.things.filter(t => SC.TARGETS.includes(t.k) && t.tag);
  let h = `<h2>TRIGGERS</h2><p class="note">Each one listens to a plate, an unseen zone or a switch, and moves gates, water, flows, platforms and traps by their names; or fires the crypt's own triggers on a thing of its level. A life lost puts everything back.</p>`;
  tr.forEach((g, i) => {
    h += `<div class="well" style="padding:8px;display:flex;flex-direction:column;gap:6px">
      <div class="row"><b>${i + 1}</b><select data-tsrc="${i}">${opt('', 'choose what presses', g.src)}${srcs.map(t => opt(t.tag, `${t.tag} (${t.k === 'zone' ? 'unseen zone' : t.k})`, g.src)).join('')}</select>
        <select data-tmode="${i}">${SC.MODES.map(md => opt(md, md.toLowerCase(), g.mode)).join('')}</select>${g.mode === 'TIMED' ? `<input type="number" data-tsecs="${i}" min="0.1" step="0.1" value="${g.secs || 3}">s` : ''}</div>
      <p class="note">${esc(MODE_SAYS[g.mode])}.</p>
      ${(g.acts || []).map((a, j) => `<div class="row"><select data-atag="${i}_${j}">${opt('', 'choose', a.crypt != null ? '#crypt' : a.tag)}${tgts.map(t => opt(t.tag, `${t.tag} (${t.k === 'haz' ? 'trap' : t.k === 'plat' ? 'platform' : t.k})`, a.tag)).join('')}${opt('#crypt', "the crypt's thing", a.crypt != null ? '#crypt' : '')}</select>
        ${a.crypt != null ? `<input type="number" data-acr="${i}_${j}" min="0" max="255" value="${a.crypt}">` : `<select data-averb="${i}_${j}">${['ON', 'OFF', 'FLIP'].map(v => opt(v, v === 'ON' ? 'on (opens, runs)' : v === 'OFF' ? 'off (shuts, stops)' : 'flip', a.verb)).join('')}</select>`}
        <button class="btn warn" data-adel="${i}_${j}">X</button></div>`).join('')}
      <div class="row"><button class="btn" data-aadd="${i}">ADD WHAT IT MOVES</button><button class="btn warn" data-tdel="${i}">REMOVE TRIGGER</button></div></div>`;
  });
  h += `<div class="row"><button class="btn" id="tgAdd">ADD A TRIGGER</button></div>`;
  if (!srcs.length) h += `<p class="note">Lay a pressure plate, an unseen zone or a switch first: they are given names, which triggers use.</p>`;
  return h;
}
function wireTrigs() {
  const m = T.map, q = sel => document.querySelectorAll(sel), ij = s => s.split('_').map(Number);
  const on = (id, ev, fn) => { const el = $(id); if (el) el.addEventListener(ev, fn); };
  on('tgAdd', 'click', () => change(() => { const s = m.things.find(t => SC.SOURCES.includes(t.k) && t.tag), tg = m.things.find(t => SC.TARGETS.includes(t.k) && t.tag);
    (m.trigs = m.trigs || []).push({ src: s ? s.tag : '', mode: 'HOLD', acts: [tg ? { tag: tg.tag, verb: 'ON' } : { tag: '', verb: 'ON' }] }); }));
  q('[data-tsrc]').forEach(el => el.addEventListener('change', () => change(() => { m.trigs[+el.dataset.tsrc].src = el.value; })));
  q('[data-tmode]').forEach(el => el.addEventListener('change', () => change(() => { const g = m.trigs[+el.dataset.tmode]; g.mode = el.value; if (g.mode === 'TIMED' && !g.secs) g.secs = 3; })));
  q('[data-tsecs]').forEach(el => el.addEventListener('change', () => change(() => { m.trigs[+el.dataset.tsecs].secs = Math.max(0.1, +el.value || 1); })));
  q('[data-atag]').forEach(el => el.addEventListener('change', () => change(() => { const [i, j] = ij(el.dataset.atag); m.trigs[i].acts[j] = el.value === '#crypt' ? { crypt: 0 } : { tag: el.value, verb: (m.trigs[i].acts[j].verb || 'ON') }; })));
  q('[data-averb]').forEach(el => el.addEventListener('change', () => change(() => { const [i, j] = ij(el.dataset.averb); m.trigs[i].acts[j].verb = el.value; })));
  q('[data-acr]').forEach(el => el.addEventListener('change', () => change(() => { const [i, j] = ij(el.dataset.acr); m.trigs[i].acts[j].crypt = Math.max(0, +el.value | 0); })));
  q('[data-adel]').forEach(el => el.addEventListener('click', () => change(() => { const [i, j] = ij(el.dataset.adel); m.trigs[i].acts.splice(j, 1); })));
  q('[data-aadd]').forEach(el => el.addEventListener('click', () => change(() => { m.trigs[+el.dataset.aadd].acts.push({ tag: '', verb: 'ON' }); })));
  q('[data-tdel]').forEach(el => el.addEventListener('click', () => change(() => { m.trigs.splice(+el.dataset.tdel, 1); })));
}

/* ---- TUNING: every number of how the caster moves and what harms it (TUNE[] in side_text.c), this passage's own ---- */
const TU = () => E.DATA.tune || [];
const tuneVal = (m, k) => (m.tune && m.tune[k.name] != null ? +m.tune[k.name] : k.def);
function tuneRows(m, prefix) {
  return TU().map((k, i) => { const v = tuneVal(m, k), changed = v !== k.def;
    return `<div class="tunerow"><label for="${prefix}${i}" title="${esc(k.what)}">${esc(k.name.replace(/_/g, ' '))}</label>
      <input type="range" id="${prefix}${i}" data-tu="${i}" min="${k.lo}" max="${k.hi}" step="${k.step}" value="${v}">
      <span class="num${changed ? ' tuned' : ''}" id="${prefix}v${i}">${+v.toFixed(3)}</span><button class="btn" data-tureset="${i}" title="Back to the game's ${k.def}"${changed ? '' : ' disabled'}>&#8634;</button></div>`; }).join('');
}
function paneTune() {
  return `<h2>TUNING</h2><p class="note">This passage's own numbers; the rest are the game's. Hover a name for what it is. In PLAY the same sliders change the game as it runs (TUNING, top right).</p>
    <div class="tune">${tuneRows(T.map, 'tu')}</div>
    <div class="row"><button class="btn" id="tuAll">ALL BACK TO THE GAME'S</button><button class="btn" id="tuCopy">COPY AS THE GAME'S DEFAULTS</button></div>
    <p class="note">The game's defaults: COPY gives the table for TUNE[] in src/crawl/game/side_text.c, with these numbers, so every passage plays so.</p>`;
}
function setTune(i, v, live) {
  const k = TU()[i]; if (!k) return;
  v = Math.max(k.lo, Math.min(k.hi, +v));
  const apply = () => { T.map.tune = T.map.tune || {}; if (v === k.def) delete T.map.tune[k.name]; else T.map.tune[k.name] = v; };
  if (live) { apply(); T.dirty = true; badge(); draft(); } else change(apply, true);
  const f = $('playFrame'); if (f && !$('playLayer').hidden && f.contentWindow) f.contentWindow.postMessage({ type: 'hvs-tune', k: i, v }, location.origin && location.origin !== 'null' ? location.origin : '*');
}
function wireTune(root) {
  root.querySelectorAll('[data-tu]').forEach(el => {
    el.addEventListener('input', () => { const i = +el.dataset.tu, v = +el.value; root.querySelector('#' + el.id.replace(/(\d+)$/, 'v$1')).textContent = +v.toFixed(3); setTune(i, v, true); });
    el.addEventListener('change', () => { T.hist.push(snap()); T.fut = []; if (root.id === 'sdPane') pane(); });
  });
  root.querySelectorAll('[data-tureset]').forEach(b => b.addEventListener('click', () => { const i = +b.dataset.tureset; setTune(i, TU()[i].def, false); if (root.id === 'sdPane') pane(); else drawer(); }));
  const all = root.querySelector('#tuAll'); if (all) all.addEventListener('click', () => change(() => { T.map.tune = {}; }));
  const cp = root.querySelector('#tuCopy'); if (cp) cp.addEventListener('click', () => {
    const rows = TU().map(k => { const v = tuneVal(T.map, k), f = x => (Number.isInteger(x) ? x.toFixed(1) : String(+x.toFixed(4))) + 'f';
      return `    { "${k.name}", ${f(v)}, ${f(k.lo)}, ${f(k.hi)}, ${f(k.step)}, "${k.what}" },`; });
    E.showText("THE GAME'S TUNING", "Paste over the rows of TUNE[] in src/crawl/game/side_text.c (the same order), then build: every passage plays with these unless its own TUNE lines say otherwise.", rows.join('\n'), 'side-tuning.txt');
  });
}
function drawer() {                                    /* the tuning beside the game while a passage plays */
  const d = $('sdTuneDrawer'); if (!d || d.hidden) return;
  d.innerHTML = `<div class="row" style="justify-content:space-between"><h2>TUNING</h2><button class="btn" id="tuShut">CLOSE</button></div><div class="tune">${tuneRows(T.map, 'tp')}</div>
    <p class="note">Each change goes into the game at once, and into this passage: SAVE keeps it.</p>`;
  wireTune(d); $('tuShut').addEventListener('click', () => { d.hidden = true; });
}
function removeSelected() { const t = selected(); if (t) change(() => { T.map.things = T.map.things.filter(o => o !== t); T.sel = null; }); }

let checkTimer = null;
function refresh(quiet) {
  if (!T.map) return;
  draw();
  $('mapName').value = T.map.name; $('mapLevel').value = T.map.level;
  $('sdUndo').disabled = !T.hist.length; $('sdRedo').disabled = !T.fut.length;
  badge();
  clearTimeout(checkTimer);
  checkTimer = setTimeout(() => {
    T.checks = SC.check(T.map);
    if (T.hl && !T.checks.some(c => c.msg === T.hl.msg)) T.hl = null;
    const e = T.checks.filter(c => c.sev === 'error').length; $('sdCheckN').textContent = e ? e : '';
    if (T.tab !== 'inspect' || !quiet) pane();
  }, 100);
  if (T.tab === 'inspect') pane();
}
function badge() {
  const b = $('saved');
  b.className = 'saved' + (T.example ? '' : T.dirty ? ' dirty' : T.savedAt ? ' ok' : '');
  b.textContent = T.example && !T.dirty ? 'EXAMPLE: NOT SAVED' : T.dirty ? 'UNSAVED CHANGES' : T.savedAt ? 'SAVED ' + new Date(T.savedAt).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }) : 'NOT SAVED';
}

/* ---- in and out of the passage's columns ---- */
function show(on) {
  if (!on) previewStop();
  $('sdMain').hidden = !on;
  document.querySelector('#app > .main:not(#sdMain)').hidden = on;
  ['bLattice', 'bLanes'].forEach(id => { const b = $(id); if (b) b.disabled = on; });
  $('bExport').textContent = on ? 'EXPORT TEXT' : 'EXPORT C';
  document.querySelector('label[for="mapLevel"]').textContent = on ? 'Played on' : 'Level';
}
SideUI.open = (id, body, example) => {
  previewStop();
  const m = unpack(body.map || body);
  m.kind = 'side';
  T.map = m; T.id = id; T.hist = []; T.fut = []; T.sel = null; T.hl = null; T.drag = null;
  T.dirty = false; T.example = !!example; T.savedAt = example ? null : body.updated || null;
  show(true); setTool({ kind: 'select' }, T.selectBtn, 'A side passage. Choose a tool at the left; choose nothing for the passage itself.');
  refresh(); E.close();
};
SideUI.leave = () => { if (!T.map) return; T.map = null; show(false); };
SideUI.newPassage = () => { SideUI.open(null, { map: pack(SC.blank()) }, false); T.dirty = true; badge(); E.toast('A NEW SIDE PASSAGE'); };
SideUI.example = n => {
  const s = E.DATA.sides.find(x => x.n === n), r = SC.parse(s.text, E.DATA.kinds.map(k => k.id), (E.DATA.tune || []).map(k => k.name));
  if (r.error) { E.toast('THE EXAMPLE DID NOT READ: ' + r.error.toUpperCase()); return; }
  r.map.num = n; r.map.name = r.map.name.toLowerCase().replace(/(^|\s)\S/g, c => c.toUpperCase());
  SideUI.open(null, { map: pack(r.map) }, true); E.toast('THE EXAMPLE, UNSAVED');
};
SideUI.rename = v => change(() => { T.map.name = v.trim() || 'A side passage'; }, true);
SideUI.setLevel = v => change(() => { T.map.level = Math.max(1, Math.min(160, +v || 1)); });
SideUI.undo = undo; SideUI.redo = redo;
SideUI.dirty = () => T.dirty;
SideUI.key = e => {                                  /* the keys the editor's own handler passes on while a passage is open */
  const k = e.key.toLowerCase();
  if ((e.ctrlKey || e.metaKey) && k === 'z') { e.preventDefault(); e.shiftKey ? redo() : undo(); return; }
  if ((e.ctrlKey || e.metaKey) && k === 'y') { e.preventDefault(); redo(); return; }
  if ((e.ctrlKey || e.metaKey) && k === 's') { e.preventDefault(); SideUI.save(); return; }
  if (e.ctrlKey || e.metaKey || e.altKey) return;
  if (k === 'delete' || k === 'backspace') { e.preventDefault(); removeSelected(); }
  else if (k === 'escape') { const bk = T.tool && T.tool.back; closePops(); if (bk && REG[bk.reg]) arm(bk.reg, bk.f, bk.tpl); else setTool({ kind: 'select' }, T.selectBtn, ''); T.sel = null; T.hl = null; refresh(); }
  else if (k === 'r') cycleHand(e.shiftKey ? -1 : 1);
  else if (k === 'i') setTool({ kind: 'pick' }, T.pickBtn, 'Click a tile or a thing on the map: the tool that lays it, with its settings, is in hand.');
  else if (/^[1-9]$/.test(k)) { const b = T.bank && T.bank[+k - 1]; if (b) arm(b.id, b.f, b.tpl); }
  else if (k === 'v') setTool({ kind: 'select' }, T.selectBtn, 'Choose a thing; drag it to move it.');
  else if (k === '+' || k === '=') zoom(1);
  else if (k === '-') zoom(-1);
};
SideUI.save = async () => {
  if (!T.id) T.id = E.newId();
  const body = { name: T.map.name, level: T.map.level, kind: 'side', num: T.map.num, updated: Date.now(), map: pack(T.map) };
  try {
    if (E.S.db) {
      await E.S.db.doc('maps/' + T.id).set(body);
      await E.S.db.doc('maps/' + T.id).collection('versions').doc(String(body.updated)).set({ saved: body.updated, name: body.name, map: body.map });
    } else {
      const all = JSON.parse(localStorage.getItem('cme.maps') || '{}'); all[T.id] = body; localStorage.setItem('cme.maps', JSON.stringify(all));
      const v = JSON.parse(localStorage.getItem('cme.v.' + T.id) || '[]'); v.push({ saved: body.updated, name: body.name, map: body.map }); while (v.length > 30) v.shift();
      localStorage.setItem('cme.v.' + T.id, JSON.stringify(v));
    }
    T.dirty = false; T.example = false; T.savedAt = body.updated; badge();
    try { localStorage.removeItem('cme.sdraft'); } catch (e) {}
    E.toast(E.S.db ? 'SAVED, WITH A SAVE POINT' : 'SAVED IN THIS BROWSER ONLY');
  } catch (e) { E.toast('NOT SAVED: ' + (e && e.code === 'quota_exceeded' ? 'THE STORE IS FULL' : 'TRY AGAIN')); }
};
SideUI.backup = () => {
  const slug = T.map.name.toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '') || 'passage';
  E.offer(`haunted-side-${T.map.num}-${slug}.json`, JSON.stringify({ format: 'haunted-world-editor', v: 1, kind: 'side', saved: Date.now(), map: pack(T.map) }, null, 1));
};
SideUI.exportText = () => {
  const errs = T.checks.filter(c => c.sev === 'error').length;
  E.showText(`EXPORT: SIDE PASSAGE ${T.map.num}`, (errs ? `${errs} check${errs > 1 ? 's say' : ' says'} the game would refuse this: see CHECKS. ` : '') +
    `Paste the block into SIDE_TEXT[] in src/crawl/game/side_levels.c as entry ${T.map.num} (the entries before it must be there). The same text, without the quotes, is what PLAY hands the game.`,
    SC.exportC(T.map), `side-passage-${T.map.num}.txt`);
};
SideUI.play = () => {
  const errs = T.checks.filter(c => c.sev === 'error');
  if (errs.length) { E.ask('Mend it first?', `${errs.length} check${errs.length > 1 ? 's are errors' : ' is an error'}, and the game would refuse the passage. The first: ${errs[0].msg}`, 'SHOW THE CHECKS', () => setTab('checks'), 'KEEP EDITING'); return; }
  $('sdTuneBtn').hidden = false;
  E.playOpen('', { sides: [{ n: T.map.num, text: SC.exportText(T.map) }], sideNow: T.map.num, level: T.map.level, name: T.map.name },
    `PLAYING THE SIDE PASSAGE ${String(T.map.name).toUpperCase()}: A NEW RUN ON LEVEL ${T.map.level}, STRAIGHT IN. ITS DOORWAYS LEAD BACK TO WHERE IT BEGAN.`);
};
/* a crypt level's PLAY: the passages its side doorways name, the newest saved of each number (a number none is saved for: the game's own) */
SideUI.sidesFor = async (cryptMap) => {
  const nums = [...new Set((cryptMap.things || []).filter(t => t.t === 'sidedoor').map(t => t.num | 0))];
  if (!nums.length) return [];
  let maps = [];
  try { maps = await E.listMaps(); } catch (e) { maps = []; }
  const out = [];
  nums.forEach(n => {
    const m = maps.filter(x => SideUI.isSide(x) && (x.num != null ? x.num : unpack(x.map).num) === n).sort((a, b) => b.updated - a.updated)[0];
    if (m) out.push({ n, text: SC.exportText(unpack(m.map)) });
  });
  return out;
};
SideUI.init = env => {
  E = env; $ = env.$; esc = env.esc;
  build();
  const st = document.createElement('style');                    /* the sliders, in the tab and in the drawer over the game */
  st.textContent = '.tune { display: flex; flex-direction: column; gap: 4px; } .tunerow { display: grid; grid-template-columns: 7.5em minmax(0, 1fr) 3.4em auto; gap: 6px; align-items: center; font-size: 17px; }'
    + ' .tunerow .tuned { color: var(--gold); } .tunerow .btn { padding: 2px 6px; }'
    + ' #sdTuneDrawer { position: absolute; right: 10px; top: 46px; bottom: 10px; width: min(380px, 92vw); overflow: auto; padding: 10px; z-index: 60; display: flex; flex-direction: column; gap: 8px; }'
    + ' #sdTuneDrawer[hidden] { display: none; } #playLayer { position: fixed; }';
  document.head.appendChild(st);
  const btn = document.createElement('button'); btn.className = 'btn'; btn.id = 'sdTuneBtn'; btn.textContent = 'TUNING'; btn.hidden = true;
  $('bPlayClose').parentNode.insertBefore(btn, $('bPlayClose'));
  const dr = document.createElement('div'); dr.id = 'sdTuneDrawer'; dr.className = 'slab'; dr.hidden = true; $('playLayer').appendChild(dr);
  btn.addEventListener('click', () => { dr.hidden = !dr.hidden; drawer(); });
  $('bPlayClose').addEventListener('click', () => { btn.hidden = true; dr.hidden = true; if (T.map) refresh(); });
  let d = null;
  try { d = JSON.parse(localStorage.getItem('cme.sdraft') || 'null'); } catch (e) {}
  T.draft = d && d.map ? d : null;
};
SideUI.draftWaiting = () => T.draft;
SideUI.takeDraft = () => { const d = T.draft; T.draft = null; if (!d) return; SideUI.open(d.id, { map: d.map }, false); T.dirty = true; badge(); };
})();
