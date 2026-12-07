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
    this->xyz_tile_tab->SetLayerCallback([this](const std::string &name, const std::string &url) {
        this->AddXyzLayer(name, url);
    });
    this->xyz_tile_service = std::make_unique<XyzTileService>();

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
        const bool was_content_focused = this->content_focused;
        if (!was_content_focused) {
            if (down & HidNpadButton_Right) {
                this->content_focused = this->focused_tab == this->active_tab;
                this->UpdateTabVisuals();
            }
            if (down & HidNpadButton_Up) this->MoveFocus(-1);
            if (down & HidNpadButton_Down) this->MoveFocus(1);
            if (down & HidNpadButton_A) this->ActivateTab(this->focused_tab);
        }
        for (u32 i = 0; i < TabY.size(); i++) {
            if (touch.HitsRegion(64, TabY[i] - 20, 302, 72)) {
                this->focused_tab = i;
                this->content_focused = false;
                this->ActivateTab(i);
                break;
            }
        }

        if (this->active_tab == 0) {
            if (this->active_tab == this->focused_tab && this->content_focused) {
                if (down & HidNpadButton_Left) {
                    this->content_focused = false;
                    this->UpdateTabVisuals();
                } else {
                    this->map_canvas->HandleControllerInput(down, held);
                }
            }
        } else if (this->active_tab == 2) {
            if (this->active_tab == this->focused_tab && ((was_content_focused && this->content_focused) || !touch.IsEmpty())) {
                if (this->content_focused) {
                    const bool exit_content = this->xyz_tile_tab->HandleInput(down, held, touch);
                    if (exit_content) {
                        this->content_focused = false;
                        this->UpdateTabVisuals();
                    }
                } else {
                    this->xyz_tile_tab->HandleInput(0, held, touch);
                }
            }
        }
        this->UpdateTileLayer();
    });
}

void HomeScreen::MoveFocus(const s32 offset) {
    const s32 next = static_cast<s32>(this->focused_tab) + offset;
    if (next < 0 || next >= static_cast<s32>(TabNames.size())) return;
    this->focused_tab = static_cast<u32>(next);
    this->content_focused = false;
    this->UpdateTabVisuals();
}

void HomeScreen::ActivateTab(const u32 index) {
    if (index >= TabNames.size()) return;
    this->focused_tab = index;
    this->content_focused = false;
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
    this->dialog_callback = callback;
    this->xyz_tile_tab->SetDialogCallback(callback);
}

void HomeScreen::AddXyzLayer(const std::string &name, const std::string &url) {
    this->layer_control->AddLayer(name, url);
    const auto &layer = this->layer_control->GetLayers().back();
    this->active_xyz_name = layer.name;
    this->active_xyz_url = layer.url;
    this->requested_xyz_url.clear();
    this->view_change_pending = false;
    if (name == "OpenStreetMap") this->map_canvas->SetAttribution("© OpenStreetMap contributors · openstreetmap.org/copyright");
    else if (name == "Google Map") this->map_canvas->SetAttribution("Google Maps");
    else if (name.find("地理院") != std::string::npos) this->map_canvas->SetAttribution("地理院タイル © 国土地理院");
    else this->map_canvas->SetAttribution(name);
    this->map_canvas->SetTileStatus("タイルを取得中...");
}

void HomeScreen::UpdateTileLayer() {
    if (this->active_xyz_url.empty()) return;
    DownloadedTileBatch batch{};
    std::string error;
    if (this->xyz_tile_service->Poll(batch, error)) {
        if (!batch.tiles.empty()) {
            this->map_canvas->SetTileBatch(batch);
            if (!error.empty()) this->map_canvas->SetTileStatus("一部のタイルを取得できませんでした");
        } else if (!error.empty()) {
            this->map_canvas->SetTileStatus("タイルを取得できませんでした");
            if (this->dialog_callback) {
                this->dialog_callback(this->active_xyz_name, error, { "OK" }, false);
            }
        }
    }

    const s32 center_x = this->map_canvas->GetCenterX();
    const s32 center_y = this->map_canvas->GetCenterY();
    const u32 zoom = this->map_canvas->GetZoomPercent();
    if (center_x != this->observed_center_x || center_y != this->observed_center_y || zoom != this->observed_zoom) {
        this->observed_center_x = center_x;
        this->observed_center_y = center_y;
        this->observed_zoom = zoom;
        this->view_change_ticks = armGetSystemTick();
        this->view_change_pending = true;
    }
    if (this->xyz_tile_service->IsBusy() ||
        (this->requested_xyz_url == this->active_xyz_url && this->requested_center_x == center_x &&
         this->requested_center_y == center_y && this->requested_zoom == zoom)) return;

    if (!this->requested_xyz_url.empty() && this->view_change_pending &&
        armTicksToNs(armGetSystemTick() - this->view_change_ticks) < 500'000'000ULL) return;

    if (this->xyz_tile_service->Request(this->active_xyz_url, center_x, center_y, zoom,
                                        this->map_canvas->GetWidth(), this->map_canvas->GetHeight())) {
        this->requested_xyz_url = this->active_xyz_url;
        this->requested_center_x = center_x;
        this->requested_center_y = center_y;
        this->requested_zoom = zoom;
        this->view_change_pending = false;
        this->map_canvas->SetTileStatus("タイルを取得中...");
    }
}

void HomeScreen::UpdateTabVisuals() {
    for (u32 i = 0; i < this->tab_labels.size(); i++) {
        this->tab_labels[i]->SetColor(!this->content_focused && i == this->focused_tab ? Highlight : White);
    }
    this->focus_bar->SetY(TabY[this->focused_tab] - 12);
    this->focus_bar->SetVisible(!this->content_focused);
}
