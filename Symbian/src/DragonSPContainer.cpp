
#include "DragonSPContainer.h"
#include "DragonSPAppUi.h"

#include <eikenv.h>
#include <gdi.h>
#include <coemain.h>

// =========================================================
// DRAGONSP COLORS
// =========================================================

static const TRgb KDragonBackground(10, 18, 38);
static const TRgb KDragonHeader(15, 35, 72);
static const TRgb KDragonPanel(19, 39, 76);
static const TRgb KDragonTile(27, 53, 94);
static const TRgb KDragonBlue(25, 105, 190);
static const TRgb KDragonCyan(40, 210, 245);
static const TRgb KDragonWhite(240, 247, 255);
static const TRgb KDragonGray(155, 175, 205);

// =========================================================
// TEXT LABELS
// =========================================================

_LIT(KDragonTitle, "DragonSP");
_LIT(KDragonSubtitle, "STELLAR DRAGON");

_LIT(KTabGrid, "GRID");
_LIT(KTabList, "LIST");
_LIT(KTabCover, "COVER BOX");

_LIT(KLibraryTitle, "GAME LIBRARY");
_LIT(KQuickMenuTitle, "QUICK MENU");

_LIT(KGameOne, "Game 01");
_LIT(KGameTwo, "Game 02");
_LIT(KGameThree, "Game 03");
_LIT(KGameFour, "Game 04");

_LIT(KLoadGame, "LOAD GAME");
_LIT(KSaveLoad, "SAVE & LOAD");
_LIT(KCheat, "CHEAT");
_LIT(KDisplay, "DISPLAY");
_LIT(KSettings, "SETTINGS");
_LIT(KBluetooth, "BLUETOOTH");
_LIT(KWifi, "WI-FI");

_LIT(KMenuTitle, "DRAGONSP MENU");
_LIT(KMenuInfo, "Select a menu item");

_LIT(KExitTitle, "EXIT DRAGONSP?");
_LIT(KExitMessage, "Press PILIH to confirm");
_LIT(KExitCancel, "Press KELUAR to cancel");

_LIT(KButtonMenu, "MENU");
_LIT(KButtonSelect, "PILIH");
_LIT(KButtonExit, "KELUAR");

_LIT(KPlaceholder, "GAME COVER");

// =========================================================
// CONSTRUCTOR
// =========================================================

CDragonSPContainer::CDragonSPContainer()
    : iAppUi(NULL),
      iFocus(0),
      iSelectedView(0),
      iCurrentPage(0),
      iExitConfirmation(EFalse)
{
}

// =========================================================
// DESTRUCTOR
// =========================================================

CDragonSPContainer::~CDragonSPContainer()
{
}

// =========================================================
// NewL
// =========================================================

CDragonSPContainer* CDragonSPContainer::NewL(
    const TRect& aRect,
    CDragonSPAppUi* aAppUi
)
{
    CDragonSPContainer* self =
        new(ELeave) CDragonSPContainer();

    CleanupStack::PushL(self);

    self->iAppUi = aAppUi;

    self->ConstructL(aRect);

    CleanupStack::Pop(self);

    return self;
}

// =========================================================
// ConstructL
// =========================================================

void CDragonSPContainer::ConstructL(
    const TRect& aRect
)
{
    CreateWindowL();

    SetRect(aRect);

    // Enable touchscreen pointer events.
    EnableDragEvents();

    // Calculate virtual button areas.
    const TInt width = aRect.Width();
    const TInt height = aRect.Height();

    const TInt margin = 8;
    const TInt buttonHeight = 42;
    const TInt buttonGap = 8;

    const TInt buttonWidth =
        (width - (margin * 2) - (buttonGap * 2)) / 3;

    const TInt buttonTop =
        height - buttonHeight - 8;

    iMenuRect.SetRect(
        margin,
        buttonTop,
        margin + buttonWidth,
        buttonTop + buttonHeight
    );

    iSelectRect.SetRect(
        margin + buttonWidth + buttonGap,
        buttonTop,
        margin + (buttonWidth * 2) + buttonGap,
        buttonTop + buttonHeight
    );

    iExitRect.SetRect(
        margin + (buttonWidth * 2) + (buttonGap * 2),
        buttonTop,
        width - margin,
        buttonTop + buttonHeight
    );

    ActivateL();
}

