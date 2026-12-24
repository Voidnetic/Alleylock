// Draws the 25 shop item icons as SVG and renders them to "Assets/UI/item icons/<Id>.png" (512 x 512, see-through
// background) with the Edge browser that ships with Windows. Then run Tools/Shop/import_icons.py to import them.
//   node Tools/Shop/make_icons.js           all icons
//   node Tools/Shop/make_icons.js SparkCell only this one
const { execFile } = require('child_process');
const fs = require('fs'), os = require('os'), path = require('path');
const EDGE = 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe';
const OUT = path.resolve(__dirname, '../../Assets/UI/item icons');

// One colour per rarity: bright, middle, dark. The same colours as UShopMenu::RarityColours.
const RARITY = [
  { hi: '#eef4ff', c: '#9fb0c8', d: '#3b4657' },  // common
  { hi: '#e2ffe9', c: '#3fe07a', d: '#14583a' },  // uncommon
  { hi: '#e3f4ff', c: '#2fa8ff', d: '#123f7c' },  // rare
  { hi: '#f7e8ff', c: '#b45cff', d: '#4a1c85' },  // epic
  { hi: '#fff8dc', c: '#ffb526', d: '#8a4708' },  // legendary
];

const INK = '#05070b';
const poly = (pts, cls, extra = '') => `<path class="${cls}" d="M${pts.map(p => p.join(' ')).join('L')}Z" ${extra}/>`;
const shape = (d, cls, extra = '') => `<path class="${cls}" d="${d}" ${extra}/>`;
const circle = (x, y, r, cls, extra = '') => `<circle cx="${x}" cy="${y}" r="${r}" class="${cls}" ${extra}/>`;
const line = (d, cls = 'l') => `<path class="${cls}" d="${d}"/>`;
const ring = n => Array.from({ length: n }, (_, i) => i * 360 / n);
const turn = (deg, s) => `<g transform="rotate(${deg} 256 256)">${s}</g>`;
const mirror = s => s + `<g transform="translate(512 0) scale(-1 1)">${s}</g>`;
const plus = (x, y, r, t, cls) => shape(`M${x - t} ${y - r}h${2 * t}v${r - t}h${r - t}v${2 * t}h${t - r}v${r - t}h${-2 * t}v${t - r}h${t - r}v${-2 * t}h${r - t}Z`, cls);
const bolt = (x, y, s, cls) => poly([[8, -60], [-34, 10], [-6, 10], [-14, 60], [34, -16], [6, -16], [22, -60]].map(p => [x + p[0] * s, y + p[1] * s]), cls);

const HEART = 'M256 372C196 322 146 280 146 220C146 178 178 152 210 152C232 152 248 164 256 182C264 164 280 152 302 152C334 152 366 178 366 220C366 280 316 322 256 372Z';
const BOOT = 'M196 140H288V246C300 268 368 272 380 314V346H196Z';

