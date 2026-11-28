
#include "DragonSPApplication.h"
#include "DragonSPDocument.h"

#include <eikstart.h>

// ---------------------------------------------------------
// CreateDocumentL
// ---------------------------------------------------------

CApaDocument* CDragonSPApplication::CreateDocumentL()
{
    return CDragonSPDocument::NewL(*this);
}

// ---------------------------------------------------------
// AppDllUid
// ---------------------------------------------------------

TUid CDragonSPApplication::AppDllUid() const
{
    return TUid::Uid(0xE000D5A1);
}

// ---------------------------------------------------------
// NewApplication
// ---------------------------------------------------------

LOCAL_C CApaApplication* NewApplication()
{
    return new CDragonSPApplication;
}

// ---------------------------------------------------------
// E32Main
// ---------------------------------------------------------

GLDEF_C TInt E32Main()
{
    return EikStart::RunApplication(
        NewApplication
    );
}
