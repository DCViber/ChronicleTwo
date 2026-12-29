// Called by Kazarov's Vita exit wrapper (tools/kazarov/tools/vita/src/diag.cpp) before the process ends: the GL
// thread is stopped so the exit does not pull the GPU from under a picture, and the game's log reaches log.txt
// even when the game exits from deep inside a failure.

#include "log/log.hpp"

extern "C" void VitaGlQuiesce(); // gfx_vgl.cpp

extern "C" void KzVitaBeforeExit() {
    VitaGlQuiesce();
    if (!LogIsBackendThread()) {
        LogFlush();
    }
}
