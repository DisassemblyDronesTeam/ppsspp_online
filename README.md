# PPSSPP-NativeUI

A modification for PPSSPP that replaces the emulator's built-in HLE (High-Level Emulation) interface windows with authentic system dialogs and XMB (CrossMediaBar) components from a real PlayStation Portable.

## Overview

By default, PPSSPP uses its own custom-rendered menus for system utilities (like saving data, on-screen keyboard, and network configuration). While fast and functional, they break the nostalgic immersion of the original console. 

This project restores the authentic PSP user experience by integrating real system modules and UI elements directly into the emulator.

## Features

* **Authentic Save/Load Utility (`sceUtilitySavedata`):** Replaces PPSSPP's modern save manager with the classic PSP system save/load screen, complete with original animations, icons, and sound effects.
* **XMB Network Integration (`sceUtilityNetconf`):** Restores the genuine PSP network connection wizard and XMB network settings menu instead of bypassing them.
* **Native System Dialogs:** Replaces emulator pop-ups (message boxes, error screens, and OSK — On-Screen Keyboard) with original PSP system overlays.
* **XMB Integration:** Brings missing CrossMediaBar elements and system behaviors into the emulation environment.

## Roadmap

- [x] Authentic Savedata screen
- [x] XMB Network connection dialog
- [ ] **sceUtilityScreenshot** (Screenshot PSP Menu)
- [ ] **sceUtilityGameSharing** (Game Sharing in XMB)

## Credits

* Based on the [PPSSPP](https://github.com/hrydgard/ppsspp) emulator by Henrik Rydgård and contributors.
