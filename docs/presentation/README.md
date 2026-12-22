# Demo-day presentation

- `Alleylock.html`: the slide deck. Open it in Chrome or Edge. Arrow keys or a click move between slides; **F** is fullscreen.
- `SCRIPT.md`: who says what on each slide, the demo steps, and likely questions.

It's one HTML file with no build step. Images are in `img/`, and the heading font (Oxanium, the hero select font) is in `fonts/`.

## The slides

1. Title: logo, the four heroes, Hassan vs Rayyan
2. The game and who built what
3. *(optional)* "From the alley": screenshots, see below
4. Live demo 1: Champion Select
5. How it's built: class tree and the four passives
6. Design patterns, one column each
7. Live demo 2: Fight!
8. OOP checklist, GG, questions

## Things Rayyan may want to change

**Background.** The background is drawn in code to look like the map at night: moon, pagoda, houses, torii gate, cherry trees, stone lanterns and the lane wall. It's in the `<script>` near the bottom, in the section `// ---------- background: a night garden from the map ----------`:
- `buildScene()` draws the still parts once;
- `frame()` animates the moon glow, mist, lantern flames, floating lanterns and petals.

To use a real picture of `garden_lane`, put it in `img/` and draw it in `buildScene()` instead of the hills and buildings, keeping the animated parts on top.

**Screenshots.** Put up to four images in `img/shots/`, named `lobby`, `hero-select`, `fight` and `victory` (.png or .jpg). The screenshot slide shows whichever ones exist, and is skipped when there are none.

**Hero colours and art.** The portraits in `img/` are web-sized copies of `Assets/icons/*.png` and `Assets/UI/alleylock logo.png`. The hero colours (Tank teal, Fighter blue, Mage violet, Assassin red) match the hero select cards; they're set per hero with `--c:` in the HTML.

**Effects.** These live in the `// ---------- petals in front of the slides, gusts and bursts ----------` section and the CSS above it (`#slash`, `.kanji`, `@keyframes cut`, `shine`):
- falling petals in front of and behind the slides;
- a gust of petals and a sword slash on each slide change;
- a petal burst on click;
- demo titles cut in by a blade;
- faint kanji behind some slides.

Petals are drawn from pre-rendered sprites. Don't use `ctx.filter` blur per frame: it dropped the deck to 3 fps.
