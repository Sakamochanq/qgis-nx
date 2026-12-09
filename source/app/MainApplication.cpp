#include <MainApplication.hpp>
#include <cstdio>
#include <string>

namespace {
    constexpr u64 SplashDurationMs = 5000;
}

void MainApplication::OnLoad() {
    this->joycon_led.Start();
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

    if (elapsed_ms >= SplashDurationMs) {
        this->splash_finished = true;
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
}
