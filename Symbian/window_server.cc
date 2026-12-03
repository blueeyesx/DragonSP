
#include "window_server.h"
#include "key_mapping.h"
#include "wallpaper_manager.h"

#include <e32base.h>
#include <w32std.h>
#include <f32file.h>
#include <fbs.h>

namespace
{
    const TUint KBackground = 0x0010182C;
    const TUint KPanel      = 0x001B2D49;
    const TUint KPanelLight = 0x00243D60;
    const TUint KBlue       = 0x002B70C5;
    const TUint KCyan       = 0x0000DFFF;
    const TUint KWhite      = 0x00FFFFFF;
    const TUint KMuted      = 0x0097B2CE;
    const TUint KDark       = 0x000A1220;

    _LIT(KLanguageFile, "C:\\Data\\DragonSP\\language.dat");
    _LIT(KViewFile, "C:\\Data\\DragonSP\\view.dat");
    _LIT(KQuickMenuFile, "C:\\Data\\DragonSP\\quick_menu.dat");
    _LIT(KLanguageFolder, "C:\\Data\\DragonSP\\");
    _LIT(KInputDebugFile, "C:\\Data\\DragonSP\\input_debug.log");
    const TInt KVisibleGridGames = 4;
    const TInt KVisibleListGames = 5;
    const TInt KVisibleAllGames = 8;

    // Temporary hardware-key diagnostics for Nokia E6. This records the
    // actual Window Server key fields before any key mapping is applied.
    void LogPhysicalKeyEvent(const TKeyEvent& aKey)
    {
        RFs fs;
        if (fs.Connect() != KErrNone)
            return;

        fs.MkDirAll(KLanguageFolder);

        RFile file;
        TInt err = file.Open(fs, KInputDebugFile,
                             EFileWrite | EFileShareAny);
        if (err != KErrNone)
            err = file.Create(fs, KInputDebugFile,
                              EFileWrite | EFileShareAny);

        if (err == KErrNone)
        {
            TBuf8<128> line;
            line.Append(_L8("KEY code="));
            line.AppendNum(aKey.iCode);
            line.Append(_L8(" scan="));
            line.AppendNum(aKey.iScanCode);
            line.Append(_L8(" modifiers="));
            line.AppendNum((TInt)aKey.iModifiers);
            line.Append(_L8(" repeats="));
            line.AppendNum((TInt)aKey.iRepeats);
            line.Append(_L8("\\n"));

            TInt position = 0;
            if (file.Seek(ESeekEnd, position) == KErrNone)
                file.Write(line);
            file.Close();
        }

        fs.Close();
    }