// w = white metal, c = rarity colour, d = dark rarity colour, k = black, g = glowing colour without outline, l / lw = coloured / white line
const ICONS = {
  // ---- common
  SparkCell: [0, () => shape('M222 124h68v30h-68Z', 'c') + shape('M180 150h152v230h-152Z', 'w') + shape('M200 172h112v186h-112Z', 'k') + bolt(256, 265, 1.25, 'c')],
  AlleyRunners: [0, () => shape(BOOT, 'w') + shape('M184 336H392V372H184Z', 'c') + shape('M196 140H288V172H196Z', 'c') + line('M286 214h-38M296 244h-40', 'lk') + line('M112 216h58M92 262h78M122 308h48')],
  ScrapPlating: [0, () => turn(-9, shape('M150 156H362V262H150Z', 'c')) + shape('M138 230L374 214V338L330 372H138Z', 'w') + line('M160 312L250 262M262 372L352 300', 'lc') + [[166, 254], [346, 242], [166, 344]].map(p => circle(...p, 9, 'k')).join('')],
  VitalStim: [0, () => turn(45, shape('M250 364h12v64h-12Z', 'w') + shape('M212 176h88v190h-88Z', 'w') + shape('M228 236h56v114h-56Z', 'c') + shape('M190 158h132v26h-132Z', 'c') + shape('M244 104h24v56h-24Z', 'w') + shape('M214 84h84v24h-84Z', 'c')) + plus(348, 344, 42, 14, 'c')],
  HonedShard: [0, () => poly([[372, 122], [306, 276], [214, 366], [146, 386], [168, 316], [246, 208]], 'w') + poly([[372, 122], [246, 208], [168, 316], [146, 386], [226, 284]], 'c') + poly([[340, 310], [366, 330], [346, 366], [322, 346]], 'c') + poly([[172, 170], [204, 160], [196, 204]], 'w')],

  // ---- uncommon
  MenderCoil: [1, () => [0, 1, 2].map(i => turn(i * 120, shape('M256 116A140 140 0 0 1 377 186L343 206A101 101 0 0 0 256 155Z', i ? 'c' : 'w') + poly([[392, 158], [388, 224], [326, 212]], i ? 'c' : 'w'))).join('') + plus(256, 256, 62, 21, 'w')],
  QuickdrawGrips: [1, () => mirror(turn(42, poly([[256, 92], [282, 134], [282, 290], [230, 290], [230, 134]], 'w') + line('M256 128V276', 'lc') + shape('M206 286h100v28h-100Z', 'c') + shape('M238 314h36v84h-36Z', 'd'))) + line('M218 128Q256 108 294 128M206 98Q256 72 306 98')],
  ManaBattery: [1, () => poly([[256, 106], [336, 200], [336, 312], [256, 406], [176, 312], [176, 200]], 'w') + poly([[256, 146], [308, 212], [308, 300], [256, 364], [204, 300], [204, 212]], 'd') + poly([[204, 262], [256, 244], [308, 262], [308, 300], [256, 364], [204, 300]], 'g') + line('M204 212L256 236L308 212M256 236V146', 'lw') + mirror(line('M150 208V304'))],
  LeechFang: [1, () => shape('M156 132H356L336 176H176Z', 'c') + shape('M182 176H258C258 262 232 330 176 384C178 310 164 250 182 176Z', 'w') + shape('M270 176H330C332 232 322 280 296 314C288 270 272 230 270 176Z', 'w') + line('M208 200C210 256 204 296 196 330') + shape('M318 322C338 352 346 366 346 380A28 28 0 0 1 290 380C290 366 298 352 318 322Z', 'c')],
  RiotVest: [1, () => shape('M176 128H216C222 172 290 172 296 128H336L346 212C346 240 366 250 372 262V372L256 398L140 372V262C146 250 166 240 166 212Z', 'w') + shape('M178 268H242V356L178 344Z', 'c') + shape('M334 268H270V356L334 344Z', 'c') + line('M256 190V376M178 226H334', 'lk')],

  // ---- rare
  PhaseBoots: [2, () => `<g transform="translate(-52 0)" opacity=".5">${shape(BOOT, 'd')}</g>` + shape(BOOT, 'w', 'transform="translate(14 0)"') + shape('M198 336H408V372H198Z', 'c') + shape('M262 206C214 206 158 182 128 126C124 182 134 214 162 236C150 236 142 234 134 230C146 268 196 282 262 262Z', 'c') + line('M250 234C214 234 186 224 164 204', 'lw')],
  HeartReactor: [2, () => shape(HEART, 'c') + circle(256, 238, 62, 'k') + circle(256, 238, 46, 'w') + circle(256, 238, 24, 'g') + ring(6).map(a => `<g transform="rotate(${a} 256 238)">${line('M256 194v-12', 'lw')}</g>`).join('') + line('M176 212C178 194 188 186 200 184', 'lw')],
  OverclockChip: [2, () => ring(4).map(a => turn(a, [200, 237, 275, 312].map(x => shape(`M${x - 9} 108h18v52h-18Z`, 'c')).join(''))).join('') + shape('M158 158H330L354 182V354H158Z', 'w') + circle(256, 256, 68, 'k') + shape('M256 256V200A56 56 0 1 1 207 284Z', 'g') + line('M256 256V206M256 256L292 236', 'lw')],
  RazorFan: [2, () => ring(6).map((a, i) => turn(a, shape('M244 232C216 190 236 134 306 108C292 150 302 186 278 226Z', i % 2 ? 'c' : 'w'))).join('') + circle(256, 256, 40, 'w') + circle(256, 256, 17, 'k')],
  BulwarkShield: [2, () => shape('M256 104L376 144V254C376 326 322 378 256 410C190 378 136 326 136 254V144Z', 'w') + shape('M256 142L344 170V254C344 306 304 344 256 370Z', 'c') + shape('M256 142L168 170V254C168 306 208 344 256 370Z', 'd') + poly([[256, 190], [292, 256], [256, 322], [220, 256]], 'w')],

  // ---- epic
  VampireSignet: [3, () => shape('M256 210A92 92 0 1 0 257 210ZM256 246A56 56 0 1 1 255 246Z', 'w', 'fill-rule="evenodd"') + mirror(shape('M250 176C220 132 172 124 112 138C140 156 146 178 142 210C166 198 184 202 194 224C210 208 232 208 250 222Z', 'c')) + poly([[256, 122], [294, 170], [256, 238], [218, 170]], 'w') + poly([[256, 146], [276, 172], [256, 210], [236, 172]], 'g')],
  StormGauntlets: [3, () => shape('M188 306H324V398H188Z', 'c') + shape('M170 208C170 190 176 180 190 180V168C190 144 226 144 226 168C226 140 264 140 264 166C264 142 302 144 302 170C302 152 336 154 336 180V262C336 296 324 310 312 318H200C184 304 170 284 170 262Z', 'w') + line('M226 170V222M264 168V222M302 172V222', 'lk') + shape('M164 226H262C284 226 284 262 262 262H214', 'c') + line('M206 336H306M206 366H306', 'lw') + bolt(378, 176, .95, 'g') + bolt(132, 330, .8, 'g')],
  ChronoLens: [3, () => circle(256, 256, 138, 'w') + circle(256, 256, 106, 'k') + ring(12).map(a => turn(a, line('M256 164v16', 'l'))).join('') + shape('M204 188H308V202C308 236 272 244 272 256C272 268 308 276 308 310V324H204V310C204 276 240 268 240 256C240 244 204 236 204 202Z', 'w') + shape('M222 206H290C286 228 262 236 256 250C250 236 226 228 222 206Z', 'g') + shape('M216 314C222 288 250 288 256 276C262 288 290 288 296 314Z', 'g') + shape('M236 100h40v24h-40Z', 'c')],
  TitanCore: [3, () => ring(6).map((a, i) => turn(a, poly([[196, 112], [316, 112], [288, 170], [224, 170]], i % 2 ? 'c' : 'w'))).join('') + poly([[256, 176], [326, 216], [326, 296], [256, 336], [186, 296], [186, 216]], 'd') + poly([[256, 206], [300, 231], [300, 281], [256, 306], [212, 281], [212, 231]], 'g') + poly([[256, 226], [282, 241], [256, 256], [230, 241]], 'gw')],
  GhostCloak: [3, () => shape('M256 100C330 118 362 184 364 262L386 392L344 366L318 404L286 372L256 410L226 372L194 404L168 366L126 392L148 262C150 184 182 118 256 100Z', 'c') + shape('M256 138C306 154 324 200 318 262C300 292 280 304 256 308C232 304 212 292 194 262C188 200 206 154 256 138Z', 'k') + mirror(poly([[206, 218], [246, 238], [240, 256], [214, 246]], 'gw')) + line('M186 316L176 356M326 316L336 356M256 334V382', 'lw')],

  // ---- legendary
  PhoenixHeart: [4, () => mirror(shape('M238 262C190 262 120 226 96 130C128 154 152 158 170 154C162 132 160 118 164 100C190 154 226 186 240 214Z', 'c') + shape('M236 300C200 300 160 286 134 250C172 262 206 256 240 246Z', 'w')) + shape('M256 104C282 150 316 190 316 258C316 300 292 322 280 340L300 400L256 372L212 400L232 340C220 322 196 300 196 258C196 190 230 150 256 104Z', 'w') + shape('M256 176C272 208 292 232 292 264C292 294 274 310 256 318C238 310 220 294 220 264C220 232 240 208 256 176Z', 'g') + shape('M256 236C266 254 272 262 272 276C272 290 264 298 256 300C248 298 240 290 240 276C240 262 246 254 256 236Z', 'gw')],
  AlleyAegis: [4, () => shape('M256 96L300 126L378 128L372 262C366 330 320 376 256 412C192 376 146 330 140 262L134 128L212 126Z', 'w') + shape('M256 138L290 160L346 162L340 260C334 310 300 346 256 372C212 346 178 310 172 260L166 162L222 160Z', 'd') + line('M256 144V366M170 250H342') + shape('M222 226V200A34 34 0 0 1 290 200V226H272V202A16 16 0 0 0 240 202V226Z', 'w') + shape('M202 224H310V310H202Z', 'c') + circle(256, 256, 14, 'k') + poly([[249, 260], [263, 260], [270, 292], [242, 292]], 'k')],
  InfinityKey: [4, () => turn(45, shape('M242 200h28v214h-28Z', 'w') + shape('M270 340h48v24h-48ZM270 380h34v26h-34Z', 'w') + shape('M226 226h60v24h-60Z', 'c') + `<path d="M256 162C228 116 154 112 154 162C154 212 228 208 256 162C284 116 358 112 358 162C358 212 284 208 256 162Z" fill="none" stroke="${INK}" stroke-width="48"/><path d="M256 162C228 116 154 112 154 162C154 212 228 208 256 162C284 116 358 112 358 162C358 212 284 208 256 162Z" fill="none" stroke="var(--c)" stroke-width="29"/><path d="M256 162C228 116 154 112 154 162C154 212 228 208 256 162C284 116 358 112 358 162C358 212 284 208 256 162Z" fill="none" stroke="var(--hi)" stroke-width="8"/>`)],
  CrimsonReaver: [4, () => turn(28, shape('M244 122h24v300h-24Z', 'w') + shape('M236 250h40v20h-40ZM236 320h40v20h-40Z', 'c') + shape('M280 164C220 96 130 116 78 226C140 176 196 182 246 216L280 206Z', 'r') + shape('M262 152C206 116 148 136 104 194C158 160 212 164 262 190Z', 'w') + poly([[256, 134], [294, 174], [256, 214], [218, 174]], 'c') + poly([[294, 158], [352, 150], [300, 194]], 'r'))],
  AlleyCrown: [4, () => shape('M130 330L108 172L188 246L256 118L324 246L404 172L382 330Z', 'c') + shape('M256 166L292 238L256 304L220 238Z', 'w') + poly([[256, 194], [274, 238], [256, 274], [238, 238]], 'r') + mirror(circle(108, 168, 17, 'w') + poly([[166, 256], [186, 290], [166, 318], [148, 290]], 'w')) + circle(256, 112, 19, 'w') + shape('M130 334H382V384H130Z', 'w') + [180, 256, 332].map(x => poly([[x, 342], [x + 18, 359], [x, 376], [x - 18, 359]], 'c')).join('')],
};

