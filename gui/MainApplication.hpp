#pragma once

#include <pu/Plutonium>
#include "HomeScreen.hpp"
#include "SplashScreen.hpp"
#include "../services/JoyConLedController.hpp"

class MainApplication : public pu::ui::Application {
public:
    using Application::Application;
    PU_SMART_CTOR(MainApplication)

    void OnLoad() override;
    void Shutdown();

private:
    void Update();

    SplashScreen::Ref splash_screen;
    HomeScreen::Ref home_screen;
    bool splash_finished = false;
    u64 splash_started_at = 0;
    JoyConLedController joycon_led;
};
