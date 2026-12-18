# Arcane Runes

**SKSE Plugin — Zero ESP Magic Rune Framework** *(Alpha)*

Inspired by *Strange Runes*, **Arcane Runes** projects counter-rotating, two-layer geometric spell circles onto your hands (and NPCs' hands) while casting or readying magic—built as a native C++ SKSE plugin with zero ESPs and zero Papyrus scripts.

> **Alpha Release Note:** Default hand positions are calibrated and tested on the author's setup, but Skyrim hand bone orientations, FOVs, gauntlets, and custom animation packs vary across mod lists. You may need to adjust rune offsets and tilts in the in-game **F1 SKSE Menu** (*General & Placement* + Live Preview modes).

## Features
- **2-Layer Arcane Artwork & 3 Styles:** Switch live between *Classic Arcane*, *Celestial Astral*, and *Minimalist Sigil* (`1024x1024` DXT5 `.dds` with full mipmaps).
- **12 Spell Categories:** Fire, Frost, Shock, Restoration, Sun / Dawn, Conjuration, Necromancy, Alteration, Illusion, Poison / Ash, Ward / Shield, and Ritual / Master.
- **Themed 3D Rune Particles:** All 12 spell categories emit custom particles with configurable count, scale, speed, glow, and cast boost.
- **Pose-Aware Smart Casting:**
  - *Aimed Spells & Wards* (Flames, Firebolt, Lightning Bolt, Wards): rotate smoothly to face your crosshair aim.
  - *Dual-Cast Fusion* (forward spells): merges left and right hands into one scaled centered shield.
  - *Self / Healing / Conjure / Banish / Turn Undead / Two-Handed Rituals*: stay flush against the palm(s).
  - *Staves*: keep forward-aimed casting alignment cleanly.
- **Master Two-Handed Ground Circle:** Projects a large counter-rotating magic circle beneath your feet on two-handed master spells.
- **Dynamic Real-Time Point Lighting:** Optional colored hand point light compatible with ENB, Community Shaders, and vanilla lighting.
- **Highly Customizable In-Game (`SKSE Menu Framework`):** Press **F1** to configure live previews, Left/Right & 1P/3P/NPC offsets and tilts, custom RGB + split Outer/Inner colors, spin speeds, glow, opacity, visibility filters, and shareable JSON presets.
- **Zero Save Bloat:** No `.esp`/`.esm`/`.esl` and no Papyrus scripts. Safe to install, update, or uninstall mid-save.

## Requirements
- **Required:** [SKSE64](https://skse.silverlock.org/)
- **Required:** [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)
- **Recommended:** [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) (for the in-game `F1` menu; without it, settings still load/save via `Data/SKSE/Plugins/ArcaneRunes.json`)

## Compatibility
- **Tested In-Game:** Skyrim Special Edition `1.6.1170` (Steam).
- **Compiled Cross-Version:** Built with `alandtse/CommonLibSSE-NG` (`SKSE::StructCompatibility::Independent` + Address Library) targeting SE `1.5.97`, AE `1.6.x`, and `1.7.x` (`1.5.97` and `1.7.x` are Address-Library compiled; untested in-game).

## Building from Source
Clone dependencies into `extern/`:
- `extern/vcpkg`
- `extern/CommonLibSSE-NG` (`alandtse/CommonLibSSE-NG`, `v20.1.0+`)
- `extern/SKSE-Menu-Framework-3`

Configure and build with CMake + MSVC (`Release|x64`), e.g.:
```powershell
cmake -B build/plugin -G "Visual Studio 17 2022" -A x64
cmake --build build/plugin --config Release
```

## Logs & Config Paths
- **Config:** `Data/SKSE/Plugins/ArcaneRunes.json`
- **Presets:** `Data/SKSE/Plugins/ArcaneRunes_Presets/`
- **Log:** `Documents/My Games/Skyrim Special Edition/SKSE/ArcaneRunes.log`
