
#ifndef DRAGONSP_APPUI_H
#define DRAGONSP_APPUI_H

#include <aknappui.h>

class CDragonSPContainer;

class CDragonSPAppUi : public CAknAppUi
{
public:
    CDragonSPAppUi();

    void ConstructL();

    ~CDragonSPAppUi();

    // Dipanggil container ketika pengguna
    // mengonfirmasi keluar dari DragonSP.
    void RequestExit();

private:
    void HandleCommandL(TInt aCommand);

private:
    CDragonSPContainer* iContainer;
};

#endif