// =========================================================
// MOVE FOCUS
// =========================================================

void CDragonSPContainer::MoveFocus(
    TInt aDelta
)
{
    if (aDelta == -1 || aDelta == 1)
    {
        MoveFocusHorizontal(aDelta);
    }
    else
    {
        MoveFocusVertical(aDelta);
    }

    DrawDeferred();
}

// =========================================================
// HORIZONTAL NAVIGATION
// =========================================================

void CDragonSPContainer::MoveFocusHorizontal(
    TInt aDelta
)
{
    if (iCurrentPage == 2)
    {
        const TInt row = iFocus / 2;
        const TInt column = iFocus % 2;

        TInt newColumn = column + aDelta;

        if (newColumn < 0)
        {
            newColumn = 1;
        }

        if (newColumn > 1)
        {
            newColumn = 0;
        }

        iFocus = row * 2 + newColumn;

        if (iFocus > 6)
        {
            iFocus = 6;
        }

        return;
    }

    if (iFocus >= 0 && iFocus <= 3)
    {
        iFocus += aDelta;

        if (iFocus < 0)
        {
            iFocus = 3;
        }

        if (iFocus > 3)
        {
            iFocus = 0;
        }

        return;
    }

    if (iFocus >= 4 && iFocus <= 10)
    {
        const TInt index = iFocus - 4;
        const TInt row = index / 4;
        const TInt column = index % 4;

        TInt newColumn = column + aDelta;

        if (row == 0)
        {
            if (newColumn < 0)
            {
                newColumn = 3;
            }

            if (newColumn > 3)
            {
                newColumn = 0;
            }
        }
        else
        {
            if (newColumn < 0)
            {
                newColumn = 2;
            }

            if (newColumn > 2)
            {
                newColumn = 0;
            }
        }

        iFocus = 4 + row * 4 + newColumn;
    }
}

// =========================================================
// VERTICAL NAVIGATION
// =========================================================

void CDragonSPContainer::MoveFocusVertical(
    TInt aDelta
)
{
    if (iCurrentPage == 2)
    {
        const TInt row = iFocus / 2;
        const TInt column = iFocus % 2;

        TInt newRow = row + (aDelta > 0 ? 1 : -1);

        if (newRow < 0)
        {
            newRow = 3;
        }

        if (newRow > 3)
        {
            newRow = 0;
        }

        iFocus = newRow * 2 + column;

        if (iFocus > 6)
        {
            iFocus = 6;
        }

        return;
    }

    if (iFocus >= 0 && iFocus <= 3)
    {
        iFocus = 4 + iFocus;
        return;
    }

    if (iFocus >= 4 && iFocus <= 10)
    {
        const TInt index = iFocus - 4;

        if (aDelta > 0)
        {
            if (index < 4)
            {
                iFocus = 8 + (index % 4);

                if (iFocus > 10)
                {
                    iFocus = 10;
                }
            }
            else
            {
                iFocus = index % 4;
            }
        }
        else
        {
            if (index >= 4)
            {
                iFocus = 4 + (index % 4);
            }
            else
            {
                iFocus = index;
            }
        }
    }
}

// =========================================================
// HANDLE MENU
// =========================================================

void CDragonSPContainer::HandleMenu()
{
    if (iExitConfirmation)
    {
        iExitConfirmation = EFalse;
    }

    if (iCurrentPage == 0)
    {
        iCurrentPage = 2;
        iFocus = 0;
    }
    else
    {
        iCurrentPage = 0;
        iFocus = 0;
    }

    DrawDeferred();
}

// =========================================================
// CONFIRM EXIT
// =========================================================

void CDragonSPContainer::ConfirmExit()
{
    if (iAppUi)
    {
        iAppUi->RequestExit();
    }
}

// =========================================================
// HANDLE SELECT
// =========================================================

void CDragonSPContainer::HandleSelect()
{
    if (iExitConfirmation)
    {
        iExitConfirmation = EFalse;
        ConfirmExit();
        return;
    }

    if (iCurrentPage == 2)
    {
        // Menu feature placeholders.
        iCurrentPage = 0;
        iFocus = 0;

        DrawDeferred();
        return;
    }

    // Sample game selection.
    if (iFocus >= 0 && iFocus <= 3)
    {
        DrawDeferred();
        return;
    }

    // Quick menu selection.
    if (iFocus >= 4 && iFocus <= 10)
    {
        iCurrentPage = 2;
        iFocus -= 4;

        DrawDeferred();
    }
}

