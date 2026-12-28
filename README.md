# Moon Miner

A procedural mining and exploration game for the **Arduboy** (ATmega32u4, 128×64 1-bit OLED).

[![Play in Browser](https://img.shields.io/badge/▶_Play_in_Browser-GitHub_Pages-brightgreen?style=for-the-badge)](https://gusocosta.github.io/moon_miner_arduboy/)
[![Download .hex](https://img.shields.io/badge/Download_.hex-flash_to_Arduboy-blue?style=for-the-badge)](https://github.com/gusocosta/moon_miner_arduboy/raw/main/dist/moon_miner.hex)

Your ship took critical damage on an exploration mission. With no way to call for help, your scanners lock onto an uncharted, mineral-rich moon. Mine ore and gems, trade them at the outpost, upgrade your equipment, and raise enough money to repair your ship and continue your journey.

<p align="center">
  <img src="docs/assets/gameplay.gif" alt="Moon Miner gameplay" width="512">
</p>

## ▶ Play in the Browser

GitHub does not allow live `<iframe>` emulators inside `README.md` files, so there are two ways to play online:

1. **GitHub Pages (embedded player, no third-party proxy):** **[Play Moon Miner here](https://gusocosta.github.io/moon_miner_arduboy/)**. The game runs right on the page via the [Ardens](https://github.com/tiberiusbrown/Ardens) WebAssembly emulator, with keyboard, gamepad and mobile touch support. A **Download `.hex`** button is included on the page.
2. **Instant link (works without waiting for Pages):** open the ROM directly in the hosted [Ardens minimal player](https://tiberiusbrown.github.io/Ardens/player.html?file=https://raw.githubusercontent.com/gusocosta/moon_miner_arduboy/main/dist/moon_miner.hex).

### Enabling GitHub Pages (one-time setup)

This repo includes `.github/workflows/pages.yml`, which compiles the sketch from source and publishes the playable site automatically on every push to `main`.

- Go to **Settings → Pages → Build and deployment → Source** and select **GitHub Actions**.
- Run the workflow once from the **Actions** tab (**Build, Release & Pages → Run workflow**) or push a new commit.
- The game will be live at `https://gusocosta.github.io/moon_miner_arduboy/`.
- Bonus: pushing a tag starting with `v` (for example `git tag v1.0.0 && git push origin v1.0.0`) automatically builds and attaches a fresh `moon_miner.hex` to a GitHub Release.

## Screenshots

| Outpost / Base | Digging deep |
| --- | --- |
| ![Base interior](docs/assets/base.png) | ![Mining underground](docs/assets/mining.png) |
| **Upgrade shop** | **Bag / Inventory** |
| ![Upgrade shop](docs/assets/upgrades.png) | ![Inventory](docs/assets/inventory.png) |

## Features

- **Procedural mine:** a `48 × 160` tile underground world generated on demand from a random seed, with clustered ore veins. A fresh mine layout is generated for every expedition.
- **16 collectible resources:**
  - **Coal**
  - **7 metals:** Copper, Bronze, Iron, Steel, Titanium, Platinum, Mithril
  - **8 gems:** Quartz, Amethyst, Topaz, Opal, Sapphire, Ruby, Emerald, Diamond
- **7 depth layers:** deeper metals and overlapping gem bands become harder to break but sell for much more. Dirt, metal and gem hardness all scale by tier.
- **Oxygen survival:** oxygen ticks down only while underground. Running out ends the run — return to the ship surface entrance (`y = 4`) or to an unlocked portal room to get back to base in time.
- **Base hub:** sell your haul at the outpost counter, buy gear upgrades, or depart through the surface exit (`>`) and two unlockable deep portals (`>>` and `>>>`).
- **Permanent run shortcuts:** reaching depths **50** and **94** unlocks deep portals in the base for the rest of the run, letting you skip already-cleared upper layers.
- **5 upgrade tracks** (bought with coins; higher tiers also require that you have *discovered* specific ores/gems first — materials are not consumed):
  - **Pickaxe** (6 levels): breaks blocks faster.
  - **Bag** (6 levels): raises capacity from **20 to 100** items.
  - **Oxygen** (6 levels): bigger oxygen tank, refilled on purchase.
  - **Boots** (2 levels): faster movement (1× → 1.5× → 2×).
  - **Fix Ship** (final goal): costs **$30,000** and requires discovering **all 16** mineral and gem types. Buying it launches your ship and shows your total play time.
- **Small footprint:** fits in ~22 KB of flash and ~2.3 KB of SRAM on the ATmega32u4, using bitset-mined tracking and a sliding 17×9 tile cache.

## Controls

### On the Arduboy

| Context | Input | Action |
| --- | --- | --- |
| Title | **A** | Start (skip prologue slides with **A** or **B**) |
| Mine / Surface | **D-pad** | Move; **hold** a direction against a block to mine it |
| Mine / Surface | **A** | Enter the base or a portal when prompted |
| Mine / Surface | **B** | Open the Bag (inventory) |
| Base | **← / →** | Walk between shop counters and portals |
| Base | **A** | Enter the door/counter in front of you |
| Inventory / Sell | **↑ / ↓** | Select item |
| Inventory / Sell | **A** | Select item → confirm (use **← / →** to change quantity) |
| Upgrades | **← / →** | Cycle upgrade cards |
| Upgrades | **A** | Buy selected upgrade |
| Any menu | **B** | Back / close |
| Game Over / Win | **B** | Return to title |

### In the web emulator (Ardens)

- **Arrow keys:** D-pad
- **Z** or **A:** Arduboy A button
- **X**, **S** or **B:** Arduboy B button
- **Touch:** on-screen buttons appear automatically on touch devices (or drag & drop a `.hex` onto the player page).
- **Gamepad:** supported through the browser Gamepad API.

## Flashing to an Arduboy

### Precompiled binary

Download [`dist/moon_miner.hex`](dist/moon_miner.hex) (or grab a `.hex` from **Releases**) and flash it with your preferred uploader (Arduino IDE, AVRDUDE, or a web-based Arduboy flasher such as [Arduboy Web Tools](https://bateske.github.io/Arduboy-Webtools/)).

Example with `avrdude`:

```bash
avrdude -v -p atmega32u4 -c avr109 -P COM3 -b 57600 -D -U flash:w:dist/moon_miner.hex:i
```

> **USB disabled build:** by default `MINI_MINER_NO_USB` is `1` to save precious SRAM (the 160-tile map data structures nearly fill the 2.5 KB SRAM). With this build, USB serial/auto-reset is off — **hold DOWN while plugging in or resetting the board** to enter the bootloader for re-flashing. To build with USB enabled instead, set `#define MINI_MINER_NO_USB 0` (note that `max_depth` must be `<= 144` when USB is enabled).

### Compiling from source

Requires the Arduino AVR core and the **Arduboy2** library (tested with `Arduboy2 6.0.0` and AVR core `1.8.6`).

**Arduino IDE:**
1. Install the **Arduboy2** library from the Library Manager.
2. Open `miner_arduboy.ino` in this repository.
3. Select **Arduino Leonardo** (or an Arduboy/Pro Micro ATmega32u4 board profile at 16 MHz, 5 V) and click **Upload**.

**Arduino CLI** (run from the repository root):

```bash
arduino-cli core install arduino:avr
arduino-cli lib install "Arduboy2@6.0.0"
arduino-cli compile --fqbn arduino:avr:leonardo --upload -p COM3 .
```

## Repository Layout

- `miner_arduboy.ino` — game loop, input handling, expedition and state flow.
- `config.h` — balance constants, block types, inventory and upgrade definitions.
- `world.cpp` — seeded procedural generation, vein clustering and sliding tile cache.
- `render.cpp`, `sprites.h`, `font3x3.h` — 1-bit rendering, sprites and tiny bitmap font.
- `menu.cpp`, `data.cpp` — shop/inventory menus, item names, prices and upgrade tables.
- `game.h` — shared declarations across translation units.
- `dist/moon_miner.hex` — ready-to-flash compiled firmware.
- `docs/` — GitHub Pages site and custom web player wrapper around Ardens.
- `.github/workflows/pages.yml` — CI build, GitHub Pages deployment and tagged releases.

## License

Licensed under the **GNU General Public License v3.0** — see [`LICENSE`](LICENSE).

The browser emulator uses [Ardens](https://github.com/tiberiusbrown/Ardens) by Peter "Tiberius" Brown (MIT License).
