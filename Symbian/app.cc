#include "window_server.h"

int main()
{
    // Run the Window Server event loop on the process' primary thread.
    // The Symbian leave runtime is initialized for this thread; creating a
    // std::thread here can leave the GUI thread without its per-thread
    // leave/TRAP state on legacy Symbian devices.
    return GuiWindowServerMain();
}
