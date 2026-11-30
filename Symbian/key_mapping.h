#ifndef DRAGONSP_KEY_MAPPING_H
#define DRAGONSP_KEY_MAPPING_H

#include <e32std.h>

enum TDragonSPKeyAction
{
    EDragonSPKeyNone = 0,
    EDragonSPKeyMenu,
    EDragonSPKeySelect,
    EDragonSPKeyBack,
    EDragonSPKeyUp,
    EDragonSPKeyDown,
    EDragonSPKeyLeft,
    EDragonSPKeyRight,
    EDragonSPKeyGbaA,
    EDragonSPKeyGbaB,
    EDragonSPKeyGbaStart,
    EDragonSPKeyGbaSelect,
    EDragonSPKeyGbaL,
    EDragonSPKeyGbaR,
    EDragonSPKeyActionCount
};

struct TDragonSPKeyBinding
{
    TInt keyCode;
    TDragonSPKeyAction action;
};

const TInt KDragonSPMaxKeyBindings = 16;

struct TDragonSPKeyMap
{
    TInt count;
    TDragonSPKeyBinding bindings[KDragonSPMaxKeyBindings];
};

void DragonSPDefaultKeyMap(TDragonSPKeyMap& aMap);
TInt DragonSPLoadKeyMap(TDragonSPKeyMap& aMap);
TInt DragonSPSaveKeyMap(const TDragonSPKeyMap& aMap);

TDragonSPKeyAction DragonSPFindKeyAction(
    const TDragonSPKeyMap& aMap,
    TInt aKeyCode
);

TInt DragonSPSetKeyBinding(
    TDragonSPKeyMap& aMap,
    TInt aKeyCode,
    TDragonSPKeyAction aAction
);

void DragonSPResetKeyMap(TDragonSPKeyMap& aMap);

#endif // DRAGONSP_KEY_MAPPING_H