// =========================================================
// HANDLE EXIT
// =========================================================

void CDragonSPContainer::HandleExit()
{
    if (iExitConfirmation)
    {
        iExitConfirmation = EFalse;
        DrawDeferred();
        return;
    }

    if (iCurrentPage != 0)
    {
        iCurrentPage = 0;
        iFocus = 0;

        DrawDeferred();
        return;
    }

    iExitConfirmation = ETrue;

    DrawDeferred();
}

// =========================================================
// DRAW VIRTUAL BUTTONS
// =========================================================

void CDragonSPContainer::DrawVirtualSoftkeys(
    CWindowGc& aGc,
    const TRect& aRect
) const
{
    (void)aRect;

    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);

    // MENU
    aGc.SetPenColor(KDragonCyan);
    aGc.SetBrushColor(KDragonBlue);
    aGc.DrawRect(iMenuRect);

    // PILIH
    aGc.SetPenColor(KDragonCyan);
    aGc.SetBrushColor(KDragonBlue);
    aGc.DrawRect(iSelectRect);

    // KELUAR
    aGc.SetPenColor(KDragonGray);
    aGc.SetBrushColor(KDragonTile);
    aGc.DrawRect(iExitRect);

    CFont* font = CEikonEnv::Static()->NormalFont();

    if (!font)
    {
        return;
    }

    aGc.UseFont(font);

    const TInt baseline =
        (iMenuRect.Height() / 2) +
        (font->AscentInPixels() / 2);

    aGc.SetPenColor(KDragonWhite);

    TInt textWidth = font->TextWidthInPixels(
        KButtonMenu
    );

    aGc.DrawText(
        KButtonMenu,
        TPoint(
            iMenuRect.iTl.iX +
            (iMenuRect.Width() - textWidth) / 2,
            iMenuRect.iTl.iY + baseline
        )
    );

    textWidth = font->TextWidthInPixels(
        KButtonSelect
    );

    aGc.DrawText(
        KButtonSelect,
        TPoint(
            iSelectRect.iTl.iX +
            (iSelectRect.Width() - textWidth) / 2,
            iSelectRect.iTl.iY + baseline
        )
    );

    textWidth = font->TextWidthInPixels(
        KButtonExit
    );

    aGc.DrawText(
        KButtonExit,
        TPoint(
            iExitRect.iTl.iX +
            (iExitRect.Width() - textWidth) / 2,
            iExitRect.iTl.iY + baseline
        )
    );

    aGc.DiscardFont();
}

// =========================================================
// DRAW
// =========================================================

