<p align="center">
  <img src="assets/banner.png" alt="Modmee Character Editor" width="860">
</p>

<p align="center">
  <a href="https://github.com/Modmee/modmee-character-editor/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/Modmee/modmee-character-editor?style=for-the-badge&color=8df3d6&labelColor=0b0c0e"></a>
  <a href="https://github.com/Modmee/modmee-character-editor/releases"><img alt="Downloads" src="https://img.shields.io/github/downloads/Modmee/modmee-character-editor/total?style=for-the-badge&color=ff96d6&labelColor=0b0c0e"></a>
  <img alt="Game version" src="https://img.shields.io/badge/GTA%20VI-1.0.2.1-8df3d6?style=for-the-badge&labelColor=0b0c0e">
  <img alt="Needs VISE" src="https://img.shields.io/badge/needs-VISE-ff96d6?style=for-the-badge&labelColor=0b0c0e">
  <a href="LICENSE"><img alt="Licence" src="https://img.shields.io/badge/licence-GPL--3.0-8df3d6?style=for-the-badge&labelColor=0b0c0e"></a>
</p>

<p align="center">
  <b>An in-game character editor for GTA VI.</b><br>
  Press <kbd>F5</kbd> (on a controller: hold <kbd>RB</kbd>, then press D-pad <kbd>Right</kbd>) and reshape the character you play:<br>
  body sliders with the game's own names, size, bounce, clothes fit, skin tone, the game's own hair,<br>
  makeup, tattoos, clothes and jewellery, or the whole look of another adult of the game. People of the world too.
</p>

<p align="center">
  <a href="#install">Install</a> ·
  <a href="#what-it-does">Features</a> ·
  <a href="#the-f5-panel">The F5 panel</a> ·
  <a href="#with-a-controller">Controller</a> ·
  <a href="#settings">Settings</a> ·
  <a href="#found-a-bug">Report a bug</a> ·
  <a href="#build-from-source">Build</a> ·
  <a href="#licence-and-credits">Credits</a>
</p>

## New in 0.32.0

Built on 0.31.1 (0.31.2 to 0.31.5 are not part of it).

- **Sharp card pictures:** after the first frame, the picture is checked frame by frame and written only once it has stopped changing and stopped getting sharper (or, after `picture_settle` seconds, the sharpest frame seen). Soft pictures, taken while textures and the upscaler were still settling, should no longer be written.
- **More time between pictures:** the camera rests longer on the copies before each picture (`picture_wait`), your view stays live longer between two picture moments (`picture_gap`), pieces wait longer to be confirmed worn, and at most 2 copies share one picture (`picture_group`), so the camera is closer.
- **The "Taking card pictures" bar** now sits in the middle of the screen (`picture_bar_y`).
- New `modmee.ini` settings: `picture_settle=0.6`, `picture_wait=0.45`, `picture_gap=0.8`, `picture_group=2`, `picture_bar_y=0.5`. Set `picture_settle=0` and `picture_wait=0.12` for the 0.31.1 way.
- The log shows what the settle did: `settle: calm, N frames in N ms, sharpness A -> B`.
- Trade-off: a full bake takes longer than in 0.31.1.

## New in 0.31.1

- **Fixed:** the character no longer flickers while card pictures are taken. One frame from the picture camera could show for a moment after each picture; the view now holds until the camera is really back.
- **Known limit:** while you are idle and a long batch of pictures runs, the view can stand still for a few seconds. Any key, mouse move or controller button brings it back at once.

## New in 0.31.0

