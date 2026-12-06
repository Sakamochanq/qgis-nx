#include "SplashScreen.hpp"

namespace {
    constexpr pu::ui::Color Background = { 37, 39, 42, 255 };
    constexpr pu::ui::Color Surface = { 47, 50, 54, 255 };
    constexpr pu::ui::Color White = { 244, 246, 246, 255 };
    constexpr pu::ui::Color Muted = { 157, 164, 166, 255 };
    constexpr pu::ui::Color Green = { 91, 190, 115, 255 };
    constexpr pu::ui::Color Teal = { 47, 210, 177, 255 };
}

SplashScreen::SplashScreen() : pu::ui::Layout() {
    using namespace pu::ui::elm;
    this->SetBackgroundColor(Background);

    auto logo_texture = pu::sdl2::TextureHandle::New(
        pu::ui::render::LoadImageFromFile("romfs:/qgis-nx-logo.png")
    );
    this->logo = Image::New(450, 300, logo_texture);
    this->logo->SetWidth(240);
    this->logo->SetHeight(240);
    this->Add(this->logo);

    auto title = TextBlock::New(740, 335, "QGIS Nx");
    title->SetColor(White);
    this->Add(title);

    auto subtitle = TextBlock::New(744, 392, "Not Long term Release :)");
    subtitle->SetColor(Muted);
    this->Add(subtitle);

    auto separator = Rectangle::New(744, 450, 660, 2, pu::ui::Color{ 76, 80, 84, 255 });
    this->Add(separator);

    this->status_text = TextBlock::New(420, 675, "Nintendo Switchを起動中");
    this->status_text->SetColor(White);
    this->Add(this->status_text);

    this->Add(Rectangle::New(420, 730, 1080, 10, pu::ui::Color{ 72, 76, 79, 255 }, 5));
    this->progress_fill = Rectangle::New(420, 730, 0, 10, Green, 5);
    this->Add(this->progress_fill);

    this->progress_text = TextBlock::New(1530, 720, "0%");
    this->progress_text->SetColor(Teal);
    this->Add(this->progress_text);

    auto footer = TextBlock::New(420, 780, "Developing by Sakamochanq");
    footer->SetColor(Muted);
    this->Add(footer);
}

void SplashScreen::SetProgress(const u32 progress) {
    const u32 safe_progress = progress > 100 ? 100 : progress;
    this->progress_fill->SetWidth((1080 * safe_progress) / 100);
    this->progress_text->SetText(std::to_string(safe_progress) + "%");

    const char *status = "Nintendo Switchを起動中";
    if (safe_progress >= 20) status = "GUIを構成しています";
    if (safe_progress >= 40) status = "地図ビューを準備しています";
    if (safe_progress >= 60) status = "レイヤー管理を準備しています";
    if (safe_progress >= 80) status = "ホーム画面に移行しています";
    if (safe_progress >= 100) status = "起動完了";
    if (this->status_text->GetText() != status) {
        this->status_text->SetText(status);
    }
}
