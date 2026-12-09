#pragma once

namespace SpideyUI
{
    // Oyunun orijinal "sp_fnt00.fnt" ve "font_big.fnt" fontlarini yukleyip
    // Vulkan 2D UI atlasina kaydeder. Birden fazla cagrilmasi guvenlidir.
    bool EnsureGameFontsLoaded();
    void ResetGameFontsState();
}