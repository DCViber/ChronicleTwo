#pragma once

// Native Tracy events follow the game's debug-mode setting.
#ifdef CT_ENABLE_TRACY
#include <tracy/Tracy.hpp>

#include <atomic>

#include "gfx/profile.hpp"
#include "test_hooks.hpp"

namespace ct::profile {
inline std::atomic<bool> enabled{false}; /**< Whether native profiling events are active. */

/**
 * Reports whether debug mode currently enables profiling events.
 */
inline bool Enabled() {
    return enabled.load(std::memory_order_relaxed);
}

/**
 * Publishes the main thread's debug-mode setting to profiling workers.
 */
inline void RefreshEnabled() {
    const bool value = GameDebugEnabled();
    enabled.store(value, std::memory_order_relaxed);
    ::gfx::profile::SetEnabled(value);
}
} // namespace ct::profile

#define CT_PROFILE_ZONE(name) ZoneNamedN(ct_profile_zone, name, ::ct::profile::Enabled())
#define CT_PROFILE_TEXT(text, size)                 \
    do {                                            \
        if (::ct::profile::Enabled()) {             \
            ZoneTextV(ct_profile_zone, text, size); \
        }                                           \
    } while (false)
#define CT_PROFILE_FRAME(name)          \
    do {                                \
        if (::ct::profile::Enabled()) { \
            FrameMarkNamed(name);       \
        }                               \
    } while (false)
#define CT_PROFILE_MAIN_FRAME()         \
    do {                                \
        if (::ct::profile::Enabled()) { \
            FrameMark;                  \
        }                               \
    } while (false)
#define CT_PROFILE_PLOT(name, value)    \
    do {                                \
        if (::ct::profile::Enabled()) { \
            TracyPlot(name, value);     \
        }                               \
    } while (false)
#define CT_PROFILE_THREAD(name)         \
    do {                                \
        if (::ct::profile::Enabled()) { \
            tracy::SetThreadName(name); \
        }                               \
    } while (false)
#define CT_PROFILE_REFRESH() ::ct::profile::RefreshEnabled()
#define CT_PROFILE_FINE_ZONE(name) CT_PROFILE_ZONE(name)
#define CT_PROFILE_SECTIONS(variable)
#define CT_PROFILE_SECTION(variable, name) \
    do {                                   \
    } while (false)
#define CT_PROFILE_FINE_SECTION(variable, name) \
    do {                                        \
    } while (false)
#else
#include "gfx/profile.hpp"

#include <optional>

// Without Tracy, zones feed --perf-seconds' per-site timing report while it samples.
#define CT_PROFILE_ZONE(name) KZ_PROFILE_SITE_ZONE(ct_profile_zone, name)
// A zone entered many times a frame: timed only with DC2_PERF_ZONES=fine, since the clock reads cost more than
// the work they time on slow platforms.
#define CT_PROFILE_FINE_ZONE(name) KZ_PROFILE_SITE_FINE_ZONE(ct_profile_zone, name)

namespace ct::profile {
/** Times a long function in consecutive sections: each Mark closes the section before it. */
class Sections {
public:
    void Mark(::gfx::profile::Site &site) {
        zone_.reset();
        zone_.emplace(site);
    }

private:
    std::optional<::gfx::profile::Zone> zone_;
};
} // namespace ct::profile

#define CT_PROFILE_SECTIONS(variable) ::ct::profile::Sections variable
#define CT_PROFILE_SECTION(variable, name)                                                          \
    do {                                                                                           \
        static ::gfx::profile::Site &ct_section_site = ::gfx::profile::RegisterSite(name);         \
        (variable).Mark(ct_section_site);                                                          \
    } while (false)
// As CT_PROFILE_SECTION, timed only with fine zones on (DC2_PERF_ZONES=fine).
#define CT_PROFILE_FINE_SECTION(variable, name)                                                     \
    do {                                                                                           \
        static ::gfx::profile::Site &ct_section_site = ::gfx::profile::RegisterFineSite(name);     \
        (variable).Mark(ct_section_site);                                                          \
    } while (false)
#define CT_PROFILE_TEXT(text, size)
#define CT_PROFILE_FRAME(name)
#define CT_PROFILE_MAIN_FRAME()
#define CT_PROFILE_PLOT(name, value)
#define CT_PROFILE_THREAD(name)
#define CT_PROFILE_REFRESH()
#endif
