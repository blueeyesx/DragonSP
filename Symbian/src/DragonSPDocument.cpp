
#include "DragonSPDocument.h"
#include "DragonSPAppUi.h"

#include <eikapp.h>

// ---------------------------------------------------------
// Constructor
// ---------------------------------------------------------

CDragonSPDocument::CDragonSPDocument(
    CEikApplication& aApp
)
    : CAknDocument(aApp)
{
}

// ---------------------------------------------------------
// NewL
// ---------------------------------------------------------

CDragonSPDocument* CDragonSPDocument::NewL(
    CEikApplication& aApp
)
{
    CDragonSPDocument* self =
        new(ELeave) CDragonSPDocument(aApp);

    CleanupStack::PushL(self);

    self->ConstructL();

    CleanupStack::Pop(self);

    return self;
}

// ---------------------------------------------------------
// ConstructL
// ---------------------------------------------------------

void CDragonSPDocument::ConstructL()
{
    // Document initialization.
    // Future ROM and emulator services
    // can be initialized here.
}

// ---------------------------------------------------------
// CreateAppUiL
// ---------------------------------------------------------

CEikAppUi* CDragonSPDocument::CreateAppUiL()
{
    return new(ELeave) CDragonSPAppUi;
}
