#include "core/emulator.h"

#include <iostream>

int main()
{
    dragonsp::Emulator emulator;
    if (!emulator.Initialize()) {
        std::cerr << "DragonSP: initialization failed\n";
        return 1;
    }

    std::cout << "DragonSP source scaffold\n";
    std::cout << "Status: GBA emulation core is not implemented yet.\n";
    emulator.Shutdown();
    return 0;
}
