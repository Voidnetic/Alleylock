// Makes every sound effect of the game from scratch and writes them as WAV files, plus sounds.json for import_sounds.py.
//   node Tools/Sfx/make_sounds.js <output folder>
// Everything is synthesised here, so there is no licence to follow. Notes are from E minor, the key of the music.
// The set is meant to feel heavy and dark: low notes, iron, stone and sub, no bells or glass sparkle. beef() in dsp.js is the last step on every sound.
// db = how loud it is in the game. The third value of each entry says how it is played: see FSfxEntry in Source/Alleylock/Audio/SfxBank.h.
const fs = require('fs'), path = require('path');
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const D = require('./dsp.js');
const { reseed, rr, noise, pink, osc, filt, mul, drive, ad, hump, swell, sweep, mix, struck, METAL, BELL, GLASS, thump, boom, clunk, steel, slash, beef, whoosh, grains, rubble, shards, zap, crack, rumble, fire, neon, pad, hall } = D;
const N = { E1: 41.2, B1: 61.7, D2: 73.4, E2: 82.4, G2: 98, A2: 110, B2: 123.5, C3: 130.8, D3: 146.8, E3: 164.8, G3: 196, A3: 220, B3: 246.9, D4: 293.7, E4: 329.6, Fs4: 370, G4: 392, A4: 440, B4: 493.9, D5: 587.3, E5: 659.3, Fs5: 740, G5: 784, A5: 880, B5: 987.8, D6: 1174.7, E6: 1318.5, G6: 1568, B6: 1975.5 };
const bell = (f, d = 1) => struck(f, BELL(d), 1.6 * d, .002);
// Heavy iron, not cutlery: everything metal sounds at 0.4 of the pitch written in the recipe.
const ring = (f, d, dur = d * 6) => struck(f * .4, METAL(d * 6), dur);
const blade = (p, f, d) => mix([whoosh(.3, p, 700, 3600, 1.3), 1], [mul(ring(f, d, .3), hump(p, p * .6, .09)), .09]);
const riser = (end, f0, f1) => mul(osc(end + .1, sweep(f0, f1, end), 'saw'), swell(end, 2.2));

// beef: how the last step treats this one (see beef() in dsp.js); the Fighter's ultimate turns it off to stay sharp.
// name: [variations, make(i) -> sound, how it is played]
// screen: true = heard everywhere at full level. far: true = carries across the lane.
const TAU_ = Math.PI * 2;

