#include <SplashScreen.hpp>

#ifndef QGIS_NX_VERSION
#define QGIS_NX_VERSION "unknown"
#endif

namespace {
    constexpr pu::ui::Color Background = { 37, 39, 42, 255 };
    constexpr pu::ui::Color White = { 244, 246, 246, 255 };
    constexpr pu::ui::Color Muted = { 157, 164, 166, 255 };
    constexpr pu::ui::Color Quiet = { 108, 114, 117, 255 };
    constexpr pu::ui::Color Highlight = { 12, 248, 200, 255 };
    constexpr s32 ScreenWidth = 1920;
    constexpr s32 TitleGap = 12;
    constexpr s32 ScreenHeight = 1080;
    constexpr s32 EdgePadding = 28;
    constexpr char songname[] = "Lost Woods - Zelda Ocarina of Time";
}

SplashScreen::SplashScreen() : pu::ui::Layout() {
    using namespace pu::ui::elm;
    this->SetBackgroundColor(Background);

    auto version = TextBlock::New(28, 24, std::string("v") + QGIS_NX_VERSION + " | Not long term release :)");
    version->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    version->SetColor(Quiet);
    this->Add(version);

    auto song = TextBlock::New(0, 0, std::string("♪ ") + songname);
    song->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    song->SetColor(Quiet);
    song->SetX(ScreenWidth - EdgePadding - song->GetWidth());
    song->SetY(ScreenHeight - EdgePadding - song->GetHeight());
    this->Add(song);

    auto logo_texture = pu::sdl2::TextureHandle::New(
        pu::ui::render::LoadImageFromFile("romfs:/qgis-nx-logo.png")
    );
    this->logo = Image::New(840, 360, logo_texture);
    this->logo->SetWidth(240);
    this->logo->SetHeight(240);
    this->Add(this->logo);

    auto title = TextBlock::New(0, 615, "QGIS Nx");
    title->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::MediumLarge));
    title->SetColor(White);
    auto author = TextBlock::New(0, 628, "by Sakamochanq");
    author->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    author->SetColor(Muted);

    const s32 title_width = title->GetWidth();
    const s32 author_width = author->GetWidth();
    this->progress_width = title_width + TitleGap + author_width;
    const s32 title_x = (ScreenWidth - this->progress_width) / 2;
    title->SetX(title_x);
    author->SetX(title_x + title_width + TitleGap);
    this->Add(title);
    this->Add(author);

    const s32 progress_x = title_x;
    this->Add(Rectangle::New(progress_x, 700, this->progress_width, 10, pu::ui::Color{ 72, 76, 79, 255 }, 5));
    this->progress_fill = Rectangle::New(progress_x, 700, 0, 10, Highlight, 5);
    this->Add(this->progress_fill);
}

void SplashScreen::SetProgress(const u32 progress) {
    const u32 safe_progress = progress > 100 ? 100 : progress;
    this->progress_fill->SetWidth((this->progress_width * safe_progress) / 100);
}
