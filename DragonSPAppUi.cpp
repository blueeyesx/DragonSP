
#include "DragonSPAppUi.h"
#include "DragonSPContainer.h"

#include <eikenv.h>
#include <eikdef.h>

// ---------------------------------------------------------
// Constructor
// ---------------------------------------------------------

CDragonSPAppUi::CDragonSPAppUi()
    : iContainer(NULL)
{
}

// ---------------------------------------------------------
// ConstructL
// ---------------------------------------------------------

void CDragonSPAppUi::ConstructL()
{
    BaseConstructL();

    iContainer = CDragonSPContainer::NewL(
        ClientRect(),
        this
    );

    AddToStackL(iContainer);
}

// ---------------------------------------------------------
// Destructor
// ---------------------------------------------------------

CDragonSPAppUi::~CDragonSPAppUi()
{
    if (iContainer)
    {
        RemoveFromStack(iContainer);

        delete iContainer;

        iContainer = NULL;
    }
}

// ---------------------------------------------------------
// RequestExit
// ---------------------------------------------------------

void CDragonSPAppUi::RequestExit()
{
    Exit();
}

// ---------------------------------------------------------
// HandleCommandL
// ---------------------------------------------------------

void CDragonSPAppUi::HandleCommandL(
    TInt aCommand
)
{
    switch (aCommand)
    {
        case EAknSoftkeyExit:
        case EEikCmdExit:
            RequestExit();
            break;

        default:
            break;
    }
}
