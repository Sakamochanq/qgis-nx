#include <HomeScreen.hpp>
#include <algorithm>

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

    this->map_canvas = std::make_unique<MapCanvas>(*this, 30, 102, 1860, 876);
    this->content_background = Rectangle::New(430, 102, 1460, 876, Panel);
    this->content_background->SetVisible(false);
    this->Add(this->content_background);

    this->drawer_background = Rectangle::New(-430, 102, 430, 876, Sidebar);
    this->Add(this->drawer_background);
    this->drawer_positioners.push_back([element = this->drawer_background](const s32 offset) { element->SetX(offset); });

    for (u32 i = 0; i < TabNames.size(); i++) {
        auto label = TextBlock::New(100, TabY[i], TabNames[i]);
        label->SetColor(i == this->focused_tab ? Highlight : White);
        this->tab_labels[i] = label;
        this->Add(label);
        this->drawer_positioners.push_back([element = label](const s32 offset) { element->SetX(100 + offset); });
    }

    this->focus_bar = Rectangle::New(68, TabY[0] - 12, 5, 58, Highlight);
    this->Add(this->focus_bar);
    this->drawer_positioners.push_back([element = this->focus_bar](const s32 offset) { element->SetX(68 + offset); });
    for (const s32 divider_y : { 278, 565, 820 }) {
        auto divider = Rectangle::New(64, divider_y, 302, 1, Divider);
        this->Add(divider);
        this->drawer_positioners.push_back([element = divider](const s32 offset) { element->SetX(64 + offset); });
    }

    this->active_number = TextBlock::New(1120, 470, "1");
    this->active_number->SetColor(Highlight);
    this->active_number->SetVisible(false);
    this->Add(this->active_number);

    this->layer_control = std::make_unique<LayerControl>(*this, 1480, 442, 390, 518);
    this->layer_control->SetFocused(true);
    this->layer_control->SetChangedCallback([this]() { this->RefreshLayerStack(); });
    this->xyz_tile_tab = std::make_unique<XyzTileTab>(*this, 515, 170, 1345, 760);
    this->xyz_tile_tab->SetVisible(false);
    this->xyz_tile_tab->SetLayerCallback([this](const std::string &name, const std::string &url) {
        this->AddXyzLayer(name, url);
    });
    this->xyz_tile_service = std::make_unique<XyzTileService>();
    this->SetDrawerOffset(-430);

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
    this->controls_hint = TextBlock::New(66, 1026, "Ⓐ 決定　Ⓑ キャンセル　Ⓨ 非表示");
    this->controls_hint->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->controls_hint->SetColor(pu::ui::Color{ 155, 158, 163, 255 });
    this->Add(this->controls_hint);

    this->SetOnInput([this](const u64 down, const u64, const u64 held, const pu::ui::TouchPoint touch) {
        if (down & HidNpadButton_Plus) {
            if (this->drawer_open) {
                this->CloseDrawer();
            } else {
                this->OpenDrawer();
            }
            return;
        }
        if (this->active_tab == 0 && (down & HidNpadButton_Y)) {
            this->map_info_visible = !this->map_info_visible;
            this->map_canvas->SetInfoVisible(this->map_info_visible);
            this->layer_control->SetVisible(this->map_info_visible);
            this->layer_control->SetFocused(this->map_info_visible && !this->drawer_open);
            this->controls_hint->SetText(this->map_info_visible
                ? "Ⓐ 決定　Ⓑ キャンセル　Ⓨ 非表示"
                : "Ⓐ 決定　Ⓑ キャンセル　Ⓨ 表示");
            if (!this->map_info_visible) {
                this->layer_control_focused = false;
                if (this->drawer_open && this->content_focused) {
                    this->content_focused = false;
                    this->UpdateTabVisuals();
                }
            }
            return;
        }
        if (!this->drawer_open) {
            if (this->active_tab == 0 && this->map_info_visible &&
                ((down & (HidNpadButton_Up | HidNpadButton_Down | HidNpadButton_A)) || !touch.IsEmpty())) {
                this->layer_control->HandleInput(down, touch, [this](const std::string &title, const std::string &content,
                        const std::vector<std::string> &options, const bool cancel) {
                    return this->dialog_callback ? this->dialog_callback(title, content, options, cancel) : -1;
                });
            }
            this->map_canvas->HandleControllerInput(down, held);
            return;
        }
        if (down & HidNpadButton_B) {
            this->CloseDrawer();
            return;
        }
        if (this->drawer_animating) return;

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
            if (touch.HitsRegion(64 + this->drawer_offset, TabY[i] - 20, 302, 72)) {
                this->focused_tab = i;
                this->content_focused = false;
                this->ActivateTab(i);
                break;
            }
        }

        if (this->active_tab == 0) {
            if (this->active_tab == this->focused_tab && was_content_focused && this->content_focused) {
                if (this->layer_control_focused && (down & HidNpadButton_Left)) {
                    this->layer_control_focused = false;
                    this->layer_control->SetFocused(false);
                } else if (!this->layer_control_focused && (down & HidNpadButton_Right)) {
                    this->layer_control_focused = true;
                    this->layer_control->SetFocused(true);
                } else if (this->layer_control_focused && this->map_info_visible) {
                    this->layer_control->HandleInput(down, touch, [this](const std::string &title, const std::string &content,
                            const std::vector<std::string> &options, const bool cancel) {
                        return this->dialog_callback ? this->dialog_callback(title, content, options, cancel) : -1;
                    });
                } else if (down & HidNpadButton_Left) {
                    this->content_focused = false;
                    this->UpdateTabVisuals();
                } else {
                    this->map_canvas->HandleControllerInput(down, held);
                }
            } else if (this->active_tab == this->focused_tab && this->map_info_visible && !touch.IsEmpty()) {
                this->layer_control->HandleInput(0, touch, [this](const std::string &title, const std::string &content,
                        const std::vector<std::string> &options, const bool cancel) {
                    return this->dialog_callback ? this->dialog_callback(title, content, options, cancel) : -1;
                });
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
    });
    this->AddRenderCallback([this]() {
        this->UpdateDrawerAnimation();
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
    this->layer_control_focused = false;
    this->layer_control->SetFocused(false);
    if (index == TabNames.size() - 1) {
        if (this->exit_callback) this->exit_callback();
        return;
    }
    this->active_tab = index;
    const bool is_help_tab = index == TabNames.size() - 2;
    const bool is_map_tab = index == 0;
    const bool is_xyz_tab = index == 2;
    const bool show_contents = this->drawer_open && !this->drawer_animating;
    this->layer_control->SetFocused(is_map_tab && this->map_info_visible && !this->drawer_open);
    this->content_background->SetVisible(show_contents && !is_map_tab);
    for (u32 i = 0; i < this->help_text.size(); i++) {
        this->help_text[i]->SetVisible(show_contents && is_help_tab);
    }
    this->map_canvas->SetVisible(true);
    this->layer_control->SetVisible(is_map_tab && this->map_info_visible);
    this->xyz_tile_tab->SetVisible(show_contents && is_xyz_tab);
    this->active_number->SetVisible(show_contents && !is_map_tab && !is_help_tab && !is_xyz_tab);
    if (!is_map_tab && !is_help_tab && !is_xyz_tab) {
        this->active_number->SetText(std::to_string(index + 1));
    }
    this->UpdateTabVisuals();
}

void HomeScreen::OpenDrawer() {
    if (this->drawer_open && !this->drawer_animating) return;
    this->drawer_open = true;
    this->drawer_animating = true;
    this->drawer_start_offset = this->drawer_offset;
    this->drawer_animation_started = armGetSystemTick();
    this->layer_control->SetFocused(false);
    this->xyz_tile_tab->SetVisible(false);
    this->content_background->SetVisible(false);
    for (auto &line : this->help_text) line->SetVisible(false);
    for (auto &label : this->tab_labels) label->SetVisible(true);
    this->drawer_background->SetVisible(true);
    this->content_focused = false;
    this->UpdateTabVisuals();
}

void HomeScreen::CloseDrawer() {
    if (!this->drawer_open && !this->drawer_animating) return;
    if (this->active_tab != 0) this->ActivateTab(0);
    this->drawer_open = false;
    this->drawer_animating = true;
    this->drawer_start_offset = this->drawer_offset;
    this->drawer_animation_started = armGetSystemTick();
    this->layer_control->SetFocused(this->active_tab == 0 && this->map_info_visible);
    this->content_background->SetVisible(false);
    this->xyz_tile_tab->SetVisible(false);
    for (auto &line : this->help_text) line->SetVisible(false);
    this->content_focused = false;
    this->UpdateTabVisuals();
}

void HomeScreen::UpdateDrawerAnimation() {
    if (!this->drawer_animating) return;
    constexpr u64 DurationNanoseconds = 220'000'000ULL;
    const u64 elapsed = armTicksToNs(armGetSystemTick() - this->drawer_animation_started);
    const u64 clamped = std::min(elapsed, DurationNanoseconds);
    const s32 target = this->drawer_open ? 0 : -430;
    const s32 distance = target - this->drawer_start_offset;
    const double progress = static_cast<double>(clamped) / DurationNanoseconds;
    const double eased = progress * progress * (3.0 - 2.0 * progress);
    this->SetDrawerOffset(this->drawer_start_offset + static_cast<s32>(std::lround(distance * eased)));
    if (clamped < DurationNanoseconds) return;

    this->SetDrawerOffset(target);
    this->drawer_animating = false;
    this->drawer_background->SetVisible(this->drawer_open);
    if (this->drawer_open) this->ActivateTab(this->active_tab);
    else this->UpdateTabVisuals();
}

void HomeScreen::SetDrawerOffset(const s32 offset) {
    this->drawer_offset = offset;
    for (const auto &positioner : this->drawer_positioners) positioner(offset);
}

void HomeScreen::SetExitCallback(std::function<void()> callback) {
    this->exit_callback = callback;
}

void HomeScreen::SetDialogCallback(XyzTileTab::DialogCallback callback) {
    this->dialog_callback = callback;
    this->xyz_tile_tab->SetDialogCallback(callback);
}

void HomeScreen::LoadProject(const ProjectState &state) {
    this->layer_control->ClearLayers();
    for (auto layer = state.layers.rbegin(); layer != state.layers.rend(); ++layer) {
        this->layer_control->AddLayer(layer->name, layer->url, layer->visible);
    }
    this->RefreshLayerStack();
    this->map_canvas->SetViewState(state.center_x, state.center_y, state.zoom_percent);
    this->map_canvas->SetTileLoading(!state.layers.empty());
}

ProjectState HomeScreen::CreateProjectState() const {
    ProjectState state;
    for (const auto &layer : this->layer_control->GetLayers()) {
        state.layers.push_back({ layer.name, layer.url, layer.visible });
    }
    state.center_x = this->map_canvas->GetCenterX();
    state.center_y = this->map_canvas->GetCenterY();
    state.zoom_percent = this->map_canvas->GetZoomPercent();
    return state;
}

void HomeScreen::AddXyzLayer(const std::string &name, const std::string &url) {
    this->layer_control->AddLayer(name, url);
    this->requested_xyz_url.clear();
    this->map_canvas->SetTileLoading(true);
}

void HomeScreen::RefreshLayerStack() {
    std::vector<std::pair<std::string, bool>> stack;
    std::string attribution;
    for (const auto &layer : this->layer_control->GetLayers()) {
        stack.push_back({ layer.url, layer.visible });
        if (attribution.empty() && layer.visible) attribution = layer.name;
    }
    this->map_canvas->SetLayerStack(stack);
    this->map_canvas->SetAttribution(attribution);
    this->requested_xyz_url.clear();
}

void HomeScreen::UpdateTileLayer() {
    this->map_canvas->UpdateTileLoadingAnimation();
    DownloadedTileBatch batch{};
    std::string error;
    if (this->xyz_tile_service->Poll(batch, error)) {
        this->map_canvas->SetTileLoading(false);
        if (!batch.tiles.empty()) {
            this->map_canvas->SetTileBatch(std::move(batch));
            if (!error.empty()) this->map_canvas->SetTileStatus("一部のタイルを取得できませんでした");
        } else if (!error.empty()) {
            this->map_canvas->SetTileStatus("タイルを取得できませんでした");
            if (this->dialog_callback) {
                const auto &layers = this->layer_control->GetLayers();
                const auto layer = std::find_if(layers.begin(), layers.end(), [&batch](const LayerControl::LayerInfo &item) {
                    return item.url == batch.source_key;
                });
                this->dialog_callback(layer == layers.end() ? "XYZタイル" : layer->name, error, { "OK" }, false);
            }
        }
    }

    if (this->xyz_tile_service->IsBusy()) {
        this->map_canvas->SetTileLoading(true);
        return;
    }
    if (this->map_canvas->HasPendingTiles()) {
        this->map_canvas->SetTileLoading(true);
        return;
    }

    const auto &layers = this->layer_control->GetLayers();
    const LayerControl::LayerInfo *next_layer = nullptr;
    for (auto layer = layers.rbegin(); layer != layers.rend(); ++layer) {
        if (layer->visible && !this->map_canvas->HasTileCoverage(layer->url)) {
            next_layer = &*layer;
            break;
        }
    }
    if (!next_layer) {
        this->map_canvas->SetTileLoading(false);
        this->map_canvas->SetTileStatus("");
        return;
    }

    const u64 now = armGetSystemTick();
    const bool source_changed = this->requested_xyz_url != next_layer->url;
    if (!source_changed && this->last_tile_request_ticks != 0 &&
        armTicksToNs(now - this->last_tile_request_ticks) < 250'000'000ULL) {
        this->map_canvas->SetTileLoading(true);
        return;
    }

    if (this->xyz_tile_service->Request(next_layer->name, next_layer->url,
                                        this->map_canvas->GetCenterX(), this->map_canvas->GetCenterY(),
                                        this->map_canvas->GetZoomPercent(),
                                        this->map_canvas->GetWidth(), this->map_canvas->GetHeight())) {
        this->requested_xyz_url = next_layer->url;
        this->last_tile_request_ticks = now;
        this->map_canvas->SetTileLoading(true);
    }
}

void HomeScreen::UpdateTabVisuals() {
    for (u32 i = 0; i < this->tab_labels.size(); i++) {
        this->tab_labels[i]->SetColor(!this->content_focused && i == this->focused_tab ? Highlight : White);
    }
    this->focus_bar->SetY(TabY[this->focused_tab] - 12);
    this->focus_bar->SetVisible(!this->content_focused);
}
