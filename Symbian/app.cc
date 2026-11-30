#include <memory>
#include <thread>

#include "window_server.h"

namespace
{
    struct TDragonSPRunState
    {
        int exitCode;
        TDragonSPRunState() : exitCode(0) {}
    };
}

int main()
{
    // Window Server session and event requests belong to this worker thread.
    const std::shared_ptr<TDragonSPRunState> run(
        new TDragonSPRunState()
    );

    std::thread eventThread(
        [run]()
        {
            run->exitCode = GuiWindowServerMain();
        }
    );

    eventThread.join();
    return run->exitCode;
}
