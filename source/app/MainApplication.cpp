#include <MainApplication.hpp>
#include <cstdio>
#include <string>

namespace {
    constexpr u64 SplashDurationMs = 13000;
    constexpr s32 MusicFadeInMs = 800;
    constexpr s32 MusicFadeOutMs = 800;
    constexpr u64 MusicFadeOutStartMs = SplashDurationMs - MusicFadeOutMs;
}

void MainApplication::OnLoad() {
    this->joycon_led.Start();
    // Request only the decoder we need. Requiring every optional mixer codec can
    // make audio initialization fail even when MP3 playback itself is available.
    this->audio_initialized = pu::audio::Initialize(MIX_INIT_MP3);
    if (this->audio_initialized) {
        this->splash_music = pu::audio::OpenMusic("romfs:/boot.mp3");
        if (this->splash_music != nullptr) {
            pu::audio::PlayMusicWithFadeIn(this->splash_music, -1, MusicFadeInMs);
        } else {
            std::fprintf(stderr, " Bonk! Failed: %s\n", Mix_GetError());
        }
    } else {
        std::fprintf(stderr, "Bonk Initialization: %s\n", Mix_GetError());
    }
    this->splash_screen = SplashScreen::New();
    this->home_screen = HomeScreen::New();
    this->home_screen->SetExitCallback([this]() { this->Close(); });
    this->home_screen->SetDialogCallback([this](
        const std::string &title,
        const std::string &content,
        const std::vector<std::string> &options,
        const bool use_last_as_cancel
    ) {
        return this->CreateShowDialog(title, content, options, use_last_as_cancel);
    });
    ProjectState project;
    std::string project_error;
    if (ProjectFileService::Load("sdmc:/switch/qgis-nx/qgis-nx.qgz", project, project_error)) {
        this->home_screen->LoadProject(project);
    }
    this->splash_started_at = armGetSystemTick();
    this->LoadLayout(this->splash_screen);

    this->SetOnInput([this](const u64, const u64, const u64, const pu::ui::TouchPoint) {
        this->Update();
    });
}

void MainApplication::Update() {
    this->joycon_led.Update();
    if (this->splash_finished) {
        return;
    }

    const u64 elapsed_ticks = armGetSystemTick() - this->splash_started_at;
    const u64 elapsed_ms = armTicksToNs(elapsed_ticks) / 1000000;
    const u64 clamped_ms = elapsed_ms > SplashDurationMs ? SplashDurationMs : elapsed_ms;
    const u32 progress = static_cast<u32>((clamped_ms * 100) / SplashDurationMs);
    this->splash_screen->SetProgress(progress);

    if (!this->splash_music_fading_out && elapsed_ms >= MusicFadeOutStartMs && this->splash_music != nullptr) {
        pu::audio::FadeOutMusic(MusicFadeOutMs);
        this->splash_music_fading_out = true;
    }

    if (elapsed_ms >= SplashDurationMs) {
        this->splash_finished = true;
        if (this->splash_music != nullptr) {
            pu::audio::StopMusic();
            pu::audio::DestroyMusic(this->splash_music);
        }
        this->LoadLayout(this->home_screen);
    }
}

void MainApplication::Shutdown() {
    if (this->home_screen) {
        std::string error;
        if (!ProjectFileService::Save("sdmc:/switch/qgis-nx/qgis-nx.qgz", this->home_screen->CreateProjectState(), error)) {
            std::fprintf(stderr, "QGIS Nx project save failed: %s\n", error.c_str());
        }
    }
    this->joycon_led.Stop();
    if (this->audio_initialized) {
        if (this->splash_music != nullptr) {
            pu::audio::StopMusic();
            pu::audio::DestroyMusic(this->splash_music);
        }
        pu::audio::Finalize();
        this->audio_initialized = false;
    }
}
