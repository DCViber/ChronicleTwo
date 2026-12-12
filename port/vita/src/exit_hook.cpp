// Called by Kazarov's Vita exit wrapper (tools/kazarov/tools/vita/src/diag.cpp) before the process ends, so the
// game's log reaches log.txt even when the game exits from deep inside a failure.

#include "log/log.hpp"

extern "C" void KzVitaBeforeExit() {
    if (!LogIsBackendThread()) {
        LogFlush();
    }
}