    void LoadLanguage(TInt& aLanguage)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        RFile file;
        if (file.Open(fs, KLanguageFile, EFileRead | EFileShareReadersOnly) == KErrNone)
        {
            TBuf8<4> data;
            if (file.Read(data) == KErrNone && data.Length() > 0)
                aLanguage = (data[0] == '1') ? 1 : 0;
            file.Close();
        }
        fs.Close();
    }

    void SaveLanguage(TInt aLanguage)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        fs.MkDirAll(KLanguageFolder);
        RFile file;
        if (file.Replace(fs, KLanguageFile, EFileWrite | EFileShareExclusive) == KErrNone)
        {
            TBuf8<1> data;
            data.Append((TUint8)(aLanguage ? '1' : '0'));
            file.Write(data);
            file.Close();
        }
        fs.Close();
    }

    void LoadView(TInt& aView)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        RFile file;
        if (file.Open(fs, KViewFile, EFileRead | EFileShareReadersOnly) == KErrNone)
        {
            TBuf8<4> data;
            if (file.Read(data) == KErrNone && data.Length() > 0)
            {
                const TInt value = data[0] - '0';
                if (value >= 0 && value <= 2) aView = value;
            }
            file.Close();
        }
        fs.Close();
    }

    void SaveView(TInt aView)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        fs.MkDirAll(KLanguageFolder);
        RFile file;
        if (file.Replace(fs, KViewFile, EFileWrite | EFileShareExclusive) == KErrNone)
        {
            TBuf8<1> data;
            data.Append((TUint8)('0' + aView));
            file.Write(data);
            file.Close();
        }
        fs.Close();
    }

    void LoadQuickMenu(TBool& aEnabled)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        RFile file;
        if (file.Open(fs, KQuickMenuFile, EFileRead | EFileShareReadersOnly) == KErrNone)
        {
            TBuf8<4> data;
            if (file.Read(data) == KErrNone && data.Length() > 0)
                aEnabled = (data[0] == '1');
            file.Close();
        }
        fs.Close();
    }

    void SaveQuickMenu(TBool aEnabled)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        fs.MkDirAll(KLanguageFolder);
        RFile file;
        if (file.Replace(fs, KQuickMenuFile, EFileWrite | EFileShareExclusive) == KErrNone)
        {
            TBuf8<1> data;
            data.Append((TUint8)(aEnabled ? '1' : '0'));
            file.Write(data);
            file.Close();
        }
        fs.Close();
    }

    const TDesC& KTitleRgbFile()
    {
        _LIT(KFile, "C:\\Data\\DragonSP\\title_rgb.dat");
        return KFile;
    }

    void LoadTitleRgb(TBool& aEnabled)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        RFile file;
        if (file.Open(fs, KTitleRgbFile(), EFileRead | EFileShareReadersOnly) == KErrNone)
        {
            TBuf8<4> data;
            if (file.Read(data) == KErrNone && data.Length() > 0)
                aEnabled = (data[0] != '0');
            file.Close();
        }
        fs.Close();
    }

    void SaveTitleRgb(TBool aEnabled)
    {
        RFs fs;
        if (fs.Connect() != KErrNone) return;
        fs.MkDirAll(KLanguageFolder);
        RFile file;
        if (file.Replace(fs, KTitleRgbFile(), EFileWrite | EFileShareExclusive) == KErrNone)
        {
            TBuf8<1> data;
            data.Append((TUint8)(aEnabled ? '1' : '0'));
            file.Write(data);
            file.Close();
        }
        fs.Close();
    }

    // Create the cover directory on the same preferred storage drive.
    // If mass storage (E:) is unavailable, fall back to internal storage (C:).
    void EnsureCoverFolder()
    {
        RFs fs;
        if (fs.Connect() != KErrNone)
            return;

        TInt err = fs.MkDirAll(_L("E:\\DragonSP\\Covers\\"));
        if (err != KErrNone)
            fs.MkDirAll(_L("C:\\DragonSP\\Covers\\"));

        fs.Close();
    }

    struct TDragonSPState;
    void ScanDragonSPGames(TDragonSPState& aState);

    struct TDragonSPState
    {
        // Global home-screen focus: 0=view tabs, 1=game carousel,
        // 2=quick actions, 3=bottom actions.
        TInt focusArea;
        TInt focusIndex;
        TInt selectedView;
        TInt selectedGame;
        TInt selectedMenu;
        TBool menuVisible;
        TBool quickMenuEnabled;
        TBool titleRgbEnabled;
        TBool menuInfoVisible;
        TInt menuInfoItem;
        TBool exitDialog;
        TBool running;
        TBool settingsVisible;
        TBool waitingForKey;
        TInt selectedBinding;
        TInt selectedSettingPage;
        TInt selectedSettingOption;
        TInt dialogFocus;
        TInt language; // 0 = English, 1 = Bahasa Indonesia
        TDragonSPKeyMap keyMap;
        TDragonSPWallpaperSettings wallpaper;
        RPointerArray<HBufC> gameNames;
        TInt gameCount;
        TInt gridScrollOffset;
        TInt listScrollOffset;
        TInt allGamesScrollOffset;
        TInt gridAnimationFromQ;
        TInt gridAnimationToQ;
        TInt gridAnimationOffsetQ;
        TInt gridAnimationFrame;
        TBool gridAnimationActive;
        TInt titleMarqueeGame;
        TInt titleMarqueeOffset;
        TInt titleMarqueeFrame;
        TBool pointerTracking;
        TInt pointerStartX;
        TInt pointerStartY;

        TDragonSPState()
            : focusArea(1),
              focusIndex(0),
              selectedView(0),
              selectedGame(0),
              selectedMenu(0),
              menuVisible(EFalse),
              quickMenuEnabled(EFalse),
              titleRgbEnabled(ETrue),
              menuInfoVisible(EFalse),
              menuInfoItem(0),
              exitDialog(EFalse),
              running(ETrue),
              settingsVisible(EFalse),
              waitingForKey(EFalse),
              selectedBinding(0),
              selectedSettingPage(-1),
              selectedSettingOption(0),
              dialogFocus(0),
              language(0),
              gameCount(0),
              gridScrollOffset(0),
              listScrollOffset(0),
              allGamesScrollOffset(0),
              gridAnimationFromQ(0),
              gridAnimationToQ(0),
              gridAnimationOffsetQ(0),
              gridAnimationFrame(0),
              gridAnimationActive(EFalse),
              titleMarqueeGame(-1),
              titleMarqueeOffset(0),
              titleMarqueeFrame(0),
              pointerTracking(EFalse),
              pointerStartX(0),
              pointerStartY(0)
        {
            DragonSPDefaultKeyMap(keyMap);
            DragonSPDefaultWallpaper(wallpaper);
            DragonSPLoadWallpaper(wallpaper);
            DragonSPLoadKeyMap(keyMap);
            LoadLanguage(language);
            LoadView(selectedView);
            LoadQuickMenu(quickMenuEnabled);
            LoadTitleRgb(titleRgbEnabled);
            EnsureCoverFolder();
            ScanDragonSPGames(*this);
        }

        ~TDragonSPState()
        {
            gameNames.ResetAndDestroy();
            gameNames.Close();
        }
    };

    void ScanDragonSPGames(TDragonSPState& aState)
    {
        aState.gameCount = 0;
        aState.gridScrollOffset = 0;
        aState.listScrollOffset = 0;
        aState.allGamesScrollOffset = 0;
        aState.gameNames.ResetAndDestroy();
        RFs fs;
        if (fs.Connect() != KErrNone) return;

        CDir* entries = NULL;
        fs.MkDirAll(_L("E:\\DragonSP\\"));
        TInt err = fs.GetDir(_L("E:\\DragonSP\\*"), KEntryAttNormal,
                             ESortByName, entries);
        if (err != KErrNone)
        {
            fs.MkDirAll(_L("C:\\DragonSP\\"));
            err = fs.GetDir(_L("C:\\DragonSP\\*"), KEntryAttNormal,
                            ESortByName, entries);
        }

        if (err == KErrNone && entries != NULL)
        {
            for (TInt i = 0; i < entries->Count(); ++i)
            {
                const TEntry& entry = (*entries)[i];
                if (entry.IsDir()) continue;
                TParsePtrC parsed(entry.iName);
                const TDesC& ext = parsed.Ext();
                if (ext.CompareF(_L(".gba")) != 0 &&
                    ext.CompareF(_L(".agb")) != 0) continue;
                HBufC* gameName = entry.iName.Alloc();
                if (gameName == NULL) break;
                const TInt appendError = aState.gameNames.Append(gameName);
                if (appendError != KErrNone)
                {
                    delete gameName;
                    break;
                }
                ++aState.gameCount;
            }
            delete entries;
        }
        fs.Close();
    }

    TInt FocusCount(const TDragonSPState& aState, TInt aArea)
    {
        switch (aArea)
        {
        case 0: return 1; // Single view-mode shortcut
        case 1: return (aState.gameCount > 0) ? aState.gameCount : 1; // Scanned ROMs
        case 2: return 1; // Reserved
        default: return 2; // Menu, Exit
        }
    }

    void SetFocus(TDragonSPState& aState, TInt aArea, TInt aIndex)
    {
        if (aArea < 0) aArea = 0;
        if (aArea > 3) aArea = 3;
        const TInt count = FocusCount(aState, aArea);
        if (aIndex < 0) aIndex = 0;
        if (aIndex >= count) aIndex = count - 1;
        aState.focusArea = aArea;
        aState.focusIndex = aIndex;
        if (aArea == 1) aState.selectedGame = aIndex;
        if (aArea == 2)
        {
            aState.selectedMenu = aIndex;
            aState.menuVisible = ETrue;
        }
    }

    // Focus nodes use logical 320x240 screen coordinates. Directional
    // movement selects the nearest control in the requested half-plane,
    // so D-pad navigation can cross between every home-screen region.
    void MoveGlobalFocus(TDragonSPState& aState, TDragonSPKeyAction aDirection)
    {
        // Modal layers own focus while visible. Directional movement never
        // activates an item; Select is the only activation command.
        if (aState.exitDialog)
        {
            if (aDirection == EDragonSPKeyLeft || aDirection == EDragonSPKeyRight)
                aState.dialogFocus = 1 - aState.dialogFocus;
            return;
        }

        if (aState.menuInfoVisible)
            return;

        if (aState.menuVisible)
        {
            if (aDirection == EDragonSPKeyUp && aState.selectedMenu > 0)
                --aState.selectedMenu;
            else if (aDirection == EDragonSPKeyDown && aState.selectedMenu < 10)
                ++aState.selectedMenu;
            return;
        }

        if (aState.settingsVisible)
        {
            if (aState.waitingForKey) return;
            if (aState.selectedSettingPage < 0)
            {
                // Settings categories are displayed as one vertical list.
                // Move exactly one row for each Up/Down key press.
                if (aDirection == EDragonSPKeyUp)
                    aState.selectedBinding =
                        (aState.selectedBinding + 5) % 6;
                else if (aDirection == EDragonSPKeyDown)
                    aState.selectedBinding =
                        (aState.selectedBinding + 1) % 6;
            }
            else if (aState.selectedSettingPage == 0)
            {
                if (aDirection == EDragonSPKeyLeft)
                    aState.selectedSettingOption = (aState.selectedSettingOption + 4) % 5;
                else if (aDirection == EDragonSPKeyRight)
                    aState.selectedSettingOption = (aState.selectedSettingOption + 1) % 5;
                else if (aDirection == EDragonSPKeyUp || aDirection == EDragonSPKeyDown)
                    aState.selectedSettingOption = 4;
            }
            else if (aState.selectedSettingPage == 5)
            {
                // Language choice is focused by arrows and applied only by OK.
                if (aDirection == EDragonSPKeyLeft)
                    aState.selectedSettingOption = (aState.selectedSettingOption + 2) % 3;
                else if (aDirection == EDragonSPKeyRight)
                    aState.selectedSettingOption = (aState.selectedSettingOption + 1) % 3;
                else if (aDirection == EDragonSPKeyUp || aDirection == EDragonSPKeyDown)
                    aState.selectedSettingOption = 2;
            }
            else
            {
                // Other setting subpages currently expose one actionable
                // Back row; up/down and left/right keep focus reachable.
                aState.selectedSettingOption = 0;
                if (aDirection == EDragonSPKeyUp || aDirection == EDragonSPKeyDown)
                    aState.selectedSettingOption = 0;
            }
            return;
        }

        // All Games view: four columns by two rows, moving by one cell horizontally
        // and by one complete row vertically. The viewport advances in 8-game pages.
        if (aState.focusArea == 1 && aState.selectedView == 2)
        {
            const TInt last = aState.gameCount > 0 ? aState.gameCount - 1 : 0;
            if (aDirection == EDragonSPKeyLeft && aState.selectedGame > 0)
                --aState.selectedGame;
            else if (aDirection == EDragonSPKeyRight && aState.selectedGame < last)
                ++aState.selectedGame;
            else if (aDirection == EDragonSPKeyUp && aState.selectedGame >= 4)
                aState.selectedGame -= 4;
            else if (aDirection == EDragonSPKeyDown && aState.selectedGame + 4 <= last)
                aState.selectedGame += 4;
            if (aState.selectedGame < aState.allGamesScrollOffset)
                aState.allGamesScrollOffset = (aState.selectedGame / KVisibleAllGames) * KVisibleAllGames;
            if (aState.selectedGame >= aState.allGamesScrollOffset + KVisibleAllGames)
                aState.allGamesScrollOffset = (aState.selectedGame / KVisibleAllGames) * KVisibleAllGames;
            aState.focusIndex = aState.selectedGame;
            return;
        }

        // Grid remains four cards wide and scrolls through the full ROM list.
        if (aState.focusArea == 1 && aState.selectedView != 1 &&
            (aDirection == EDragonSPKeyLeft || aDirection == EDragonSPKeyRight))
        {
            const TInt last = aState.gameCount > 0 ? aState.gameCount - 1 : 0;
            if (aDirection == EDragonSPKeyLeft && aState.selectedGame > 0)
                --aState.selectedGame;
            else if (aDirection == EDragonSPKeyRight && aState.selectedGame < last)
                ++aState.selectedGame;
            if (aState.selectedGame < aState.gridScrollOffset)
                aState.gridScrollOffset = aState.selectedGame;
            if (aState.selectedGame >= aState.gridScrollOffset + KVisibleGridGames)
                aState.gridScrollOffset = aState.selectedGame - KVisibleGridGames + 1;
            aState.focusIndex = aState.selectedGame;
            return;
        }

        // List mode scrolls vertically through the same scanned ROM collection.
        if (aState.focusArea == 1 && aState.selectedView == 1 &&
            (aDirection == EDragonSPKeyUp || aDirection == EDragonSPKeyDown))
        {
            const TInt last = aState.gameCount > 0 ? aState.gameCount - 1 : 0;
            if (aDirection == EDragonSPKeyUp && aState.selectedGame > 0)
                --aState.selectedGame;
            else if (aDirection == EDragonSPKeyDown && aState.selectedGame < last)
                ++aState.selectedGame;

            // Keep five rows visible while scrolling through the full ROM list.
            if (aState.selectedGame < aState.listScrollOffset)
                aState.listScrollOffset = aState.selectedGame;
            else if (aState.selectedGame >=
                     aState.listScrollOffset + KVisibleListGames)
                aState.listScrollOffset =
                    aState.selectedGame - KVisibleListGames + 1;
            const TInt maxOffset = aState.gameCount > KVisibleListGames
                ? aState.gameCount - KVisibleListGames : 0;
            if (aState.listScrollOffset > maxOffset)
                aState.listScrollOffset = maxOffset;
            aState.focusIndex = aState.selectedGame;
            return;
        }

        static const TInt nodeArea[7] = {0, 1,1,1,1, 3,3};
        static const TInt nodeIndex[7] = {0, 0,1,2,3, 0,1};
        static const TInt nodeX[7] = {290, 43,117,191,265, 44,276};
        static const TInt nodeY[7] = {59, 128,128,128,128, 226,226};
        TInt current = -1;
        for (TInt i = 0; i < 7; ++i)
            if (nodeArea[i] == aState.focusArea && nodeIndex[i] == aState.focusIndex) current = i;
        if (current < 0) current = 3;
        TInt best = -1;
        TInt bestScore = 0x7fffffff;
        for (TInt i = 0; i < 7; ++i)
        {
            if (i == current) continue;
            const TInt dx = nodeX[i] - nodeX[current];
            const TInt dy = nodeY[i] - nodeY[current];
            TBool eligible = EFalse;
            TInt primary = 0, secondary = 0;
            if (aDirection == EDragonSPKeyLeft && dx < 0) { eligible = ETrue; primary = -dx; secondary = dy; }
            else if (aDirection == EDragonSPKeyRight && dx > 0) { eligible = ETrue; primary = dx; secondary = dy; }
            else if (aDirection == EDragonSPKeyUp && dy < 0) { eligible = ETrue; primary = -dy; secondary = dx; }
            else if (aDirection == EDragonSPKeyDown && dy > 0) { eligible = ETrue; primary = dy; secondary = dx; }
            if (!eligible) continue;
            if (secondary < 0) secondary = -secondary;
            const TInt score = primary * primary + secondary * secondary * 2;
            if (score < bestScore) { bestScore = score; best = i; }
        }
        if (best < 0)
        {
            for (TInt i = 0; i < 7; ++i)
            {
                if (i == current) continue;
                const TInt dx = nodeX[i] - nodeX[current];
                const TInt dy = nodeY[i] - nodeY[current];
                const TInt primary = (aDirection == EDragonSPKeyLeft || aDirection == EDragonSPKeyRight) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
                const TInt secondary = (aDirection == EDragonSPKeyLeft || aDirection == EDragonSPKeyRight) ? (dy < 0 ? -dy : dy) : (dx < 0 ? -dx : dx);
                const TInt score = primary * primary + secondary * secondary * 2;
                if (score < bestScore) { bestScore = score; best = i; }
            }
        }
        if (best >= 0) SetFocus(aState, nodeArea[best], nodeIndex[best]);
    }

    void FillRect(
        CWindowGc& aGc,
        TInt aX,
        TInt aY,
        TInt aWidth,
        TInt aHeight,
        TUint aColor)
    {
        if (aWidth <= 0 || aHeight <= 0)
            return;

        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(TRgb(aColor));

        aGc.DrawRect(
            TRect(
                aX,
                aY,
                aX + aWidth,
                aY + aHeight
            )
        );
    }

    // Gradient palette values are authored as 0x00RRGGBB.
    // Use TRgb(red, green, blue), because TRgb(TUint32) expects legacy
    // 0x00BBGGRR ordering and would swap red and blue.
    void FillRgbRect(CWindowGc& aGc, TInt aX, TInt aY,
                     TInt aWidth, TInt aHeight, TUint aRgb)
    {
        if (aWidth <= 0 || aHeight <= 0)
            return;

        const TInt red = (aRgb >> 16) & 255;
        const TInt green = (aRgb >> 8) & 255;
        const TInt blue = aRgb & 255;

        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(TRgb(red, green, blue));
        aGc.DrawRect(TRect(aX, aY, aX + aWidth, aY + aHeight));
    }

    void FillRoundRect(
        CWindowGc& aGc,
        TInt aX,
        TInt aY,
        TInt aWidth,
        TInt aHeight,
        TInt aRadius,
        TUint aColor)
    {
        if (aWidth <= 0 || aHeight <= 0)
            return;

        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(TRgb(aColor));
        aGc.DrawRoundRect(
            TRect(aX, aY, aX + aWidth, aY + aHeight),
            TSize(aRadius, aRadius));
    }

    // Bright per-game RGB gradients. The first nine cards follow the
    // requested sequence; later cards use additional vivid deterministic hues.
    TUint CardGradientColor(TInt aGameIndex, TInt aBand)
    {
        static const TUint top[16] = {
            0x00FF2525, 0x0025F05A, 0x002A68FF, 0x00933BFF,
            0x00FF3FA8, 0x00FFE52B, 0x00FFC52E, 0x00FF781F,
            0x00E8EDF5, 0x0000DFFF, 0x0000D6B8, 0x00A8F000,
            0x00FF4D00, 0x004B7BFF, 0x00D92EFF, 0x00B7A0FF
        };
        static const TUint bottom[16] = {
            0x00A90D18, 0x000A9B35, 0x000D2FA8, 0x004B168F,
            0x00A81767, 0x00B88A08, 0x009B6410, 0x00B83B08,
            0x007D8798, 0x000078A8, 0x00007870, 0x00517D00,
            0x009B2600, 0x00213A9B, 0x008A1264, 0x00614AA8
        };
        // Use the ROM's sorted display position directly. The first nine
        // positions are fixed to the user's exact requested color order.
        // After position nine, rotate only through the extra vivid colors.
        TInt palette = 0;
        if (aGameIndex >= 0 && aGameIndex < 9)
            palette = aGameIndex;
        else
        {
            TInt extra = aGameIndex < 0 ? 0 : (aGameIndex - 9);
            palette = 9 + (extra % 7);
        }
        const TUint c1 = top[palette];
        const TUint c2 = bottom[palette];
        const TInt r1 = (c1 >> 16) & 255, g1 = (c1 >> 8) & 255, b1 = c1 & 255;
        const TInt r2 = (c2 >> 16) & 255, g2 = (c2 >> 8) & 255, b2 = c2 & 255;
        const TInt t = aBand < 0 ? 0 : (aBand > 10 ? 10 : aBand);
        const TInt r = r1 + ((r2 - r1) * t) / 10;
        const TInt g = g1 + ((g2 - g1) * t) / 10;
        const TInt b = b1 + ((b2 - b1) * t) / 10;
        return (TUint)((r << 16) | (g << 8) | b);
    }

    void FillCardGradient(CWindowGc& aGc, TInt aX, TInt aY,
                          TInt aWidth, TInt aHeight, TInt aRadius,
                          TInt aGameIndex)
    {
        if (aWidth <= 0 || aHeight <= 0) return;
        if (aRadius < 1) aRadius = 1;
        if (aRadius * 2 > aWidth) aRadius = aWidth / 2;
        if (aRadius * 2 > aHeight) aRadius = aHeight / 2;

        // Paint each scanline only inside the same rounded silhouette used
        // by the transparent cover mask. This prevents square RGB bands
        // from overwriting the card's rounded corners.
        for (TInt row = 0; row < aHeight; ++row)
        {
            TInt inset = 0;
            TInt edgeDistance = 0;
            if (row < aRadius)
                edgeDistance = aRadius - row - 1;
            else if (row >= aHeight - aRadius)
                edgeDistance = row - (aHeight - aRadius);

            if (edgeDistance > 0)
            {
                while (inset < aRadius)
                {
                    const TInt dx = aRadius - inset - 1;
                    if (dx * dx + edgeDistance * edgeDistance <=
                        aRadius * aRadius)
                        break;
                    ++inset;
                }
            }

            const TInt lineWidth = aWidth - 2 * inset;
            if (lineWidth <= 0) continue;
            const TInt band = (row * 11) / aHeight;
            FillRgbRect(aGc, aX + inset, aY + row, lineWidth, 1,
                        CardGradientColor(aGameIndex, band));
        }
    }

    // Font bitmap sederhana agar UI tidak bergantung
    // pada resource font Avkon.

    void GetGlyph(TChar aChar, TUint8 aRows[7])
    {
        for (TInt i = 0; i < 7; ++i)
            aRows[i] = 0;

        switch (aChar)
        {
        case 'A':
            { const TUint8 p[7] = {14,17,17,31,17,17,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'B':
            { const TUint8 p[7] = {30,17,17,30,17,17,30};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'C':
            { const TUint8 p[7] = {14,17,16,16,16,17,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'D':
            { const TUint8 p[7] = {30,17,17,17,17,17,30};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'E':
            { const TUint8 p[7] = {31,16,16,30,16,16,31};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'F':
            { const TUint8 p[7] = {31,16,16,30,16,16,16};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;        case 'G':
            { const TUint8 p[7] = {14,17,16,23,17,17,15};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'H':
            { const TUint8 p[7] = {17,17,17,31,17,17,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'I':
            { const TUint8 p[7] = {14,4,4,4,4,4,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'J':
            { const TUint8 p[7] = {7,2,2,2,18,18,12};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'K':
            { const TUint8 p[7] = {17,18,20,24,20,18,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'L':
            { const TUint8 p[7] = {16,16,16,16,16,16,31};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'M':
            { const TUint8 p[7] = {17,27,21,21,17,17,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'N':
            { const TUint8 p[7] = {17,25,21,19,17,17,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'O':
            { const TUint8 p[7] = {14,17,17,17,17,17,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'P':
            { const TUint8 p[7] = {30,17,17,30,16,16,16};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'Q':
            { const TUint8 p[7] = {14,17,17,17,21,18,13};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'R':
            { const TUint8 p[7] = {30,17,17,30,20,18,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'S':
            { const TUint8 p[7] = {15,16,16,14,1,1,30};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'T':
            { const TUint8 p[7] = {31,4,4,4,4,4,4};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'U':
            { const TUint8 p[7] = {17,17,17,17,17,17,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'V':
            { const TUint8 p[7] = {17,17,17,17,17,10,4};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'W':
            { const TUint8 p[7] = {17,17,17,21,21,21,10};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'X':
            { const TUint8 p[7] = {17,17,10,4,10,17,17};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'Y':
            { const TUint8 p[7] = {17,17,10,4,4,4,4};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case 'Z':
            { const TUint8 p[7] = {31,1,2,4,8,16,31};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '0':
            { const TUint8 p[7] = {14,17,19,21,25,17,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '1':
            { const TUint8 p[7] = {4,12,4,4,4,4,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '2':
            { const TUint8 p[7] = {14,17,1,2,4,8,31};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '3':
            { const TUint8 p[7] = {30,1,1,14,1,1,30};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '4':
            { const TUint8 p[7] = {2,6,10,18,31,2,2};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '5':
            { const TUint8 p[7] = {31,16,16,30,1,1,30};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '6':
            { const TUint8 p[7] = {14,16,16,30,17,17,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '7':
            { const TUint8 p[7] = {31,1,2,4,8,8,8};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '8':
            { const TUint8 p[7] = {14,17,17,14,17,17,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '9':
            { const TUint8 p[7] = {14,17,17,15,1,1,14};
              for (TInt i=0;i<7;++i) aRows[i]=p[i]; }
            break;
        case '-':
            aRows[3] = 14;
            break;
        default:
            break;
        }
    }

    void DrawTextBitmap(
        CWindowGc& aGc,
        const char* aText,
        TInt aX,
        TInt aY,
        TInt aScale,
        TUint aColor)
    {
        TInt x = aX;

        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(TRgb(aColor));

        while (*aText)
        {
            TUint8 rows[7];
            GetGlyph(*aText, rows);

            for (TInt row = 0; row < 7; ++row)
            {
                for (TInt col = 0; col < 5; ++col)
                {
                    if (rows[row] & (1 << (4 - col)))
                    {
                        aGc.DrawRect(
                            TRect(
                                x + col * aScale,
                                aY + row * aScale,
                                x + (col + 1) * aScale,
                                aY + (row + 1) * aScale
                            )
                        );
                    }
                }
            }

            x += 6 * aScale;
            ++aText;
        }
    }

    // Smooth RGB rainbow gradient for the dot-matrix game title.
    // Position is mapped through a six-colour RGB spectrum.
    TUint GameTitleRgb(TInt aPosition)
    {
        TInt p = aPosition % 1536;
        if (p < 0) p += 1536;
        TInt r = 0, g = 0, b = 0;
        if (p < 256) { r = 255; g = p; }
        else if (p < 512) { r = 511 - p; g = 255; }
        else if (p < 768) { g = 255; b = p - 512; }
        else if (p < 1024) { g = 1023 - p; b = 255; }
        else if (p < 1280) { r = p - 1024; b = 255; }
        else { r = 255; b = 1535 - p; }
        return (TUint)((r << 16) | (g << 8) | b);
    }

    // Draw a rounded LED dot-matrix title with a continuous RGB gradient.
    // Long titles scroll smoothly inside the same fixed header lane.
    void DrawMarqueeGameTitle(CWindowGc& aGc, const TDesC& aName,
                              TInt aX, TInt aY, TInt aScale,
                              TUint aColor, TInt aLaneWidth,
                              TInt aOffset, TBool aRgbEnabled)
    {
        const TInt length = aName.Length();
        const TInt charWidth = 6 * aScale;
        const TInt laneRight = aX + aLaneWidth;
        if (length <= 0 || charWidth <= 0 || aLaneWidth <= 0)
            return;

        const TBool scrolling = length * charWidth > aLaneWidth;
        const TInt cycleLength = scrolling ? length + 3 : length;
        const TInt cycleWidth = cycleLength * charWidth;
        const TInt copies = scrolling ? 2 : 1;

        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);

        for (TInt copy = 0; copy < copies; ++copy)
        {
            for (TInt i = 0; i < cycleLength; ++i)
            {
                TUint8 rows[7];
                if (i >= length)
                    for (TInt row = 0; row < 7; ++row) rows[row] = 0;
                else
                {
                    TChar ch(aName[i]);
                    const TUint code = ch.GetUpperCase();
                    GetGlyph((code >= 32 && code <= 126) ?
                             (TUint8)code : (TUint8)' ', rows);
                }

                const TInt glyphX = aX + copy * cycleWidth +
                                    i * charWidth - (scrolling ? aOffset : 0);
                for (TInt row = 0; row < 7; ++row)
                {
                    for (TInt col = 0; col < 5; ++col)
                    {
                        if (!(rows[row] & (1 << (4 - col))))
                            continue;
                        const TInt left = glyphX + col * aScale;
                        const TInt right = left + aScale;
                        const TInt clippedLeft = left < aX ? aX : left;
                        const TInt clippedRight = right > laneRight ? laneRight : right;
                        if (clippedLeft >= clippedRight)
                            continue;

                        const TInt gradientPosition =
                            ((left - aX) * 1536) / aLaneWidth;
                        aGc.SetBrushColor(TRgb(aRgbEnabled ?
                            GameTitleRgb(gradientPosition) : aColor));
                        const TInt top = aY + row * aScale;
                        aGc.DrawEllipse(TRect(clippedLeft, top,
                            clippedRight, top + aScale));
                    }
                }
            }
        }
    }

    void DrawGameTitle(CWindowGc& aGc, const TDesC& aName,
                       TInt aX, TInt aY, TInt aScale, TUint aColor,
                       TInt aMaxChars)
    {
        char label[32];
        TInt count = aName.Length();
        if (count > aMaxChars) count = aMaxChars;
        if (count > 30) count = 30;
        for (TInt i = 0; i < count; ++i)
        {
            TChar ch(aName[i]);
            const TUint code = ch.GetUpperCase();
            label[i] = (code >= 32 && code <= 126) ? (char)code : ' ';
        }
        label[count] = 0;
        DrawTextBitmap(aGc, label, aX, aY, aScale, aColor);
    }

    TUint ReadBmpU16(const TUint8* aData)
    {
        return (TUint)aData[0] | ((TUint)aData[1] << 8);
    }

    TUint32 ReadBmpU32(const TUint8* aData)
    {
        return (TUint32)aData[0] |
               ((TUint32)aData[1] << 8) |
               ((TUint32)aData[2] << 16) |
               ((TUint32)aData[3] << 24);
    }

    // Decode standard uncompressed 24-bit Windows BMP files ourselves.
    // CFbsBitmap::Load() expects Symbian bitmap data, not arbitrary .bmp files.
    TBool LoadBmp24(const TDesC& aPath, CFbsBitmap& aBitmap)
    {
        RFs fs;
        if (fs.Connect() != KErrNone)
            return EFalse;

        RFile file;
        TInt err = file.Open(fs, aPath, EFileRead | EFileShareReadersOnly);
        if (err != KErrNone)
        {
            fs.Close();
            return EFalse;
        }

        TBuf8<54> header;
        err = file.Read(header, 54);
        if (err != KErrNone || header.Length() != 54 ||
            header[0] != 'B' || header[1] != 'M')
        {
            file.Close();
            fs.Close();
            return EFalse;
        }

        const TUint32 pixelOffset = ReadBmpU32(header.Ptr() + 10);
        const TUint32 dibSize = ReadBmpU32(header.Ptr() + 14);
        const TInt32 width = (TInt32)ReadBmpU32(header.Ptr() + 18);
        const TInt32 signedHeight = (TInt32)ReadBmpU32(header.Ptr() + 22);
        const TUint planes = ReadBmpU16(header.Ptr() + 26);
        const TUint bitsPerPixel = ReadBmpU16(header.Ptr() + 28);
        const TUint32 compression = ReadBmpU32(header.Ptr() + 30);

        TInt height = signedHeight < 0 ? -signedHeight : signedHeight;
        if (dibSize < 40 || width <= 0 || width > 2048 ||
            height <= 0 || height > 4096 || planes != 1 ||
            bitsPerPixel != 24 || compression != 0)
        {
            file.Close();
            fs.Close();
            return EFalse;
        }

        const TInt rowBytes = ((width * 3 + 3) / 4) * 4;
        HBufC8* row = HBufC8::New(rowBytes);
        if (row == NULL ||
            aBitmap.Create(TSize(width, height), EColor16M) != KErrNone)
        {
            delete row;
            file.Close();
            fs.Close();
            return EFalse;
        }

        TPtr8 rowPtr = row->Des();
        for (TInt y = 0; y < height; ++y)
        {
            const TInt sourceY = signedHeight > 0 ? height - 1 - y : y;
            TInt position = (TInt)(pixelOffset + (TUint32)sourceY * rowBytes);
            err = file.Seek(ESeekStart, position);
            if (err != KErrNone)
                break;
            rowPtr.Zero();
            err = file.Read(rowPtr, rowBytes);
            if (err != KErrNone || rowPtr.Length() != rowBytes)
                break;
            aBitmap.SetScanLine(rowPtr, y);
        }

        delete row;
        file.Close();
        fs.Close();
        return err == KErrNone;
    }

        // Build a grayscale transparency mask for the Grid cover.
    // White keeps the cover visible; black reveals the live UI underneath.
    TBool CreateRoundedCoverMask(CFbsBitmap& aMask, TInt aSourceWidth,
                                 TInt aSourceHeight, TInt aDestWidth,
                                 TInt aDestHeight, TInt aRadius)
    {
        if (aSourceWidth <= 0 || aSourceHeight <= 0 ||
            aDestWidth <= 0 || aDestHeight <= 0 || aRadius <= 0)
            return EFalse;

        if (aMask.Create(TSize(aSourceWidth, aSourceHeight),
                         EGray256) != KErrNone)
            return EFalse;

        HBufC8* row = HBufC8::New(aSourceWidth);
        if (row == NULL)
            return EFalse;

        TPtr8 rowPtr = row->Des();
        for (TInt y = 0; y < aSourceHeight; ++y)
        {
            rowPtr.SetLength(aSourceWidth);
            rowPtr.Fill(0xFF);

            const TInt destY = (y * aDestHeight) / aSourceHeight;
            if (destY < aRadius || destY >= aDestHeight - aRadius)
            {
                const TInt localY = destY < aRadius
                    ? destY : aDestHeight - destY - 1;
                const TInt dy2 = 2 * aRadius - (2 * localY + 1);

                for (TInt x = 0; x < aSourceWidth; ++x)
                {
                    const TInt destX = (x * aDestWidth) / aSourceWidth;
                    if (destX >= aRadius &&
                        destX < aDestWidth - aRadius)
                        continue;

                    const TInt localX = destX < aRadius
                        ? destX : aDestWidth - destX - 1;
                    const TInt dx2 = 2 * aRadius - (2 * localX + 1);

                    if (dx2 * dx2 + dy2 * dy2 >
                        4 * aRadius * aRadius)
                        rowPtr[x] = 0x00;
                }
            }

            aMask.SetScanLine(rowPtr, y);
        }

        delete row;
        return ETrue;
    }

    // Cover filenames match the ROM basename. BMP support is independent
    // of ImageConversion so a missing JPEG decoder cannot prevent startup.
    TBool DrawGridGameCover(CWindowGc& aGc, const TDesC& aRomName,
                            TInt aX, TInt aY, TInt aWidth, TInt aHeight,
                            TInt aRadius)
    {
        TInt baseLength = aRomName.Length();
        for (TInt i = baseLength - 1; i >= 0; --i)
        {
            if (aRomName[i] == '.')
            {
                baseLength = i;
                break;
            }
        }
        if (baseLength <= 0)
            return EFalse;

        RFbsSession bitmapSession;
        if (bitmapSession.Connect() != KErrNone)
            return EFalse;

        TBool drawn = EFalse;
        for (TInt drive = 0; drive < 2 && !drawn; ++drive)
        {
            TFileName coverPath;
            if (drive == 0)
                coverPath.Copy(_L("E:\\DragonSP\\Covers\\"));
            else
                coverPath.Copy(_L("C:\\DragonSP\\Covers\\"));
            coverPath.Append(aRomName.Left(baseLength));
            coverPath.Append(_L(".bmp"));

            CFbsBitmap bitmap;
            if (LoadBmp24(coverPath, bitmap))
            {
                const TSize sourceSize = bitmap.SizeInPixels();
                CFbsBitmap mask;
                if (CreateRoundedCoverMask(mask, sourceSize.iWidth,
                        sourceSize.iHeight, aWidth, aHeight, aRadius))
                {
                    aGc.DrawBitmapMasked(
                        TRect(aX, aY, aX + aWidth, aY + aHeight),
                        &bitmap,
                        TRect(TPoint(0, 0), sourceSize),
                        &mask,
                        EFalse);
                    drawn = ETrue;
                }
            }
        }
        bitmapSession.Disconnect();
        return drawn;
    }


    // Draw a compact, correctly proportioned Game Boy Advance handheld.
    // Keep the screen and the A/B controls in separate, non-overlapping zones.
    // The colored card underneath is intentionally left untouched.
    void DrawGbaConsoleIcon(CWindowGc& aGc, TInt aX, TInt aY,
                            TInt aWidth, TInt aHeight)
    {
        if (aWidth < 8 || aHeight < 8)
            return;

        const TInt bodyW = aWidth * 86 / 100;
        const TInt bodyH = aHeight * 48 / 100;
        const TInt bodyX = aX + (aWidth - bodyW) / 2;
        const TInt bodyY = aY + (aHeight - bodyH) / 2;
        const TInt radius = bodyH / 4 > 0 ? bodyH / 4 : 1;

        FillRoundRect(aGc, bodyX, bodyY, bodyW, bodyH,
                      radius, 0x00D8D2E3);
        FillRoundRect(aGc, bodyX + 1, bodyY + 1,
                      bodyW - 2, bodyH - 2, radius, 0x00877F9B);
        FillRoundRect(aGc, bodyX + 2, bodyY + 2,
                      bodyW - 4, bodyH - 4, radius, 0x00D8D2E3);

        // Screen occupies only the center-left portion of the shell.
        const TInt screenW = bodyW * 32 / 100;
        const TInt screenH = bodyH * 60 / 100;
        const TInt screenX = bodyX + bodyW * 32 / 100;
        const TInt screenY = bodyY + (bodyH - screenH) / 2;
        FillRoundRect(aGc, screenX - 1, screenY - 1,
                      screenW + 2, screenH + 2, 1, 0x004C465D);
        FillRect(aGc, screenX, screenY, screenW, screenH, 0x0010182C);
        if (screenW > 3 && screenH > 3)
            FillRect(aGc, screenX + 1, screenY + 1,
                     screenW - 2, screenH - 2, 0x003B9B73);

        // D-pad stays in the left control bay.
        const TInt cx = bodyX + bodyW * 15 / 100;
        const TInt cy = bodyY + bodyH * 48 / 100;
        const TInt arm = bodyH / 5 > 1 ? bodyH / 5 : 2;
        const TInt thick = bodyH / 6 > 1 ? bodyH / 6 : 2;
        FillRect(aGc, cx - thick / 2, cy - arm,
                 thick, arm * 2, 0x003B3548);
        FillRect(aGc, cx - arm, cy - thick / 2,
                 arm * 2, thick, 0x003B3548);

        // A and B are two distinct buttons on the far right, outside the screen.
        const TInt buttonR = bodyH / 10 > 1 ? bodyH / 10 : 1;
        const TInt buttonAX = bodyX + bodyW * 85 / 100;
        const TInt buttonAY = bodyY + bodyH * 38 / 100;
        const TInt buttonBX = bodyX + bodyW * 76 / 100;
        const TInt buttonBY = bodyY + bodyH * 64 / 100;
        FillRoundRect(aGc, buttonAX - buttonR, buttonAY - buttonR,
                      buttonR * 2 + 1, buttonR * 2 + 1,
                      buttonR, 0x00C83F54);
        FillRoundRect(aGc, buttonBX - buttonR, buttonBY - buttonR,
                      buttonR * 2 + 1, buttonR * 2 + 1,
                      buttonR, 0x00D7A52B);

        // Small Start/Select keys sit below the screen, not on top of it.
        const TInt keyW = bodyW / 11 > 1 ? bodyW / 11 : 2;
        const TInt keyH = bodyH / 10 > 1 ? bodyH / 10 : 1;
        FillRoundRect(aGc, bodyX + bodyW * 43 / 100,
                      bodyY + bodyH * 82 / 100,
                      keyW, keyH, 1, 0x00635D70);
        FillRoundRect(aGc, bodyX + bodyW * 56 / 100,
                      bodyY + bodyH * 82 / 100,
                      keyW, keyH, 1, 0x00635D70);
    }

void DrawCard(
        CWindowGc& aGc,
        TInt aX,
        TInt aY,
        TInt aWidth,
        TInt aHeight,
        TInt aNumber,
        TBool aSelected)
    {
        FillRect(
            aGc,
            aX,
            aY,
            aWidth,
            aHeight,
            aSelected ? KCyan : KPanelLight
        );

        FillRect(
            aGc,
            aX + 3,
            aY + 3,
            aWidth - 6,
            aHeight - 6,
            KPanel
        );

        // Placeholder artwork.
        FillRect(
            aGc,
            aX + 10,
            aY + 10,
            aWidth - 20,
            aHeight - 38,
            KDark
        );

        // Dragon-like geometric emblem.
        FillRect(aGc, aX + aWidth / 2 - 3, aY + 20, 6, 28, KCyan);
        FillRect(aGc, aX + aWidth / 2 - 15, aY + 27, 12, 5, KBlue);
        FillRect(aGc, aX + aWidth / 2 + 3, aY + 27, 12, 5, KBlue);
        FillRect(aGc, aX + aWidth / 2 - 10, aY + 42, 20, 4, KCyan);

        if (aNumber < 10)
        {
            char title[] = "GAME 0";
            title[5] = '0' + aNumber;

            DrawTextBitmap(
                aGc,
                title,
                aX + 9,
                aY + aHeight - 23,
                1,
                KWhite
            );
        }
    }

    void DrawVirtualButton(
        CWindowGc& aGc,
        TInt aX,
        TInt aY,
        TInt aWidth,
        TInt aHeight,
        const char* aLabel,
        TUint aColor)
    {
        FillRect(aGc, aX, aY, aWidth, aHeight, KCyan);
        FillRect(
            aGc,
            aX + 2,
            aY + 2,
            aWidth - 4,
            aHeight - 4,
            aColor
        );

        TInt textWidth = 6 * 2 * 1;
        (void)textWidth;

        DrawTextBitmap(
            aGc,
            aLabel,
            aX + 9,
            aY + aHeight / 2 - 3,
            1,
            KWhite
        );
    }

    TInt SX(TInt v, TInt scale) { return v * scale; }

    void DrawDragonSP(
        CWindowGc& aGc,
        TInt aWidth,
        TInt aHeight,
        const TDragonSPState& aState)
    {
        DragonSPDrawWallpaper(aGc, aWidth, aHeight, aState.wallpaper);

        // The home screen is designed on a 320x240 logical canvas and
        // scaled to the device. This keeps the layout proportional on E6.
        const TInt sx = aWidth / 320 > 0 ? aWidth / 320 : 1;
        const TInt sy = aHeight / 240 > 0 ? aHeight / 240 : 1;
        const TInt sc = sx < sy ? sx : sy;
        const TInt fs = sc > 1 ? 2 : 1;

        // Keep the selected wallpaper visible behind the dark glass-style panels.

        // Header and brand.
        FillRect(aGc, 0, 0, aWidth, 38 * sy, 0x0010182C);
        FillRect(aGc, 0, 37 * sy, aWidth, 1 * sy, 0x003B526E);
        // Larger centered brand text, while keeping clear space above GAME LIBRARY.
        DrawTextBitmap(aGc, "DRAGONSP", 119 * sx, 5 * sy, fs + 1, KMuted);
        DrawTextBitmap(aGc, aState.language ? "PUSTAKA GAME" : "GAME LIBRARY", 18 * sx, 27 * sy, fs + 1, KWhite);

        // One compact shortcut cycles Grid -> List -> All Games.
        const TBool viewShortcutFocused =
            (!aState.settingsVisible && !aState.menuVisible &&
             aState.focusArea == 0);
        FillRoundRect(aGc, 274 * sx, 48 * sy, 32 * sx, 22 * sy,
                      7 * sc, viewShortcutFocused ? KCyan : 0x00202B3D);
        FillRoundRect(aGc, 276 * sx, 50 * sy, 28 * sx, 18 * sy,
                      5 * sc, 0x00243D60);
        const char* viewMark = aState.selectedView == 0 ? "G" :
                               (aState.selectedView == 1 ? "L" : "A");
        DrawTextBitmap(aGc, viewMark, 286 * sx, 56 * sy, fs + 1, KWhite);
        DrawTextBitmap(aGc, aState.language ? "MODE" : "VIEW",
                       238 * sx, 62 * sy, fs, KMuted);

        // GBA label and focused game title share the header row.
        // The title follows the currently selected game in Grid, List and All Games.
        DrawTextBitmap(aGc, "GBA", 18 * sx, 46 * sy, fs + 1, KMuted);
        if (aState.gameCount > 0 &&
            aState.selectedGame >= 0 &&
            aState.selectedGame < aState.gameCount)
        {
            // Match the GAME LIBRARY heading font. The title occupies a
            // fixed lane between GBA and the view-mode shortcut.
            const TInt titleScale = fs + 2;
            // Use the full header lane: after GBA and ending just before VIEW.
            const TInt titleLaneWidth = 174 * sx;
            DrawMarqueeGameTitle(aGc,
                *aState.gameNames[aState.selectedGame],
                58 * sx, 46 * sy, titleScale, KWhite,
                titleLaneWidth, aState.titleMarqueeOffset,
                aState.titleRgbEnabled);
        }
        // All Games has no separate heading so the square cover tiles
        // can use the full library area below the shared header.

        // The List selector switches the library to compact vertical rows:
        // a small cover at left and the game title at right.
        if (aState.selectedView == 1)
        {
            const TInt listStart = aState.listScrollOffset;
            TInt listCount = aState.gameCount - listStart;
            if (listCount > KVisibleListGames)
                listCount = KVisibleListGames;
            for (TInt i = 0; i < listCount; ++i)
            {
                const TInt gameIndex = listStart + i;
                const TInt y = (76 + i * 28) * sy;
                const TBool selected = (!aState.settingsVisible &&
                    aState.focusArea == 1 && aState.selectedGame == gameIndex);

                // A stronger two-layer focus frame makes the selected row easier to see.
                FillRoundRect(aGc, 7 * sx, y - sy, 306 * sx, 28 * sy,
                              6 * sc, selected ? KCyan : 0x00202B3D);
                FillCardGradient(aGc, 9 * sx, y, 302 * sx, 26 * sy,
                                 5 * sc, gameIndex);

                // Larger square artwork remains on the left of each List row.
                const TInt iconSize = 22 * sc;
                const TInt iconX = 17 * sx;
                const TInt iconY = y + (26 * sy - iconSize) / 2;
                FillCardGradient(aGc, iconX, iconY, iconSize, iconSize,
                                 4 * sc, gameIndex);
                const TBool hasListCover = DrawGridGameCover(
                    aGc, *aState.gameNames[gameIndex],
                    iconX, iconY, iconSize, iconSize, 4 * sc);
#if defined(DRAGONSP_GBA_CARD_ICON)
                if (!hasListCover)
                    DrawGbaConsoleIcon(aGc, iconX, iconY, iconSize, iconSize);
#else
                (void)hasListCover;
#endif
                // A real cover is drawn above only when its BMP file exists.
                // Slightly larger text, aligned vertically with the cover.
                DrawGameTitle(aGc, *aState.gameNames[gameIndex], 45 * sx,
                              y + 2 * sy, fs + 2,
                              selected ? KWhite : KMuted, 22);
            }
            if (aState.gameCount == 0)
                DrawTextBitmap(aGc, "NO GAMES FOUND", 92 * sx, 112 * sy, fs, KMuted);
        }
        else if (aState.selectedView == 2)
        {
            // All Games: four columns of square 1:1 cover tiles.
            // The cover fills the tile; no small game-title caption is drawn.
            const TInt start = aState.allGamesScrollOffset;
            TInt visibleCount = aState.gameCount - start;
            if (visibleCount > KVisibleAllGames) visibleCount = KVisibleAllGames;
            const TInt cardSize = 60 * sc;
            const TInt gapX = 14 * sx;
            const TInt rowY[2] = {79 * sy, 147 * sy};
            for (TInt i = 0; i < visibleCount; ++i)
            {
                const TInt gameIndex = start + i;
                const TInt col = i % 4;
                const TInt row = i / 4;
                const TInt x = 10 * sx + col * (cardSize + gapX);
                const TInt y = rowY[row];
                const TBool selected = (!aState.settingsVisible &&
                    aState.focusArea == 1 && aState.selectedGame == gameIndex);
                // Focus frame and cover are both square (1:1).
                FillRoundRect(aGc, x - 2 * sx, y - 2 * sy,
                              cardSize + 4 * sx, cardSize + 4 * sy, 8 * sc,
                              selected ? KCyan : 0x00202B3D);
                FillCardGradient(aGc, x, y, cardSize, cardSize, 7 * sc,
                                 gameIndex);
                const TBool hasAllGamesCover = DrawGridGameCover(
                    aGc, *aState.gameNames[gameIndex],
                    x, y, cardSize, cardSize, 7 * sc);
                // Show the small title only when no real cover is available.
                // When a cover exists, keep the cover card free of title text.
                if (!hasAllGamesCover)
                {
#if defined(DRAGONSP_GBA_CARD_ICON)
                    DrawGbaConsoleIcon(aGc, x, y, cardSize, cardSize);
#endif
                    DrawGameTitle(aGc, *aState.gameNames[gameIndex],
                                  x + 5 * sx, y + 49 * sy, fs,
                                  KWhite, 9);
                }
            }
            if (aState.gameCount == 0)
                DrawTextBitmap(aGc, "NO GAMES FOUND", 92 * sx, 125 * sy, fs, KMuted);
        }
        else
        {
            // Grid carousel: interpolate the horizontal content offset for
            // a short slide instead of replacing all four cards instantly.
            const TInt cardY = 96 * sy;
            const TInt cardW = 66 * sx;
            const TInt cardH = 64 * sy;
            const TInt gap = 8 * sx;
            const TInt stride = cardW + gap;
            const TInt visualOffsetQ = aState.gridAnimationActive ?
                aState.gridAnimationOffsetQ : aState.gridScrollOffset * 100;
            TInt firstGame = visualOffsetQ / 100;
            if (firstGame < 0) firstGame = 0;
            TInt visibleEnd = firstGame + KVisibleGridGames + 1;
            if (visibleEnd > aState.gameCount) visibleEnd = aState.gameCount;
            for (TInt gameIndex = firstGame; gameIndex < visibleEnd; ++gameIndex)
            {
                const TInt x = 10 * sx +
                    ((gameIndex * 100 - visualOffsetQ) * stride) / 100;
                const TBool selected = (!aState.settingsVisible &&
                    aState.focusArea == 1 && aState.selectedGame == gameIndex);
                FillRoundRect(aGc, x - 2 * sx, cardY - 2 * sy,
                              cardW + 4 * sx, cardH + 4 * sy, 9 * sc,
                              selected ? KCyan : 0x00202B3D);
                FillCardGradient(aGc, x, cardY, cardW, cardH, 8 * sc,
                                 gameIndex);
                // Real cover fills the card up to the focus frame.
                // Show the placeholder and small title only when no cover exists.
                // The bitmap mask makes the cover corners truly transparent.
                const TBool hasCover = DrawGridGameCover(
                    aGc, *aState.gameNames[gameIndex],
                    x, cardY, cardW, cardH, 8 * sc);
if (!hasCover)
                {
#if defined(DRAGONSP_GBA_CARD_ICON)
                    DrawGbaConsoleIcon(aGc, x, cardY, cardW, cardH);
#endif
                    // Retain the game title below the console illustration.
                    DrawGameTitle(aGc, *aState.gameNames[gameIndex],
                                  x + 5 * sx, cardY + 49 * sy, fs,
                                  KWhite, 9);
                }
            }
            if (aState.gameCount == 0)
                DrawTextBitmap(aGc, "NO GAMES FOUND", 92 * sx, 175 * sy, fs, KMuted);
            else
                for (TInt i = 0; i < KVisibleGridGames; ++i)
                    FillRect(aGc, (138 + i * 12) * sx, 166 * sy,
                             (i == aState.selectedGame - aState.gridScrollOffset) ? 5 * sx : 3 * sx,
                             3 * sy,
                             (i == aState.selectedGame - aState.gridScrollOffset) ? KCyan : KMuted);
        }

        // Optional Quick Menu is shown only in Grid mode when enabled in Display settings.
        if (aState.selectedView == 0 && aState.quickMenuEnabled)
        {
            const TInt panelX = 46 * sx;
            const TInt panelY = 178 * sy;
            const TInt panelW = 228 * sx;
            const TInt panelH = 39 * sy;
            FillRoundRect(aGc, panelX, panelY, panelW, panelH, 9 * sc, 0x00202B3D);
            FillRoundRect(aGc, panelX + 2 * sx, panelY + 2 * sy,
                          panelW - 4 * sx, panelH - 4 * sy, 8 * sc, 0x00192335);
            DrawTextBitmap(aGc, aState.language ? "MENU CEPAT" : "QUICK MENU",
                           142 * sx, 181 * sy, fs, KMuted);
            const char* quickItems[4] = {
                aState.language ? "MUAT" : "LOAD",
                aState.language ? "KATEGORI" : "CATEGORY",
                "CHEAT",
                aState.language ? "PENGATURAN" : "SETTINGS"
            };
            const TUint quickColors[4] = {0x006A493B, 0x003D3B66, 0x00452A69, 0x002B3658};
            for (TInt i = 0; i < 4; ++i)
            {
                const TInt x = (58 + i * 53) * sx;
                FillRoundRect(aGc, x, 190 * sy, 42 * sx, 18 * sy,
                              6 * sc, 0x00313B54);
                FillRoundRect(aGc, x + sx, 191 * sy, 40 * sx, 16 * sy,
                              5 * sc, quickColors[i]);
                FillRect(aGc, x + 17 * sx, 194 * sy, 8 * sx, 7 * sy, KCyan);
                DrawTextBitmap(aGc, quickItems[i], x + 2 * sx, 202 * sy, fs, KWhite);
            }
        }

        // Bottom actions.
        const TInt buttonY = 218 * sy;
        const TBool menuFocused = (!aState.settingsVisible && aState.focusArea == 3 && aState.focusIndex == 0);
        const TBool exitFocused = (!aState.settingsVisible && aState.focusArea == 3 && aState.focusIndex == 1);
        FillRoundRect(aGc, 8 * sx, buttonY, 72 * sx, 17 * sy, 9 * sc,
                      menuFocused ? KCyan : 0x00313B54);
        FillRoundRect(aGc, (aWidth / sx - 80) * sx, buttonY, 72 * sx, 17 * sy, 9 * sc,
                      exitFocused ? KCyan : 0x00313B54);
        DrawTextBitmap(aGc, aState.language ? "MENU" : "MENU", 25 * sx, 224 * sy, fs, KWhite);
        DrawTextBitmap(aGc, aState.language ? "KELUAR" : "EXIT", (aWidth / sx - 58) * sx, 224 * sy, fs, KWhite);

        if (aState.menuVisible)
        {
            const TInt panelX = 36 * sx;
            const TInt panelY = 40 * sy;
            const TInt panelW = 248 * sx;
            const TInt panelH = 184 * sy;
            FillRoundRect(aGc, panelX, panelY, panelW, panelH,
                          10 * sc, KCyan);
            FillRoundRect(aGc, panelX + 2 * sx, panelY + 2 * sy,
                          panelW - 4 * sx, panelH - 4 * sy,
                          8 * sc, KBackground);
            DrawTextBitmap(aGc, aState.language ? "MENU UTAMA" : "MAIN MENU",
                           50 * sx, 55 * sy, fs + 1, KCyan);
            const char* items[11] = {
                aState.language ? "SEMUA GAME" : "ALL GAMES",
                "GRID", "LIST",
                "RESUME",
                aState.language ? "PINDAI GAME" : "SCAN GAME",
                aState.language ? "LOAD & SAVE STATE GAME" : "LOAD & SAVE STATE GAME",
                "CHEAT",
                "LINK REMOTE & LOCAL",
                aState.language ? "PENGATURAN" : "SETTINGS",
                aState.language ? "KIRIM LOG" : "SEND LOG",
                aState.language ? "KELUAR" : "EXIT"
            };
            for (TInt i = 0; i < 11; ++i)
            {
                const TInt itemY = (64 + i * 14) * sy;
                const TBool selected = (i == aState.selectedMenu);
                FillRoundRect(aGc, 44 * sx, itemY, 232 * sx, 13 * sy,
                              4 * sc, selected ? KCyan : KPanel);
                DrawTextBitmap(aGc, items[i], 52 * sx, (itemY / sy + 4) * sy,
                               fs, selected ? KDark : KWhite);
            }
        }

        if (aState.menuInfoVisible)
        {
            FillRoundRect(aGc, 38 * sx, 82 * sy, 244 * sx, 76 * sy,
                          9 * sc, KCyan);
            FillRoundRect(aGc, 40 * sx, 84 * sy, 240 * sx, 72 * sy,
                          8 * sc, KPanel);
            DrawTextBitmap(aGc, aState.language ? "FITUR BELUM TERHUBUNG" : "FEATURE NOT CONNECTED",
                           52 * sx, 104 * sy, fs, KCyan);
            DrawTextBitmap(aGc, aState.language ? "FUNGSI INI BELUM AKTIF" : "THIS FEATURE IS NOT ACTIVE",
                           52 * sx, 124 * sy, fs, KWhite);
            DrawTextBitmap(aGc, aState.language ? "TEKAN OK UNTUK KEMBALI" : "PRESS OK TO RETURN",
                           52 * sx, 144 * sy, fs, KMuted);
        }

        if (aState.settingsVisible)
        {
            FillRect(aGc, 0, 38 * sy, aWidth, aHeight - 38 * sy, KBackground);
            DrawTextBitmap(aGc, aState.language ? "PENGATURAN" : "SETTINGS", 20 * sx, 48 * sy, fs + 1, KCyan);
            if (aState.selectedSettingPage < 0)
            {
                const char* sections[6] = {aState.language ? "TAMPILAN" : "DISPLAY", aState.language ? "WALLPAPER" : "WALLPAPER", aState.language ? "AUDIO" : "AUDIO", aState.language ? "INPUT" : "INPUT", aState.language ? "SISTEM" : "SYSTEM", aState.language ? "BAHASA" : "LANGUAGE"};
                for (TInt i = 0; i < 6; ++i)
                {
                    const TInt y = (58 + i * 27) * sy;
                    FillRoundRect(aGc, 12 * sx, y, (aWidth / sx - 24) * sx, 23 * sy,
                        7 * sc, i == aState.selectedBinding ? KBlue : KPanel);
                    DrawTextBitmap(aGc, sections[i], 20 * sx, y + 8 * sy, fs, KWhite);
                }
            }
            else
            {
                const char* titles[6] = {aState.language ? "PENGATURAN TAMPILAN" : "DISPLAY SETTINGS", aState.language ? "PENGELOLA WALLPAPER" : "WALLPAPER MANAGER", aState.language ? "PENGATURAN AUDIO" : "AUDIO SETTINGS", aState.language ? "PENGATURAN TOMBOL" : "INPUT KEY MAPPING", aState.language ? "PENGATURAN SISTEM" : "SYSTEM SETTINGS", aState.language ? "PILIH BAHASA" : "LANGUAGE"};
                DrawTextBitmap(aGc, titles[aState.selectedSettingPage], 20 * sx, 66 * sy, fs, KWhite);
                FillRoundRect(aGc, 12 * sx, 84 * sy, (aWidth / sx - 24) * sx, 88 * sy, 8 * sc, KPanel);
                if (aState.selectedSettingPage == 0)
                {
                    DrawTextBitmap(aGc, aState.language ? "MENU CEPAT DI MODE GRID" : "QUICK MENU IN GRID MODE", 20 * sx, 94 * sy, fs, KCyan);
                    FillRoundRect(aGc, 20 * sx, 103 * sy, 126 * sx, 22 * sy, 6 * sc,
                                  aState.selectedSettingOption == 0 ? KCyan : (aState.quickMenuEnabled ? KBlue : KPanelLight));
                    FillRoundRect(aGc, 154 * sx, 103 * sy, 126 * sx, 22 * sy, 6 * sc,
                                  aState.selectedSettingOption == 1 ? KCyan : (!aState.quickMenuEnabled ? KBlue : KPanelLight));
                    DrawTextBitmap(aGc, aState.language ? "AKTIF" : "ON", 66 * sx, 111 * sy, fs, KWhite);
                    DrawTextBitmap(aGc, aState.language ? "NONAKTIF" : "OFF", 194 * sx, 111 * sy, fs, KWhite);

                    DrawTextBitmap(aGc, aState.language ? "EFEK JUDUL RGB DOT MATRIX" : "RGB DOT MATRIX TITLE", 20 * sx, 133 * sy, fs, KCyan);
                    FillRoundRect(aGc, 20 * sx, 142 * sy, 126 * sx, 22 * sy, 6 * sc,
                                  aState.selectedSettingOption == 2 ? KCyan : (aState.titleRgbEnabled ? KBlue : KPanelLight));
                    FillRoundRect(aGc, 154 * sx, 142 * sy, 126 * sx, 22 * sy, 6 * sc,
                                  aState.selectedSettingOption == 3 ? KCyan : (!aState.titleRgbEnabled ? KBlue : KPanelLight));
                    DrawTextBitmap(aGc, aState.language ? "AKTIF" : "ON", 66 * sx, 150 * sy, fs, KWhite);
                    DrawTextBitmap(aGc, aState.language ? "NONAKTIF" : "OFF", 194 * sx, 150 * sy, fs, KWhite);
                    DrawTextBitmap(aGc, aState.language ? "ARAH / OK UNTUK PILIH" : "ARROWS / OK TO SELECT", 20 * sx, 168 * sy, fs, KMuted);
                }
                else if (aState.selectedSettingPage == 5)
                {
                    DrawTextBitmap(aGc, aState.language ? "PILIH BAHASA" : "SELECT LANGUAGE", 22 * sx, 98 * sy, fs, KCyan);
                    FillRoundRect(aGc, 20 * sx, 116 * sy, 126 * sx, 25 * sy, 7 * sc,
                                  aState.selectedSettingOption == 0 ? KCyan : (aState.language == 1 ? KBlue : KPanelLight));
                    FillRoundRect(aGc, 154 * sx, 116 * sy, 126 * sx, 25 * sy, 7 * sc,
                                  aState.selectedSettingOption == 1 ? KCyan : (aState.language == 0 ? KBlue : KPanelLight));
                    DrawTextBitmap(aGc, "INDONESIA", 28 * sx, 125 * sy, fs, KWhite);
                    DrawTextBitmap(aGc, "ENGLISH", 184 * sx, 125 * sy, fs, KWhite);
                    DrawTextBitmap(aGc, aState.language ? "KIRI / KANAN UNTUK MEMILIH" : "LEFT / RIGHT TO CHANGE", 20 * sx, 166 * sy, fs, KMuted);
                }
                else
                    DrawTextBitmap(aGc, "OPTIONS", 22 * sx, 98 * sy, fs, KCyan);
                FillRoundRect(aGc, 12 * sx, 178 * sy, 92 * sx, 22 * sy, 7 * sc,
                              ((aState.selectedSettingPage == 5 && aState.selectedSettingOption == 2) ||
                               (aState.selectedSettingPage == 0 && aState.selectedSettingOption == 4)) ? KCyan : KPanel);
                DrawTextBitmap(aGc, aState.language ? "KEMBALI" : "BACK", 22 * sx, 186 * sy, fs, KWhite);
            }

            // Persistent Settings navigation: Home on the left, Back on the right.
            FillRoundRect(aGc, 8 * sx, 218 * sy, 72 * sx, 17 * sy,
                          8 * sc, 0x002B70C5);
            FillRoundRect(aGc, (aWidth / sx - 80) * sx, 218 * sy,
                          72 * sx, 17 * sy, 8 * sc, 0x002B70C5);
            DrawTextBitmap(aGc, "HOME", 27 * sx, 224 * sy, fs, KWhite);
            DrawTextBitmap(aGc, aState.language ? "KEMBALI" : "BACK",
                           (aWidth / sx - 66) * sx, 224 * sy, fs, KWhite);
        }

        if (aState.exitDialog)
        {
            const TInt boxWidth = aWidth - 100 * sx;
            const TInt boxHeight = 50 * sy;
            const TInt boxX = 50 * sx;
            const TInt boxY = (aHeight - boxHeight) / 2;
            FillRoundRect(aGc, boxX, boxY, boxWidth, boxHeight, 9 * sc, KCyan);
            FillRoundRect(aGc, boxX + 2 * sx, boxY + 2 * sy,
                          boxWidth - 4 * sx, boxHeight - 4 * sy, 8 * sc, KPanel);
            DrawTextBitmap(aGc, aState.language ? "KELUAR DARI DRAGONSP?" : "EXIT DRAGONSP?",
                           boxX + 12 * sx, boxY + 9 * sy, fs, KWhite);
            FillRoundRect(aGc, boxX + 10 * sx, boxY + 29 * sy, 92 * sx, 16 * sy,
                          6 * sc, aState.dialogFocus == 0 ? KCyan : KPanelLight);
            FillRoundRect(aGc, boxX + 112 * sx, boxY + 29 * sy, 92 * sx, 16 * sy,
                          6 * sc, aState.dialogFocus == 1 ? KCyan : KPanelLight);
            DrawTextBitmap(aGc, aState.language ? "YA" : "YES", boxX + 43 * sx,
                           boxY + 33 * sy, fs, KWhite);
            DrawTextBitmap(aGc, aState.language ? "BATAL" : "CANCEL", boxX + 139 * sx,
                           boxY + 33 * sy, fs, KWhite);
        }
    }

    void ActivateMainMenuItem(TDragonSPState& aState)
    {
        const TInt item = aState.selectedMenu;
        aState.menuVisible = EFalse;
        if (item == 0 || item == 1 || item == 2)
        {
            aState.selectedView = item == 0 ? 2 : (item == 1 ? 0 : 1);
            SaveView(aState.selectedView);
            aState.focusArea = 1;
            if (aState.selectedGame >= aState.gameCount)
                aState.selectedGame = aState.gameCount > 0 ? aState.gameCount - 1 : 0;
            aState.gridScrollOffset = aState.selectedGame >= KVisibleGridGames ?
                aState.selectedGame - KVisibleGridGames + 1 : 0;
            aState.allGamesScrollOffset =
                (aState.selectedGame / KVisibleAllGames) * KVisibleAllGames;
            aState.focusIndex = aState.selectedGame;
        }
        else if (item == 3)
        {
            aState.focusArea = 1;
            aState.focusIndex = aState.selectedGame;
        }
        else if (item == 4)
        {
            ScanDragonSPGames(aState);
            if (aState.selectedGame >= aState.gameCount)
                aState.selectedGame = aState.gameCount > 0 ? aState.gameCount - 1 : 0;
            aState.focusArea = 1;
            aState.focusIndex = aState.selectedGame;
            aState.gridScrollOffset = 0;
            aState.allGamesScrollOffset = 0;
        }
        else if (item == 8)
        {
            aState.settingsVisible = ETrue;
            aState.waitingForKey = EFalse;
            aState.selectedBinding = 0;
            aState.selectedSettingPage = -1;
        }
        else if (item == 10)
        {
            aState.exitDialog = ETrue;
            aState.dialogFocus = 0;
        }
        else
        {
            // These menu destinations are visible, but their subsystems
            // are not yet implemented in this build.
            aState.menuInfoItem = item;
            aState.menuInfoVisible = ETrue;
        }
    }

    void HandleTap(
        TDragonSPState& aState,
        TInt aX,
        TInt aY,
        TInt aWidth,
        TInt aHeight)
    {
        const TInt sx = aWidth / 320 > 0 ? aWidth / 320 : 1;
        const TInt sy = aHeight / 240 > 0 ? aHeight / 240 : 1;
        const TInt x = aX / sx;
        const TInt y = aY / sy;

        if (aState.menuInfoVisible)
        {
            aState.menuInfoVisible = EFalse;
            return;
        }
        if (aState.menuVisible)
        {
            if (x >= 44 && x < 276 && y >= 64 && y < 218)
            {
                const TInt item = (y - 64) / 14;
                if (item >= 0 && item < 11)
                {
                    aState.selectedMenu = item;
                    ActivateMainMenuItem(aState);
                }
            }
            else if (x < 36 || x >= 284 || y < 40 || y >= 224)
                aState.menuVisible = EFalse;
            return;
        }

        // Exit confirmation is modal: process its buttons before the
        // home-screen footer so Cancel can never be interpreted as Exit.
        if (aState.exitDialog)
        {
            const TInt boxX = 50;
            const TInt boxY = 95;
            const TInt yesLeft = boxX + 10;
            const TInt yesRight = boxX + 102;
            const TInt cancelLeft = boxX + 112;
            const TInt cancelRight = boxX + 204;
            const TInt buttonTop = boxY + 29;
            const TInt buttonBottom = boxY + 45;

            if (y >= buttonTop && y <= buttonBottom &&
                x >= yesLeft && x <= yesRight)
                aState.running = EFalse;
            else
                aState.exitDialog = EFalse;
            return;
        }

        if (aState.settingsVisible && y >= 218 && y <= 240)
        {
            if (x < 85)
            {
                // Home always closes Settings and returns to the library home screen.
                aState.settingsVisible = EFalse;
                aState.menuVisible = EFalse;
                aState.menuInfoVisible = EFalse;
                aState.waitingForKey = EFalse;
                aState.selectedSettingPage = -1;
                aState.focusArea = 1;
                aState.focusIndex = aState.selectedGame;
                aState.pointerTracking = EFalse;
            }
            else if (x >= 240)
            {
                // Back leaves the current settings page, or Settings itself.
                if (aState.selectedSettingPage >= 0)
                {
                    aState.selectedSettingPage = -1;
                    aState.selectedSettingOption = 0;
                    aState.waitingForKey = EFalse;
                }
                else
                {
                    aState.settingsVisible = EFalse;
                    aState.menuVisible = EFalse;
                    aState.focusArea = 1;
                    aState.focusIndex = aState.selectedGame;
                    aState.pointerTracking = EFalse;
                }
            }
            return;
        }

        if (y >= 218 && y <= 240)
        {
            if (x < 85)
            {
                SetFocus(aState, 3, 0);
                aState.menuVisible = !aState.menuVisible;
                aState.exitDialog = EFalse;
            }
            else if (x >= 240)
            {
                SetFocus(aState, 3, 1);
                if (aState.settingsVisible)
                {
                    if (aState.selectedSettingPage >= 0)
                        aState.selectedSettingPage = -1;
                    else
                    {
                        aState.settingsVisible = EFalse;
                        aState.menuVisible = EFalse;
                        aState.focusArea = 1;
                        aState.focusIndex = aState.selectedGame;
                        aState.pointerTracking = EFalse;
                    }
                    aState.waitingForKey = EFalse;
                }
                else
                    aState.exitDialog = ETrue;
            }
            return;
        }

        if (aState.settingsVisible)
        {
            if (aState.selectedSettingPage < 0 && y >= 58 && y < 220)
            {
                const TInt row = (y - 58) / 27;
                if (row >= 0 && row < 6)
                {
                    aState.selectedBinding = row;
                    aState.selectedSettingPage = row;
                }
            }
            else if (aState.selectedSettingPage == 0 && y >= 84 && y < 170)
            {
                const TInt choice = x < 160 ? 0 : 1;
                if (y < 132)
                {
                    aState.quickMenuEnabled = (choice == 0);
                    SaveQuickMenu(aState.quickMenuEnabled);
                    aState.selectedSettingOption = choice;
                }
                else
                {
                    aState.titleRgbEnabled = (choice == 0);
                    SaveTitleRgb(aState.titleRgbEnabled);
                    aState.selectedSettingOption = 2 + choice;
                }
            }
            else if (aState.selectedSettingPage == 1 && y >= 84 && y < 170)
            {
                const TInt choice = (y - 84) / 28;
                if (choice >= 0 && choice < EDragonSPWallpaperCount)
                {
                    aState.wallpaper.selected = choice;
                    DragonSPSaveWallpaper(aState.wallpaper);
                }
            }
            else if (aState.selectedSettingPage == 3 && y >= 84 && y < 205)
            {
                aState.selectedBinding = (y - 84) / 9;
                aState.waitingForKey = ETrue;
            }
            return;
        }

        // Quick Menu touch actions are available only in enabled Grid mode.
        if (aState.selectedView == 0 && aState.quickMenuEnabled &&
            y >= 190 && y <= 209 && x >= 55 && x < 270)
        {
            const TInt item = (x - 58) / 53;
            if (item == 3)
            {
                aState.settingsVisible = ETrue;
                aState.selectedBinding = 0;
                aState.selectedSettingPage = -1;
            }
            else if (item >= 0 && item < 3)
            {
                aState.menuInfoItem = item;
                aState.menuInfoVisible = ETrue;
            }
            return;
        }

        // Single shortcut cycles through the three library layouts.
        if (y >= 48 && y <= 72 && x >= 270 && x <= 310)
        {
            aState.focusArea = 0;
            aState.focusIndex = 0;
            aState.selectedView = (aState.selectedView + 1) % 3;
            SaveView(aState.selectedView);
            aState.focusArea = 1;
            aState.focusIndex = aState.selectedGame;
            return;
        }
        if (aState.selectedView == 1 && y >= 76 && y < 216 &&
            x >= 7 && x < 313)
        {
            const TInt row = (y - 76) / 28;
            const TInt gameIndex = aState.listScrollOffset + row;
            if (row >= 0 && row < KVisibleListGames &&
                gameIndex < aState.gameCount)
                SetFocus(aState, 1, gameIndex);
            return;
        }
        if (aState.selectedView == 2 && y >= 90 && y < 210 &&
            x >= 8 && x < 312)
        {
            const TInt col = (x - 10) / 74;
            const TInt row = y < 149 ? 0 : 1;
            const TInt gameIndex = aState.allGamesScrollOffset + row * 4 + col;
            if (col >= 0 && col < 4 && gameIndex < aState.gameCount)
                SetFocus(aState, 1, gameIndex);
            return;
        }
        if (aState.selectedView == 0 && y >= 94 && y <= 164 &&
            x >= 8 && x < 304)
        {
            const TInt card = (x - 10) / 74;
            const TInt gameIndex = aState.gridScrollOffset + card;
            if (card >= 0 && card < KVisibleGridGames && gameIndex < aState.gameCount)
                SetFocus(aState, 1, gameIndex);
            return;
        }

     }

    void HandlePhysicalKey(
        TDragonSPState& aState,
        TInt aKeyCode,
        TInt aScanCode)
    {
        if (aState.settingsVisible && aState.waitingForKey)
        {
            const TDragonSPKeyAction newAction =
                (TDragonSPKeyAction)(aState.selectedBinding + EDragonSPKeyMenu);

            for (TInt i = aState.keyMap.count - 1; i >= 0; --i)
            {
                if (aState.keyMap.bindings[i].action == newAction ||
                    aState.keyMap.bindings[i].keyCode == aKeyCode)
                {
                    DragonSPSetKeyBinding(
                        aState.keyMap,
                        aState.keyMap.bindings[i].keyCode,
                        EDragonSPKeyNone
                    );
                }
            }

            DragonSPSetKeyBinding(aState.keyMap, aKeyCode, newAction);
            DragonSPSaveKeyMap(aState.keyMap);
            aState.waitingForKey = EFalse;
            return;
        }

        TDragonSPKeyAction action =
            DragonSPFindKeyAction(aState.keyMap, aKeyCode);

        // Some S60 devices (including Nokia E-series) send the physical
        // center/select key as EKeyDevice3 rather than EKeyEnter. A saved
        // custom key map may also predate this alias, so always recognize
        // the platform key directly as a safe fallback.
        // Always preserve the Nokia/S60 navigation keys even when an old
        // custom keymap file exists and does not contain these aliases.
        // Nokia E6 diagnostic: the physical center/OK key reports
        // scan code 167 and key code 63557 (not EKeyDevice3/EKeyEnter).
        if (aScanCode == 167 || aKeyCode == 63557 ||
            aKeyCode == EKeyDevice3 || aKeyCode == EKeyEnter)
            action = EDragonSPKeySelect;
        else if (aKeyCode == EKeyUpArrow) action = EDragonSPKeyUp;
        else if (aKeyCode == EKeyDownArrow) action = EDragonSPKeyDown;
        else if (aKeyCode == EKeyLeftArrow) action = EDragonSPKeyLeft;
        else if (aKeyCode == EKeyRightArrow) action = EDragonSPKeyRight;

        switch (action)
        {
        case EDragonSPKeyMenu:
            if (aState.menuInfoVisible)
                aState.menuInfoVisible = EFalse;
            else
                aState.menuVisible = !aState.menuVisible;
            aState.exitDialog = EFalse;
            break;

        case EDragonSPKeySelect:
            if (aState.menuInfoVisible)
                aState.menuInfoVisible = EFalse;
            else if (aState.menuVisible)
                ActivateMainMenuItem(aState);
            else if (aState.exitDialog)
            {
                if (aState.dialogFocus == 0) aState.running = EFalse;
                else aState.exitDialog = EFalse;            }
            else if (aState.settingsVisible && aState.selectedSettingPage == 0)
            {
                if (aState.selectedSettingOption == 4)
                    aState.selectedSettingPage = -1;
                else if (aState.selectedSettingOption <= 1)
                {
                    aState.quickMenuEnabled = (aState.selectedSettingOption == 0);
                    SaveQuickMenu(aState.quickMenuEnabled);
                }
                else
                {
                    aState.titleRgbEnabled = (aState.selectedSettingOption == 2);
                    SaveTitleRgb(aState.titleRgbEnabled);
                }
            }
            else if (aState.settingsVisible && aState.selectedSettingPage == 5)
            {
                if (aState.selectedSettingOption == 2)
                    aState.selectedSettingPage = -1;
                else
                {
                    aState.language = aState.selectedSettingOption == 0 ? 1 : 0;
                    SaveLanguage(aState.language);
                }
            }
            else if (aState.settingsVisible && aState.selectedSettingPage < 0)
            {
                aState.selectedSettingPage = aState.selectedBinding;
                aState.selectedSettingOption = 0;
            }
            else if (aState.settingsVisible && aState.selectedSettingPage == 3)
                aState.waitingForKey = ETrue;
            else if (aState.settingsVisible && aState.selectedSettingPage >= 0)
                aState.selectedSettingPage = -1;
            else if (aState.focusArea == 3 && aState.focusIndex == 1)
                aState.exitDialog = ETrue;
            else if (aState.focusArea == 3 && aState.focusIndex == 0)
                aState.menuVisible = !aState.menuVisible;
            else if (aState.focusArea == 2 && aState.focusIndex == 3)
            {
                aState.settingsVisible = ETrue;
                aState.waitingForKey = EFalse;
                aState.selectedBinding = 0;
                aState.selectedSettingPage = -1;
            }
            else if (aState.focusArea == 2 && aState.focusIndex == 0)
                aState.menuVisible = EFalse; // Load action entry point
            else if (aState.focusArea == 1)
                aState.menuVisible = EFalse; // Activate selected game entry point
            else if (aState.focusArea == 0)
            {
                aState.selectedView = (aState.selectedView + 1) % 3;
                SaveView(aState.selectedView);
                aState.focusArea = 1;
                aState.focusIndex = aState.selectedGame;
            }
            break;

        case EDragonSPKeyBack:
            if (aState.menuInfoVisible)
                aState.menuInfoVisible = EFalse;
            else if (aState.exitDialog)
                aState.exitDialog = EFalse;
            else if (aState.waitingForKey)
                aState.waitingForKey = EFalse;
            else if (aState.settingsVisible && aState.selectedSettingPage >= 0)
            {
                aState.selectedSettingPage = -1;
                aState.selectedSettingOption = 0;
            }
            else if (aState.settingsVisible)
            {
                aState.settingsVisible = EFalse;
                aState.menuVisible = EFalse;
                aState.focusArea = 1;
                aState.focusIndex = aState.selectedGame;
                aState.pointerTracking = EFalse;
            }
            else if (aState.menuVisible)
                aState.menuVisible = EFalse;
            else
                aState.exitDialog = ETrue;
            break;

        case EDragonSPKeyLeft:
        case EDragonSPKeyRight:
        case EDragonSPKeyUp:
        case EDragonSPKeyDown:
            MoveGlobalFocus(aState, action);
            break;

        // Tombol GBA disediakan untuk integrasi input emulator.
        // Belum menjalankan aksi karena core emulasi belum terhubung.
        case EDragonSPKeyGbaA:
        case EDragonSPKeyGbaB:
        case EDragonSPKeyGbaStart:
        case EDragonSPKeyGbaSelect:
        case EDragonSPKeyGbaL:
        case EDragonSPKeyGbaR:
        case EDragonSPKeyNone:
        default:
            break;
        }
    }

    TInt RunWindow(
        RWsSession& aSession,
        CWsScreenDevice& aScreen,
        CWindowGc& aGc)
    {
        const TSize size = aScreen.SizeInPixels();

        if (size.iWidth < 240 || size.iHeight < 160)
            return KErrNotSupported;

        RWindowGroup group(aSession);

        TInt result = group.Construct(1, ETrue);
        if (result != KErrNone)
            return result;

        RWindow window(aSession);

        result = window.Construct(group, 2);
        if (result != KErrNone)
        {
            group.Close();
            return result;
        }

        TDragonSPState state;

        group.SetOrdinalPosition(0);

        window.SetExtent(TPoint(0, 0), size);
        window.SetVisible(ETrue);
        window.Activate();

        TRequestStatus events;
        TRequestStatus redraws;

        aSession.EventReady(&events);
        aSession.RedrawReady(&redraws);

        window.Invalidate();
        aSession.Flush();

        while (state.running)
        {
            if (events != KRequestPending)
            {
                if (events.Int() != KErrNone)
                {
                    result = events.Int();
                    break;
                }

                TWsEvent event;
                aSession.GetEvent(event);

                // Keep the standard key event used by the working build.
                // Some S60 Window Server/device combinations do not deliver
                // EEventKeyDown to this window, which leaves the UI unresponsive.
                if (event.Type() == EEventKey)
                {
                    LogPhysicalKeyEvent(*event.Key());
                    HandlePhysicalKey(state, event.Key()->iCode,
                                      event.Key()->iScanCode);
                    window.Invalidate();
                }
                else if (event.Handle() == 2 &&
                         event.Type() == EEventPointer)
                {
                    const TPointerEvent& pointer = *event.Pointer();
                    if (pointer.iType == TPointerEvent::EButton1Down)
                    {
                        state.pointerTracking = ETrue;
                        state.pointerStartX = pointer.iPosition.iX;
                        state.pointerStartY = pointer.iPosition.iY;
                    }
                    else if (pointer.iType == TPointerEvent::EButton1Up &&
                             state.pointerTracking)
                    {
                        state.pointerTracking = EFalse;
                        const TInt sx = size.iWidth / 320 > 0 ? size.iWidth / 320 : 1;
                        const TInt sy = size.iHeight / 240 > 0 ? size.iHeight / 240 : 1;
                        const TInt dx = pointer.iPosition.iX - state.pointerStartX;
                        const TInt dy = pointer.iPosition.iY - state.pointerStartY;
                        const TInt startX = state.pointerStartX / sx;
                        const TInt startY = state.pointerStartY / sy;

                        // View-aware touch gestures:
                        // Grid and All Games use horizontal swipes; List uses vertical swipes.
                        const TInt absDx = dx < 0 ? -dx : dx;
                        const TInt absDy = dy < 0 ? -dy : dy;
                        TBool gestureHandled = EFalse;

                        if (!state.settingsVisible && !state.exitDialog &&
                            state.gameCount > 0 && state.selectedView == 0 &&
                            startY >= 72 && startY <= 185 &&
                            absDx >= 24 * sx &&
                            absDx * 10 >= absDy * 6)
                        {
                            state.focusArea = 1;
                            const TInt swipeDistance = absDx;
                            TInt steps = (swipeDistance + 39 * sx) / (40 * sx);
                            if (steps < 1) steps = 1;

                            const TInt oldGridOffset = state.gridScrollOffset;
                            const TInt lastGame = state.gameCount - 1;
                            if (dx < 0)
                                state.selectedGame += steps;
                            else
                                state.selectedGame -= steps;

                            if (state.selectedGame < 0)
                                state.selectedGame = 0;
                            if (state.selectedGame > lastGame)
                                state.selectedGame = lastGame;

                            if (state.selectedGame < state.gridScrollOffset)
                                state.gridScrollOffset = state.selectedGame;
                            if (state.selectedGame >=
                                state.gridScrollOffset + KVisibleGridGames)
                                state.gridScrollOffset =
                                    state.selectedGame - KVisibleGridGames + 1;

                            state.focusIndex = state.selectedGame;
                            if (state.gridScrollOffset != oldGridOffset)
                            {
                                state.gridAnimationFromQ = oldGridOffset * 100;
                                state.gridAnimationToQ = state.gridScrollOffset * 100;
                                state.gridAnimationOffsetQ = state.gridAnimationFromQ;
                                state.gridAnimationFrame = 0;
                                state.gridAnimationActive = ETrue;
                            }
                            gestureHandled = ETrue;
                        }
                        else if (!state.settingsVisible && !state.exitDialog &&
                                 state.gameCount > 0 && state.selectedView == 2 &&
                                 startY >= 88 && startY <= 210 &&
                                 ((absDx >= 24 * sx && absDx * 10 >= absDy * 6) ||
                                  (absDy >= 20 * sy && absDy * 10 >= absDx * 6)))
                        {
                            // All Games is a 4x2 grid: horizontal gestures move
                            // one tile at a time; vertical gestures move one row
                            // (four games). Keep the selected tile in its 8-game page.
                            state.focusArea = 1;
                            const TInt lastGame = state.gameCount - 1;
                            if (absDx * 10 >= absDy * 6)
                            {
                                TInt steps = (absDx + 59 * sx) / (60 * sx);
                                if (steps < 1) steps = 1;
                                if (dx < 0)
                                    state.selectedGame += steps;
                                else
                                    state.selectedGame -= steps;
                            }
                            else
                            {
                                TInt rows = (absDy + 56 * sy) / (57 * sy);
                                if (rows < 1) rows = 1;
                                const TInt steps = rows * 4;
                                if (dy < 0)
                                    state.selectedGame += steps;
                                else
                                    state.selectedGame -= steps;
                            }

                            if (state.selectedGame < 0)
                                state.selectedGame = 0;
                            if (state.selectedGame > lastGame)
                                state.selectedGame = lastGame;

                            state.allGamesScrollOffset =
                                (state.selectedGame / KVisibleAllGames) *
                                KVisibleAllGames;
                            state.focusIndex = state.selectedGame;
                            gestureHandled = ETrue;
                        }
                        else if (!state.settingsVisible && !state.exitDialog &&
                                 state.gameCount > 0 && state.selectedView == 1 &&
                                 startY >= 76 && startY <= 214 &&
                                 absDy >= 20 * sy &&
                                 absDy * 10 >= absDx * 6)
                        {
                            // List rows are 28 logical pixels high. Swiping
                            // up advances to later games; swiping down goes back.
                            state.focusArea = 1;
                            TInt steps = (absDy + 14 * sy) / (28 * sy);
                            if (steps < 1) steps = 1;
                            const TInt lastGame = state.gameCount - 1;
                            if (dy < 0)
                                state.selectedGame += steps;
                            else
                                state.selectedGame -= steps;
                            if (state.selectedGame < 0)
                                state.selectedGame = 0;
                            if (state.selectedGame > lastGame)
                                state.selectedGame = lastGame;
                            if (state.selectedGame < state.listScrollOffset)
                                state.listScrollOffset = state.selectedGame;
                            else if (state.selectedGame >=
                                     state.listScrollOffset + KVisibleListGames)
                                state.listScrollOffset =
                                    state.selectedGame - KVisibleListGames + 1;
                            const TInt maxListOffset = state.gameCount > KVisibleListGames
                                ? state.gameCount - KVisibleListGames : 0;
                            if (state.listScrollOffset > maxListOffset)
                                state.listScrollOffset = maxListOffset;
                            state.focusIndex = state.selectedGame;
                            gestureHandled = ETrue;
                        }

                        if (!gestureHandled)
                        {
                            HandleTap(
                                state,
                                pointer.iPosition.iX,
                                pointer.iPosition.iY,
                                size.iWidth,
                                size.iHeight
                            );
                        }
                        window.Invalidate();
                    }
                }

                if (state.running)
                    aSession.EventReady(&events);
            }

            if (redraws != KRequestPending)
            {
                if (redraws.Int() != KErrNone)
                {
                    result = redraws.Int();
                    break;
                }

                TWsRedrawEvent redraw;
                aSession.GetRedraw(redraw);

                if (redraw.Handle() == 2)
                {
                    window.BeginRedraw(redraw.Rect());

                    aGc.Activate(window);

                    DrawDragonSP(
                        aGc,
                        size.iWidth,
                        size.iHeight,
                        state
                    );

                    aGc.Deactivate();
                    window.EndRedraw();
                }

                if (state.running)
                    aSession.RedrawReady(&redraws);
            }

            aSession.Flush();

            // Animate long focused game titles without a separate timer
            // object, keeping the implementation small for Symbian ARMv6.
            if (!state.settingsVisible && !state.menuVisible &&
                state.gameCount > 0 && state.selectedGame >= 0 &&
                state.selectedGame < state.gameCount)
            {
                const TInt focusedLength =
                    state.gameNames[state.selectedGame]->Length();
                if (state.titleMarqueeGame != state.selectedGame)
                {
                    state.titleMarqueeGame = state.selectedGame;
                    state.titleMarqueeOffset = 0;
                    state.titleMarqueeFrame = 0;
                    window.Invalidate();
                }
                const TInt marqueeSx =
                    size.iWidth / 320 > 0 ? size.iWidth / 320 : 1;
                const TInt marqueeSy =
                    size.iHeight / 240 > 0 ? size.iHeight / 240 : 1;
                const TInt marqueeScale =
                    marqueeSx < marqueeSy ? marqueeSx : marqueeSy;
                const TInt marqueeTextScale =
                    (marqueeScale > 1 ? 2 : 1) + 2;
                const TInt marqueeLaneWidth = 174 * marqueeSx;
                if (focusedLength * 6 * marqueeTextScale > marqueeLaneWidth)
                {
                    ++state.titleMarqueeFrame;
                    if (state.titleMarqueeFrame >= 4)
                    {
                        state.titleMarqueeFrame = 0;
                        ++state.titleMarqueeOffset;
                        if (state.titleMarqueeOffset >=
                            (focusedLength + 3) * 6 * marqueeTextScale)
                            state.titleMarqueeOffset = 0;
                        window.Invalidate();
                    }
                }
                else if (state.titleMarqueeOffset != 0)
                {
                    state.titleMarqueeOffset = 0;
                    window.Invalidate();
                }
            }

            if (state.gridAnimationActive)
            {
                ++state.gridAnimationFrame;
                if (state.gridAnimationFrame >= 8)
                {
                    state.gridAnimationOffsetQ = state.gridAnimationToQ;
                    state.gridAnimationActive = EFalse;
                }
                else
                {
                    const TInt frame = state.gridAnimationFrame;
                    state.gridAnimationOffsetQ =
                        state.gridAnimationFromQ +
                        ((state.gridAnimationToQ - state.gridAnimationFromQ) *
                         frame) / 8;
                }
                window.Invalidate();
                aSession.Flush();
                User::After(12000); // ~12 ms per frame, lightweight for ARMv6.
            }
        }

        aSession.EventReadyCancel();
        aSession.RedrawReadyCancel();

        if (events == KRequestPending)
            User::WaitForRequest(events);

        if (redraws == KRequestPending)
            User::WaitForRequest(redraws);

        window.Close();
        group.Close();
        aSession.Flush();

        return result;
    }
}

int GuiWindowServerMain()
{
    CTrapCleanup* cleanup = CTrapCleanup::New();

    if (cleanup == NULL)
        return KErrNoMemory;

    RWsSession session;

    TInt result = session.Connect();

    if (result != KErrNone)
    {
        delete cleanup;
        return result;
    }

    {
        CWsScreenDevice screen(session);

        result = screen.Construct();

        if (result == KErrNone)
        {
            CWindowGc gc(&screen);

            result = gc.Construct();

            if (result == KErrNone)
            {
                result = RunWindow(
                    session,
                    screen,
                    gc
                );
            }
        }
    }

    session.Close();
    delete cleanup;

    return result;
}