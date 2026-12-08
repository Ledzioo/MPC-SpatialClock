# MPC Audio Renderer with Atmos to Windows Spatial API

Audio renderer for MPC video players (fork of MPC Audio Renderer): decodes TrueHD Atmos, E-AC-3 Atmos, DTS:X and then sends them as objects through Windows Spatial Sound (for use with Atmos for Headphones, DTS:X), with ReClock-style audio sync to the display refresh.
Also fixes MPC Audio Renderer for PCM playback when used with LAV Filters.

**Install**

1. Unzip the folder somewhere permanent.
2. Right-click `Installer.bat` → Run as administrator.
3. MPC: Options → Audio → Audio renderer: "MPC SpatialClock".
4. Audio decoder: TrueHD and E-AC-3 pass-through ON, DTS and AC-3 OFF.

Note: For MPC-HC with LAV audio decoder, disable PCM fallback when bitstreaming is unavailable.

To remove it: `Uninstaller.bat`, as administrator.

Windows 10/11 x64. Source: this repository (GPL-3.0). Includes OpenJOC (Apache-2.0) and FFmpeg.
