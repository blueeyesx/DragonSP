
#include "window_server.h"
#include "key_mapping.h"
#include "wallpaper_manager.h"

#include <e32base.h>
#include <w32std.h>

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
        TBool exitDialog;
        TBool running;
        TBool settingsVisible;
        TBool waitingForKey;
        TInt selectedBinding;
        TInt selectedSettingPage;
        TDragonSPKeyMap keyMap;
        TDragonSPWallpaperSettings wallpaper;

        TDragonSPState()
            : focusArea(1),
              focusIndex(0),
              selectedView(0),
              selectedGame(0),
              selectedMenu(0),
              menuVisible(EFalse),
              exitDialog(EFalse),
              running(ETrue),
              settingsVisible(EFalse),
              waitingForKey(EFalse),
              selectedBinding(0),
              selectedSettingPage(-1)
        {
            DragonSPDefaultKeyMap(keyMap);
            DragonSPDefaultWallpaper(wallpaper);
            DragonSPLoadWallpaper(wallpaper);
            DragonSPLoadKeyMap(keyMap);
        }
    };

    TInt FocusCount(TInt aArea)
    {
        switch (aArea)
        {
        case 0: return 3; // Grid, List, All Games
        case 1: return 4; // Visible game cards
        case 2: return 4; // Load, Category, Cheat, Settings
        default: return 2; // Menu, Exit
        }
    }

    void SetFocus(TDragonSPState& aState, TInt aArea, TInt aIndex)
    {
        if (aArea < 0) aArea = 0;
        if (aArea > 3) aArea = 3;
        const TInt count = FocusCount(aArea);
        if (aIndex < 0) aIndex = 0;
        if (aIndex >= count) aIndex = count - 1;
        aState.focusArea = aArea;
        aState.focusIndex = aIndex;
        if (aArea == 0) aState.selectedView = aIndex;
        if (aArea == 1) aState.selectedGame = aIndex;
        if (aArea == 2)
        {
            aState.selectedMenu = aIndex;
            aState.menuVisible = ETrue;
        }
    }

    void MoveGlobalFocus(TDragonSPState& aState, TDragonSPKeyAction aDirection)
    {
        if (aState.settingsVisible)
        {
            if (aState.selectedSettingPage < 0)
            {
                if (aDirection == EDragonSPKeyUp)
                    aState.selectedBinding = (aState.selectedBinding + 4) % 5;
                else if (aDirection == EDragonSPKeyDown)
                    aState.selectedBinding = (aState.selectedBinding + 1) % 5;
            }
            return;
        }

        if (aDirection == EDragonSPKeyLeft || aDirection == EDragonSPKeyRight)
        {
            const TInt delta = aDirection == EDragonSPKeyLeft ? -1 : 1;
            const TInt count = FocusCount(aState.focusArea);
            TInt next = (aState.focusIndex + delta + count) % count;
            SetFocus(aState, aState.focusArea, next);
            return;
        }

        if (aDirection == EDragonSPKeyUp)
        {
            if (aState.focusArea > 0)
            {
                const TInt target = aState.focusArea - 1;
                TInt index = aState.focusIndex;
                if (target == 0 && index > 2) index = 2;
                SetFocus(aState, target, index);
            }
            else
                SetFocus(aState, 3, 0);
        }
        else if (aDirection == EDragonSPKeyDown)
        {
            if (aState.focusArea < 3)
            {
                const TInt target = aState.focusArea + 1;
                TInt index = aState.focusIndex;
                if (target == 3 && index > 1) index = 1;
                SetFocus(aState, target, index);
            }
            else
                SetFocus(aState, 0, 0);
        }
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
            break;
        case 'G':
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
        DrawTextBitmap(aGc, "DRAGONSP", 143 * sx, 8 * sy, fs, KMuted);
        DrawTextBitmap(aGc, "GAME LIBRARY", 18 * sx, 27 * sy, fs + 1, KWhite);

        // View selector.
        FillRoundRect(aGc, 18 * sx, 49 * sy, 170 * sx, 20 * sy, 10 * sc, 0x00202B3D);
        const TInt viewX[3] = {20, 76, 119};
        const TInt viewW[3] = {48, 40, 67};
        const char* viewNames[3] = {"GRID", "LIST", "ALL GAMES"};
        for (TInt v = 0; v < 3; ++v)
        {
            const TBool focused = (!aState.settingsVisible && aState.focusArea == 0 && aState.focusIndex == v);
            const TUint viewColor = (aState.selectedView == v) ? KWhite : 0x00202B3D;
            if (focused)
                FillRoundRect(aGc, (viewX[v] - 2) * sx, 49 * sy,
                              (viewW[v] + 4) * sx, 20 * sy, 10 * sc, KCyan);
            FillRoundRect(aGc, viewX[v] * sx, 51 * sy, viewW[v] * sx,
                          16 * sy, 8 * sc, viewColor);
            DrawTextBitmap(aGc, viewNames[v], (viewX[v] + 8) * sx,
                           56 * sy, fs, (aState.selectedView == v) ? KDark : (focused ? KWhite : KMuted));
        }

        // Selected game heading.
        DrawTextBitmap(aGc, "GBA", 18 * sx, 79 * sy, fs + 1, KMuted);
        DrawTextBitmap(aGc, "SELECT A GAME", 88 * sx, 79 * sy, fs + 1, KWhite);

        // Four cover-style tiles. Artwork is intentionally generated from
        // native primitives until real per-ROM cover assets are available.
        const TInt cardY = 96 * sy;
        const TInt cardW = 66 * sx;
        const TInt cardH = 64 * sy;
        const TInt gap = 8 * sx;
        const TUint coverColors[4] = {0x00B64B25, 0x003B9B73, 0x00204B91, 0x002A285F};
        const char* coverNames[4] = {"GAME 01", "GAME 02", "GAME 03", "GAME 04"};
        for (TInt i = 0; i < 4; ++i)
        {
            const TInt x = 10 * sx + i * (cardW + gap);
            FillRoundRect(aGc, x - 2 * sx, cardY - 2 * sy,
                          cardW + 4 * sx, cardH + 4 * sy, 9 * sc,
                          ((!aState.settingsVisible && aState.focusArea == 1 && aState.focusIndex == i) ? KCyan : 0x00202B3D));
            FillRoundRect(aGc, x, cardY, cardW, cardH, 8 * sc, coverColors[i]);
            FillRoundRect(aGc, x + 4 * sx, cardY + 5 * sy,
                          cardW - 8 * sx, 38 * sy, 5 * sc, 0x0010182C);
            // Distinct geometric emblem on each cover.
            FillRect(aGc, x + 27 * sx, cardY + 12 * sy,
                     12 * sx, 23 * sy, i == 1 ? 0x0000DFFF : 0x00E8C56A);
            FillRect(aGc, x + 18 * sx, cardY + 20 * sy,
                     30 * sx, 5 * sy, 0x00FFFFFF);
            DrawTextBitmap(aGc, coverNames[i], x + 6 * sx,
                           cardY + 49 * sy, fs, KWhite);
        }

        // Carousel position dots.
        for (TInt i = 0; i < 4; ++i)
            FillRect(aGc, (48 + i * 12) * sx, 166 * sy,
                     (i == 0 ? 5 : 3) * sx, 3 * sy,
                     i == 0 ? KCyan : KMuted);

        // Centered quick menu with four primary actions.
        const TInt panelX = 46 * sx;
        const TInt panelY = 178 * sy;
        const TInt panelW = 228 * sx;
        const TInt panelH = 39 * sy;
        FillRoundRect(aGc, panelX, panelY, panelW, panelH, 9 * sc, 0x00202B3D);
        FillRoundRect(aGc, panelX + 2 * sx, panelY + 2 * sy,
                      panelW - 4 * sx, panelH - 4 * sy, 8 * sc, 0x00192335);
        DrawTextBitmap(aGc, "QUICK MENU", 142 * sx, 181 * sy, fs, KMuted);

        const char* menuItems[4] = {"LOAD", "CATEGORY", "CHEAT", "SETTINGS"};
        const TUint menuColors[4] = {0x006A493B, 0x003D3B66, 0x00452A69, 0x002B3658};
        for (TInt i = 0; i < 4; ++i)
        {
            const TInt x = (58 + i * 53) * sx;
            FillRoundRect(aGc, x, 190 * sy, 42 * sx, 18 * sy, 6 * sc,
                          (!aState.settingsVisible && aState.focusArea == 2 &&
                           aState.focusIndex == i) ? KCyan : 0x00313B54);
            FillRoundRect(aGc, x + sx, 191 * sy, 40 * sx, 16 * sy, 5 * sc, menuColors[i]);
            // Simple icon marks.
            FillRect(aGc, x + 17 * sx, 194 * sy, 8 * sx, 7 * sy, KCyan);
            DrawTextBitmap(aGc, menuItems[i], x + 2 * sx, 202 * sy, fs, KWhite);
        }

        // Bottom actions.
        const TInt buttonY = 218 * sy;
        const TBool menuFocused = (!aState.settingsVisible && aState.focusArea == 3 && aState.focusIndex == 0);
        const TBool exitFocused = (!aState.settingsVisible && aState.focusArea == 3 && aState.focusIndex == 1);
        FillRoundRect(aGc, 8 * sx, buttonY, 72 * sx, 17 * sy, 9 * sc,
                      menuFocused ? KCyan : 0x00313B54);
        FillRoundRect(aGc, (aWidth / sx - 80) * sx, buttonY, 72 * sx, 17 * sy, 9 * sc,
                      exitFocused ? KCyan : 0x00313B54);
        DrawTextBitmap(aGc, "MENU", 25 * sx, 224 * sy, fs, KWhite);
        DrawTextBitmap(aGc, "EXIT", (aWidth / sx - 58) * sx, 224 * sy, fs, KWhite);

        if (aState.settingsVisible)
        {
            FillRect(aGc, 0, 38 * sy, aWidth, aHeight - 38 * sy, KBackground);
            DrawTextBitmap(aGc, "SETTINGS", 20 * sx, 48 * sy, fs + 1, KCyan);
            if (aState.selectedSettingPage < 0)
            {
                const char* sections[5] = {"DISPLAY", "WALLPAPER", "AUDIO", "INPUT", "SYSTEM"};
                for (TInt i = 0; i < 5; ++i)
                {
                    const TInt y = (65 + i * 29) * sy;
                    FillRoundRect(aGc, 12 * sx, y, (aWidth / sx - 24) * sx, 25 * sy,
                        7 * sc, i == aState.selectedBinding ? KBlue : KPanel);
                    DrawTextBitmap(aGc, sections[i], 20 * sx, y + 8 * sy, fs, KWhite);
                }
            }
            else
            {
                const char* titles[5] = {"DISPLAY SETTINGS", "WALLPAPER MANAGER", "AUDIO SETTINGS", "INPUT KEY MAPPING", "SYSTEM SETTINGS"};
                DrawTextBitmap(aGc, titles[aState.selectedSettingPage], 20 * sx, 66 * sy, fs, KWhite);
                FillRoundRect(aGc, 12 * sx, 84 * sy, (aWidth / sx - 24) * sx, 65 * sy, 8 * sc, KPanel);
                DrawTextBitmap(aGc, "OPTIONS", 22 * sx, 98 * sy, fs, KCyan);
                DrawTextBitmap(aGc, "BACK TO RETURN", 20 * sx, 190 * sy, fs, KMuted);
            }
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
            DrawTextBitmap(aGc, "EXIT DRAGONSP", boxX + 12 * sx,
                           boxY + 12 * sy, fs, KWhite);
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
                        aState.settingsVisible = EFalse;
                    aState.waitingForKey = EFalse;
                }
                else
                    aState.exitDialog = ETrue;
            }
            return;
        }

        if (aState.exitDialog)
        {
            if (x >= 80 && x <= 240 && y >= 90 && y <= 155)
                aState.running = EFalse;
            else
                aState.exitDialog = EFalse;
            return;
        }

        if (aState.settingsVisible)
        {
            if (aState.selectedSettingPage < 0 && y >= 65 && y < 210)
            {
                const TInt row = (y - 65) / 29;
                if (row >= 0 && row < 5)
                {
                    aState.selectedBinding = row;
                    aState.selectedSettingPage = row;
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

        // Touch selection updates the same global focus used by the D-pad.
        if (y >= 49 && y <= 70 && x >= 18 && x <= 188)
        {
            if (x < 72) SetFocus(aState, 0, 0);
            else if (x < 119) SetFocus(aState, 0, 1);
            else SetFocus(aState, 0, 2);
            return;
        }
        if (y >= 94 && y <= 164 && x >= 8 && x < 304)
        {
            const TInt card = (x - 10) / 74;
            if (card >= 0 && card < 4) SetFocus(aState, 1, card);
            return;
        }

        if (y >= 190 && y <= 210 && x >= 55 && x < 270)
        {
            const TInt index = (x - 55) / 53;
            if (index >= 0 && index < 4)
            {
                SetFocus(aState, 2, index);
                aState.selectedMenu = index;
                aState.menuVisible = ETrue;
                if (index == 3)
                {
                    aState.settingsVisible = ETrue;
                    aState.waitingForKey = EFalse;
                    aState.selectedBinding = 0;
                    aState.selectedSettingPage = -1;
                }
            }
        }
    }

    void HandlePhysicalKey(
        TDragonSPState& aState,
        TInt aKeyCode)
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
        if (action == EDragonSPKeyNone &&
            (aKeyCode == EKeyDevice3 || aKeyCode == EKeyEnter))
        {
            action = EDragonSPKeySelect;
        }

        switch (action)
        {
        case EDragonSPKeyMenu:
            aState.menuVisible = !aState.menuVisible;
            aState.exitDialog = EFalse;
            break;

        case EDragonSPKeySelect:
            if (aState.exitDialog)
                aState.running = EFalse;
            else if (aState.settingsVisible)
                aState.waitingForKey = ETrue;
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
                aState.selectedView = aState.focusIndex;
            break;

        case EDragonSPKeyBack:
            if (aState.exitDialog)
                aState.exitDialog = EFalse;
            else if (aState.waitingForKey)
                aState.waitingForKey = EFalse;
            else if (aState.settingsVisible && aState.selectedSettingPage >= 0)
                aState.selectedSettingPage = -1;
            else if (aState.settingsVisible)
                aState.settingsVisible = EFalse;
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

                if (event.Type() == EEventKey)
                {
                    HandlePhysicalKey(state, event.Key()->iCode);
                    window.Invalidate();
                }
                else if (event.Handle() == 2 &&
                         event.Type() == EEventPointer &&
                         event.Pointer()->iType == TPointerEvent::EButton1Down)
                {
                    const TPoint position = event.Pointer()->iPosition;

                    HandleTap(
                        state,
                        position.iX,
                        position.iY,
                        size.iWidth,
                        size.iHeight
                    );

                    window.Invalidate();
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
