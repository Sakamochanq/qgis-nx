#include "HomeScreen.hpp"

namespace {
    constexpr pu::ui::Color Background = { 39, 39, 39, 255 };
    constexpr pu::ui::Color Sidebar = { 43, 43, 43, 255 };
    constexpr pu::ui::Color Panel = { 32, 34, 39, 255 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Divider = { 83, 85, 88, 255 };
    constexpr pu::ui::Color Cyan = { 83, 203, 224, 255 };

    constexpr std::array<const char *, 6> TabNames = {
        "地図", "レイヤの追加", "XYZタイル", "座標参照系", "設定", "ヘルプ情報"
    };
    constexpr std::array<s32, 6> TabY = { 205, 315, 405, 495, 615, 715 };
}

HomeScreen::HomeScreen() : pu::ui::Layout() {
    using namespace pu::ui::elm;
    this->SetBackgroundColor(Background);

    auto heading = TextBlock::New(66, 34, "QGIS Nx");
    heading->SetColor(White);
    this->Add(heading);
    this->Add(Rectangle::New(30, 100, 1860, 2, White));

    this->Add(Rectangle::New(0, 102, 430, 876, Sidebar));
    this->Add(Rectangle::New(430, 102, 1, 876, Divider));

    for (u32 i = 0; i < TabNames.size(); i++) {
        auto label = TextBlock::New(100, TabY[i], TabNames[i]);
        label->SetColor(i == this->focused_tab ? Cyan : White);
        this->tab_labels[i] = label;
        this->Add(label);
    }

    this->focus_bar = Rectangle::New(68, TabY[0] - 12, 5, 58, Cyan);
    this->Add(this->focus_bar);
    this->Add(Rectangle::New(64, 278, 302, 1, Divider));
    this->Add(Rectangle::New(64, 565, 302, 1, Divider));

    this->Add(Rectangle::New(490, 145, 1400, 810, Panel));
    this->active_number = TextBlock::New(1120, 470, "1");
    this->active_number->SetColor(Cyan);
    this->Add(this->active_number);

    this->Add(Rectangle::New(30, 1000, 1860, 2, White));

    this->SetOnInput([this](const u64 down, const u64, const u64, const pu::ui::TouchPoint touch) {
        if (down & HidNpadButton_Up) this->MoveFocus(-1);
        if (down & HidNpadButton_Down) this->MoveFocus(1);
        if (down & HidNpadButton_A) this->ActivateTab(this->focused_tab);

        for (u32 i = 0; i < TabY.size(); i++) {
            if (touch.HitsRegion(64, TabY[i] - 20, 302, 72)) {
                this->focused_tab = i;
                this->ActivateTab(i);
                break;
            }
        }
    });
}

void HomeScreen::MoveFocus(const s32 offset) {
    const s32 next = static_cast<s32>(this->focused_tab) + offset;
    if (next < 0 || next >= static_cast<s32>(TabNames.size())) return;
    this->focused_tab = static_cast<u32>(next);
    this->UpdateTabVisuals();
}

void HomeScreen::ActivateTab(const u32 index) {
    if (index >= TabNames.size()) return;
    this->focused_tab = index;
    this->active_number->SetText(std::to_string(index + 1));
    this->UpdateTabVisuals();
}

void HomeScreen::UpdateTabVisuals() {
    for (u32 i = 0; i < this->tab_labels.size(); i++) {
        this->tab_labels[i]->SetColor(i == this->focused_tab ? Cyan : White);
    }
    this->focus_bar->SetY(TabY[this->focused_tab] - 12);
}
