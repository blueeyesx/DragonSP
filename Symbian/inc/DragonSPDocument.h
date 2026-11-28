
#ifndef DRAGONSP_DOCUMENT_H
#define DRAGONSP_DOCUMENT_H

#include <akndoc.h>

class CEikApplication;
class CEikAppUi;

class CDragonSPDocument : public CAknDocument
{
public:
    static CDragonSPDocument* NewL(
        CEikApplication& aApp
    );

private:
    explicit CDragonSPDocument(
        CEikApplication& aApp
    );

    void ConstructL();

    CEikAppUi* CreateAppUiL();
};

#endif
