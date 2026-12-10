#pragma once

#include <pu/Plutonium>
#include <HomeScreen.hpp>
#include <SplashScreen.hpp>
#include <JoyConLedController.hpp>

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
    bool audio_initialized = false;
    bool splash_music_fading_out = false;
    u64 splash_started_at = 0;
    pu::audio::Music splash_music = nullptr;
    JoyConLedController joycon_led;
};
