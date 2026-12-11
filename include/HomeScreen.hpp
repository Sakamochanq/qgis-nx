#pragma once

#include <pu/Plutonium>
#include <array>
#include <functional>
#include <memory>
#include <LayerControl.hpp>
#include <MapCanvas.hpp>
#include <XyzTileTab.hpp>
#include <XyzTileService.hpp>
#include <ProjectFileService.hpp>

class HomeScreen : public pu::ui::Layout {
public:
    HomeScreen();
    PU_SMART_CTOR(HomeScreen)

    void SetExitCallback(std::function<void()> callback);
    void SetDialogCallback(XyzTileTab::DialogCallback callback);
    void LoadProject(const ProjectState &state);
    ProjectState CreateProjectState() const;

private:
    void MoveFocus(const s32 offset);
    void ActivateTab(const u32 index);
    void UpdateTabVisuals();
    void AddXyzLayer(const std::string &name, const std::string &url);
    void RefreshLayerStack();
    void UpdateTileLayer();
    void OpenDrawer();
    void CloseDrawer();
    void UpdateDrawerAnimation();
    void SetDrawerOffset(const s32 offset);

    u32 focused_tab = 0;
    u32 active_tab = 0;
    bool content_focused = false;
    bool layer_control_focused = false;
    bool drawer_open = false;
    bool drawer_animating = false;
    bool map_info_visible = true;
    s32 drawer_offset = -430;
    s32 drawer_start_offset = -430;
    u64 drawer_animation_started = 0;
    std::string requested_xyz_url;
    u64 last_tile_request_ticks = 0;
    std::unique_ptr<XyzTileService> xyz_tile_service;
    XyzTileTab::DialogCallback dialog_callback;
    std::array<pu::ui::elm::TextBlock::Ref, 7> tab_labels;
    std::array<pu::ui::elm::TextBlock::Ref, 9> help_text;
    pu::ui::elm::Rectangle::Ref focus_bar;
    pu::ui::elm::Rectangle::Ref drawer_background;
    pu::ui::elm::Rectangle::Ref content_background;
    pu::ui::elm::TextBlock::Ref active_number;
    pu::ui::elm::TextBlock::Ref controls_hint;
    std::vector<std::function<void(s32)>> drawer_positioners;
    std::function<void()> exit_callback;
    std::unique_ptr<MapCanvas> map_canvas;
    std::unique_ptr<LayerControl> layer_control;
    std::unique_ptr<XyzTileTab> xyz_tile_tab;
};
