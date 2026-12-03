
#include <Geode/Geode.hpp>
#include <cstring>

#if defined(GEODE_IS_WINDOWS)
#include <Windows.h>
#endif

using namespace geode::prelude;

double get_refresh_rate() {
#if defined(GEODE_IS_WINDOWS)
    static const double refresh_rate = [] {
        DEVMODEA device_mode{};
        device_mode.dmSize = sizeof(device_mode);

        if (EnumDisplaySettingsA(
            NULL,
            ENUM_CURRENT_SETTINGS,
            &device_mode
        ) == 0) {
            return 60.0;
        }

        auto freq = device_mode.dmDisplayFrequency;

        if (device_mode.dmDisplayFlags & DM_INTERLACED) {
            freq *= 2;
        }

        return static_cast<double>(freq);
    }();

    return refresh_rate;
#else
    // Temporary fallback for platforms without
    // a verified native refresh-rate implementation.
    return 60.0;
#endif
}

double g_delta_count = 0.0;
bool g_enabled = true;
bool g_force_target_fps = false;
int g_force_fps = 60;

#include <Geode/modify/CCDirector.hpp>

class $modify(CCDirector) {
    void drawScene() {
        if (!g_enabled || this->getTotalFrames() < 150) {
            return CCDirector::drawScene();
        }

        const double target_fps =
            g_force_target_fps
                ? static_cast<double>(g_force_fps)
                : get_refresh_rate();

        if (target_fps <= 0.0) {
            return CCDirector::drawScene();
        }

        const double target_delta = 1.0 / target_fps;

        g_delta_count += this->getActualDeltaTime();

        if (g_delta_count >= target_delta) {
            g_delta_count -= target_delta;
            return CCDirector::drawScene();
        }

        if (!this->isPaused()) {
            this->CCDirector::getScheduler()
                ->CCScheduler::update(this->CCDirector::getDeltaTime());
        }

        if (this->getNextScene()) {
            this->setNextScene();
        }
    }
};

$on_mod(Loaded) {
    listenForSettingChanges<bool>("enabled", [](bool value) {
        g_enabled = value;
    });

    listenForSettingChanges<bool>("override-visual-fps", [](bool value) {
        g_force_target_fps = value;
    });

    listenForSettingChanges<int>("visual-fps", [](int value) {
        g_force_fps = value;
    });

    g_enabled = Mod::get()->getSettingValue<bool>("enabled");
    g_force_target_fps =
        Mod::get()->getSettingValue<bool>("override-visual-fps");
    g_force_fps =
        Mod::get()->getSettingValue<int>("visual-fps");
}