void CDragonSPContainer::Draw(
    const TRect& aRect
) const
{
    CWindowGc& gc = SystemGc();

    gc.SetClippingRect(aRect);

    const TRect rect = Rect();

    const TInt width = rect.Width();
    const TInt height = rect.Height();

    gc.SetPenStyle(CGraphicsContext::ENullPen);
    gc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    gc.SetBrushColor(KDragonBackground);

    gc.DrawRect(rect);

    gc.SetPenStyle(CGraphicsContext::ESolidPen);

    CFont* font = CEikonEnv::Static()->NormalFont();

    if (!font)
    {
        gc.CancelClippingRect();
        return;
    }

    gc.UseFont(font);

    // -----------------------------------------------------
    // HEADER
    // -----------------------------------------------------

    TRect header(0, 0, width, 46);

    gc.SetPenColor(KDragonCyan);
    gc.SetBrushColor(KDragonHeader);
    gc.DrawRect(header);

    gc.SetPenColor(KDragonWhite);

    gc.DrawText(
        KDragonTitle,
        TPoint(12, 24)
    );

    gc.SetPenColor(KDragonCyan);

    gc.DrawText(
        KDragonSubtitle,
        TPoint(12, 39)
    );

    // -----------------------------------------------------
    // EXIT CONFIRMATION
    // -----------------------------------------------------

    if (iExitConfirmation)
    {
        const TInt dialogWidth = width - 50;
        const TInt dialogHeight = 145;

        TRect dialog(
            25,
            (height - dialogHeight) / 2,
            25 + dialogWidth,
            (height + dialogHeight) / 2
        );

        gc.SetPenColor(KDragonCyan);
        gc.SetBrushColor(KDragonPanel);
        gc.DrawRect(dialog);

        gc.SetPenColor(KDragonWhite);

        gc.DrawText(
            KExitTitle,
            TPoint(
                dialog.iTl.iX + 15,
                dialog.iTl.iY + 35
            )
        );

        gc.SetPenColor(KDragonGray);

        gc.DrawText(
            KExitMessage,
            TPoint(
                dialog.iTl.iX + 15,
                dialog.iTl.iY + 65
            )
        );

        gc.DrawText(
            KExitCancel,
            TPoint(
                dialog.iTl.iX + 15,
                dialog.iTl.iY + 90
            )
        );

        DrawVirtualSoftkeys(gc, rect);

        gc.DiscardFont();
        gc.CancelClippingRect();
        return;
    }

    // -----------------------------------------------------
    // MENU PAGE
    // -----------------------------------------------------

    if (iCurrentPage == 2)
    {
        gc.SetPenColor(KDragonCyan);

        gc.DrawText(
            KMenuTitle,
            TPoint(15, 80)
        );

        gc.SetPenColor(KDragonGray);

        gc.DrawText(
            KMenuInfo,
            TPoint(15, 105)
        );

        const TInt menuTop = 125;
        const TInt menuHeight = 48;
        const TInt gap = 7;
        const TInt columns = 2;
        const TInt margin = 12;

        const TInt tileWidth =
            (width - (margin * 2) - gap) / columns;

        const TDesC* menuLabels[7] =
        {
            &KLoadGame,
            &KSaveLoad,
            &KCheat,
            &KDisplay,
            &KSettings,
            &KBluetooth,
            &KWifi
        };

        for (TInt i = 0; i < 7; ++i)
        {
            const TInt column = i % columns;
            const TInt row = i / columns;

            const TInt left =
                margin + column * (tileWidth + gap);

            const TInt top =
                menuTop + row * (menuHeight + gap);

            TRect tile(
                left,
                top,
                left + tileWidth,
                top + menuHeight
            );

            gc.SetPenColor(
                (i == iFocus) ?
                KDragonCyan :
                KDragonBlue
            );

            gc.SetBrushColor(KDragonTile);
            gc.DrawRect(tile);

            gc.SetPenColor(KDragonWhite);

            gc.DrawText(
                *menuLabels[i],
                TPoint(
                    tile.iTl.iX + 10,
                    tile.iTl.iY + 29
                )
            );
        }

        DrawVirtualSoftkeys(gc, rect);

        gc.DiscardFont();
        gc.CancelClippingRect();
        return;
    }

    // -----------------------------------------------------
    // VIEW TABS
    // -----------------------------------------------------

    TRect tabs(
        8,
        53,
        width - 8,
        85
    );

    gc.SetPenColor(KDragonBlue);
    gc.SetBrushColor(KDragonPanel);
    gc.DrawRect(tabs);

    const TInt tabWidth = (width - 16) / 3;

    TRect tabRects[3] =
    {
        TRect(8, 53, 8 + tabWidth, 85),
        TRect(8 + tabWidth, 53, 8 + tabWidth * 2, 85),
        TRect(8 + tabWidth * 2, 53, width - 8, 85)
    };

    const TDesC* tabLabels[3] =
    {
        &KTabGrid,
        &KTabList,
        &KTabCover
    };

    for (TInt t = 0; t < 3; ++t)
    {
        gc.SetPenColor(
            (iSelectedView == t) ?
            KDragonCyan :
            KDragonBlue
        );

        gc.SetBrushColor(
            (iSelectedView == t) ?
            KDragonBlue :
            KDragonPanel
        );

        gc.DrawRect(tabRects[t]);

        gc.SetPenColor(KDragonWhite);

        gc.DrawText(
            *tabLabels[t],
            TPoint(
                tabRects[t].iTl.iX + 10,
                tabRects[t].iTl.iY + 21
            )
        );
    }

    // -----------------------------------------------------
    // GAME LIBRARY TITLE
    // -----------------------------------------------------

    gc.SetPenColor(KDragonCyan);

    gc.DrawText(
        KLibraryTitle,
        TPoint(12, 108)
    );

    // -----------------------------------------------------
    // GAME CARDS
    // -----------------------------------------------------

    const TInt cardTop = 120;
    const TInt cardHeight = 142;
    const TInt cardGap = 8;
    const TInt cardMargin = 8;

    const TInt cardWidth =
        (width -
        (cardMargin * 2) -
        (cardGap * 3)) / 4;

    const TDesC* gameNames[4] =
    {
        &KGameOne,
        &KGameTwo,
        &KGameThree,
        &KGameFour
    };

    for (TInt i = 0; i < 4; ++i)
    {
        const TInt left =
            cardMargin + i * (cardWidth + cardGap);

        TRect card(
            left,
            cardTop,
            left + cardWidth,
            cardTop + cardHeight
        );

        gc.SetPenColor(
            (i == iFocus) ?
            KDragonCyan :
            KDragonBlue
        );

        gc.SetBrushColor(KDragonPanel);
        gc.DrawRect(card);

        TRect cover(
            card.iTl.iX + 5,
            card.iTl.iY + 5,
            card.iBr.iX - 5,
            card.iTl.iY + 100
        );

        gc.SetPenColor(KDragonBlue);
        gc.SetBrushColor(KDragonTile);
        gc.DrawRect(cover);

        gc.SetPenColor(KDragonCyan);

        gc.DrawText(
            KPlaceholder,
            TPoint(
                cover.iTl.iX + 5,
                cover.iTl.iY + 48
            )
        );

        gc.SetPenColor(KDragonWhite);

        gc.DrawText(
            *gameNames[i],
            TPoint(
                card.iTl.iX + 5,
                card.iTl.iY + 122
            )
        );
    }

    // -----------------------------------------------------
    // QUICK MENU
    // -----------------------------------------------------

    gc.SetPenColor(KDragonCyan);

    gc.DrawText(
        KQuickMenuTitle,
        TPoint(12, 286)
    );

    const TInt quickTop = 297;
    const TInt quickHeight = 42;
    const TInt quickGap = 6;
    const TInt quickMargin = 8;
    const TInt quickColumns = 4;

    const TInt quickWidth =
        (width -
        (quickMargin * 2) -
        (quickGap * 3)) / quickColumns;

    const TDesC* quickLabels[7] =
    {
        &KLoadGame,
        &KSaveLoad,
        &KCheat,
        &KDisplay,
        &KSettings,
        &KBluetooth,
        &KWifi
    };

    for (TInt q = 0; q < 7; ++q)
    {
        const TInt column = q % quickColumns;
        const TInt row = q / quickColumns;

        const TInt left =
            quickMargin + column * (quickWidth + quickGap);

        const TInt top =
            quickTop + row * (quickHeight + quickGap);

        TRect tile(
            left,
            top,
            left + quickWidth,
            top + quickHeight
        );

        gc.SetPenColor(
            (iFocus == q + 4) ?
            KDragonCyan :
            KDragonBlue
        );

        gc.SetBrushColor(KDragonTile);
        gc.DrawRect(tile);

        gc.SetPenColor(KDragonWhite);

        gc.DrawText(
            *quickLabels[q],
            TPoint(
                tile.iTl.iX + 5,
                tile.iTl.iY + 25
            )
        );
    }

    // -----------------------------------------------------
    // VIRTUAL TOUCHSCREEN BUTTONS
    // -----------------------------------------------------

    DrawVirtualSoftkeys(gc, rect);

    gc.DiscardFont();
    gc.CancelClippingRect();
}

