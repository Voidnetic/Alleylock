# Demo-day presentation

- `Alleylock.html`: the slide deck. Open it in Chrome or Edge. Arrow keys or a click move between slides; **F** is fullscreen. On a phone, hold it sideways and swipe or tap the sides.
- `SCRIPT.md`: who says what on each slide, the demo steps, and likely questions.

It's one self-contained HTML file: the logo and hero portraits are stored once in the `IMG` list near the bottom (as base64 WebP), and the heading font (Oxanium, the hero select font, SIL Open Font License) is embedded in the `@font-face` rule. Every slide is laid out on a fixed 1600x900 stage (`#stage`) that scales to fit the screen, so the layout looks the same on a laptop and a projector.

## The slides

1. Title: logo, the four heroes, Hassan vs Rayyan
2. The idea: why a one-lane MOBA, and the goal
3. How a match works: lobby → hero select → lane → victory, plus the numbers
4. Who built what
5. How we built it: timeline from the git history, commit and code counts
6. How we worked: C++ vs Blueprints, folder ownership, Git, UML, testing
7. *(optional)* "From the alley": screenshots, see below
8. Live demo 1: Champion Select
9. The heroes: role, passive and ultimate of each
10. The class tree and the four passives
11. Design patterns, one column each
12. Live demo 2: Fight!
13. OOP checklist, GG, questions

Text is sized to be read from the back of a classroom (body text 21 to 27 px on the 1600x900 stage). Keep it that big if you add anything: shorten the wording instead of shrinking the font.

## Things Rayyan may want to change

**Background.** The background is drawn in code to look like the map at night: moon, pagoda, houses, torii gate, cherry trees, stone lanterns and the lane wall. It's in the `<script>` near the bottom, in the section `// ---------- background: a night garden from the map ----------`:
- `buildScene()` draws the still parts once;
- `frame()` animates the moon glow, mist, lantern flames, floating lanterns and petals.

To use a real picture of `garden_lane`, put it in `img/` and draw it in `buildScene()` instead of the hills and buildings, keeping the animated parts on top.

**Screenshots.** Put up to four images in `img/shots/`, named `lobby`, `hero-select`, `fight` and `victory` (.png or .jpg). The screenshot slide shows whichever ones exist, and is skipped when there are none.

**Hero colours and art.** The portraits are 560 px WebP copies of `Assets/icons/*.png` and `Assets/UI/alleylock logo.png`, stored in the `IMG` list; an `<img data-img="tank">` shows one. The hero colours (Tank teal, Fighter blue, Mage violet, Assassin red) match the hero select cards; they're set per hero with `--c:` in the HTML.

**Effects.** These live in the `// ---------- petals in front of the slides, gusts and bursts ----------` section and the CSS above it (`#slash`, `.kanji`, `@keyframes cut`, `shine`):
- falling petals in front of and behind the slides;
- a gust of petals and a sword slash on each slide change;
- a petal burst on click;
- demo titles cut in by a blade;
- faint kanji behind some slides.

Petals are drawn from pre-rendered sprites. Don't use `ctx.filter` blur per frame: it dropped the deck to 3 fps.
