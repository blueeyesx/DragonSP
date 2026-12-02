#include "key_mapping.h"

#include <e32std.h>
#include <w32std.h>

namespace
{
    _LIT(KDragonSPKeyMapPath, "C:\\Data\\DragonSP\\keymap.ini");
    _LIT(KDragonSPKeyMapFolder, "C:\\Data\\DragonSP\\");

    TInt ParseDecimal(const TDesC8& aText, TInt& aValue)
    {
        if (aText.Length() == 0)
            return KErrArgument;

        TInt value = 0;

        for (TInt i = 0; i < aText.Length(); ++i)
        {
            const TChar ch(aText[i]);

            if (ch < '0' || ch > '9')
                return KErrArgument;

            value = value * 10 + (TInt)(ch - '0');

            if (value > 0x7FFFFFF)
                return KErrOverflow;
        }

        aValue = value;
        return KErrNone;
    }

    void AddDefault(
        TDragonSPKeyMap& aMap,
        TInt aKeyCode,
        TDragonSPKeyAction aAction)
    {
        if (aMap.count >= KDragonSPMaxKeyBindings)
            return;

        aMap.bindings[aMap.count].keyCode = aKeyCode;
        aMap.bindings[aMap.count].action = aAction;
        ++aMap.count;
    }
}

void DragonSPDefaultKeyMap(TDragonSPKeyMap& aMap)
{
    aMap.count = 0;

    AddDefault(aMap, 'M', EDragonSPKeyMenu);
    // Nokia S60 center/OK key is commonly reported as EKeyDevice3.
    // Keep EKeyEnter as an additional select alias for keyboards/emulators.
    AddDefault(aMap, EKeyDevice3, EDragonSPKeySelect);
    AddDefault(aMap, EKeyEnter, EDragonSPKeySelect);
    AddDefault(aMap, EKeyBackspace, EDragonSPKeyBack);
    AddDefault(aMap, EKeyUpArrow, EDragonSPKeyUp);
    AddDefault(aMap, EKeyDownArrow, EDragonSPKeyDown);
    AddDefault(aMap, EKeyLeftArrow, EDragonSPKeyLeft);
    AddDefault(aMap, EKeyRightArrow, EDragonSPKeyRight);

    AddDefault(aMap, 'Z', EDragonSPKeyGbaA);
    AddDefault(aMap, 'X', EDragonSPKeyGbaB);
    AddDefault(aMap, 'S', EDragonSPKeyGbaStart);
    AddDefault(aMap, 'A', EDragonSPKeyGbaSelect);
    AddDefault(aMap, 'Q', EDragonSPKeyGbaL);
    AddDefault(aMap, 'W', EDragonSPKeyGbaR);
}

void DragonSPResetKeyMap(TDragonSPKeyMap& aMap)
{
    DragonSPDefaultKeyMap(aMap);
}

TDragonSPKeyAction DragonSPFindKeyAction(
    const TDragonSPKeyMap& aMap,
    TInt aKeyCode)
{
    for (TInt i = 0; i < aMap.count; ++i)
    {
        if (aMap.bindings[i].keyCode == aKeyCode)
            return aMap.bindings[i].action;
    }

    return EDragonSPKeyNone;
}

TInt DragonSPSetKeyBinding(
    TDragonSPKeyMap& aMap,
    TInt aKeyCode,
    TDragonSPKeyAction aAction)
{
    if (aAction < EDragonSPKeyNone ||
        aAction >= EDragonSPKeyActionCount)
        return KErrArgument;

    TInt existing = -1;

    for (TInt i = 0; i < aMap.count; ++i)
    {
        if (aMap.bindings[i].keyCode == aKeyCode)
        {
            existing = i;
            break;
        }
    }

    if (aAction == EDragonSPKeyNone)
    {
        if (existing >= 0)
        {
            for (TInt j = existing; j < aMap.count - 1; ++j)
                aMap.bindings[j] = aMap.bindings[j + 1];

            --aMap.count;
        }

        return KErrNone;
    }

    if (existing >= 0)
    {
        aMap.bindings[existing].action = aAction;
        return KErrNone;
    }

    if (aMap.count >= KDragonSPMaxKeyBindings)
        return KErrOverflow;

    aMap.bindings[aMap.count].keyCode = aKeyCode;
    aMap.bindings[aMap.count].action = aAction;
    ++aMap.count;

    return KErrNone;
}