// =========================================================
// KEYBOARD EVENTS
// =========================================================

TKeyResponse CDragonSPContainer::OfferKeyEventL(
    const TKeyEvent& aKeyEvent,
    TEventCode aType
)
{
    if (aType != EEventKey)
    {
        return EKeyWasNotConsumed;
    }

    switch (aKeyEvent.iCode)
    {
        case EKeyLeftArrow:
            MoveFocus(-1);
            return EKeyWasConsumed;

        case EKeyRightArrow:
            MoveFocus(1);
            return EKeyWasConsumed;

        case EKeyUpArrow:
            MoveFocus(-4);
            return EKeyWasConsumed;

        case EKeyDownArrow:
            MoveFocus(4);
            return EKeyWasConsumed;

        case EKeyEnter:
            HandleSelect();
            return EKeyWasConsumed;

        case EKeyBackspace:
            HandleExit();
            return EKeyWasConsumed;

        default:
            break;
    }

    return EKeyWasNotConsumed;
}

// =========================================================
// POINTER EVENTS
// =========================================================

void CDragonSPContainer::HandlePointerEventL(
    const TPointerEvent& aPointerEvent
)
{
    if (aPointerEvent.iType != TPointerEvent::EButton1Down)
    {
        return;
    }

    const TPoint point = aPointerEvent.iPosition;

    // MENU BUTTON
    if (iMenuRect.Contains(point))
    {
        HandleMenu();
        return;
    }

    // PILIH BUTTON
    if (iSelectRect.Contains(point))
    {
        HandleSelect();
        return;
    }

    // KELUAR BUTTON
    if (iExitRect.Contains(point))
    {
        HandleExit();
        return;
    }

    if (iExitConfirmation)
    {
        return;
    }

    // -----------------------------------------------------
    // MENU PAGE TOUCH
    // -----------------------------------------------------

    if (iCurrentPage == 2)
    {
        const TInt width = Rect().Width();

        const TInt margin = 12;
        const TInt gap = 7;
        const TInt columns = 2;

        const TInt tileWidth =
            (width - (margin * 2) - gap) / columns;

        const TInt menuTop = 125;
        const TInt menuHeight = 48;

        for (TInt i = 0; i < 7; ++i)
        {
            const TInt column = i % columns;
            const TInt row = i / columns;

            const TInt left =
                margin + column * (tileWidth + gap);

            const TInt top =
                menuTop + row * (menuHeight + gap);

            TRect tile(
                left,
                top,
                left + tileWidth,
                top + menuHeight
            );

            if (tile.Contains(point))
            {
                iFocus = i;
                DrawDeferred();
                return;
            }
        }

        return;
    }

    // -----------------------------------------------------
    // VIEW TABS TOUCH
    // -----------------------------------------------------

    if (point.iY >= 53 && point.iY <= 85)
    {
        const TInt tabWidth =
            (Rect().Width() - 16) / 3;

        if (point.iX < 8 + tabWidth)
        {
            iSelectedView = 0;
        }
        else if (point.iX < 8 + tabWidth * 2)
        {
            iSelectedView = 1;
        }
        else
        {
            iSelectedView = 2;
        }

        DrawDeferred();
        return;
    }

    // -----------------------------------------------------
    // GAME CARDS TOUCH
    // -----------------------------------------------------

    if (point.iY >= 120 && point.iY <= 262)
    {
        const TInt width = Rect().Width();
        const TInt cardGap = 8;
        const TInt cardMargin = 8;

        const TInt cardWidth =
            (width -
            (cardMargin * 2) -
            (cardGap * 3)) / 4;

        for (TInt i = 0; i < 4; ++i)
        {
            const TInt left =
                cardMargin + i * (cardWidth + cardGap);

            TRect card(
                left,
                120,
                left + cardWidth,
                262
            );

            if (card.Contains(point))
            {
                iFocus = i;
                DrawDeferred();
                return;
            }
        }
    }

    // -----------------------------------------------------
    // QUICK MENU TOUCH
    // -----------------------------------------------------

    if (point.iY >= 297 && point.iY <= 390)
    {
        const TInt width = Rect().Width();

        const TInt quickGap = 6;
        const TInt quickMargin = 8;
        const TInt columns = 4;

        const TInt quickWidth =
            (width -
            (quickMargin * 2) -
            (quickGap * 3)) / columns;

        for (TInt q = 0; q < 7; ++q)
        {
            const TInt column = q % 4;
            const TInt row = q / 4;

            const TInt left =
                quickMargin +
                column * (quickWidth + quickGap);

            const TInt top =
                297 + row * 48;

            TRect tile(
                left,
                top,
                left + quickWidth,
                top + 42
            );

            if (tile.Contains(point))
            {
                iFocus = q + 4;
                DrawDeferred();
                return;
            }
        }
    }
}
