# WellLovely 2.0

Ghost client for Minecraft 1.8.9 — C++ DLL injected via JNI/JVMTI.

## Features

**52 modules** across combat, movement, render, and misc categories.

### v2.0 Highlights

- **StreamProof** — Overlay invisible to OBS, Discord, and all capture software (WDA_EXCLUDEFROMCAPTURE)
- **AutoDestruct** — Erase all traces: configs, Prefetch, registry entries, DLL memory
- **Per-Server Configs** — Auto-detect server IP and load matching config profiles
- **JNI Cache** — Centralized field/method ID caching for lower overhead
- **Target Manager** — Centralized entity iteration with FOV-based selection
- **Packet System** — C03/C04/C0A/C02 packet builders via addToSendQueue
- **BackTrack + Reach integration** — Past positions improve BB expansion direction
- **ClickAssist + AutoClicker integration** — Butterfly/jitter patterns from ClickAssist applied to AutoClicker

### Combat
Reach, Aimbot, AutoClicker, BackTrack, HitSelect, ReachLimiter, ClickAssist, TriggerBot, Velocity, Strafe

### Movement
Sprint, NoFall, Speed, Step, FastPlace, Fly, Clutch, BridgeAssist, BlockIn

### Render
ESP, Tracers, Nametags, NickHider, Hitboxes, Fullbright, StreamProof, ItemESP, ChestESP

### Misc
AutoDestruct, Configs, AutoSoup

## Multi-Client Support

Compile-time flags in `sdk/includes.h`:
- **Lunar Client** — `CUSTOM_CLIENT = true` (MCP names)
- **Badlion Client** — `BADLION_CLIENT = true` (Notch obfuscated names)
- **Forge/Vanilla** — both false (SRG names)

## Build

**Requirements:** Visual Studio 2026, C++17, x64

```
MSBuild WellLovely.vcxproj /p:Configuration=Release /p:Platform=x64
```

Output: `x64/Release/WellLovely.dll`

## Usage

Inject the DLL into a running Minecraft 1.8.9 process using a manual mapper. Press **INSERT** to toggle the menu. Press **HOME** to unload.

## Disclaimer

For educational purposes only. Use at your own risk.
