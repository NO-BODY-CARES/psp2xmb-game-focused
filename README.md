# PSP2XMB - Game Focused

An unofficial modification of [psp2xmb](https://github.com/originalflava/psp2xmb), based on v0.4.1, organized around Vita, PSP and PS1 games.

## Screenshots

<p align="center">
  <img src="docs/screenshots/gf-vita.png" width="48%">
  <img src="docs/screenshots/gf-emulators.png" width="48%">
</p>

## Changes

- Dedicated Vita, PSP and PS1 categories with matching icons and automatic classification of supported Adrenaline game bubbles.
- Consolidated existing media categories into a single Media category.
- Automatic classification of supported Adrenaline game bubbles.
- Custom folder artwork for Vita and Emulators, including console-specific icons where available.
- Extended `names.txt` support to ROMs, allowing custom display names alongside existing application renaming support.
- Gaming-first default category order: Vita, PSP, PS1, Emulators, Media, Utilities, Network, Settings, then custom categories.
- One-time migration of existing PSP2XMB configurations.
- **Triangle → Change Icon → Refresh icon** rebuilds cached artwork without removing its saved override; **Default icon** removes the override and refreshes the cache.

Adrenaline games require individual bubbles; direct library scanning is not included.

## Installation

Requires a compatible PSP2XMB v0.4.1 installation and its runtime resources. Existing Game Focused users should retain their configuration when updating. Back up your existing plugin, resources and `ux0:data/psp2xmb/` settings. Copy the modified build package's `ur0/` contents to `ur0:` and reboot.

The modified build replaces `ur0:tai/psp2xmb.suprx` and `ur0:data/psp2xmb/psp2xmb.rco`. Install both together. Restore the backed-up binaries and configuration to roll back.

On first use with an original configuration, choose **Migrate configuration** to reorganize recognized PSP/PS1 bubbles (including those in folders or custom categories) and consolidate media, or **Keep configuration and reorganize manually**. Both choices back up configuration files to `ux0:data/psp2xmb/backup/`; a full manual backup is still recommended. If you have not made one, choose manual reorganization. Existing Game Focused configurations are not migrated again.

### Custom themes

Rename `tex_game.png` to `tex_vita.png` and `tex_photo.png` to `tex_media.png` if you want to retain those theme icons. Music and Video no longer have separate icons; PSP and PS1 use `tex_psp.png` and `tex_ps1.png`. The same applies to `.32bit.png` files in either theme directory. No theme files are renamed automatically.

## Optional artwork

Custom console icons and a Ports category icon are available separately in [Releases](../../releases).

Copy the `custom/` folder to `ux0:data/psp2xmb/`.

Change the digit in `category1.png` (1-4) to match the custom category slot assigned to Ports, then select the custom PNG through the category's icon menu.

![Console and Ports icons preview](docs/screenshots/gf-console-icons.png)

## Building

Use Docker and the ScePaf/RCO toolchain described in [the upstream documentation](README-UPSTREAM.md), then run `bash scripts/build.sh` from the repository root. Output is in `build/shell/`.

## Credits

Original PSP2XMB by [originalflava](https://github.com/originalflava/psp2xmb). Wave parameters from [psp2wpp](https://github.com/Princess-of-Sleeping/psp2wpp). Built with VitaSDK and taiHEN. Modifications developed with AI assistance.

See [upstream documentation](README-UPSTREAM.md) for original features and configuration.
