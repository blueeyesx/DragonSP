
#ifndef DRAGONSP_CONTAINER_H
#define DRAGONSP_CONTAINER_H

#include <coecntrl.h>

class CDragonSPAppUi;

class CDragonSPContainer : public CCoeControl
{
public:
    static CDragonSPContainer* NewL(
        const TRect& aRect,
        CDragonSPAppUi* aAppUi
    );

    ~CDragonSPContainer();

    void Draw(
        const TRect& aRect
    ) const;

    TKeyResponse OfferKeyEventL(
        const TKeyEvent& aKeyEvent,
        TEventCode aType
    );

    void HandlePointerEventL(
        const TPointerEvent& aPointerEvent
    );

private:
    CDragonSPContainer();

    void ConstructL(
        const TRect& aRect
    );

    // Dipanggil ketika ukuran container berubah.
    void SizeChanged();

    // Memperbarui posisi tombol virtual.
    void UpdateVirtualButtonRects();

    // Navigasi fokus.
    void MoveFocus(
        TInt aDelta
    );

    void MoveFocusHorizontal(
        TInt aDelta
    );

    void MoveFocusVertical(
        TInt aDelta
    );

    // Pengendali tombol.
    void HandleMenu();

    void HandleSelect();

    void HandleExit();

    void ConfirmExit();

    // Menggambar tombol virtual.
    void DrawVirtualSoftkeys(
        CWindowGc& aGc,
        const TRect& aRect
    ) const;

private:
    CDragonSPAppUi* iAppUi;

    TInt iFocus;

    // 0 = Grid
    // 1 = List
    // 2 = Cover Box
    TInt iSelectedView;

    // 0 = Game Library
    // 2 = Menu
    TInt iCurrentPage;

    // Area sentuh tombol virtual.
    TRect iMenuRect;
    TRect iSelectRect;
    TRect iExitRect;

    TBool iExitConfirmation;
};

#endif
