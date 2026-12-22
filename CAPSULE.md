# CAPSULE (handoff for Claude; overwrite each session, <= 35 lines)

## 2026-12-22: GF update to upstream v0.4.1 (Stage 2, in progress)
Base: upstream v0.4.1 (595634768c94fb331f8b8d6c2b3efb8731e45f34), branch gf-update-v0.4.1.
Accepted upstream base was v0.3.3 (5945803...). Upstream releases since: v0.3.4, v0.4.0, v0.4.1.
Game Focused modifications carried forward onto v0.4.1:
- Category remap: Settings, Media, PS1, PSP, Vita, Network, Utilities, Emulators (IDs 0-7 unchanged, names/theme keys changed)
- Default rank GF_DEFAULT_RANK {7,4,2,1,0,6,5,3,8,9,10,11}, order 4327165089:;
- Bubble classification: bubble_hint, bubble_platform_id, pbp_platform, refresh_bubble_defaults
- Custom icon management: invalidate_game_icon, clear_game_icon, process_icon_clear, Refresh/Default icon
- AXP5 cache magic (0x35505841), distinct from upstream AXP3
- gf_detect: AXP2/AXP3 = original (prompt migrate), AXP4/AXP5 = refined (recognized)
- Migration folder limit 16→48, AXP3 detection added
- Console folder breadcrumbs, custom category icon normalization (9→Own PNG)
- Migration UI (gf_gate), artwork (cat_media/ps1/psp/vita icons + GXTs, RCO texture table)

## Next
1. Review main.cpp diff against both v0.4.1 and GF's 722f388 for completeness
2. Verify CODE_MAP.md is accurate (regenerate with scripts/map_repo.py if possible)
3. Build locally (VitaSDK + paf) before any push
4. Run migration tests (host, needs g++)

## Rules that bit this session
- No && in PowerShell; run commands separately
- No head/tail in PowerShell; use Select-Object
- rm -f is ambiguous in PowerShell; use Remove-Item -Force