const S = {
	// ---- Menus. No notes here or on the way into the match (title, hero select, countdown): knocks, air and thuds only.
	UiHover: [1, () => clunk(190, .01), { screen: true, db: -17, pitch: .02, gap: .06, voices: 1 }],
	UiClick: [1, () => hall(mix([clunk(165, .035), 1], [thump(240, 44, .03), .9], [crack(.003, 1500), .3]), .25, .1), { screen: true, db: -7, pitch: .03, gap: .04, voices: 2 }],
	UiBack: [1, () => hall(mix([clunk(140, .035), .9], [thump(190, 40, .035), .9, .045], [clunk(105, .04), .7, .045]), .25, .1), { screen: true, db: -7, pitch: .03, gap: .05, voices: 2 }],
	UiOpen: [1, () => hall(mix([whoosh(.32, .13, 160, 800, .8), .8], [boom(48, .11), 1, .1], [clunk(130, .06), .7, .1]), .5, .16), { screen: true, db: -6, gap: .1, voices: 1 }],
	UiToggle: [1, () => hall(mix([clunk(250, .018), .7], [clunk(150, .03), 1, .035], [thump(170, 65, .035), .7, .035]), .2, .08), { screen: true, db: -8, gap: .05, voices: 2 }],
	UiSlider: [1, () => clunk(260, .009), { screen: true, db: -15, pitch: .03, gap: .07, voices: 1 }],
	UiWarning: [1, () => hall(mix([thump(150, 46, .09), 1], [clunk(130, .05), .9], [thump(140, 42, .13), 1.1, .17], [clunk(110, .07), .9, .17]), .4, .14), { screen: true, db: -7, gap: .1, voices: 1 }],
	UiRefused: [1, () => hall(mix([clunk(120, .035), 1], [thump(120, 48, .05), .8], [clunk(95, .05), 1, .09], [thump(100, 42, .07), .9, .09]), .25, .08), { screen: true, db: -8, gap: .15, voices: 1 }],
	ShopBuy: [1, () => hall(mix([clunk(330, .03), .6], [clunk(270, .035), .6, .055], [ring(1500, .03, .2), .22, .055], [boom(50, .1), 1, .11], [clunk(120, .06), .8, .11]), .4, .13), { screen: true, db: -6, gap: .08, voices: 2 }],
	ShopSell: [1, () => hall(mix([clunk(150, .04), .9], [thump(140, 55, .06), .8], [clunk(290, .03), .6, .08], [clunk(350, .025), .45, .13]), .35, .12), { screen: true, db: -7, gap: .08, voices: 2 }],
	SkillUp: [1, () => hall(mix([mul(filt(pink(.2), 'bp', sweep(150, 900, .16), .9), swell(.16, 2)), .7], [boom(44, .2), 1.1, .16], [neon(N.E3, .3, 9), .55, .16], [neon(N.B3, .3, 8), .45, .16], [ring(900, .07, .5), .2, .16]), .8, .2), { screen: true, db: -6, gap: .1, voices: 1 }],
	AbilityReady: [1, () => hall(mix([thump(130, 58, .07), 1], [neon(N.E4, .09, 5), .45], [clunk(190, .025), .4]), .35, .13), { screen: true, db: -13, gap: .12, voices: 2 }],

	// ---- Title, hero select, start and end of the match
	TitleNeon: [1, () => { const flick = grains(1.1, 16, () => mul(zap(.05, 100, 130, 2600), ad(.001, .018)), 1); return hall(mix([flick, .7], [mul(filt(osc(1.4, 100, 'saw'), 'bp', 1200, 1), t => .22 * Math.min(1, t / .5) * Math.exp(-Math.max(0, t - .5) / .3)), .5]), .9, .25); }, { screen: true, stereo: true, db: -12, gap: 1, voices: 1 }],
	TitleThunder: [2, i => hall(mix([mul(crack(.03, 400), 1), .16], [mul(rumble(2.4, 150 + 40 * i), t => Math.min(1, t / .06) * Math.exp(-t / .75)), 1, .02]), 1.6, .3, 1800), { screen: true, stereo: true, db: -12, pitch: .06, gap: .5, voices: 2 }],
	// The rings of the lock turn for 0.55 s, then it clicks and flies open (UTitleScreen: ClickAt).
	TitleEnter: [1, () => hall(mix(...Array.from({ length: 9 }, (_, i) => [mix([clunk(210, .014), .7], [crack(.002, 2000), .3]), .3 + .04 * i, .52 * (1 - (1 - i / 9) ** 1.5)]), [clunk(120, .09), .9, .55], [boom(40, .24), 1, .55], [thump(170, 46, .16), 1.1, .55], [crack(.012, 1200), .5, .55], [whoosh(1.05, .62, 220, 2600, .8), 1.1, .6], [mul(rumble(1.3, 120), hump(.45, .3, .35)), .5, .6]), 1.2, .28), { screen: true, stereo: true, db: -4, keep: true, gap: 1, voices: 1, duck: .6, hold: 1.2 }],
	HeroSelectOpen: [1, () => hall(mix(...[0, 1, 2, 3].map(i => [mix([whoosh(.32, .17, 500, 2600), .8], [clunk(150, .04), .9, .19], [thump(180, 62, .045), .7, .19]), .8, .08 * i])), .6, .2), { screen: true, stereo: true, db: -8, keep: true, gap: 1, voices: 1 }],
	HeroLockIn: [1, () => hall(mix([boom(42, 0.2), 1], [clunk(170, .06), .9], [clunk(120, .08), .8, .06], [steel(.4, .06, .6), .25], [thump(180, 42, .08), .9], [crack(.005, 1500), .5]), .9, .24), { screen: true, stereo: true, db: -5, gap: .1, voices: 2 }],
	// The logo starts large and hits 0.12 s after it appears (DrawMatchIntro: HitAge).
	LogoSlam: [1, () => hall(mix([mul(filt(pink(.16), 'bp', sweep(300, 3000, .12), 1), swell(.12, 2)), .8], [thump(150, 38, .3), 1.4, .12], [crack(.02, 600), .5, .12], [boom(34, .45), 1.2, .12], [clunk(90, .12), .8, .12], [mul(rumble(1.6, 130), t => Math.exp(-t / .45)), .8, .12]), 1.6, .3), { screen: true, stereo: true, db: -3, keep: true, gap: 1, voices: 1, duck: .5, hold: 1 }],
	CountdownTick: [1, () => hall(mix([boom(46, .11), 1], [clunk(140, .06), .9], [thump(200, 60, .07), .8]), .6, .2), { screen: true, stereo: true, db: -6, gap: .4, voices: 1 }],
	CountdownFight: [1, () => hall(mix([boom(36, .35), 1.2], [clunk(110, .1), .8], [thump(170, 42, .2), 1.3], [crack(.015, 900), .5], [mul(rumble(1, 130), t => Math.exp(-t / .3)), .7], [whoosh(.7, .12, 600, 4000, .8), .8]), 1.1, .26), { screen: true, stereo: true, db: -4, gap: 1, voices: 1, duck: .6, hold: .6 }],
	WaveSpawn: [1, () => hall(mix([pad([N.E3, N.B3], .8, .12, .5, 900), .6], [pad([N.E4], .7, .1, .45, 1300), .25, .16], [thump(90, 50, .12), .4]), 1.2, .3), { screen: true, db: -12, gap: 5, voices: 1 }],
	LevelUp: [1, () => hall(mix([neon(N.E4, .1, 7), .5], [neon(N.G4, .1, 7), .5, .07], [neon(N.B4, .12, 7), .5, .14], [neon(N.E5, .4, 7), .6, .21], [boom(41, .3), 1.1, .21], [ring(800, .1, .7), .2, .21], [whoosh(.6, .22, 180, 1500), .4]), 1.2, .28), { screen: true, stereo: true, db: -6, gap: .3, voices: 1 }],
	GoldGain: [2, i => mix([clunk(420 + 50 * i, .02), .7], [clunk(330 + 40 * i, .025), .6, .05], [ring(2100 + 200 * i, .02, .12), .15, .05]), { screen: true, db: -15, pitch: .05, gap: .12, voices: 2 }],
	HeroSlain: [1, () => hall(mix([boom(38, 0.3), 0.9], [thump(140, 45, .2), 1], [ring(1500, .1, .7), .35], [neon(N.E3, .35, 9), .5], [neon(N.G4, .12, 8), .45, .1], [neon(N.B4, .12, 8), .45, .2], [neon(N.E5, .4, 8), .5, .3]), 1.1, .27), { screen: true, stereo: true, db: -6, gap: .5, voices: 1, duck: .7, hold: .8 }],
	PlayerDeath: [1, () => hall(mix([thump(110, 36, .35), 1.2], [bell(N.E3, 1.4), .6], [bell(N.E3 * 1.006, 1.4), .4], [neon(N.B3, .25, 5), .35, .15], [neon(N.G3, .3, 5), .35, .4], [neon(N.E3, .6, 5), .45, .65]), 1.6, .32, 2600), { screen: true, stereo: true, db: -6, gap: .5, voices: 1, duck: .6, hold: 1.4 }],
	// The diamond lands, then breaks after 0.28 s (UTowerAnnouncement: CrackAt).
	TowerFallen: [1, () => hall(mix([thump(150, 60, .08), .8], [ring(1250, .06, .3), .25], [crack(.008, 1800), .45, .28], [shards(.7, 26, 2200, 6500), .24, .28], [thump(120, 45, .15), .9, .28], [neon(N.E4, .3, 8), .45, .3], [neon(N.B4, .35, 8), .45, .38], [neon(N.E5, .5, 7), .45, .46]), 1.3, .28), { screen: true, stereo: true, db: -5, keep: true, gap: 2.7, voices: 1, duck: .6, hold: 1.4 }],
	TowerLost: [1, () => hall(mix([thump(130, 50, .1), .9], [ring(900, .06, .3), .25], [crack(.008, 1500), .45, .28], [shards(.7, 22, 1600, 4800), .24, .28], [thump(95, 38, .22), 1.1, .28], [neon(N.B3, .3, 6), .45, .3], [neon(N.G3, .35, 6), .45, .42], [neon(N.E3, .6, 6), .55, .54]), 1.4, .3, 3000), { screen: true, stereo: true, db: -5, keep: true, gap: 2.7, voices: 1, duck: .6, hold: 1.4 }],
	Victory: [1, () => hall(mix([thump(150, 40, .3), 1.2], [crack(.02, 800), .35], [neon(N.E3, .9, 9), .5], [neon(N.G4, .2, 8), .4], [neon(N.B4, .2, 8), .4, .16], [neon(N.D5, .2, 8), .4, .32], [neon(N.E5, 1, 8), .55, .48], [neon(N.B4, 1, 7), .35, .48], [neon(N.Fs5, 1, 5), .35, .48], [boom(36, .5), 1.1, .48], [ring(700, .2, 1.4), .15, .48], [shards(1.2, 22, 3500, 8000), .07, .5], [pad([N.E3, N.B3, N.E4, N.Fs4], 2.4, .3, 1.4, 1700), .28, .45]), 1.8, .3), { screen: true, stereo: true, db: -3, gap: 2, voices: 1, duck: .4, hold: 2.6 }],
	Defeat: [1, () => hall(mix([thump(100, 34, .5), 1.1], [neon(N.B3, .4, 5), .45, .02], [neon(N.A3, .4, 5), .45, .35], [neon(N.G3, .45, 5), .45, .7], [neon(N.E3, 1.1, 5), .6, 1.05], [bell(N.E3, 1.7), .35, 1.05], [pad([N.E2, N.B2, N.G3], 2.6, .9, 1.4, 800), .4, .4]), 2, .34, 2400), { screen: true, stereo: true, db: -4, gap: 2, voices: 1, duck: .4, hold: 2.8 }],

	// ---- Basic attacks and hits
	SwingBlade: [3, i => blade(.075, 2300 + 260 * i, .05), { db: -9, pitch: .06, gap: .05, voices: 4 }],
	SwingHeavy: [2, i => mix([whoosh(.38, .1, 260, 1300 + 200 * i, 1), 1], [whoosh(.3, .1, 120, 420), .8]), { db: -8, pitch: .06, gap: .05, voices: 3 }],
	SwingMagic: [2, i => hall(mix([mul(zap(.16, 200, 700, 3400), ad(.004, .04)), .35], [mul(osc(.25, sweep(560 + 70 * i, 120, .12), 'tri'), ad(.003, .05)), .6], [whoosh(.25, .05, 900, 3000), .5]), .35, .15), { db: -10, pitch: .06, gap: .05, voices: 3 }],
	HitBlade: [3, i => mix([boom(62, 0.06), 0.6], [crack(.006, 1500), .45], [thump(210 - 15 * i, 75, .045), 1], [ring(1900 + 330 * i, .025, .2), .22], [mul(filt(noise(.12), 'bp', 900 + 200 * i, 1), ad(.001, .022)), .8]), { db: -7, pitch: .06, gap: .05, voices: 4 }],
	HitHeavy: [2, i => mix([boom(48, 0.1), 0.7], [crack(.008, 900), .4], [thump(170 - 15 * i, 52, .085), 1.3], [mul(filt(noise(.2), 'bp', 480 + 90 * i, .9), ad(.001, .035)), 1]), { db: -6, pitch: .06, gap: .05, voices: 3 }],
	HitMagic: [2, i => hall(mix([boom(58, 0.07), 0.7], [mul(zap(.18, 90, 380, 2900), ad(.001, .04)), .6], [thump(260, 110, .035), .7], [struck(520 + 80 * i, GLASS(.7), .2), .2]), .3, .12), { db: -8, pitch: .06, gap: .05, voices: 3 }],
	HitStone: [3, i => mix([rubble(.28, 7, 320, 1300), .55], [struck(270 + 40 * i, D.STONE, .25), 1], [thump(150, 65, .05), .9], [crack(.004, 1600), .3]), { db: -9, pitch: .06, gap: .07, voices: 3 }],

	// ---- Fighter
	LungeDash: [1, () => mix([boom(46, 0.1), 0.6, 0.05], [whoosh(.42, .13, 350, 2400, .9), 1.1], [mul(ring(1900, .1, .4), hump(.14, .08, .12)), .08], [thump(120, 60, .05), .5]), { db: -6, pitch: .04, voices: 2 }],
	LungeHit: [1, () => hall(mix([boom(44, 0.17), 1], [crack(.009, 1200), .5], [thump(190, 52, .1), 1.2], [ring(1500, .06, .5), .3], [ring(2300, .05, .4), .2, .012], [whoosh(.25, .03, 900, 3500), .6]), .5, .15), { db: -4, pitch: .04, voices: 2 }],
	CleaveWindup: [1, () => mix([mul(filt(pink(.58), 'bp', sweep(90, 560, .55), 1), swell(.54, 1.8)), 1], [riser(.54, 41, 82), .1]), { db: -11, keep: true, voices: 2 }],
	CleaveHit: [1, () => hall(mix([boom(42, 0.19), 1.1], [whoosh(.45, .05, 700, 3400, .9), 1.1], [mul(ring(1700, .12, .5), ad(.01, .12)), .14], [thump(180, 48, .11), 1.2], [crack(.006, 1000), .4]), .5, .15), { db: -4, pitch: .04, voices: 2 }],
	BattleCry: [1, () => { const v = t => 118 * (1 + .28 * Math.min(1, t / .12)) * (1 - .18 * Math.max(0, t - .35)) * (1 + .012 * Math.sin(38 * t)); const src = mix([osc(.75, v, 'saw'), .7], [osc(.75, t => v(t) * .5, 'saw'), .5], [noise(.75), .22]); const e = t => Math.min(1, t / .06) * Math.exp(-Math.max(0, t - .3) / .13);
		return hall(mix([boom(40, 0.2), 0.9], [mul(drive(mix([filt(src, 'bp', 620, 3), 1], [filt(src, 'bp', 1150, 4), .8], [filt(src, 'bp', 2600, 4), .35]), 3), e), .55], [pad([N.E3, N.B3], .8, .05, .5, 1900), .35], [thump(130, 45, .15), .9], [ring(1300, .1, .7), .14, .05]), .9, .25); }, { db: -4, voices: 1 }],
	DecimateVanish: [1, () => hall(mix([mul(filt(noise(.34), 'bp', sweep(1500, 7500, .28), 2.2), swell(.27, 1.6, .02)), .9], [mul(steel(.34, 1), swell(.27, 1.4, .03)), .5], [slash(.4, .035, 8500, 1500), 1.2, .25], [steel(.6, .13), .5, .27], [thump(150, 55, .04), .3, .27]), .6, .16, 7000), { db: -5, voices: 1, duck: .55, hold: 2.2, beef: { gain: 0, knock: 0, top: 15000, sat: 1.4 } }],
	DecimateSlash: [4, i => slash(.2 + .02 * (i % 3), .02, ...(i & 1 ? [8200 - 500 * i, 2200] : [2200, 7600 + 500 * i]), .9 + .08 * i), { db: -10, pitch: .09, gap: .04, voices: 4, beef: { gain: 0, knock: 0, top: 15000, sat: 1.4 } }],
	DecimateFinish: [1, () => hall(mix([slash(.5, .03, 2000, 9000), 1.2], [slash(.7, .04, 9500, 1100, .8), 1.3, .055], [crack(.012, 2500), .5, .08], [steel(1.1, .28), .55, .08], [mul(filt(noise(.9), 'bp', sweep(7000, 700, .7), 1.2), ad(.02, .2)), .7, .1], [thump(150, 48, .09), .45, .08]), 1.1, .22, 7000), { far: true, db: -3, voices: 1, duck: .5, hold: .7, beef: { gain: 0, knock: 0, top: 15000, sat: 1.4 } }],

	// ---- Assassin
	ShadowDash: [1, () => hall(mix([boom(46, 0.09), 0.6, 0.05], [whoosh(.38, .11, 500, 3000, 1), 1], [mul(filt(pink(.5), 'lp', 420), hump(.13, .09, .16)), .8]), .5, .2), { db: -7, pitch: .04, voices: 2 }],
	ShadowHit: [1, () => hall(mix([boom(46, 0.14), 1], [blade(.02, 2500, .1), .6], [crack(.007, 1600), .5], [thump(200, 58, .075), 1.1], [ring(2100, .05, .4), .3]), .45, .15), { db: -4, pitch: .04, voices: 2 }],
	VenomFlip: [1, () => mix([whoosh(.36, .15, 400, 2100, 1), 1], [grains(.2, 8, () => mul(filt(pink(.05), 'bp', rr(600, 1500), 2), ad(.004, .012)), 1), .25]), { db: -12, pitch: .04, keep: true, voices: 2 }],
	VenomHit: [1, () => hall(mix([boom(48, 0.12), 1], [blade(.02, 2700, .06), .5], [crack(.005, 1700), .4], [thump(190, 70, .05), .8], [mul(filt(noise(.6), 'bp', sweep(2400, 900, .5), 1.5), ad(.03, .14)), .5], [grains(.45, 14, () => mul(osc(.07, sweep(rr(110, 220), rr(280, 480), .05)), ad(.004, .013)), 1.2), .3, .05]), .4, .14), { db: -5, pitch: .04, voices: 2 }],
	SmokeBurst: [1, () => hall(mix([boom(42, 0.16), 1], [thump(150, 50, .07), 1], [crack(.004, 1300), .3], [mul(filt(pink(.9), 'lp', sweep(3000, 350, .5)), ad(.012, .22)), 1.5], [mul(filt(noise(.8), 'hp', 3500), ad(.03, .16)), .1]), .6, .2), { db: -6, pitch: .04, voices: 2 }],
	// The katana burns for 0.8 s before the strike (Delay).
	HellrendCharge: [1, () => { const e = swell(.79, 1.7); return hall(mix([mul(fire(.9), e), .9], [mul(rumble(.9, 110), e), .7], [riser(.79, N.E1, N.E2), .2], [riser(.79, N.B1, N.B2), .14], [mul(ring(2100, .3, .9), t => .2 * Math.exp(-t / .2) + .5 * e(t) * .4), .16]), .6, .2); }, { far: true, db: -5, keep: true, voices: 1, duck: .55, hold: 1.3 }],
	HellrendErupt: [1, () => hall(mix([boom(33, 0.42), 1.3], [crack(.02, 700), .55], [thump(150, 34, .3), 1.5], [ring(1300, .1, .7), .2], [mul(fire(1), t => ad(.02, .3)(t)), 1.5], [mul(filt(pink(.6), 'bp', sweep(350, 2400, .28), .8), hump(.2, .14, .18)), 1.2], [rubble(.5, 10), .25, .03]), 1, .22), { far: true, db: -1, voices: 1 }],
	// The flames race along the line (0.28 s), burn 2.5 s and die away in 0.5 s, like the wall (FFireWallSettings).
	HellrendBurn: [1, () => mul(fire(3.28), t => Math.min(1, t / .25) * (t < 2.78 ? 1 : Math.max(0, 1 - (t - 2.78) / .5))), { far: true, db: -10, voices: 2 }],

	// ---- Mage
	// The bolt leaves her hands after 0.33 s (Release Point).
	ArcBoltCharge: [1, () => mix([mul(zap(.36, 90, 300, 2600), swell(.33, 1.6)), .5], [mul(rumble(.36, 120), swell(.33, 1.6)), .5], [riser(.33, 55, 220), .22]), { db: -11, keep: true, voices: 2 }],
	ArcBoltLaunch: [1, () => hall(mix([boom(46, 0.13), 0.9], [mul(zap(.3, 120, 600, 3300), ad(.001, .07)), .6], [mul(osc(.35, sweep(760, 70, .16), 'saw'), ad(.002, .06)), .35], [thump(210, 70, .06), .9], [whoosh(.4, .05, 900, 3600), .7]), .5, .18), { db: -5, pitch: .04, voices: 2 }],
	ArcBoltHit: [1, () => hall(mix([boom(44, 0.16), 1], [crack(.008, 1300), .5], [mul(zap(.4, 70, 420, 2700), ad(.001, .09)), .7], [thump(180, 52, .09), 1.1], [struck(600, GLASS(1), .3), .2]), .5, .18), { db: -5, pitch: .04, voices: 2 }],
	// Builds for 0.6 s, then her hand hits the ground (Delay).
	StaticCharge: [1, () => mix([mul(zap(.63, 50, 190, 2300), swell(.59, 1.5)), .5], [riser(.59, N.E1, N.E2), .15], [mul(rumble(.63, 110), swell(.59, 1.6)), .8]), { db: -9, keep: true, voices: 2 }],
	StaticHit: [1, () => hall(mix([boom(40, 0.24), 1.1], [crack(.012, 900), .5], [mul(zap(.65, 60, 330, 2600), ad(.001, .16)), .75], [thump(170, 44, .15), 1.3]), .7, .2), { db: -3, pitch: .04, voices: 2 }],
	Blink: [1, () => hall(mix([boom(44, 0.13), 1, 0.07], [mul(osc(.3, sweep(70, 330, .1), 'tri'), hump(.07, .05, .06)), .5], [mul(filt(pink(.3), 'bp', sweep(250, 1800, .11), 1.4), hump(.08, .05, .07)), 1], [shards(.35, 10, 3000, 7000, .6), .16, .07], [thump(190, 80, .04), .7, .07]), .6, .24), { db: -6, pitch: .04, voices: 2 }],
	// One second until the grand bolt (Delay); the six small ones play on top of it.
	StormCharge: [1, () => mix([mul(rumble(1.03, 150), swell(.98, 1.2)), .8], [riser(.98, N.E1, N.E2), .1], [mul(zap(1.03, 50, 160, 2100), swell(.98, 2)), .3]), { far: true, db: -8, keep: true, voices: 1, duck: .55, hold: 1.6 }],
	StormBolt: [3, i => hall(mix([boom(48, 0.11), 0.9], [crack(.009, 1100 + 150 * i), .6], [mul(zap(.25, 90, 500, 3100), ad(.001, .05)), .5], [thump(190, 60, .06), .8]), .5, .18), { far: true, db: -7, pitch: .07, gap: .05, voices: 4 }],
	StormGrand: [1, () => hall(mix([boom(32, 0.5), 1.2], [crack(.04, 500), .7], [crack(.02, 900), .5, .08], [crack(.03, 700), .4, .17], [mul(zap(.6, 50, 300, 2500), ad(.001, .16)), .5], [thump(140, 32, .4), 1.6], [mul(rumble(2, 170), t => Math.exp(-t / .55)), .9]), 1.6, .3, 3000), { far: true, db: -1, voices: 1 }],

	// ---- Tank
	SlamWindup: [1, () => mix([whoosh(.7, .3, 130, 560, .9), 1], [mul(rumble(.7, 100), hump(.5, .25, .12)), .3]), { db: -12, keep: true, voices: 2 }],
	SlamHit: [1, () => hall(mix([boom(36, 0.28), 1.1], [thump(140, 36, .2), 1.5], [crack(.01, 600), .4], [rubble(.6, 16, 220, 1100), .5], [mul(filt(noise(.4), 'lp', 700), ad(.001, .07)), 1.1]), .6, .16), { db: -3, pitch: .04, voices: 2 }],
	RockBurst: [3, i => mix([boom(50, 0.09), 0.7], [struck(230 + 45 * i, D.STONE, .3), .9], [rubble(.3, 9, 260, 1300), .6], [thump(140, 56, .06), .8], [crack(.004, 1000), .3]), { db: -9, pitch: .08, gap: .04, voices: 4 }],
	IronSkin: [1, () => hall(mix([boom(42, 0.2), 1], [ring(420, .22, 1.3), .5], [ring(690, .16, 1), .35, .03], [thump(130, 48, .12), 1.1], [crack(.006, 1400), .3], [mul(ring(1500, .3, 1), hump(.22, .12, .2)), .16], [neon(N.E3, .3, 6), .4, .04]), .9, .22), { db: -5, voices: 1 }],
	GrappleLaunch: [1, () => mix([boom(48, 0.1), 0.8], [thump(170, 60, .07), 1], [crack(.005, 1200), .35], [whoosh(.4, .06, 400, 2000), .7], ...Array.from({ length: 9 }, (_, i) => [ring(rr(2300, 3300), .012, .08), .3 - .02 * i, .04 + .034 * i])), { db: -6, pitch: .04, voices: 2 }],
	GrappleHit: [1, () => hall(mix([boom(40, 0.18), 1.1], [ring(950, .07, .5), .55], [ring(1500, .05, .4), .4, .02], [thump(170, 48, .11), 1.3], [crack(.008, 1000), .4]), .5, .15), { db: -4, pitch: .04, voices: 2 }],
	// One second in the air (Delay), then the slam and three rings of rock, 0.4 s apart.
	QuakeWindup: [1, () => mix([whoosh(1.02, .42, 110, 480, .9), 1], [mul(rumble(1.03, 90), swell(.98, 1.4)), .7], [riser(.98, N.E1, N.E2), .14]), { far: true, db: -8, keep: true, voices: 1, duck: .55, hold: 2 }],
	QuakeSlam: [1, () => hall(mix([boom(31, 0.5), 1.2], [thump(130, 30, .42), 1.7], [crack(.02, 450), .5], [mul(filt(noise(.7), 'lp', 600), ad(.001, .11)), 1.2], [rubble(.9, 26, 170, 1000), .5], [mul(rumble(1.2, 100), ad(.01, .35)), .6]), 1.2, .22, 2600), { far: true, db: -1, voices: 1 }],
	QuakeRing: [3, i => hall(mix([boom(36, 0.24), 1], [thump(130 - 10 * i, 36, .17), 1.3], [struck(170 - 12 * i, D.STONE, .3), .9], [rubble(.6, 20, 200, 1200), .7], [crack(.009, 700), .4]), .8, .18, 3000), { far: true, db: -2, pitch: .03, gap: .1, voices: 3 }],

	// ---- Units
	ShieldHit: [2, i => hall(mix([struck(460 + 70 * i, GLASS(1.2), .35), .5], [ring(820, .04, .25), .3], [thump(210, 100, .03), .5]), .4, .15), { db: -9, pitch: .05, gap: .08, voices: 2 }],
	ShieldBreak: [1, () => hall(mix([boom(46, 0.14), 0.9], [crack(.006, 1800), .45], [shards(.6, 26, 1700, 5500), .5], [thump(180, 62, .07), .9], [ring(700, .06, .4), .25]), .6, .2), { db: -6, gap: .1, voices: 2 }],
	Stunned: [1, () => hall(mul(mix([thump(120, 45, .12), .9], [osc(.65, t => N.B3 * (1 + .035 * Math.sin(TAU_ * 9 * t))), .5], [osc(.65, t => N.E3 * (1 + .035 * Math.cos(TAU_ * 9 * t))), .5], [osc(.65, t => N.B3 * 2.01), .1]), t => ad(.008, .17)(t) * (.7 + .3 * Math.cos(TAU_ * 9 * t))), .5, .2), { db: -11, gap: .3, voices: 2 }],
	HeroDeath: [1, () => hall(mix([thump(130, 34, .3), 1.3], [mul(osc(.8, sweep(420, 60, .6), 'saw'), ad(.004, .18)), .25], [shards(.8, 20, 1500, 4500), .2, .04], [mul(filt(pink(.9), 'bp', sweep(2400, 220, .7), .9), ad(.01, .25)), .9]), 1.1, .26, 3000), { far: true, db: -4, gap: .1, voices: 2 }],
	Respawn: [1, () => hall(mix([mul(filt(pink(.8), 'bp', sweep(140, 1500, .5), 1), hump(.45, .22, .16)), .7], [neon(N.E4, .16, 6), .4, .15], [neon(N.B4, .18, 6), .4, .28], [neon(N.E5, .35, 6), .45, .42], [boom(41, .22), 1, .43], [thump(120, 60, .1), .6, .43]), 1.1, .28), { db: -5, gap: .2, voices: 2 }],
	Heal: [1, () => hall(mix([pad([N.E2, N.B2, N.E3], .9, .15, .5, 700), .7], [mul(osc(.6, sweep(70, 140, .4)), hump(.25, .15, .15)), .5], [mul(filt(pink(.7), 'bp', sweep(300, 1100, .5), .8), hump(.3, .18, .18)), .5]), .8, .22), { db: -12, gap: 1, voices: 1 }],
	MinionShot: [3, i => mix([mul(osc(.13, sweep(640 + 70 * i, 150, .07), 'tri'), ad(.002, .028)), .7], [mul(filt(noise(.1), 'bp', 1300, 1.2), ad(.001, .014)), .35]), { db: -17, pitch: .1, gap: .09, voices: 3 }],
	MinionHit: [2, i => mix([thump(300 - 30 * i, 130, .022), .8], [mul(filt(noise(.09), 'bp', 1500 + 300 * i, 1), ad(.0008, .013)), .6]), { db: -19, pitch: .1, gap: .09, voices: 2 }],
	MinionDeath: [3, i => hall(mix([mul(osc(.25, sweep(330 + 35 * i, 55, .16), 'tri'), ad(.002, .06)), .7], [struck(420 + 60 * i, GLASS(.7), .2), .25], [mul(filt(pink(.3), 'bp', sweep(1900, 350, .2), 1), ad(.004, .06)), .9]), .35, .14), { db: -12, pitch: .08, gap: .07, voices: 3 }],
	BigMinionDeath: [1, () => hall(mix([thump(150, 42, .14), 1.2], [mul(osc(.5, sweep(330, 55, .35), 'saw'), ad(.003, .11)), .3], [rubble(.5, 14, 250, 1300), .5, .02], [mul(filt(pink(.5), 'bp', sweep(1500, 220, .35), .9), ad(.005, .12)), .9]), .5, .16), { db: -7, pitch: .06, gap: .08, voices: 2 }],

	// ---- Towers and cores
	TowerShot: [2, i => hall(mix([mul(osc(.45, sweep(900 + 80 * i, 60, .2), 'saw'), ad(.001, .075)), .4], [mul(osc(.45, sweep(450, 45, .2)), ad(.001, .1)), .8], [mul(filt(noise(.2), 'hp', 2500), ad(.0008, .02)), .3], [thump(170, 55, .08), .8]), .6, .2), { far: true, db: -8, pitch: .04, gap: .08, voices: 3 }],
	TowerDestroyed: [1, () => hall(mix([crack(.03, 500), .5], [thump(120, 30, .45), 1.6], [mul(rumble(2, 140), t => Math.exp(-t / .5)), .9], [rubble(1.7, 60, 160, 1100), .7, .05], [shards(1.2, 30, 1600, 5000), .2, .06]), 1.5, .26, 2800), { far: true, db: -1, voices: 2, duck: .5, hold: 1 }],
	CoreDestroyed: [1, () => hall(mix([mul(osc(.25, sweep(100, 900, .2), 'saw'), swell(.2, 2)), .15], [crack(.05, 400), .6, .02], [thump(110, 27, .7), 1.8, .02], [mul(rumble(2.6, 150), t => Math.exp(-t / .75)), 1, .02], [rubble(2.1, 70, 150, 1000), .6, .1], [shards(1.8, 46, 1400, 5000), .25, .08], [neon(N.E2, 1, 8), .5, .02]), 2, .3, 2800), { screen: true, stereo: true, db: -1, gap: 1, voices: 1, duck: .3, hold: 1.8 }],
};

