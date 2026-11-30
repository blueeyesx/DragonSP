#include "wallpaper_manager.h"

#include <e32std.h>
#include <w32std.h>

namespace
{
    _LIT(KWallpaperFolder, "C:\\Data\\DragonSP\\");
    _LIT(KWallpaperFile, "C:\\Data\\DragonSP\\wallpaper.ini");

    void Fill(
        CWindowGc& aGc,
        TInt aX,
        TInt aY,
        TInt aW,
        TInt aH,
        TUint aColor)
    {
        if (aW <= 0 || aH <= 0)
            return;
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(TRgb(aColor));
        aGc.DrawRect(TRect(aX, aY, aX + aW, aY + aH));
    }

    void DrawDragonMark(CWindowGc& aGc, TInt aWidth, TInt aHeight, TUint aGlow)
    {
        const TInt cx = aWidth / 2;
        const TInt cy = aHeight / 2;
        const TInt unit = (aWidth < aHeight ? aWidth : aHeight) / 18;
        if (unit < 2)
            return;

        // Geometric dragon silhouette, drawn with inexpensive GDI rectangles.
        Fill(aGc, cx - unit, cy - 5 * unit, 2 * unit, 8 * unit, aGlow);
        Fill(aGc, cx - 5 * unit, cy - 3 * unit, 4 * unit, unit, aGlow);
        Fill(aGc, cx + unit, cy - 3 * unit, 4 * unit, unit, aGlow);
        Fill(aGc, cx - 7 * unit, cy - 4 * unit, 2 * unit, 3 * unit, aGlow);
        Fill(aGc, cx + 5 * unit, cy - 4 * unit, 2 * unit, 3 * unit, aGlow);
        Fill(aGc, cx - 3 * unit, cy + 2 * unit, 6 * unit, unit, aGlow);
        Fill(aGc, cx - 5 * unit, cy + 3 * unit, 2 * unit, 2 * unit, aGlow);
        Fill(aGc, cx + 3 * unit, cy + 3 * unit, 2 * unit, 2 * unit, aGlow);
    }
}

void DragonSPDefaultWallpaper(TDragonSPWallpaperSettings& aSettings)
{
    aSettings.selected = EDragonSPWallpaperDragon;
}

TInt DragonSPLoadWallpaper(TDragonSPWallpaperSettings& aSettings)
{
    RFs fs;
    TInt err = fs.Connect();
    if (err != KErrNone)
        return err;

    RFile file;
    err = file.Open(fs, KWallpaperFile, EFileRead | EFileShareReadersOnly);
    if (err == KErrNone)
    {
        TBuf8<16> value;
        err = file.Read(value);
        file.Close();
        if (err == KErrNone && value.Length() > 0)
        {
            const TInt selected = value[0] - '0';
            if (selected >= 0 && selected < EDragonSPWallpaperCount)
                aSettings.selected = selected;
            else
                err = KErrCorrupt;
        }
    }
    fs.Close();
    return err;
}

TInt DragonSPSaveWallpaper(const TDragonSPWallpaperSettings& aSettings)
{
    if (aSettings.selected < 0 || aSettings.selected >= EDragonSPWallpaperCount)
        return KErrArgument;

    RFs fs;
    TInt err = fs.Connect();
    if (err != KErrNone)
        return err;

    err = fs.MkDirAll(KWallpaperFolder);
    if (err != KErrNone && err != KErrAlreadyExists)
    {
        fs.Close();
        return err;
    }

    RFile file;
    err = file.Replace(fs, KWallpaperFile, EFileWrite | EFileShareExclusive);
    if (err == KErrNone)
    {
        TBuf8<4> value;
        value.Append((TUint8)('0' + aSettings.selected));
        value.Append('\n');
        err = file.Write(value);
        file.Close();
    }
    fs.Close();
    return err;
}

void DragonSPDrawWallpaper(
    CWindowGc& aGc,
    TInt aWidth,
    TInt aHeight,
    const TDragonSPWallpaperSettings& aSettings)
{
    TUint background = 0x0010182C;
    TUint glow = 0x0000DFFF;
    TUint accent = 0x002B70C5;

    if (aSettings.selected == EDragonSPWallpaperMidnight)
    {
        background = 0x00060816;
        glow = 0x003A78C8;
        accent = 0x00152B50;
    }
    else if (aSettings.selected == EDragonSPWallpaperAurora)
    {
        background = 0x00081724;
        glow = 0x0000C9B7;
        accent = 0x00204458;
    }

    Fill(aGc, 0, 0, aWidth, aHeight, background);

    // Low-cost diagonal bands provide depth without image decoding.
    Fill(aGc, 0, aHeight * 3 / 4, aWidth, aHeight / 4, accent);
    Fill(aGc, 0, aHeight * 7 / 8, aWidth, aHeight / 8, background);
    DrawDragonMark(aGc, aWidth, aHeight, glow);
}