TInt DragonSPSaveKeyMap(const TDragonSPKeyMap& aMap)
{
    if (aMap.count < 0 || aMap.count > KDragonSPMaxKeyBindings)
        return KErrArgument;

    RFs fs;
    TInt result = fs.Connect();

    if (result != KErrNone)
        return result;

    result = fs.MkDirAll(KDragonSPKeyMapFolder);

    if (result != KErrNone && result != KErrAlreadyExists)
    {
        fs.Close();
        return result;
    }

    RFile file;
    result = file.Replace(
        fs,
        KDragonSPKeyMapPath,
        EFileWrite | EFileShareExclusive
    );

    if (result == KErrNone)
    {
        TBuf8<512> data;
        _LIT8(KHeader, "DRAGONSP_KEYMAP_1\n");
        data.Append(KHeader);

        for (TInt i = 0; i < aMap.count; ++i)
        {
            data.AppendNum(aMap.bindings[i].keyCode);
            data.Append(',');
            data.AppendNum((TInt)aMap.bindings[i].action);
            data.Append('\n');
        }

        result = file.Write(data);
        file.Close();
    }

    fs.Close();
    return result;
}

TInt DragonSPLoadKeyMap(TDragonSPKeyMap& aMap)
{
    RFs fs;
    TInt result = fs.Connect();

    if (result != KErrNone)
        return result;

    RFile file;
    result = file.Open(
        fs,
        KDragonSPKeyMapPath,
        EFileRead | EFileShareReadersOnly
    );

    if (result != KErrNone)
    {
        fs.Close();
        return result;
    }

    TBuf8<512> data;
    result = file.Read(data);
    file.Close();
    fs.Close();

    if (result != KErrNone)
        return result;

    TInt lineStart = 0;
    TInt lineEnd = 0;

    while (lineEnd < data.Length() && data[lineEnd] != '\n')
        ++lineEnd;

    if (lineEnd >= data.Length())
        return KErrCorrupt;

    lineStart = lineEnd + 1;

    TDragonSPKeyMap loaded;
    loaded.count = 0;

    while (lineStart < data.Length())
    {
        lineEnd = lineStart;

        while (lineEnd < data.Length() &&
               data[lineEnd] != '\n' &&
               data[lineEnd] != '\r')
            ++lineEnd;

        if (lineEnd > lineStart)
        {
            TPtrC8 line(data.Mid(lineStart, lineEnd - lineStart));
            TInt comma = 0;

            while (comma < line.Length() && line[comma] != ',')
                ++comma;

            if (comma >= line.Length())
                return KErrCorrupt;

            TInt keyCode = 0;
            TInt action = 0;

            result = ParseDecimal(line.Left(comma), keyCode);
            if (result != KErrNone)
                return KErrCorrupt;

            result = ParseDecimal(line.Mid(comma + 1), action);
            if (result != KErrNone ||
                action <= EDragonSPKeyNone ||
                action >= EDragonSPKeyActionCount ||
                loaded.count >= KDragonSPMaxKeyBindings)
                return KErrCorrupt;

            loaded.bindings[loaded.count].keyCode = keyCode;
            loaded.bindings[loaded.count].action =
                (TDragonSPKeyAction)action;
            ++loaded.count;
        }

        lineStart = lineEnd + 1;
    }

    if (loaded.count == 0)
        return KErrCorrupt;

    aMap = loaded;
    return KErrNone;
}