/** Every file is brought to this loudness; db above is relative to it. Short clicks end up lower (their peaks hit the ceiling), the volume makes up for that. */
const TARGET = -9;

const out = process.argv[2];
fs.mkdirSync(out, { recursive: true });
// The work is shared by a few workers. Each sound has its own random seed, so the result is the same as in one go.
const WORKERS = 4, mine = isMainThread ? -1 : workerData;
const list = [], table = [];
/** Percent of the energy below a frequency. */
const share = (x, f) => { const e = y => y.reduce((a, v) => a + v * v, 0); return Math.round(100 * e(filt(filt(x, 'lp', f), 'lp', f)) / e(x)); };
let id = 1;
for (const [index, [name, [count, build, how]]] of Object.entries(S).entries()) {
	if (index % WORKERS !== mine) { id += count; continue; }
	const files = []; let worst = -99;
	for (let i = 0; i < count; i++) {
		reseed(7919 * id++);
		const ch = D.finish(beef(build(i), how.beef), { target: TARGET, stereo: !!how.stereo, keepStart: !!how.keep });
		const file = count > 1 ? `S_${name}_${i + 1}` : `S_${name}`;
		D.writeWav(path.join(out, file + '.wav'), ch);
		files.push(file);
		worst = Math.max(worst, D.loudness(ch)); let best = 0, at = 0; ch[0].forEach((v, k) => { if (Math.abs(v) > best) { best = Math.abs(v); at = k; } });
		table.push([file, (ch[0].length / D.SR).toFixed(2) + 's', 'pk ' + (20 * Math.log10(D.peak(ch))).toFixed(1), 'loud ' + D.loudness(ch).toFixed(1), 'peak at ' + (at / D.SR).toFixed(3), 'low ' + share(ch[0], 90) + '% high ' + (100 - share(ch[0], 4000)) + '%']);
	}
	list.push({ index, name, files, volume: +Math.min(1, 10 ** ((TARGET + how.db - worst) / 20)).toFixed(3), pitch: how.pitch || 0, gap: how.gap || 0, voices: how.voices || 0, reach: how.screen ? 'SCREEN' : how.far ? 'FAR' : 'NEAR', duck: how.duck || 1, hold: how.hold || 0 });
}
if (!isMainThread) parentPort.postMessage({ list, table });
else Promise.all(Array.from({ length: WORKERS }, (_, w) => new Promise((done, fail) => new Worker(__filename, { argv: [out], workerData: w }).on('message', done).on('error', fail)))).then(parts => {
	const all = parts.flatMap(p => p.list).sort((a, b) => a.index - b.index).map(({ index, ...row }) => row);
	fs.writeFileSync(path.join(out, 'sounds.json'), JSON.stringify(all, null, 1));
	console.log(parts.flatMap(p => p.table).sort((a, b) => a[0] < b[0] ? -1 : 1).map(r => r.join('  ')).join('\n'));
});
