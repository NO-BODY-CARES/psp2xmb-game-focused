# psp2xmb-refined

An unofficial modification of [psp2xmb](https://github.com/originalflava/psp2xmb), based on v0.3.3, focused on organization, customization and quality-of-life improvements.

## Screenshots

<p align="center">
  <img src="docs/screenshots/refined-vita.png" width="48%">
  <img src="docs/screenshots/refined-emulators.png" width="48%">
</p>

## Changes

- Dedicated Vita, PSP and PS1 categories with matching icons.
- Consolidated existing media categories into a single Media category.
- Automatic classification of supported Adrenaline game bubbles.
- Improved folder artwork for Vita and Emulators, including console-specific icons where available.
- Extended `names.txt` support to ROMs, allowing custom display names alongside existing application renaming support.
- Per-item cache deletion via **Triangle → Change Icon → Delete cached icon**.

Adrenaline games require individual bubbles; direct library scanning is not included.

## Installation

Install the original v0.3.3 release first if PSP2XMB is not already installed. Back up your existing plugin, resources and `ux0:data/psp2xmb/` settings. Copy the modified build package's `ur0/` contents to `ur0:` and reboot.

The modified build replaces `ur0:tai/psp2xmb.suprx` and `ur0:data/psp2xmb/psp2xmb.rco`. Restore the backed-up files to roll back.

## Optional artwork

Custom console icons and a Ports category icon are available separately in [Releases](../../releases).

Copy the `custom/` folder to `ux0:data/psp2xmb/`.

Change the digit in `category1.png` (1-4) to match the custom category slot assigned to Ports, then select the custom PNG through the category's icon menu.

![Console icons preview](docs/screenshots/refined-console-icons.png)

## Building

Use Docker and the ScePaf/RCO toolchain described in [the upstream documentation](README-UPSTREAM.md), then run `bash scripts/build.sh` from the repository root. Output is in `build/shell/`.

## Credits

Original PSP2XMB by [originalflava](https://github.com/originalflava/psp2xmb). Wave parameters from [psp2wpp](https://github.com/Princess-of-Sleeping/psp2wpp). Built with VitaSDK and taiHEN. Modifications developed with AI assistance.

See [upstream documentation](README-UPSTREAM.md) for original features and configuration.
