# Spider-Man (2002) — Modern PC Modernization & Hook Layer (`spidey-2027`)

A custom C++ hook library (`spider.dll`) and launcher project aimed at modernizing the 2002 PC port of *Spider-Man* (`SpideyPC.exe`) for modern Windows systems. This project replaces legacy DirectX 7 / DirectInput 7 dependencies with modern graphics and input pipelines while maintaining full compatibility with the original game binary.

## Current Features

* **Vulkan Rendering Backend:** Integrates `vulkan-1.dll` into the rendering pipeline to modernize frame presentation and improve compatibility on modern GPUs.
* **Modernized Input System (`PCInput`):**
  * Replaces legacy DirectInput 7 polling with native Win32 keyboard/mouse handling and modern controller support.
  * Hooks core engine input routines (`PCINPUT_GetMappedStates`, `PCINPUT_IsKeyPressed`, `PCINPUT_IsControllerButtonPressed`, `PCINPUT_UpdateMouse`) via memory signatures and function redirection (`PATCH_PUSH_RET`).
  * Full support for intro video skipping, shell menu navigation, and in-game character controls.
* **Alt+Tab & Focus Stability:** Resolves legacy exclusive fullscreen lockups, allowing seamless Alt+Tab window switching during intro cutscenes, menus, and active 3D gameplay.

## Architecture Overview

The project operates as a hybrid hook layer injected into the original `SpideyPC.exe`:

1. **Function Redirection (`PATCH_PUSH_RET`):** Locates target functions inside `SpideyPC.exe` via byte patterns and redirects execution flow to reimplemented C++ routines inside `spider.dll`.
2. **Input Abstraction (`PCInput.cpp`):** Translates modern hardware states into the bitmask action flags expected by the original game loop.
3. **Graphics Pipeline (`PCGfx` / Vulkan):** Bridges legacy DirectDraw/D3D7 calls with a modern Vulkan swapchain and renderer.

## Building

### Prerequisites
* Windows 10/11 (x86 / 32-bit target toolchain)
* CMake 3.20+
* MSVC (Visual Studio) or MinGW-w64 (32-bit)
* Vulkan SDK

### Build Steps
1. Clone the repository:
   ```bash
   git clone [https://github.com/](https://github.com/)<your-username>/spidey-2027.git
   cd spidey-2027