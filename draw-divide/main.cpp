
#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PlayLayer.hpp>

#ifdef _WIN32
#include <Windows.h>
#endif

using namespace geode::prelude;

// ======================================
// REFRESH RATE
// ======================================

double get_refresh_rate() {
#ifdef _WIN32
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
    return 60.0;
#endif
}

// ======================================
// MOD SETTINGS
// ======================================

double g_delta_count = 0.0;
bool g_enabled = true;
bool g_force_target_fps = false;
int g_force_fps = 60;

// ======================================
// FPS CONTROLLER
// ======================================

class $modify(CCDirector) {
    void drawScene() {
        if (!g_enabled || this->getTotalFrames() < 150) {
            return CCDirector::drawScene();
        }

        double target_fps = g_force_target_fps
            ? static_cast<double>(g_force_fps)
            : get_refresh_rate();

        if (target_fps < 1.0) {
            target_fps = 60.0;
        }

        double target_delta = 1.0 / target_fps;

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

// ======================================
// IN-GAME GEAR BUTTON
// ======================================

class $modify(DrawDividePlayLayer, PlayLayer) {
    bool init(
        GJGameLevel* level,
        bool useReplay,
        bool dontCreateObjects
    ) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->setContentSize(winSize);

        auto gear = CCSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png"
        );

        if (!gear) {
            gear = CCSprite::createWithSpriteFrameName(
                "GJ_optionsBtn_001.png"
            );
        }

        if (gear) {
            gear->setScale(0.75f);

            auto button = CCMenuItemSpriteExtra::create(
                gear,
                this,
                menu_selector(DrawDividePlayLayer::onDrawDivideSettings)
            );

            button->setPosition(
                winSize.width - 30.0f,
                winSize.height - 75.0f
            );

            menu->addChild(button);
            this->addChild(menu, 10000);
        }

        return true;
    }

    void onDrawDivideSettings(CCObject*) {
        openSettingsPopup(Mod::get());
    }
};

// ======================================
// LOAD SETTINGS
// ======================================

$on_mod(Loaded) {
    listenForSettingChanges<bool>("enabled", [](bool value) {
        g_enabled = value;
        g_delta_count = 0.0;
    });

    listenForSettingChanges<bool>("override-visual-fps", [](bool value) {
        g_force_target_fps = value;
        g_delta_count = 0.0;
    });

    listenForSettingChanges<int>("visual-fps", [](int value) {
        g_force_fps = value;
        g_delta_count = 0.0;
    });

    g_enabled = Mod::get()->getSettingValue<bool>("enabled");

    g_force_target_fps =
        Mod::get()->getSettingValue<bool>("override-visual-fps");

    g_force_fps =
        Mod::get()->getSettingValue<int>("visual-fps");
}