// The badge behind the symbol gets more elaborate with the rarity.
function badge(r) {
  const cut = (m, c) => [[m + c, m], [512 - m - c, m], [512 - m, m + c], [512 - m, 512 - m - c], [512 - m - c, 512 - m], [m + c, 512 - m], [m, 512 - m - c], [m, m + c]];
  let s = '';
  const spike = (half, tip, base) => [[256 - half, base], [256, tip], [256 + half, base]];
  if (r === 2) s += [90, 270].map(a => turn(a, poly(spike(74, 14, 60), 'bo'))).join('');
  if (r >= 3) s += ring(4).map(a => turn(a, poly(spike(r === 4 ? 96 : 80, 6, 60), 'bo'))).join('');
  if (r === 4) s += ring(4).map(a => turn(a + 45, poly(spike(46, -10, 60), 'bo'))).join('');
  s += poly(cut(44, 62), 'bo') + poly(cut(62, 58), 'bi') + poly(cut(76, 54), 'bg');
  if (r === 1 || r === 2) s += ring(4).map(a => turn(a + 45, line('M232 28H280', 'bt'))).join('');
  if (r >= 3) s += ring(4).map(a => turn(a, poly([[256, 22], [272, 42], [256, 62], [240, 42]], 'bd'))).join('');
  return s;
}

