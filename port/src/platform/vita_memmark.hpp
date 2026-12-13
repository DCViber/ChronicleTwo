#pragma once

// Memory marks for the PS Vita: with KZ_VITA_MEMLOG set, logs how much the newlib heap grew across a step, so the
// memory log can be read against what the game loaded. Nothing on other platforms.

#ifdef __vita__
#include <cstddef>
#include <cstdio>
#include <cstdlib>

extern "C" std::size_t KzVitaHeapUsed();

namespace vita_memmark {

inline bool Enabled() {
    static const bool enabled = std::getenv("KZ_VITA_MEMLOG") != nullptr;
    return enabled;
}

/** Logs the heap change since `start` (from Now()) against a label. */
inline void Report(const char *what, const char *detail, std::size_t start) {
    if (Enabled()) {
        const std::size_t now = KzVitaHeapUsed();
        std::fprintf(stderr, "memmark: %s %s %+.2f MB (heap %.1f MB)\n", what, detail != nullptr ? detail : "",
                     (static_cast<double>(now) - static_cast<double>(start)) / 1048576.0, now / 1048576.0);
    }
}

inline std::size_t Now() { return Enabled() ? KzVitaHeapUsed() : 0; }

} // namespace vita_memmark
#endif
