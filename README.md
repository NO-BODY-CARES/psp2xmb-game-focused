# PSP2XMB - Game Focused

An unofficial, game-focused fork of [PSP2XMB](https://github.com/originalflava/psp2xmb), based on v0.4.1. It retains the original functionality while reorganizing game categories, updating artwork and adding a few quality-of-life features.

## Screenshots

<p align="center">
  <img src="docs/screenshots/gf-vita.png" width="48%">
  <img src="docs/screenshots/gf-emulators.png" width="48%">
</p>

## Changes

- Dedicated Vita, PSP and PS1 categories with matching icons and automatic classification of supported Adrenaline game bubbles.
- Consolidated existing media categories into a single Media category.
- Custom folder artwork for Vita and Emulators, including console-specific icons where available.
- Extended `names.txt` support to ROMs, allowing custom display names alongside existing application renaming support.
- Game-focused default category order, with Vita, PSP and PS1 first.
- One-time migration of existing PSP2XMB configurations.
- **Refresh icon** in the Triangle → Change Icon menu rebuilds a game's cached artwork while keeping its custom icon selection. **Default icon** removes the custom selection and restores the default artwork.

Adrenaline games require individual bubbles; direct library scanning is not included.

## Installation

Requires the original [PSP2XMB v0.4.1](https://github.com/originalflava/psp2xmb/releases/tag/v0.4.1) and its runtime resources. Install the original first if starting fresh. Back up your existing files and settings, then copy the Game Focused package's `ur0/` contents to `ur0:`, replacing matching files. Reboot.

The modified build replaces `ur0:tai/psp2xmb.suprx` and `ur0:data/psp2xmb/psp2xmb.rco`. Install both together. Restore the backed-up binaries and configuration to roll back.

When switching from the original PSP2XMB, Game Focused offers two options:

- **Migrate configuration:** Automatically reorganizes recognized PSP/PS1 bubbles and consolidates media categories.
- **Keep configuration and reorganize manually:** Preserves the existing category assignments for manual organization.

Both options back up configuration files to `ux0:data/psp2xmb/backup/`. Make a separate backup before proceeding. If you have not made one, choose manual reorganization. Existing Game Focused configurations are not migrated again.

### Custom themes

Rename `tex_game.png` to `tex_vita.png` and `tex_photo.png` to `tex_media.png` if you want to retain those theme icons. Music and Video no longer have separate icons; PSP and PS1 use `tex_psp.png` and `tex_ps1.png`. The same applies to `.32bit.png` files in either theme directory. No theme files are renamed automatically.

## Optional artwork

Custom console icons and a Ports category icon are available separately in [Releases](../../releases).

Copy the `custom/` folder to `ux0:data/psp2xmb/`.

For the optional Ports icon, rename `category1.png` to match your custom category slot (`category1.png` through `category4.png`), then select **Own PNG** from that category's icon menu.

![Console and Ports icons preview](docs/screenshots/gf-console-icons.png)

## Building

Use Docker and the ScePaf/RCO toolchain described in [the upstream documentation](README-UPSTREAM.md), then run `bash scripts/build.sh` from the repository root. Output is in `build/shell/`.

## Credits

Original PSP2XMB by [originalflava](https://github.com/originalflava/psp2xmb). Wave parameters from [psp2wpp](https://github.com/Princess-of-Sleeping/psp2wpp) by Princess-of-Sleeping. Built with VitaSDK and taiHEN.

Game Focused modifications were developed through AI-assisted coding, with human direction, testing and refinement.

See [upstream documentation](README-UPSTREAM.md) for original features and configuration.