function svg(id) {
  const [r, draw] = ICONS[id], { hi, c, d } = RARITY[r], symbol = draw();
  return `<!DOCTYPE html><style>html,body{margin:0;background:transparent}svg{display:block;--hi:${hi};--c:${c};--d:${d}}
path,circle{stroke-linejoin:miter}
.w{fill:url(#w);stroke:${INK};stroke-width:11}.c{fill:url(#c);stroke:${INK};stroke-width:11}.d{fill:${d};stroke:${INK};stroke-width:11}
.r{fill:#ff2f4d;stroke:${INK};stroke-width:11}.k{fill:${INK}}.g{fill:${c}}.gw{fill:${hi}}
.l,.lw,.lk,.lc{fill:none;stroke-width:11;stroke:${c}}.lw{stroke:${hi};stroke-width:8}.lk{stroke:${INK};stroke-width:9}.lc{stroke:${c};stroke-width:9}
.bo{fill:${INK};stroke:${INK};stroke-width:14}.bi{fill:url(#rim)}.bg{fill:url(#bg)}.bt{stroke:${c};stroke-width:9}.bd{fill:${c}}
</style><svg width="512" height="512" viewBox="0 0 512 512" xmlns="http://www.w3.org/2000/svg"><defs>
<linearGradient id="w" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff"/><stop offset=".5" stop-color="${hi}"/><stop offset="1" stop-color="color-mix(in srgb, ${hi} 62%, ${c})"/></linearGradient>
<linearGradient id="c" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="color-mix(in srgb, ${c} 72%, #fff)"/><stop offset=".55" stop-color="${c}"/><stop offset="1" stop-color="color-mix(in srgb, ${c} 60%, ${d})"/></linearGradient>
<linearGradient id="rim" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="${c}"/><stop offset=".5" stop-color="${d}"/><stop offset="1" stop-color="${c}"/></linearGradient>
<radialGradient id="bg"><stop offset="0" stop-color="color-mix(in srgb, ${d} 80%, ${INK})"/><stop offset="1" stop-color="#0a0d14"/></radialGradient>
<filter id="glow" x="-30%" y="-30%" width="160%" height="160%"><feMorphology operator="dilate" radius="3"/><feGaussianBlur stdDeviation="16"/><feColorMatrix type="matrix" values="0 0 0 0 ${parseInt(c.slice(1, 3), 16) / 255} 0 0 0 0 ${parseInt(c.slice(3, 5), 16) / 255} 0 0 0 0 ${parseInt(c.slice(5, 7), 16) / 255} 0 0 0 .75 0"/></filter></defs>
${badge(r)}<g filter="url(#glow)">${symbol}</g>${symbol}</svg>`;
}

const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'alleylock-icons-'));
fs.mkdirSync(OUT, { recursive: true });
const wanted = process.argv.slice(2);
const queue = Object.keys(ICONS).filter(id => !wanted.length || wanted.includes(id));

// A few browsers at a time, each with its own profile folder.
async function worker(number) {
  for (let id; (id = queue.shift());) {
    const page = path.join(temp, id + '.html');
    fs.writeFileSync(page, svg(id));
    await new Promise((done, fail) => execFile(EDGE, ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run',
      `--user-data-dir=${path.join(temp, 'profile' + number)}`, '--default-background-color=00000000', '--window-size=512,512',
      `--screenshot=${path.join(OUT, id + '.png')}`, 'file:///' + page.replace(/\\/g, '/')], error => error ? fail(error) : done()));
    console.log(id, fs.statSync(path.join(OUT, id + '.png')).size);
  }
}
Promise.all([1, 2, 3, 4].map(worker)).catch(error => { console.error(error); process.exit(1); });
