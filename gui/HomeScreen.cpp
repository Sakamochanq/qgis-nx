#include "HomeScreen.hpp"

namespace {
    constexpr pu::ui::Color Background = { 39, 39, 39, 255 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Muted = { 155, 158, 163, 255 };
    constexpr pu::ui::Color Cyan = { 83, 203, 224, 255 };
}

HomeScreen::HomeScreen() : pu::ui::Layout() {
    this->SetBackgroundColor(Background);

    auto title = pu::ui::elm::TextBlock::New(96, 72, "QGIS Nx");
    title->SetColor(White);
    this->Add(title);

    auto divider = pu::ui::elm::Rectangle::New(64, 145, 1792, 2, White);
    this->Add(divider);

    auto selection = pu::ui::elm::Rectangle::New(96, 238, 8, 72, Cyan);
    this->Add(selection);

    auto map_title = pu::ui::elm::TextBlock::New(128, 250, "地図");
    map_title->SetColor(Cyan);
    this->Add(map_title);

    auto hint = pu::ui::elm::TextBlock::New(128, 355, "地図画面を準備しています");
    hint->SetColor(Muted);
    this->Add(hint);
}
