
#ifndef DRAGONSP_APPLICATION_H
#define DRAGONSP_APPLICATION_H

#include <aknapp.h>

class CApaDocument;

class CDragonSPApplication : public CAknApplication
{
protected:
    CApaDocument* CreateDocumentL();

    TUid AppDllUid() const;
};

#endif
