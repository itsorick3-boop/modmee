# Credits

**Modmee Character Editor** is built on research and data from **Z-ROX**: the outfit pool layout, the item
tables (wardrobe, appearance, heads, body layers), the body-control store chain and the item
definition look-up. Credit: **KLVS and Z-ROX**. Z-ROX is GPL-3.0-or-later; its attribution notice is
kept in `NOTICE-Z-ROX.md` and applies to this mod and to anything made from it.

It runs as a plugin of **VISE** (VI Script Extender, by letilav0, MIT licence) and adds its pages to
the VISE trainer menu.

The files `zrox_tables.hpp` and `zrox_appear.hpp` in `source/src` are generated from
Z-ROX trainer data.

The wardrobe catalog `wardrobe.inc` in `source/src` is generated from the wardrobe catalog of **VISE**
(letilav0, MIT), which comes from **Kerosene** (ACDevkit and the Kerosene contributors, MIT). Their notices
are in `NOTICE-wardrobe.md`.

The names of the game's body controls (the labels of the body sliders) come from **SixNG** by
holdmysocks (`crates/sixng-core/src/bodyshape.rs`, GPL-3.0), the library behind **OpenVI** by
TheoBIET (GPL-3.0).

The skin tone slider rests on **SixNG** too: its reading of the game's skin overlay data
(`crates/sixng-core/src/skinoverlay.rs` and its tool for the game's data files, GPL-3.0) showed how the
game's overlay presets, layers and materials are laid out and how the skin shader uses them.

The dress fix (the game's own outfit changes get the look before they show) works with the game's dress routine
and outfit composer, which the protagonist-swap mod by **Sweet-Victory** (GPL-3.0) mapped first. No code of it
is used.

The controller support reads the trainer page of **Z-ROX** (Zettrox's controller hold, GPL-3.0): its layout and
its menu-open flag. No code of it is used.

Licence of this mod: GPL-3.0-or-later (see `LICENSE`). The full source is in `source/`.

This package contains no game files, no game audio and no game animations.