- **Your character stays in view while the card pictures are taken:** a small "Taking card pictures" line at the top instead of a still picture over the view. Any key, mouse move or controller button brings the live view back at once and pauses the pictures until you stop for 2 s; the pictures are taken in short moments between live frames.
- **Card pictures show the character:** the copies the pictures are taken of are no longer hidden by the editor (no more cards of the empty sky).
- **New:** freckles and moles per zone on the Body page ([#6](https://github.com/Modmee/modmee-character-editor/issues/6)); People's outfits on the Outfits page, a person's own clothes as one pick ([#16](https://github.com/Modmee/modmee-character-editor/issues/16)); one shared "Return to Defaults" row at the top of every category page.
- **Fixes:** Surprise me makes one whole change per press; no empty eye sockets after a look; after "Back to the original" and closing the editor the character shows already dressed; the game takes no controls from the player while the editor is open ([#15](https://github.com/Modmee/modmee-character-editor/issues/15)); the colour wheel no longer traps the keys; Lucia keeps her look when the game re-dresses her while you play Jason ([#17](https://github.com/Modmee/modmee-character-editor/issues/17)); the loader says why it did not start ([#18](https://github.com/Modmee/modmee-character-editor/issues/18)); the Outfits page names saved outfits that are hidden because they were saved on the other body, and a piece the game never takes no longer makes the look flicker ([#7](https://github.com/Modmee/modmee-character-editor/issues/7)).
- **Face shape in cutscenes:** the head, eye, ear and neck sliders now also stay on the copies the game uses in cutscenes and on the main character you are not playing, and come back by themselves after loading a save.

## New in 0.30.1

- **Import and export characters:** share a saved character, or a changed person of the world, as one text file, and bring other people's files into your game ([Import / export](#import--export)).
- **Pictures about 7x faster:** the wardrobe cards are taken six at a time, the cards on the screen first (76 ms a picture in our game, 685 ms before).
- **Fixes:** the colour wheel moves with the arrow keys; with `body_swap=1` the other body is removed after the way back and the character you play can be hurt again.

## New in 0.30.0

- **A new editor:** a Character page with picture cards, a top bar, an icon rail, and a wardrobe of picture cards taken in your game.
- **A colour wheel** for hair, beard and eyebrows: any colour, with strength and brightness.
- **Back to the original Lucia and Jason** with one row or RESET ([#14](https://github.com/Modmee/modmee-character-editor/issues/14)).
- **Hair collision follows the character's size:** long hair no longer sinks into a tall character's shoulders.
- **Fixes:** the menu shows what the character wears, no deformed Jason after closing the editor, and the character you play cannot be hurt while the editor is open.

The full list is in the [release notes](https://github.com/Modmee/modmee-character-editor/releases/latest).

> **Found a bug?** [Open an issue](https://github.com/Modmee/modmee-character-editor/issues/new) and drag your
> `modmee.log` into it. The log shows what the mod did and why, and that is usually what it takes to fix it:
> [where to find it and what to include](#found-a-bug).

<p align="center">
  <img src="assets/editor.jpg" alt="The F5 editor: the Clothes page as a grid of picture cards on the left, Jason on the right trying on a tank top" width="920">
  <br><sub>Press <kbd>F5</kbd>: the pages and their choices on the left, as picture cards, your character on the right. Rest on a piece to try it on, <kbd>Enter</kbd> keeps it, Undo takes it back. Every change shows on the character at once.</sub>
</p>

---

## What it does

| | |
|---|---|
| **The F5 editor** | <kbd>F5</kbd> opens the editor over the game, in the style of the game's own shops: the camera turns onto the character (Face, Upper body, Legs, Feet and Whole body views, its own lamps) and frames what you are choosing; the pages and their choices are in one panel on the left, as an icon rail down its edge. The Character page comes first: cards for Lucia, Jason, any person, the nearest person and your saved characters. A top bar holds Undo, Redo, RESET, WEAR and SAVE LOOK. Rest on a piece to try it on. |
| **Wardrobe** | Over 6,000 of the game's own pieces on five pages: hair, beards, eyebrows and chest hair; makeup and nails; tattoos; clothes; jewellery, hats, glasses and accessories. Shown as a grid of picture cards, three a line, with a piece's colours and styles as swatches on its card. Search by name, narrow by kind; every kind starts with a None card and a Default card (new in 0.30.0). Tattoos are grouped by the place they take. Tattoos, makeup, nails, jewellery and piercings stack: click a piece again to take it off. |
| **Body sliders, properly named** | The game's own body controls: fat and muscle per body part, chest, belly, hips, butt, legs, arms, back and neck. Each one says what it does ("Butt fat: more", "Belly muscle", "Hip width"). |
| **Skin tone and wet skin** | One slider on the page "Body" makes the skin darker or lighter, through the game's own skin shading (face, body, arms and hands together). It stays on the character in the world and is saved with the character; for a person of the world it goes onto everyone of that person. A second slider makes the skin wet. |
| **Real pictures** | New in 0.30.0: the cards show pictures taken in your game: of a piece when you try it on, and of a page's missing pieces when you rest on the page. The characters get portraits. Kept in `modmee_thumbs` next to the mod. |
| **Hair and beard colour wheel** | New in 0.30.0: any colour for hair, beard and eyebrows, with strength and brightness, on a colour wheel (mouse, keys or controller). It stays with the character and works on strand hair. |
| **Face and head** | Head, jaw, chin, cheeks, eyes, ears, teeth and neck sliders, with a random face and a reset. Jaw, chin, cheeks, nose and lips reshape the face itself (up close: at a distance the game draws a simpler head without the change). |
| **Whole looks** | Give Lucia the head, skin and body of another adult of the game. Her wardrobe, shops and missions keep working. |
| **Back to the original** | New in 0.30.0: one row puts Lucia or Jason back to how the game made them (the game's default outfit, their own head, body, size and hair colour); Undo brings your choices back. |
| **Hair collision by size** | New in 0.30.0: the shapes the game's hair pushes out of grow with the character's size, so long hair stays on the shoulders of a tall character instead of sinking in. `hair_hit=0` switches it off. |
| **The other sex on their own body** | Off by default (`body_swap=1` in `modmee.ini` turns it on): a woman's whole look on Jason, or a man's on Lucia, plays on that person's own body, so hair, nails and clothes sit as made. The game still counts you as your character (money, phone, story). Weapons stay with your own body: open the weapon wheel and it takes over with them. |
| **People of the world** | "Any person" puts an adult of the game into the editor: their body, size, another person's look and their own wardrobe. Press Save and everyone of that person in the world gets it. |
| **It sticks** | When the game dresses the character itself (shops, the wardrobe, the bed, cutscenes), your look goes into its outfit before it shows. What you pick stays on through cutscenes, missions and outfit changes, with the character's own look or another person's. Buy something in a shop or at the barber's in a kind you picked, and that becomes your pick. |
| **Every character their own** | Lucia and Jason each keep their own settings and files. Switching character in the game loads the right one. |
| **Surprise me** | One click for a random pick on every page: a hairstyle with its colours, tattoos, a whole outfit that goes together, accessories, a body part's sliders. "Surprise me: everything" (or the SURPRISE ME button at the top) makes a whole random character: another person's look, face, body, size, skin tone and clothes. One Undo takes it back. |
| **Saved characters** | Save a whole character (person, body, face) under a name and put it back on later. |
| **Outfits** | Save what the character wears (clothes, jewellery and accessories) as an outfit and put it on again later, on anyone with the same kind of body, people of the world too. Each outfit is a small file you can share. |
| **Naked switch** | One click takes the clothes off while you adjust the body, one click puts them back. |
| **Bounce** | Breast and butt bounce on springs, with softness and settling. Clothes swing along. |
| **Clothes fit** | Move the clothes outward or inward at chest, waist, hips, legs and shoulders, in centimetres. |
| **Controller** | Hold <kbd>RB</kbd>, then press D-pad <kbd>Right</kbd> to open or close the editor. The D-pad moves and changes, A picks (hold A on a slider to reset it), B closes, LB and RB change the page, the right stick turns and zooms, R3 changes the view. [Every button](#with-a-controller). |
| **Safe to install** | No game file is changed. Lucia stays Lucia until you choose something. On another game version, each part whose game code is different is switched off before it touches anything. |
| **No restart needed** | Settings are read again whenever you save them, and what you set on F5 comes back after loading a save. |

<p align="center">
  <img src="assets/skin-tone.jpg" alt="Skin tone: lighter 60 %, as the game made him, darker 40 %, darker 100 %" width="920">
  <br><sub>Skin tone, from left: lighter 60 %, as the game made him, darker 40 %, darker 100 %.</sub>
</p>

<table>
  <tr>
    <td width="50%"><img src="assets/character-page.jpg" alt="The Character page: cards for Lucia, Jason, any person, the nearest person and saved characters"><br><sub>The Character page comes first.</sub></td>
    <td width="50%"><img src="assets/colour-wheel.jpg" alt="The Hair page with the colour wheel"><br><sub>Hair colour on the colour wheel.</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="assets/back-to-the-original.jpg" alt="Someone's look with the row Back to the original Jason at the top"><br><sub>Back to the original, at the top of Someone's look.</sub></td>
    <td width="50%"><img src="assets/body-swap.jpg" alt="Jason in Alicia's whole look, on her own body, in the world"><br><sub>With <code>body_swap=1</code>: a woman's whole look on Jason, on her own body.</sub></td>
  </tr>
</table>
<p align="center"><sub>Pictures from the game's own frame (0.30.0).</sub></p>

## Needs

- **GTA VI, game version 1.0.2.1** (the version VISE supports). On any other version the mod notices
  that the game's code is different and switches the affected feature off before it touches anything.
- **[VISE](https://github.com/letilav0/VISE)** (VI Script Extender), already installed and working:
  <kbd>F4</kbd> opens its menu in the game. Checked with VISE 0.3.0 and 0.3.1.

The mod is a VISE plugin, so it goes wherever your VISE is. How you run the game does not matter to
it, as long as VISE runs there.

## Install

First install VISE itself, the way [its own page](https://github.com/letilav0/VISE#install-30-seconds)
says (its bundle comes with an installer, `Install-VISE.cmd`). Start the game once and check that
<kbd>F4</kbd> opens the VISE menu. Then:

1. Download `ModmeeCharacterEditor-<version>.zip` from the
   [latest release](https://github.com/Modmee/modmee-character-editor/releases/latest) and unpack it.
2. Find your VISE folder: the one that holds `vise_core.dll` (the VISE installer shows it as "Target
   folder"). In it is a folder called `plugins`, with `vise-menu.asi` inside. On Vodka and other forks VISE
   may be installed in the runner's `bin` folder (e.g. `vodka\bin`): use the `plugins` folder next to
   `vise_core.dll`, wherever that is.
3. Copy the zip's `plugins` folder into the VISE folder (the one with `vise_core.dll`) and let Windows
   merge it. Only `plugins` goes in: the zip's `assets` (the pictures of this page) and `source` (the code,
   for building the mod yourself) are not needed to play and go nowhere. Do not copy the whole zip into the
   game's or the runner's main folder.
4. Check: `modmee.asi` must sit directly in `plugins`, next to `vise-menu.asi`, not in `plugins\plugins`.
   The folder `modmee_core` (with `modmee_core.dll` inside) sits next to it.
5. Copy, don't symlink: VISE 0.4.0 and newer skip plugin files that are symbolic links.
6. Start the game and press <kbd>F5</kbd>, or on a controller hold <kbd>RB</kbd> and press D-pad <kbd>Right</kbd>.

Not sure where your VISE folder is? Search your PC for `vise_core.dll`: the `plugins` folder next to it
is the one you need.

The settings file `modmee.ini` and the log `modmee.log` are written into that `plugins` folder on the
first start. If nothing happens on F5:

- No `modmee.log` in `plugins` at all: the mod was not loaded. It sits in the wrong folder (see step 4),
  or it is a symbolic link (step 5). VISE's own `vise.log`, next to `vise_core.dll`, lists every plugin it
  loaded; `loaded plugin 'modmee.asi'` should be in it.
- `modmee.log` is there and says `NOT STARTED`: the line says which part of VISE is missing and which VISE
  version you have. Update VISE.
- With VISE's plugin watch on (`enable_plugin_watch = true` in `vise.ini`), versions up to 0.30.1 looked for
  their files in VISE's `plugins\.vise-hot` copy folder and wrote their log there as `modmee.<numbers>.log`,
  so F5 did nothing. Update Modmee, or set `enable_plugin_watch = false`.

**Coming from 0.19.1 or older?** Those versions were called `lucia_mandy`. Copy the new files in as
above; nothing has to be deleted by hand. The mod switches the old `lucia_mandy.asi` off, removes the
old `lucia_mandy_core` folder, and takes your settings, own choices and saved looks over under the new
names (`lucia_mandy.ini` becomes `modmee.ini`, and so on). If the old version was still installed, the
first start of the game still runs it; from the second start on it is the new one.

<details>
<summary><b>Uninstall</b></summary>

Close the game, then delete from your VISE plugins folder: every file and folder whose name starts with
`modmee` (`modmee.asi`, `modmee.ini`, `modmee.log`, the folder `modmee_core` and the rest), and
anything left that starts with `lucia_mandy` (the name of versions before 0.20.0).
That is everything: the mod changes no game file and writes nothing anywhere else. To only switch
it off, pick Lucia's own look and delete `modmee_character.txt`. If a save made with the mod on
still shows pieces of another person afterwards, load it once with the mod installed, pick Lucia's own look,
and save again.

</details>

## The F5 panel

<kbd>F5</kbd> opens the Modmee panel on the left side of the screen (on a controller: <kbd>RB</kbd> + D-pad
<kbd>Right</kbd>, see [With a controller](#with-a-controller)), in the style of the game's own
shops. While it is open the game gets no keys, and the character you play cannot be hurt.
The first page, **Character**, chooses who you edit: cards for **Lucia**, **Jason**, **Any person** (an adult of
the world, see below), **The nearest person** and your saved characters; type to search, and a click or
<kbd>Enter</kbd> switches. A curtain shows the steps while the new one is made and dressed. The pages sit in a
rail of icons down the panel's left edge (<kbd>PgUp</kbd>/<kbd>PgDn</kbd>, <kbd>LB</kbd>/<kbd>RB</kbd>, a click,
or the mouse wheel over the rail), in the order you build a character: a person, the face, the wardrobe, the
body, fit, saving. The top bar holds Undo, Redo, **RESET** (press twice: everything back to the character's own
or original look), **WEAR** (keeps the piece you are trying on) and **SAVE LOOK**. The keys for what you can do
are at the bottom right.

| Page | What is on it |
|---|---|
| **Character** | Who you edit (see above). |
| **1 Someone's look** | "Back to the original" at the top puts Lucia or Jason back to how the game made them (new in 0.30.0, see below). The look of another adult of the game, for Lucia or Jason (Jason keeps his own clothes). Type to search by name, narrow the list with the buttons (women or men, age group, skin), or press "Surprise me: just the look". "Surprise me: everything" makes a whole random character from the people the buttons show. The look that is on now is marked. If the look comes with sunglasses, a row takes them off or puts them back. **Experimental, Lucia only:** with a person's look on, the row "Head from another person" puts a second person's head (face, hair, make-up) on that body: click it, then click the person. The list then shows people of the body's skin type so that head and neck match. Click the row again to take the head off. |
| **2 Face** | Head, jaw, chin, cheeks, eyes, ears, teeth and neck, in sections (jaw, chin, cheeks, nose and lips reshape the face itself), plus "Surprise me: a random face shape" and a reset. |
| **3 Hair and beard** | Hair styles, hair colour, beards, beard colour, eyebrows and chest hair. Hair colour and beard colour are a colour wheel; eyebrows have their shapes with the same wheel above for their colour (see below). |
| **4 Makeup and nails** | Makeup and nails (they stack). |
| **5 Tattoos** | Tattoos (they stack). |
| **6 Clothes** | Tops, shirts, hoodies, jackets, dresses, trousers, shorts, skirts, swimwear, shoes, socks, gloves, bags and more. |
| **7 Jewellery and accessories** | Necklaces, watches, bracelets, rings, piercings, grills, hats, helmets, masks, glasses and headphones. |
| **8 Outfits** | Save what is worn now (the Clothes and Jewellery pages) as an outfit, put a saved one on again with <kbd>Enter</kbd>, remove one with <kbd>Del</kbd> (it asks twice and moves the file into `modmee_saved\removed`), or "Surprise me" for a random outfit. Only outfits for the kind of body you edit are listed. They are kept as `modmee_saved\outfit_1.txt` and so on. |
| **9 Body** | "Body fat" and "Muscle" for the whole body at once, body size, skin tone, wet skin, a random body and a reset. Under it one page per part: Chest, Belly and waist, Hips and butt, Legs, Arms and shoulders, Back, Neck and head. |
| **10 Fit, naked and motion** | The naked switch, bounce, clothes fit and build. |
| **11 Saved characters** | Save what is on now as a character (person, body and face together), put a saved one back on, or remove it (it asks twice and moves the file into `modmee_saved\removed`). Lucia and Jason each have their own list. |
| **More sliders** | Body controls the game has no public name for yet. Their names are guessed from the bones they moved when the list was measured, so expect some wrong ones. |
| **12 Settings** | The three look switches of the menu (a person's look, keep shop haircuts and tattoos, naked), each with a line on what it does. |

On every wardrobe page the kinds sit in a strip at the top (click one, or <kbd>Left</kbd>/<kbd>Right</kbd>), each
with how many pieces it has; a gold mark shows the kinds you picked something in. The pieces are a grid of
picture cards, three a line: one card per piece, with its colours or styles as swatches on it (up to 6, then
"+N"; click a swatch for that style). ON NOW marks what is worn, TRYING ON what you rest on, and a band says which
worn piece it replaces. The pictures are taken in your game (new in 0.30.0): when you try a piece on, and the
page's missing ones when you rest on a page for a moment, behind a curtain. They are kept in
`modmee_thumbs` (women's, men's and portraits), and the characters' cards get portraits. Every kind starts with
two cards: **None** (that kind off; not for Hairstyle, Hair colour, Beard colour and Eyebrows) and **Default**
(the game's default outfit pieces of that kind for Lucia and Jason, the person's own piece for a person of the
world); <kbd>Del</kbd> is None, <kbd>Home</kbd> is Default, and Undo takes either back. Tattoos are grouped by the
place they take ("CHEST 1"), with the one worn there named. **Rest on a piece to try it on**, as on a shop's rack:
a jacket, hoodie, dress or pair of shoes worn over it comes off while you look, <kbd>Enter</kbd> (<kbd>A</kbd>)
keeps the piece, and moving off it or closing the editor puts back what was on. Tattoos, makeup, nails,
jewellery and piercings stack: <kbd>Enter</kbd> on a piece adds it or takes it off. The search box finds a
piece by name; with no hits it lists the kinds on the page that have some. "Jason's own" (or Lucia's) puts back what the
character wore in that kind before you picked anything, and "None" takes that kind off. The page opens on
what is worn, and the panel marks it. "Surprise me" at the top of each wardrobe page picks for that page: a hairstyle with its colours (and a beard on a man), tattoos, a whole outfit (a top with trousers, shorts or a skirt, or a dress, and shoes) or accessories. Each body part page has one for its sliders.

Keys and mouse: drag a slider or use <kbd>Left</kbd>/<kbd>Right</kbd>; <kbd>Del</kbd> puts a slider
back to its start (the small mark on the bar); <kbd>Ctrl</kbd>+<kbd>Z</kbd> and
<kbd>Ctrl</kbd>+<kbd>Y</kbd> undo and redo, sliders and wardrobe picks alike (also buttons at the top); hold "Hold: before" to see the
character without your changes; <kbd>F5</kbd> or <kbd>Esc</kbd> closes.

**The colour wheel** (Hair colour, Beard colour, and above Eyebrows): any colour, with strength and brightness,
kept with the character; it works on strand hair too. Drag on the ring for the colour and on the square for
strength and brightness, or click the Default chip for the game's own colour. Keys: <kbd>Left</kbd>/<kbd>Right</kbd>
colour, <kbd>Up</kbd>/<kbd>Down</kbd> brightness, <kbd>Shift</kbd>+<kbd>Up</kbd>/<kbd>Down</kbd> strength,
<kbd>Shift</kbd>+<kbd>Left</kbd>/<kbd>Right</kbd> the page's kinds, <kbd>Home</kbd> the game's own colour. On a
controller the same, with <kbd>A</kbd> held as Shift; hold <kbd>A</kbd> for 0.6 s without moving for the game's own
colour. On Eyebrows, <kbd>Enter</kbd> on the wheel goes on to the shapes.

**Back to the original** (new in 0.30.0): the row at the top of "Someone's look", and RESET, put Lucia or Jason
back to their original: the game's default outfit (else the clothes from before Modmee changed them), their own
head, body controls, size and hair colour. Undo brings your choices back. The original is kept in
`modmee_original_lucia.txt` and `modmee_original_jason.txt`. "Lucia's own look" picked in the editor also goes
back on the Lucia you play when you close it. The view buttons at the bottom right
(Face, Upper body, Legs, Feet, Whole body) move the camera; dragging turns the character and the wheel zooms.
Resets ask twice: the first press shows "PRESS AGAIN" and says what would be lost, and after 4 seconds it lapses.

The face is shaped through the bones of the head. The game moves nose, lips and brows with its
expression system instead of bones, so those have no sliders. Head and eye size are limited to
small steps.

**No set-up needed:** the slider lists for Lucia and Jason come with the mod, so the body pages work from the first start.

### With a controller

The editor works with a controller, with nothing to set up (which controllers: see below the table).

**Open and close: hold <kbd>RB</kbd>, then press D-pad <kbd>Right</kbd>.** The same again closes it, and so
does <kbd>B</kbd>. Press them in that order: <kbd>RB</kbd> first, then <kbd>Right</kbd>. The other way round
(D-pad Right held first, then RB) belongs to the game and does not open the editor. The game window has to
be in front.

| Button | In the editor |
|---|---|
| D-pad <kbd>Up</kbd> / <kbd>Down</kbd> | Move through the rows. Hold to keep going. |
| D-pad <kbd>Left</kbd> / <kbd>Right</kbd> | On a slider: move it (hold to keep going). On a switch or a row of choices: the previous or next choice. On a wardrobe list: the previous or next kind (hair, beards, eyebrows and so on). |
| <kbd>A</kbd> | Pick the row. On a wardrobe piece you rest on: keep it (tattoos, makeup, nails, jewellery and piercings: add it or take it off). Hold <kbd>A</kbd> for half a second on a slider to put it back to its start. |
| <kbd>B</kbd> | Close the editor. With text in the search box, the first press empties the search. |
| <kbd>LB</kbd> / <kbd>RB</kbd> | The previous or next page. |
| Right stick | Left and right turn the camera around the character; up and down zoom in and out. |
| <kbd>R3</kbd> (press the right stick) | The next camera view: Face, Upper body, Legs, Feet, Whole body. |

Once you use the controller, the button hints at the bottom of the panel show controller buttons; touch the
keyboard and they show keys again.

Still on the keyboard or mouse: typing in the search box, Undo and Redo (<kbd>Ctrl</kbd>+<kbd>Z</kbd> /
<kbd>Ctrl</kbd>+<kbd>Y</kbd> or the buttons at the top), "Hold: before", the dots on the body, and deleting a
saved character or outfit (kept off the controller on purpose, so a slipped button cannot delete one).

The editor leaves <kbd>X</kbd>, <kbd>Y</kbd>, the triggers, the left stick, Start and View to the game. While
it is open, the D-pad, <kbd>A</kbd>, <kbd>B</kbd>, <kbd>LB</kbd> and <kbd>RB</kbd> work only the editor, so
your character does not act on them, when the game's input layer offers the trainer controller hold (the log
says `pad: the trainer page is there`). Without it (`pad: no trainer page` in the log), only XInput
controllers (the usual PC controllers, and pads that a driver or Steam presents as one) work the editor, and the
game gets their presses too.

**Another button combination:** set `pad_open` in `modmee.ini`, for example `pad_open=LB+RIGHT` or
`pad_open=L3+R3`: hold the first buttons, then press the last one (at least two buttons; names: A B X Y LB
RB L3 R3 UP DOWN LEFT RIGHT START VIEW). `pad_open=off` leaves only <kbd>F5</kbd>, and `pad=0` switches the
controller off in the editor. The file is read again when you save it, so no restart is needed.

**Another key:** set `editor_key` in `modmee.ini`, for example `editor_key=F11`, when <kbd>F5</kbd> is taken by
another program (new in 0.26.3). It takes <kbd>F1</kbd> to <kbd>F24</kbd> except <kbd>F4</kbd> (the trainer menu's),
`INSERT`, `HOME`, `END`, `PAUSE`, `SCROLLLOCK` or a virtual-key code such as `0x7A`. Letters, digits and the keys
the editor uses itself (arrows, <kbd>Enter</kbd>, <kbd>Esc</kbd> and so on) are not taken: <kbd>F5</kbd> stays
then, and the log says so in a line that starts with `config: editor_key=`. With another key set, <kbd>F5</kbd> no
longer opens the editor, and the Close prompt at the bottom of the panel names your key. This file too is read
again when you save it.

**The controller does nothing?** Check that it is connected (a Bluetooth controller can drop off without
notice) and that the game window is in front. Then look in `modmee.log` for the lines that start with `pad:`.
`pad: first buttons seen` means the mod sees your controller, and `pad: RB+RIGHT opens and closes the
editor` shows the combination in use. Still stuck: [open an issue](#found-a-bug) with the log.

### Drag on the body

With the panel open, dots sit on the character's body: neck, shoulders, chest, belly, hips, butt,
arms and legs. Hover a dot to see what it changes, then drag it:

- Drag sideways or up and down: each direction is one body slider.
- Hold <kbd>Shift</kbd> while you grab a dot for its second pair of sliders.
- Right-click a dot to reset everything it controls.

The button "Dots" at the top right turns the dots off and on. It starts on.

<details>
<summary><b>Body sliders in detail</b></summary>

- The game shapes a body with named controls. Many have two inputs: one for more and one for
  less. The panel shows such a pair as one slider with the start in the middle ("Belly fat"):
  right is more, left is less.
- Sliders work on top of the character's own body. Jason's own shape is remembered in
  `modmee_shape_072b3ff4.txt`.
- "Body size" only goes up from the character's own size.

</details>

<details>
<summary><b>Each character has their own settings</b></summary>

What you set while playing Lucia stays hers (`modmee_character.txt`). Jason gets his own file
(`modmee_character_072b3ff4.txt`) and his own slider list (`modmee_controls_072b3ff4.txt`).
Switching character loads the right ones. Delete a character's file to go back to their base look.

"Pick a person" works for Lucia and Jason. Jason gets the person's head, skin and body and
keeps his own clothes; "Jason's own look" on the same page puts him back. The list starts on women
for Lucia and on men for Jason. The menu page "Modmee: Become someone" is for Lucia only.

The mod takes a look only from a person the game's own data marks as an adult: the game names every
head with an age letter, and a look is taken when the person's head carries one of the adult letters.
Children are never offered. A few adults whose head has no known name are still refused with
"adults only".

</details>

<details>
<summary><b>Naked switch</b></summary>

"Naked" on the page "Fit, naked and motion" (also in the menu, "Modmee: Look") takes your character's clothes off
so you can see the body while adjusting it. Click again to dress. It is never saved: after a
restart the character is dressed. It works on the played adult character only.

</details>

<details>
<summary><b>Bounce, clothes fit and build</b></summary>

- **Bounce:** "Breast bounce" and "Butt bounce" (off = the game's own motion, up to 200 %),
  "Bounce softness" (how slowly it swings) and "Bounce settling" (how long it keeps swinging).
  They put those bones on a spring that follows the body. The bra and the chest and butt rings of
  the clothes swing along with it.
- **Clothes fit**, in centimetres: "Clothes at the chest", "at the waist", "at the hips",
  "at the legs", "at the shoulders and neck" and "Bust of the clothes" move the clothes outward or
  inward from the body (0 = the game's own fit). They move the bones a garment hangs on, so loose
  cloth follows them and tight cloth mostly does not: it depends on what is worn.
- **Build:** "Shoulder width (each side)" and "Arm length", upward only. They move body bones, so
  the body and what is worn on it move together. Meant for a man's look in Lucia's clothes.

</details>

<details>
<summary><b>Whole looks</b></summary>

- By default Lucia wears her own look. Pick another one on F5 ("Pick a person"), or in the
  menu: "Modmee: Become someone" lists the adults of the game, and "Modmee: Look" switches the
  picked person's look off and on again. The look goes on a few seconds later and comes back after cutscenes and outfit
  changes. Clothes stay Lucia's own: wardrobe, shops and saves work as for any played character. The menu switch "Wear their clothes too" (off by default) holds the person's clothes on her instead; the wardrobe cannot change them while it is on.
- If a person cannot be put on (refused, or the model does not load), the character goes back to
  Lucia's own look.
- **A look of the other sex** (a woman's on Jason, a man's on Lucia) plays on that person's own
  body when `body_swap=1` is set (new in 0.25.0, off by default), so hair, nails and clothes sit as made. Off, the
  look stays on your character's own body, where hair, nails and clothes made for the other body can sit off. With it on: once you stand still
  on foot for 2 seconds, the game hands you a body of that person in their look, and your character's own body
  waits hidden where you stood. Your own body takes over again, where you are, for cutscenes, loading screens,
  the editor (F5), the game's own character switch and an arrest, and when you reach for a weapon (the weapon
  wheel or aiming): the weapons stay with it. The other body comes back once you stand still for 2 seconds
  again with no weapon in hand. Health goes over and back; if the other body dies, your character takes the
  death.
- **With a person's look on, haircuts, hair colours, make-up, nails and tattoos from the game's shops
  stay.** Lucia's stock hair means "no choice made" and shows the person's hair; any other hair style
  you pick replaces it, and a piece of the person's steps aside only for a piece of the same kind.
  Eyebrows, eyelashes and teeth always stay the person's. Pieces the mod's tables do not know (Lucia's
  own barber styles, jewellery) are learned the moment a shop swaps one in for a piece of the person's,
  and remembered in `modmee_own.txt`. Switch: `custom_looks` in `modmee.ini` (0: always
  the person's own look).

</details>

<details>
<summary><b>People of the world</b></summary>

Click **Any person** at the top of the panel, then pick someone from the list (or the adult standing
nearest to you). They are edited on a copy of them: **Their look** (another adult's whole look),
the five wardrobe pages, the body sliders and the skin tone. **Save** puts it on every one of that person standing in
the world, whenever they are there; their own look again takes it back. Only adults are offered, and
everyone is checked before anything is changed.

When the game dresses them anew (a cutscene, a mission, a change of clothes), they keep the chosen person's
face, hair, skin and body in the clothes the game gave them, with your wardrobe picks on top. The mod tells a
look's clothes from its body the way the game does, by reading a body wearing it, and keeps what it learnt in
`modmee_pieces.txt` (deleted, it is learnt again). Until then a look can go on whole, with its own clothes.

</details>

<details>
<summary><b>Skin tone: how it works</b></summary>

- The game shades skin with its own overlay layers (the ones it uses for blush and tan). The slider adds
  one such layer without a mask over the face, the body, the arms and the hands, at the strength you set:
  right is darker, left is lighter, the middle is the character as the game made them.
- A body zone (head, upper body, lower body) takes at most three such layers, in the order they come.
  The slider's layer goes in first, so the tone covers the whole body also on a person whose own look
  brings layers of its own.
- It is kept as a `skin` line in the character's file (and in a saved person's `modmee_npc_` file), put
  on as soon as the game is loaded, and put back whenever the game builds the character's look anew
  (clothes, a whole look, a reload).
- Hair, beards and eyebrows are not changed.

</details>

<details>
<summary><b>Wardrobe: how it stays on</b></summary>

- What you pick is kept per kind in the character's file (`wear` lines in `modmee_character.txt`, and in
  Jason's file for him) and laid over whatever the character wears: their own look or another person's.
- When the game dresses the character (a shop's preview or purchase, the wardrobe, the bed, a cutscene, a
  reload), the look and the picked pieces go into the game's outfit before it goes on.
- A piece the game shows new in a kind you picked (a shop's, the wardrobe's, a cutscene's) is shown instead
  of your pick while the game shows it; when the game goes back to its usual pieces (the shop left without
  buying, the cutscene over), your pick is back. Buy or get a piece in a kind you picked, and it becomes
  your pick for that kind. Kinds you never picked are left to the game.

</details>

> [!IMPORTANT]
> **Adults only, fixed in the code.** Only adult heads and adult people are offered, the size cannot
> go below the character's own, head and eye growth are capped, and the game's age and head-scale
> body controls are never offered. This has no setting and must not be removed or loosened in
> versions made from this source.

## Import / export

Share characters as files. Everything lives on the **Saved characters** page of the F5 editor.

- **Export a saved character of Lucia or Jason:** the row "Enter on a character" switches between *Puts it on* and
  *Exports it to share*. With *Exports it to share*, <kbd>Enter</kbd> on a saved character writes one `.txt` file into
  `Documents\Modmee\Characters`. Send that file.
- **Export a person of the world:** open them in the editor, press Save, then "Export *name* to share".
- **Import:** put a shared `.txt` file into `Documents\Modmee\Characters`. Under "Shared characters" every file in
  that folder shows as a card: <kbd>Enter</kbd> on one adds it to the saved characters (on a person's page it goes on
  that person). "Open the folder" opens the folder in Explorer.
- A file is never trusted: only the lines the editor itself writes are read. A piece your game does not have is left
  out and named in `modmee.log`; a broken, foreign or newer file is refused, with the reason on its card. Everything
  that goes on passes the editor's usual checks (adults only).

## The menu (F4)

Press <kbd>F4</kbd> (the VISE trainer menu), then Extensions & Custom Menus:

- **Modmee: Look**: "A person's look" (off, the default, is Lucia's own look; it needs a person picked once), "Keep shop haircuts
  and tattoos", and "Naked (to adjust the body)".
- **Modmee: Become someone**: the adults of the game, for Lucia, and the switch "Wear their clothes
  too" (off by default).

The first two switches write `enabled` and `custom_looks` in the ini file, so the menu and the file
always agree.

## Settings

`modmee.ini` in your VISE plugins folder, read again whenever you save it:

| Key | Meaning |
|---|---|
| `enabled` | 0 (the default) keeps Lucia's own look; 1 gives her the look of the person you picked. The F5 editor works either way. |
| `source_model` | The person whose look is on (written by the panel and the menu). |
| `source_clothes` | 1: the person's clothes are held on Lucia too (the menu switch "Wear their clothes too"). 0, the default, keeps her own wardrobe. |
| `body_meshes` | Only with a look on. 0 keeps Lucia's body. |
| `shape` | Only with a look on. 0 keeps Lucia's body shape. |
| `frame` | Only with a look on. 0 keeps Lucia's smaller size; 1 gives her the person's size. |
| `custom_looks` | 0: always the person's own look, shop choices ignored. |
| `glasses` | 0 leaves the look's sunglasses off (also a row on page 1 of the panel). |
| `head_model` | Experimental "Head from": the model of the person whose head is on (set by the panel; 0 = off). |
| `stand` | 1 (the default): a body taller than the character's own stands and walks on straight legs. 0 switches that off; the game then keeps the hips at the old height and the knees bend. |
| `dress_gate` | 1 (the default): when the game dresses the played character, the look and the picks go into its outfit before it shows. 0 switches that off: the look is put back after the game's change, as before 0.24.0. |
| `body_swap` | 1: a whole look of the other sex plays on that person's own body (see Whole looks; new in 0.25.0). 0, the default, keeps it on your character's own body. |
| `hair_hit` | 1 (the default; new in 0.30.0): the shapes the game's hair collides with grow with the played character's size, so long hair stays on the shoulders and back of a tall character. 0 leaves the game's own hair collision. On another game version it checks the game's code first and stays off when it differs (one log line: `hair hit: off - ...`). |
| `pad_lock` | 1 (the default; new in 0.31.0): while the editor is open the game takes no controls from the player (the lock the game's shops use). 0: as before. |
| `close_hold` | New in 0.31.0: after the editor closes, the played character stays hidden at most this many seconds (default 1.5; up to 4 after "Back to the original") until what the close puts on is on, so they show already dressed. 0: shown at once. |
| `look_clothes` | 1 (the default; new in 0.31.0): a person's look picked on their page brings their clothes once, as wardrobe picks. |
| `view_cover` | 1 (the default; new in 0.31.0): while Surprise me or a person's look is put on, the view holds still until the whole change is on. 0: as before. |
| `edit_twin` | 0 (the default). Experimental, new in 0.31.0: 1 = a second, unseen copy shows the look before while the copy changes; 2 = the still view holds during a try-on. |
| `pad` | 1 (the default): the editor works with a controller (see [With a controller](#with-a-controller)). 0 switches that off. |
| `pad_open` | The buttons that open and close the editor: hold the first ones, then press the last (default `RB+RIGHT`, for example `LB+RIGHT`; names: A B X Y LB RB L3 R3 UP DOWN LEFT RIGHT START VIEW; `off`: none). |
| `editor_key` | The key that opens and closes the editor (default `F5`; new in 0.26.3): `F1` to `F24` except `F4`, `INSERT`, `HOME`, `END`, `PAUSE`, `SCROLLLOCK` or a virtual-key code such as `0x7A`. Letters, digits and the keys the editor uses itself are not taken (F5 stays, and the log says so). |
| `add`, `remove`, `keep`, `skip` | Lists for single items (hex ids as the log shows them). |

## In this repository

| | |
|---|---|
| [`plugins/`](plugins) | The data files that ship next to the mod: the people list, the slider lists for Lucia and Jason, and a measured body shape. |
| [`source/`](source) | The full source of the loader (`modmee.asi`) and the mod (`modmee_core.dll`). |
| [`assets/`](assets) | Pictures for this page. |
| [Releases](https://github.com/Modmee/modmee-character-editor/releases) | The built mod, ready to copy into VISE's `plugins` folder. On this test branch the built mod is in `plugins/` too. |

## Not in this package

- Any voice change: Lucia keeps her own voice.
- Any game file.

## Known limits

- The public build is tested less than its source suggests: report what breaks, with the log (see
  [Found a bug?](#found-a-bug)).
- Standing height for taller bodies (`stand`) is new in 0.21.0: checked standing still; walking, chairs and
  cars less so. Set `stand=0` if it looks wrong and report it.
- "Head from another person" is experimental (new in 0.22.0), for Lucia only, not Jason. Skin tones are not
  blended: the list offers people of the same skin type, and with a different one the neck can show a line.
  Both people go through the adults-only check; if either is refused, or the game does not take the mix,
  Lucia's own look comes back. Saved characters remember the head.
- Some body controls are still unnamed (see the page "More sliders").
- New in 0.23.0: the wardrobe, people of the world, the full-screen view and the skin tone. A mission
  outfit that stays on for a few seconds while you have control can be taken for a shop pick; pick the
  kind again to fix it.
- Known issue since 0.23.0: the wardrobe pages do not always put a piece on yet. A fix follows.
- Reported, not reproduced yet: a hairstyle picked on F5 that falls out after the menu closes
  ([#3](https://github.com/Modmee/modmee-character-editor/issues/3)). If it happens to you, add your `modmee.log`
  to the issue.
- New in 0.24.0: the dress fix for shops, the wardrobe, the bed and cutscenes, the face sliders on the face
  itself, wet skin and the controller. Not tested yet: story cutscenes, Lucia in shops, wet skin and the
  controller. If the dress fix misbehaves, `dress_gate=0` switches it off.
- New in 0.24.1: changed people of the world keep their look in every outfit the game gives them.
  Not yet seen in a story cutscene. `dress_gate=0` switches the outfit hook off; the mod's once-a-second check
  stays and puts the look back (at most 4 times a minute a person).
- New in 0.25.0, off by default (`body_swap=1`): the other body for a look of the other sex. Tested as Jason in a woman's look:
  walking, running, the phone, getting in and out of a car, the pause menu, the weapon wheel, the editor and
  saves (a save made on the other body loads as Jason, with his own body, clothes, weapons and health); as Lucia
  in a man's look (0.25.1): walking, the weapon wheel, the editor and changing the look. Not tested yet: driving,
  fights, shops and the game's wardrobe, missions and story cutscenes on the other body. While your own body has the controls (a few seconds after the weapon wheel or the
  editor, or in a vehicle until you get out), it shows the look on your own body. Shops and the game's wardrobe
  may dress the other body in your character's clothes. `body_swap=0` switches it off again.
- Fixed in 0.25.2: a crash a few seconds after a save loaded, or after the played character changed, while face
  sliders were set (the face was written into a head the game had already unloaded: the mod now waits 8 s and
  finds the head again); body and clothes twitching in the F5 editor (a look was put on again and again for
  pieces the game does not show on that body: those are now remembered in `modmee_noshow.txt`, and pieces picked
  on the wardrobe pages are left to the wardrobe); and, after the editor's Lucia | Jason switch, one moment in
  which a character took the other one's sliders and wardrobe.
- New in 0.25.2, for players who also run ViceNet (AI people): the mod can tell ViceNet which people are its own
  (the editor's stand-in, the hidden body of a body swap) and ask it to rest its keys while the F5 editor is open.
  This needs a ViceNet build that has an interface for other mods, which ViceNet's releases do not have yet; until
  then nothing changes, and typing an `n` in the editor's search box can start ViceNet's push-to-talk. The log
  says which case applies ("ViceNet runs in this game ...").
- Fixed in 0.25.3: the jaw, chin, cheek, nose and lip sliders did nothing while a look was on (they went into the
  character's own head, which nobody showed): they now shape the head the body in the editor really wears, also
  after the look changes; tall bodies standing with slightly bent knees (the lift left out the height of the ankle,
  and caught up too slowly on bodies the game poses seldom, like the editor's stand-in); a tall body raised off the
  seat of a motorbike or a car (no lift in or on a vehicle now); and, with a look on Jason, the whole look going on
  again each time nails, makeup or a similar piece was picked (tattoos, face colour and body shape jumped).
- New in 0.25.3: a look of the other sex (a woman's on Jason, a man's on Lucia) brings that person's own clothes
  and has a wardrobe of its own. The picks made for the character's own body (a jacket, a beard) wait until the
  look is off, what is picked with the look on is kept for it, and the character's own clothes come back with a
  look of their own sex or their own look. On every wardrobe page the new switch "Pieces for this body |
  Everything, both sexes" also lists the pieces made for the other sex (a beard on a woman, a dress on a man); how
  those sit is the game's doing: some sit loosely or cut into the body, a few do not show. Little tested so far:
  a man's look on Lucia, and her way back to her own clothes.
- Fixed in 0.25.4: a skin tone that showed on the legs only, with the face, the body and the arms left as the
  game made them ([#2](https://github.com/Modmee/modmee-character-editor/issues/2)). The game takes at most three
  tint layers in each body zone, in the order they come. The slider's layer came last, so on a person whose own
  look already brings three to the head and the upper body it was left out there. It now goes in first, and a
  character the game built without it is built again within a second. If a tone still stops at the waist for
  you, add your `modmee.log` to the issue.
- New in 0.26.0: "Surprise me" and the Outfits page are the newest parts of the editor and have had the least
  testing. Makeup and nails are listed on a man's body too (the page says so), where the game may not show them. Hair
  sinking into the shoulders of a body made much larger than the game's own is what `hair_hit` (0.30.0) fixes; on
  bodies made much smaller, hair can still sit off them.
- New in 0.26.3: "Lucia's own hair" is a row of its own at the top of Hairstyles (for Lucia in any look and, with
  "Show pieces: both sexes", for Jason and for people of the world). What the people of the game wear is in the
  wardrobe: 3,220 pieces of 244 adults that no shop of the game sells, in the lists after the shops' pieces and
  named after their owner ("Artim's hair"). <kbd>Enter</kbd> (<kbd>A</kbd>) puts one on; they are not tried on at
  rest, and the first time one can take a few seconds to show. More than 800 of them show in a list so far: the
  others sit in places of the body the wardrobe has no kind for yet (bags, badges, aprons and more). 332 unnamed
  people of the game's events and jobs are on the "Any person" list besides the 385 named ones.
- Fixed in 0.26.3: a crash while "Read everyone once" (Jason's "Saved characters" page) worked through the list
  (the hidden copies it reads people from were not always removed; each one now is, before the next person is
  read); "The nearest person" giving the saved look of someone read before instead of the person next to you
  ([#7](https://github.com/Modmee/modmee-character-editor/issues/7)); a hairstyle, beard or tattoo picked for the
  character you play not staying on them in the world after the game's own switch to the other character
  ([#9](https://github.com/Modmee/modmee-character-editor/issues/9)); the character's own look showing for a
  moment under a whole look when the game dressed them again; and a whole look going on again every 22 seconds.
  Limit of the fix for #9: while another person's whole look is on the character, what you pick does not follow
  them into the world yet. Tested as built from `source/` alone, from a fresh start of the game on the files of a
  0.26.2 install, for 15 minutes at Height 1.25 (the editor by <kbd>F5</kbd>, by another key and by controller,
  a vehicle, the game's own switch both ways with looks on, a save, a respawn): no fault in the log. Not reached
  in that test: a shop visit, a cutscene and a mission start.
- New in 0.30.0: the Character page, the icon rail, picture cards, None and Default, tattoo places, the colour
  wheel, Back to the original and hair collision by size. 26 of 109 tattoo places are shown by area and number
  until they have a name. Pictures may be framed too tight or too wide. A haircut bought before a person's look beats
  the look's hair ([#8](https://github.com/Modmee/modmee-character-editor/issues/8)); Settings "Keep shop haircuts
  and tattoos" off is the way back. Not addressed yet: a controller's presses reaching the game while the menu is
  open ([#15](https://github.com/Modmee/modmee-character-editor/issues/15)). The colour wheel's key and controller
  moves are less tested than the mouse: once the hair changed while the wheel still showed the old colour (Undo takes
  it back). The Dunk whole look misses 2 body pieces on the editor's copy. After sleeping, the character may wake in a
  different T-shirt. With `body_swap=1`: in our 0.30.0 test, once after a swap and the way back (the editor) the
  character you play could no longer be hurt; two other swaps kept it, and the cause is not found yet. That is why
  it stays off by default. Tested as built from `source/` in a running game: the build loads with `body_swap=0` and
  hair collision on, with no fault in the log; with `body_swap=1`, Jason went into Alicia's look in 0.05 s, came back
  for a weapon and saved on her body. Not reached in that test: walking, a vehicle, a cutscene and a mission on the
  other body.
- New in 0.30.1: import / export of characters, faster pictures (six at a time, the cards on the screen first). In
  our game 2 of 584 tops got a picture of the empty backdrop without the character. With `body_swap=1`, 0.30.1 reads
  "can be hurt" before the swap and puts it back after it (the 0.30.0 problem above: 4 of 4 swaps kept it in our
  test), and removes the other body after the way back. It stays off by default: walking and a car on the other body
  were not run for this release. Tested as built from `source/` in a running game: loads with `body_swap=0` and hair
  collision on, about a minute with no fault in the log.
- New in 0.31.1: while a picture is taken the view now holds until the game's camera is really back on the
  character, so no frame from the picture camera shows. While you are idle and a long batch of pictures runs, the
  view can therefore stand still for a few seconds; any key, mouse move or controller button brings it back at once.
  The fix was measured on our test build, which has the same picture code: no frame from the picture camera in 16
  screen captures of the editor while pictures were taken (the build before showed one per picture batch). Tested
  as built from `source/` in a running game: the build loads with hair collision on and ran for over a minute with
  no fault in the log.
- New in 0.31.0: the card pictures are still taken through the game's own camera, so while they are taken the
  view leaves the character for short moments (about 0.3 s on average, sometimes up to about 0.8 s); the line at
  the top shows when. About a quarter of the cards show the character off-centre. People's outfits lists only the
  people whose clothes the game has loaded in this session. The face shape on the character you are not playing
  covers the head, eye, ear and neck sliders, not yet the nose, jaw and cheek sliders; it was tested on copies the
  game made, not in a story cutscene. With the editor open, the controller no longer moves the character (tested);
  turning the view with the right stick was not tested with a real controller for this release. `edit_twin=1` is
  an experiment and stays off by default. Tested as built from `source/` in a running game: the build
  loads with `body_swap=0` and hair collision on, and ran for over a minute with no fault in the log.
- Fixed in 0.30.0: the menu's clothes not being what the character wears (each open put the editor copy's default
  T-shirt and shorts back); a deformed Jason after closing the editor; a helmet tried on just before closing going
  on the played Lucia; vehicles hidden after the editor; the character you play being hurt while the editor is open; twitching
  (body controls are written only where they differ, animated values are left to the game, and a piece goes on again
  only on a real change); a salon cut under a person's look (#8); skin tone layer order (#2).
- The game's own wardrobe shows "Not wearing" next to the outfit the character has on while a look or picks are
  on it (the label only).
- After the game's wardrobe changes the clothes, the F5 editor's picture can show other clothes than the character
  wears in the world. Closing the editor leaves the world's clothes as they are.
- The face sliders change the close-up head only; at a distance the game draws a simpler head without the change.
- With a controller, the D-pad, A, B, LB and RB work only the editor while it is open when the game's input layer
  offers the trainer controller hold (the log says "the trainer page is there"); otherwise the game gets those
  presses too (see [With a controller](#with-a-controller)).
- A hair style that a story mission gives Lucia counts as a choice of yours and replaces the person's
  hair. Put its id (the log names it: "learned as her own (Hair styles)") into `remove=` in
  `modmee.ini`, or set `custom_looks=0`.

## Found a bug?

[Open an issue](https://github.com/Modmee/modmee-character-editor/issues/new) and attach your log. A report with
the log is one that can be fixed: it shows what the mod did, step by step, and why.

1. Make it happen once more if you can.
2. Find `modmee.log` in your VISE `plugins` folder, next to `modmee.asi`, and drag it into the issue (zip it
   first if GitHub says it is too big).
3. Say what you did and what you saw instead: Lucia or Jason, the look or person on, what you changed on F5,
   and a screenshot if you can.

The log says which version runs, your settings, the look, every piece the mod put on or took off, and why it
refused something. It also names folders on your PC, which can include your Windows user name: edit that out
if you like.

## Build from source

Visual Studio 2022 Build Tools (C++), CMake 3.20+, and the VISE source for its SDK headers:

    cmake -S source -B build -DVISE_SDK=<path to VISE>/sdk/include
    cmake --build build --config Release

`modmee.asi` is a small loader; `modmee_core.dll` is the mod and goes into the folder `modmee_core`
next to it. Versions before 0.20.0 were called `lucia_mandy`; the code that still names it takes
their files over.

## Licence and credits

GPL-3.0-or-later, source in [`source/`](source). Made by **Modmee**.

- **KLVS and Z-ROX**: the research and data this mod is built on (see [`NOTICE.md`](NOTICE.md) and
  [`NOTICE-Z-ROX.md`](NOTICE-Z-ROX.md)).
- **SixNG** by holdmysocks and **OpenVI** by TheoBIET (GPL-3.0): the names of the game's body
  controls.
- **VISE** by letilav0: the script extender this runs on.
- **VISE** by letilav0 and **Kerosene** by ACDevkit and the Kerosene contributors (MIT): the wardrobe
  catalog (see [`NOTICE-wardrobe.md`](NOTICE-wardrobe.md)).
- The protagonist-swap mod by **Sweet-Victory** (GPL-3.0): first mapped the game's dress routine and outfit
  composer that the dress fix works with (no code of it is used).
- **Z-ROX** (Zettrox's controller hold, GPL-3.0): the trainer page the controller support reads (no code of it
  is used).

Not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. This package contains no
game files, no game audio and no game animations.
