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
    constexpr std::array<const char *, 8> CrsNames = {
        "EPSG:3857  WGS 84 / Pseudo-Mercator", "EPSG:4326  WGS 84", "EPSG:4612  JGD2000",
        "EPSG:6668  JGD2011", "EPSG:6677  JGD2011 / Japan Plane Rectangular CS IX",
        "EPSG:32654  WGS 84 / UTM zone 54N", "EPSG:32653  WGS 84 / UTM zone 53N",
        "EPSG:3395  WGS 84 / World Mercator"
    };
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
    constexpr pu::ui::Color CrsPanel = { 47, 50, 54, 255 };
    constexpr pu::ui::Color CrsPanelDark = { 37, 39, 42, 255 };
    constexpr pu::ui::Color CrsMuted = { 155, 158, 163, 255 };
    this->crs_left_panel = Rectangle::New(515, 170, 560, 760, CrsPanel);
    this->crs_right_panel = Rectangle::New(1110, 170, 750, 760, CrsPanel);
    this->crs_left_divider = Rectangle::New(535, 246, 520, 1, Divider);
    this->crs_right_divider = Rectangle::New(1130, 246, 710, 1, Divider);
    for (const auto &element : { std::static_pointer_cast<pu::ui::elm::Element>(this->crs_left_panel),
                                 std::static_pointer_cast<pu::ui::elm::Element>(this->crs_right_panel),
                                 std::static_pointer_cast<pu::ui::elm::Element>(this->crs_left_divider),
                                 std::static_pointer_cast<pu::ui::elm::Element>(this->crs_right_divider) }) {
        element->SetVisible(false);
        this->Add(element);
    }
    this->crs_title = TextBlock::New(543, 196, "座標参照系");
    this->crs_title->SetColor(White);
    this->crs_title->SetVisible(false);
    this->Add(this->crs_title);
    for (u32 i = 0; i < CrsNames.size(); i++) {
        const s32 row_y = 260 + static_cast<s32>(i) * 68;
        this->crs_row_backgrounds[i] = Rectangle::New(535, row_y, 520, 60, CrsPanelDark);
        this->crs_row_markers[i] = Rectangle::New(535, row_y, 5, 60, Highlight);
        this->crs_row_names[i] = TextBlock::New(557, row_y + 17, CrsNames[i]);
        this->crs_row_names[i]->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
        this->crs_row_names[i]->SetClampWidth(480);
        this->crs_row_names[i]->SetColor(White);
        for (const auto &element : { std::static_pointer_cast<pu::ui::elm::Element>(this->crs_row_backgrounds[i]),
                                     std::static_pointer_cast<pu::ui::elm::Element>(this->crs_row_markers[i]),
                                     std::static_pointer_cast<pu::ui::elm::Element>(this->crs_row_names[i]) }) {
            element->SetVisible(false);
            this->Add(element);
        }
    }
    this->crs_properties_title = TextBlock::New(1138, 196, "プロパティ");
    this->crs_properties_title->SetColor(White);
    this->crs_properties_title->SetVisible(false);
    this->Add(this->crs_properties_title);
    this->crs_datum_title = TextBlock::New(1138, 282, "WGS 84 (G1674)");
    this->crs_datum_title->SetColor(Highlight);
    this->crs_datum_title->SetVisible(false);
    this->Add(this->crs_datum_title);
    const std::array<const char *, 5> initial_properties = {
        "WGS 84 (G1674)", "地理的（経緯度を座標に使用）", "動的（プレート固定でないデータに依拠）",
        "天体: Earth", "変換法: Lat/long (Geodetic alias)"
    };
    for (u32 i = 0; i < initial_properties.size(); i++) {
        auto line = TextBlock::New(1138, 365 + static_cast<s32>(i) * 68, initial_properties[i]);
        line->SetColor(i == 0 ? CrsMuted : White);
        line->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
        line->SetClampWidth(680);
        line->SetVisible(false);
        this->crs_properties[i] = line;
        this->Add(line);
    }
    this->crs_apply_box = Rectangle::New(539, 830, 512, 76, Highlight);
    this->crs_apply_box->SetVisible(false);
    this->Add(this->crs_apply_box);
    this->crs_apply_text = TextBlock::New(0, 0, "適用");
    this->crs_apply_text->SetColor(pu::ui::Color{ 37, 39, 42, 255 });
    this->crs_apply_text->SetVisible(false);
    this->Add(this->crs_apply_text);
    this->UpdateCrsPanel();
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
        } else if (this->active_tab == 3 && this->active_tab == this->focused_tab) {
            if (!was_content_focused && !touch.IsEmpty()) this->content_focused = true;
            if (this->content_focused || !touch.IsEmpty()) {
                const bool apply_touched = touch.HitsRegion(539, 830, 512, 76);
                if (this->crs_focus == 0) {
                    if ((down & HidNpadButton_Up) && this->crs_cursor > 0) this->crs_cursor--;
                    if (down & HidNpadButton_Down) {
                        if (this->crs_cursor + 1 < CrsNames.size()) this->crs_cursor++;
                        else this->crs_focus = 1;
                    }
                    if (down & HidNpadButton_A) {
                        this->selected_crs = this->crs_cursor;
                        this->crs_selection_confirmed = true;
                        this->crs_focus = 0;
                    }
                } else if (down & HidNpadButton_Up) {
                    this->crs_focus = 0;
                }
                for (u32 i = 0; i < CrsNames.size(); i++) {
                    if (touch.HitsRegion(535, 260 + static_cast<s32>(i) * 68, 520, 60)) {
                        this->crs_cursor = i;
                        this->selected_crs = i;
                        this->crs_selection_confirmed = true;
                        this->crs_focus = 0;
                    }
                }
                if (apply_touched) this->crs_focus = 1;
                if (this->crs_focus == 1 && this->crs_selection_confirmed && this->applied_crs != this->selected_crs &&
                    ((down & HidNpadButton_A) || apply_touched)) {
                    this->applied_crs = this->selected_crs;
                    this->crs_cursor = this->selected_crs;
                    this->crs_selection_confirmed = true;
                    const std::string selected = CrsNames[this->applied_crs];
                    this->map_canvas->SetCrs(selected.substr(0, selected.find("  ")));
                }
                this->UpdateCrsPanel();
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
    const bool is_crs_tab = index == 3;
    this->crs_focus = 0;
    const bool show_contents = this->drawer_open && !this->drawer_animating;
    this->layer_control->SetFocused(is_map_tab && this->map_info_visible && !this->drawer_open);
    this->content_background->SetVisible(show_contents && !is_map_tab);
    for (u32 i = 0; i < this->help_text.size(); i++) {
        this->help_text[i]->SetVisible(show_contents && is_help_tab);
    }
    this->map_canvas->SetVisible(true);
    this->layer_control->SetVisible(is_map_tab && this->map_info_visible);
    this->xyz_tile_tab->SetVisible(show_contents && is_xyz_tab);
    this->crs_left_panel->SetVisible(show_contents && is_crs_tab);
    this->crs_right_panel->SetVisible(show_contents && is_crs_tab);
    this->crs_left_divider->SetVisible(show_contents && is_crs_tab);
    this->crs_right_divider->SetVisible(show_contents && is_crs_tab);
    this->crs_title->SetVisible(show_contents && is_crs_tab);
    for (u32 i = 0; i < this->crs_row_backgrounds.size(); i++) {
        this->crs_row_backgrounds[i]->SetVisible(show_contents && is_crs_tab);
        this->crs_row_markers[i]->SetVisible(show_contents && is_crs_tab && i == this->selected_crs);
        this->crs_row_names[i]->SetVisible(show_contents && is_crs_tab);
    }
    this->crs_properties_title->SetVisible(show_contents && is_crs_tab);
    this->crs_datum_title->SetVisible(show_contents && is_crs_tab);
    for (auto &line : this->crs_properties) line->SetVisible(show_contents && is_crs_tab);
    this->crs_apply_box->SetVisible(show_contents && is_crs_tab);
    this->crs_apply_text->SetVisible(show_contents && is_crs_tab);
    this->active_number->SetVisible(show_contents && !is_map_tab && !is_help_tab && !is_xyz_tab && !is_crs_tab);
    if (!is_map_tab && !is_help_tab && !is_xyz_tab && !is_crs_tab) {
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
    this->crs_title->SetVisible(false);
    this->crs_left_panel->SetVisible(false);
    this->crs_right_panel->SetVisible(false);
    this->crs_left_divider->SetVisible(false);
    this->crs_right_divider->SetVisible(false);
    for (auto &row : this->crs_row_backgrounds) row->SetVisible(false);
    for (auto &marker : this->crs_row_markers) marker->SetVisible(false);
    for (auto &name : this->crs_row_names) name->SetVisible(false);
    this->crs_properties_title->SetVisible(false);
    this->crs_datum_title->SetVisible(false);
    for (auto &line : this->crs_properties) line->SetVisible(false);
    this->crs_apply_box->SetVisible(false);
    this->crs_apply_text->SetVisible(false);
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
    this->crs_title->SetVisible(false);
    this->crs_left_panel->SetVisible(false);
    this->crs_right_panel->SetVisible(false);
    this->crs_left_divider->SetVisible(false);
    this->crs_right_divider->SetVisible(false);
    for (auto &row : this->crs_row_backgrounds) row->SetVisible(false);
    for (auto &marker : this->crs_row_markers) marker->SetVisible(false);
    for (auto &name : this->crs_row_names) name->SetVisible(false);
    this->crs_properties_title->SetVisible(false);
    this->crs_datum_title->SetVisible(false);
    for (auto &line : this->crs_properties) line->SetVisible(false);
    this->crs_apply_box->SetVisible(false);
    this->crs_apply_text->SetVisible(false);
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
    this->map_canvas->SetCrs(state.crs);
    constexpr std::array<const char *, 8> ids = { "EPSG:3857", "EPSG:4326", "EPSG:4612", "EPSG:6668", "EPSG:6677", "EPSG:32654", "EPSG:32653", "EPSG:3395" };
    for (u32 i = 0; i < ids.size(); i++) if (state.crs == ids[i]) this->selected_crs = this->applied_crs = i;
    this->crs_cursor = this->selected_crs;
    this->crs_selection_confirmed = true;
    this->UpdateCrsPanel();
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
    constexpr std::array<const char *, 8> ids = { "EPSG:3857", "EPSG:4326", "EPSG:4612", "EPSG:6668", "EPSG:6677", "EPSG:32654", "EPSG:32653", "EPSG:3395" };
    state.crs = ids[this->applied_crs];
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
                                        this->map_canvas->GetWidth(), this->map_canvas->GetHeight(),
                                        this->map_canvas->GetTileCoverageScale())) {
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

void HomeScreen::UpdateCrsPanel() {
    constexpr std::array<const char *, 8> CrsIds = {
        "EPSG:3857", "EPSG:4326", "EPSG:4612", "EPSG:6668", "EPSG:6677", "EPSG:32654", "EPSG:32653", "EPSG:3395"
    };
    constexpr std::array<const char *, 8> DatumNames = {
        "WGS 84 (G1674)", "WGS 84 (G1674)", "JGD2000", "JGD2011", "JGD2011", "WGS 84", "WGS 84", "WGS 84"
    };
    constexpr std::array<const char *, 8> CoordTypes = {
        "投影座標（メートル）", "地理的（経緯度を座標に使用）", "地理的（経緯度を座標に使用）",
        "地理的（経緯度を座標に使用）", "投影座標（メートル）", "投影座標（メートル）",
        "投影座標（メートル）", "投影座標（メートル）"
    };
    constexpr std::array<const char *, 8> DynamicInfo = {
        "動的（プレート固定でないデータに依拠）", "動的（プレート固定でないデータに依拠）",
        "静的（JGD2000）", "静的（JGD2011）", "静的（JGD2011）",
        "動的（プレート固定でないデータに依拠）", "動的（プレート固定でないデータに依拠）",
        "動的（プレート固定でないデータに依拠）"
    };
    constexpr std::array<const char *, 8> Methods = {
        "変換法: Popular Visualisation Pseudo Mercator", "変換法: Lat/long (Geodetic alias)",
        "変換法: Lat/long (Geodetic alias)", "変換法: Lat/long (Geodetic alias)",
        "変換法: Transverse Mercator", "変換法: Transverse Mercator", "変換法: Transverse Mercator",
        "変換法: World Mercator"
    };
    const u32 i = this->selected_crs;
    this->crs_properties_title->SetText("プロパティ");
    this->crs_datum_title->SetText(DatumNames[i]);
    const std::array<std::string, 5> lines = {
        CrsIds[i], CoordTypes[i], DynamicInfo[i], "天体: Earth", Methods[i]
    };
    for (u32 row = 0; row < lines.size(); row++) {
        this->crs_properties[row]->SetText(lines[row]);
        this->crs_properties[row]->SetY(365 + static_cast<s32>(row) * 68);
    }
    for (u32 row = 0; row < this->crs_row_names.size(); row++) {
        const bool selected = row == i;
        this->crs_row_names[row]->SetColor(selected && (this->crs_selection_confirmed || row == this->applied_crs)
            ? Highlight : White);
        this->crs_row_backgrounds[row]->SetColor(row == this->crs_cursor && this->crs_focus == 0 ?
            pu::ui::Color{ 57, 64, 67, 255 } : pu::ui::Color{ 37, 39, 42, 255 });
        this->crs_row_markers[row]->SetVisible(this->drawer_open && !this->drawer_animating &&
            this->active_tab == 3 && selected && (this->crs_selection_confirmed || i == this->applied_crs));
    }
    const bool enabled = this->crs_selection_confirmed && this->applied_crs != i;
    this->crs_apply_box->SetColor(!enabled ? pu::ui::Color{ 74, 76, 79, 255 } :
        (this->crs_focus == 1 ? White : Highlight));
    this->crs_apply_text->SetText(enabled ? "適用" : "適用済み");
    this->crs_apply_text->SetColor(enabled ? pu::ui::Color{ 37, 39, 42, 255 } :
                                              pu::ui::Color{ 155, 158, 163, 255 });
    this->crs_apply_text->SetX(539 + (512 - this->crs_apply_text->GetWidth()) / 2);
    this->crs_apply_text->SetY(830 + (76 - this->crs_apply_text->GetHeight()) / 2);
    const bool visible = this->drawer_open && !this->drawer_animating && this->active_tab == 3;
    this->crs_left_panel->SetVisible(visible);
    this->crs_right_panel->SetVisible(visible);
    this->crs_left_divider->SetVisible(visible);
    this->crs_right_divider->SetVisible(visible);
    this->crs_title->SetVisible(visible);
    for (u32 row = 0; row < this->crs_row_backgrounds.size(); row++) {
        this->crs_row_backgrounds[row]->SetVisible(visible);
        this->crs_row_markers[row]->SetVisible(visible && row == i &&
            (this->crs_selection_confirmed || i == this->applied_crs));
        this->crs_row_names[row]->SetVisible(visible);
    }
    this->crs_properties_title->SetVisible(visible);
    this->crs_datum_title->SetVisible(visible);
    for (auto &line : this->crs_properties) line->SetVisible(visible);
    this->crs_apply_box->SetVisible(visible);
    this->crs_apply_text->SetVisible(visible);
}
