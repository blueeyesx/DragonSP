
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
            : selectedMenu(0),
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

    void DrawDragonSP(
        CWindowGc& aGc,
        TInt aWidth,
        TInt aHeight,
        const TDragonSPState& aState)
    {
        DragonSPDrawWallpaper(aGc, aWidth, aHeight, aState.wallpaper);

        // Header.
        FillRect(aGc, 0, 0, aWidth, 54, KDark);
        FillRect(aGc, 0, 52, aWidth, 2, KCyan);

        // Dragon emblem.
        FillRect(aGc, 15, 13, 5, 27, KCyan);
        FillRect(aGc, 7, 19, 8, 5, KBlue);
        FillRect(aGc, 20, 19, 9, 5, KBlue);
        FillRect(aGc, 11, 35, 15, 4, KCyan);

        DrawTextBitmap(aGc, "DRAGONSP", 40, 17, 2, KWhite);
        DrawTextBitmap(aGc, "GAME LIBRARY", 18, 68, 1, KCyan);

        // View selector.
        FillRect(aGc, 18, 84, 68, 23, KBlue);
        FillRect(aGc, 91, 84, 68, 23, KPanelLight);
        FillRect(aGc, 164, 84, 100, 23, KPanelLight);

        DrawTextBitmap(aGc, "GRID", 34, 92, 1, KWhite);
        DrawTextBitmap(aGc, "LIST", 108, 92, 1, KWhite);
        DrawTextBitmap(aGc, "COVER BOX", 172, 92, 1, KWhite);

        // Four game cards.
        const TInt cardY = 119;
        const TInt cardWidth = (aWidth - 54) / 4;
        const TInt cardHeight = 112;

        for (TInt i = 0; i < 4; ++i)
        {
            DrawCard(
                aGc,
                10 + i * (cardWidth + 10),
                cardY,
                cardWidth,
                cardHeight,
                i + 1,
                i == 0
            );
        }

        // Quick menu.
        DrawTextBitmap(aGc, "QUICK MENU", 18, 247, 1, KCyan);

        const char* menuItems[7] =
        {
            "LOAD GAME",
            "SAVE LOAD",
            "CHEAT",
            "DISPLAY",
            "SETTINGS",
            "BLUETOOTH",
            "WI-FI"
        };

        const TInt menuX = 18;
        const TInt menuY = 263;
        const TInt menuWidth = (aWidth - 46) / 4;
        const TInt menuHeight = 34;

        for (TInt i = 0; i < 7; ++i)
        {
            const TInt col = i % 4;
            const TInt row = i / 4;
            const TInt x = menuX + col * (menuWidth + 3);
            const TInt y = menuY + row * (menuHeight + 5);

            FillRect(
                aGc,
                x,
                y,
                menuWidth,
                menuHeight,
                (aState.menuVisible && aState.selectedMenu == i)
                    ? KCyan : KPanelLight
            );

            FillRect(
                aGc,
                x + 2,
                y + 2,
                menuWidth - 4,
                menuHeight - 4,
                KPanel
            );

            DrawTextBitmap(
                aGc,
                menuItems[i],
                x + 5,
                y + 13,
                1,
                KWhite
            );
        }

        // Bottom virtual touchscreen buttons.
        const TInt buttonY = aHeight - 48;
        const TInt buttonWidth = (aWidth - 48) / 3;

        DrawVirtualButton(
            aGc,
            10,
            buttonY,
            buttonWidth,
            36,
            "MENU",
            KBlue
        );

        DrawVirtualButton(
            aGc,
            19 + buttonWidth,
            buttonY,
            buttonWidth,
            36,
            "PILIH",
            KBlue
        );

        DrawVirtualButton(
            aGc,
            28 + buttonWidth * 2,
            buttonY,
            buttonWidth,
            36,
            "KELUAR",
            0x008C263A
        );

        if (aState.settingsVisible)
        {
            FillRect(aGc, 0, 54, aWidth, aHeight - 108, KBackground);
            FillRect(aGc, 12, 62, aWidth - 24, 2, KCyan);

            if (aState.selectedSettingPage < 0)
            {
                DrawTextBitmap(aGc, "SETTINGS", 20, 76, 1, KCyan);

                const char* sections[5] =
                {
                    "DISPLAY", "WALLPAPER", "AUDIO", "INPUT", "SYSTEM"
                };

                const char* details[5] =
                {
                    "SCREEN RATIO AND SCALING",
                    "STATIC AND ANIMATED BACKGROUND",
                    "VOLUME AND SOUND MODE",
                    "KEYBOARD AND TOUCH CONTROLS",
                    "LANGUAGE AND FONT SIZE"
                };

                for (TInt i = 0; i < 5; ++i)
                {
                    const TInt y = 105 + i * 54;
                    FillRect(aGc, 18, y, aWidth - 36, 46,
                        (i == aState.selectedBinding) ? KBlue : KPanel);
                    DrawTextBitmap(aGc, sections[i], 30, y + 8, 1, KWhite);
                    DrawTextBitmap(aGc, details[i], 30, y + 25, 1, KMuted);
                }
                DrawTextBitmap(aGc, "TOUCH A SECTION TO OPEN", 20,
                    aHeight - 75, 1, KMuted);
            }
            else if (aState.selectedSettingPage == 1)
            {
                DrawTextBitmap(aGc, "WALLPAPER MANAGER", 20, 76, 1, KCyan);
                const char* wallpaperNames[3] =
                {
                    "DRAGON THEME",
                    "MIDNIGHT BLUE",
                    "AURORA CYAN"
                };
                const char* wallpaperInfo[3] =
                {
                    "BUILT IN LOW CPU THEME",
                    "DARK BLUE BACKGROUND",
                    "CYAN GREEN ACCENT"
                };
                for (TInt i = 0; i < 3; ++i)
                {
                    const TInt y = 112 + i * 42;
                    FillRect(aGc, 18, y, aWidth - 36, 36,
                        (aState.wallpaper.selected == i) ? KBlue : KPanel);
                    DrawTextBitmap(aGc, wallpaperNames[i], 30, y + 6, 1, KWhite);
                    DrawTextBitmap(aGc, wallpaperInfo[i], 30, y + 21, 1, KMuted);
                }
                DrawTextBitmap(aGc, "SELECT A BUILT IN THEME", 20,
                    aHeight - 75, 1, KMuted);
            }
            else if (aState.selectedSettingPage == 3)
            {
                DrawTextBitmap(aGc, "INPUT KEY MAPPING", 20, 76, 1, KCyan);

                const char* actions[13] =
                {
                    "MENU", "SELECT", "BACK", "UP", "DOWN", "LEFT", "RIGHT",
                    "GBA A", "GBA B", "GBA START", "GBA SELECT", "GBA L", "GBA R"
                };

                for (TInt i = 0; i < 13; ++i)
                {
                    const TInt y = 101 + i * 18;
                    const TDragonSPKeyAction action =
                        (TDragonSPKeyAction)(i + EDragonSPKeyMenu);
                    TInt keyCode = 0;
                    for (TInt j = 0; j < aState.keyMap.count; ++j)
                    {
                        if (aState.keyMap.bindings[j].action == action)
                        {
                            keyCode = aState.keyMap.bindings[j].keyCode;
                            break;
                        }
                    }

                    FillRect(aGc, 14, y - 2, aWidth - 28, 16,
                        (i == aState.selectedBinding) ? KBlue : KPanel);
                    DrawTextBitmap(aGc, actions[i], 22, y + 2, 1, KWhite);
                    if (keyCode > 0 && keyCode < 128)
                    {
                        char keyLabel[2];
                        keyLabel[0] = (char)keyCode;
                        keyLabel[1] = 0;
                        DrawTextBitmap(aGc, keyLabel, aWidth - 42, y + 2, 1, KCyan);
                    }
                    else
                    {
                        DrawTextBitmap(aGc, "-", aWidth - 42, y + 2, 1, KCyan);
                    }
                }

                DrawTextBitmap(aGc,
                    aState.waitingForKey ? "PRESS A KEY NOW" : "TOUCH ROW TO CHANGE KEY",
                    20, aHeight - 75, 1, aState.waitingForKey ? KCyan : KMuted);
            }
            else
            {
                const char* pageTitles[5] =
                {
                    "DISPLAY SETTINGS",
                    "WALLPAPER SETTINGS",
                    "AUDIO SETTINGS",
                    "INPUT SETTINGS",
                    "SYSTEM SETTINGS"
                };
                const char* pageInfo[5] =
                {
                    "RATIO SCALE ORIENTATION",
                    "DRAGON THEME GIF PNG JPG BMP",
                    "VOLUME MONO STEREO",
                    "KEYBOARD AND TOUCH MAPPING",
                    "LANGUAGE FONT SIZE ABOUT"
                };
                DrawTextBitmap(aGc, pageTitles[aState.selectedSettingPage],
                    20, 76, 1, KCyan);
                FillRect(aGc, 18, 112, aWidth - 36, 92, KPanel);
                DrawTextBitmap(aGc, pageInfo[aState.selectedSettingPage],
                    30, 132, 1, KWhite);
                DrawTextBitmap(aGc, "OPTIONS WILL BE CONFIGURABLE HERE",
                    30, 158, 1, KMuted);
                DrawTextBitmap(aGc, "BACKSPACE OR KELUAR TO RETURN",
                    20, aHeight - 75, 1, KMuted);
            }
        }
        if (aState.exitDialog)
        {
            const TInt boxWidth = aWidth - 100;
            const TInt boxHeight = 100;
            const TInt boxX = 50;
            const TInt boxY = (aHeight - boxHeight) / 2;

            FillRect(aGc, boxX, boxY, boxWidth, boxHeight, KCyan);
            FillRect(
                aGc,
                boxX + 3,
                boxY + 3,
                boxWidth - 6,
                boxHeight - 6,
                KPanel
            );

            DrawTextBitmap(
                aGc,
                "EXIT DRAGONSP",
                boxX + 22,
                boxY + 20,
                1,
                KWhite
            );

            DrawTextBitmap(
                aGc,
                "TAP PILIH TO EXIT",
                boxX + 22,
                boxY + 48,
                1,
                KCyan
            );
        }
    }

    void HandleTap(
        TDragonSPState& aState,
        TInt aX,
        TInt aY,
        TInt aWidth,
        TInt aHeight)
    {
        const TInt buttonY = aHeight - 48;
        const TInt buttonWidth = (aWidth - 48) / 3;

        if (aY >= buttonY && aY <= buttonY + 36)
        {
            if (aX < 10 + buttonWidth)
            {
                aState.menuVisible = !aState.menuVisible;
                aState.exitDialog = EFalse;
            }
            else if (aX < 19 + buttonWidth * 2)
            {
                if (aState.exitDialog)
                    aState.running = EFalse;
                else
                    aState.menuVisible = EFalse;
            }
            else
            {
                if (aState.settingsVisible)
                {
                    aState.settingsVisible = EFalse;
                    aState.waitingForKey = EFalse;
                    aState.selectedSettingPage = -1;
                }
                else
                {
                    aState.exitDialog = ETrue;
                }
            }

            return;
        }

        if (aState.exitDialog)
            return;

        if (aState.settingsVisible)
        {
            if (aState.selectedSettingPage < 0)
            {
                if (aY >= 105 && aY < 105 + 5 * 54)
                {
                    const TInt row = (aY - 105) / 54;
                    if (row >= 0 && row < 5)
                    {
                        aState.selectedBinding = row;
                        aState.selectedSettingPage = row;
                    }
                }
            }
            else if (aState.selectedSettingPage == 1 &&
                     aY >= 112 && aY < 112 + 3 * 42)
            {
                const TInt choice = (aY - 112) / 42;
                if (choice >= 0 && choice < EDragonSPWallpaperCount)
                {
                    aState.wallpaper.selected = choice;
                    DragonSPSaveWallpaper(aState.wallpaper);
                }
            }
            else if (aState.selectedSettingPage == 3 &&
                     aY >= 99 && aY < 99 + 13 * 18)
            {
                const TInt row = (aY - 99) / 18;
                if (row >= 0 && row < 13)
                {
                    aState.selectedBinding = row;
                    aState.waitingForKey = ETrue;
                }
            }
            return;
        }

        const TInt menuY = 263;
        const TInt menuHeight = 34;
        const TInt menuWidth = (aWidth - 46) / 4;

        if (aY >= menuY && aY < menuY + 2 * (menuHeight + 5))
        {
            const TInt col = aX / (menuWidth + 3);
            const TInt row = (aY - menuY) / (menuHeight + 5);
            const TInt index = row * 4 + col;

            if (index >= 0 && index < 7)
            {
                aState.selectedMenu = index;
                aState.menuVisible = ETrue;
                if (index == 4)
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

        const TDragonSPKeyAction action =
            DragonSPFindKeyAction(aState.keyMap, aKeyCode);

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
            else if (aState.menuVisible && aState.selectedMenu == 4)
            {
                aState.settingsVisible = ETrue;
                aState.waitingForKey = EFalse;
                aState.selectedBinding = 0;
                aState.selectedSettingPage = -1;
            }
            else
                aState.menuVisible = EFalse;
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
            aState.selectedMenu =
                (aState.selectedMenu + 6) % 7;
            aState.menuVisible = ETrue;
            break;

        case EDragonSPKeyRight:
            aState.selectedMenu =
                (aState.selectedMenu + 1) % 7;
            aState.menuVisible = ETrue;
            break;

        case EDragonSPKeyUp:
            aState.selectedMenu =
                (aState.selectedMenu + 3) % 7;
            aState.menuVisible = ETrue;
            break;

        case EDragonSPKeyDown:
            aState.selectedMenu =
                (aState.selectedMenu + 4) % 7;
            aState.menuVisible = ETrue;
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
