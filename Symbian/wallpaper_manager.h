#ifndef DRAGONSP_WALLPAPER_MANAGER_H
#define DRAGONSP_WALLPAPER_MANAGER_H

#include <e32std.h>
#include <w32std.h>

enum TDragonSPWallpaper
{
    EDragonSPWallpaperDragon = 0,
    EDragonSPWallpaperMidnight,
    EDragonSPWallpaperAurora,
    EDragonSPWallpaperCount
};

struct TDragonSPWallpaperSettings
{
    TInt selected;
};

void DragonSPDefaultWallpaper(TDragonSPWallpaperSettings& aSettings);
TInt DragonSPLoadWallpaper(TDragonSPWallpaperSettings& aSettings);
TInt DragonSPSaveWallpaper(const TDragonSPWallpaperSettings& aSettings);
void DragonSPDrawWallpaper(
    CWindowGc& aGc,
    TInt aWidth,
    TInt aHeight,
    const TDragonSPWallpaperSettings& aSettings
);

#endif
