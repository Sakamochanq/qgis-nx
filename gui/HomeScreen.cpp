#include "HomeScreen.hpp"

#ifndef QGIS_NX_VERSION
#define QGIS_NX_VERSION "unknown"
#endif

namespace {
    constexpr pu::ui::Color Background = { 39, 39, 39, 255 };
    constexpr pu::ui::Color Sidebar = { 43, 43, 43, 255 };
    constexpr pu::ui::Color Panel = { 32, 34, 39, 255 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Divider = { 83, 85, 88, 255 };
    constexpr pu::ui::Color Highlight = { 12, 248, 200, 255 };

    constexpr std::array<const char *, 7> TabNames = {
        "地図", "レイヤの追加", "XYZタイル", "座標参照系", "設定", "ヘルプ情報", "終了"
    };
    constexpr std::array<s32, 7> TabY = { 205, 315, 405, 495, 615, 715, 860 };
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
        label->SetColor(i == this->focused_tab ? Highlight : White);
        this->tab_labels[i] = label;
        this->Add(label);
    }

    this->focus_bar = Rectangle::New(68, TabY[0] - 12, 5, 58, Highlight);
    this->Add(this->focus_bar);
    this->Add(Rectangle::New(64, 278, 302, 1, Divider));
    this->Add(Rectangle::New(64, 565, 302, 1, Divider));
    this->Add(Rectangle::New(64, 820, 302, 1, Divider));

    this->Add(Rectangle::New(490, 145, 1400, 810, Panel));
    this->active_number = TextBlock::New(1120, 470, "1");
    this->active_number->SetColor(Highlight);
    this->active_number->SetVisible(false);
    this->Add(this->active_number);

    this->map_canvas = std::make_unique<MapCanvas>(*this, 515, 170, 930, 760);
    this->layer_control = std::make_unique<LayerControl>(*this, 1470, 170, 390, 760);
    this->xyz_tile_tab = std::make_unique<XyzTileTab>(*this, 515, 170, 1345, 760);
    this->xyz_tile_tab->SetVisible(false);

    const std::array<std::string, 9> help_lines = {
        std::string("QGIS Nx by Sakamochanq - Ver. ") + QGIS_NX_VERSION,
        "Source: https://github.com/Sakamochanq/qgis-nx",
        "Library:",
        "- SwitchBrew/libnx",
        "- XorTroll/Plutonium",
        "- devkitPro/switch-example",
        "Contributors:",
        "- Sakamochanq",
        "- GPT-6-Luna"
    };
    const std::array<s32, 9> help_y = { 240, 310, 410, 475, 540, 605, 695, 760, 825 };
    for (u32 i = 0; i < help_lines.size(); i++) {
        auto line = TextBlock::New(560, help_y[i], help_lines[i]);
        line->SetColor((i == 2 || i == 6) ? Highlight : White);
        line->SetVisible(false);
        this->help_text[i] = line;
        this->Add(line);
    }

    this->Add(Rectangle::New(30, 1000, 1860, 2, White));

    this->SetOnInput([this](const u64 down, const u64, const u64 held, const pu::ui::TouchPoint touch) {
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

        if (this->active_tab == 0) {
            this->map_canvas->HandleControllerInput(down, held);
        } else if (this->active_tab == 2) {
            this->xyz_tile_tab->HandleInput(down, held, touch);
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
    if (index == TabNames.size() - 1) {
        if (this->exit_callback) this->exit_callback();
        return;
    }
    this->active_tab = index;
    const bool is_help_tab = index == TabNames.size() - 2;
    const bool is_map_tab = index == 0;
    const bool is_xyz_tab = index == 2;
    for (u32 i = 0; i < this->help_text.size(); i++) {
        this->help_text[i]->SetVisible(is_help_tab);
    }
    this->map_canvas->SetVisible(is_map_tab);
    this->layer_control->SetVisible(is_map_tab);
    this->xyz_tile_tab->SetVisible(is_xyz_tab);
    this->active_number->SetVisible(!is_map_tab && !is_help_tab && !is_xyz_tab);
    if (!is_map_tab && !is_help_tab && !is_xyz_tab) {
        this->active_number->SetText(std::to_string(index + 1));
    }
    this->UpdateTabVisuals();
}

void HomeScreen::SetExitCallback(std::function<void()> callback) {
    this->exit_callback = callback;
}

void HomeScreen::SetDialogCallback(XyzTileTab::DialogCallback callback) {
    this->xyz_tile_tab->SetDialogCallback(callback);
}

void HomeScreen::UpdateTabVisuals() {
    for (u32 i = 0; i < this->tab_labels.size(); i++) {
        this->tab_labels[i]->SetColor(i == this->focused_tab ? Highlight : White);
    }
    this->focus_bar->SetY(TabY[this->focused_tab] - 12);
}
