#pragma once

#include <pu/Plutonium>
#include <array>
#include <functional>
#include <memory>
#include "components/LayerControl.hpp"
#include "components/MapCanvas.hpp"
#include "tabs/XyzTileTab.hpp"
#include "../services/XyzTileService.hpp"

class HomeScreen : public pu::ui::Layout {
public:
    HomeScreen();
    PU_SMART_CTOR(HomeScreen)

    void SetExitCallback(std::function<void()> callback);
    void SetDialogCallback(XyzTileTab::DialogCallback callback);

private:
    void MoveFocus(const s32 offset);
    void ActivateTab(const u32 index);
    void UpdateTabVisuals();
    void AddXyzLayer(const std::string &name, const std::string &url);
    void UpdateTileLayer();

    u32 focused_tab = 0;
    u32 active_tab = 0;
    bool content_focused = false;
    std::string active_xyz_name;
    std::string active_xyz_url;
    std::string requested_xyz_url;
    s32 requested_center_x = 0;
    s32 requested_center_y = 0;
    u32 requested_zoom = 0;
    s32 observed_center_x = 0;
    s32 observed_center_y = 0;
    u32 observed_zoom = 0;
    u64 view_change_ticks = 0;
    bool view_change_pending = false;
    std::unique_ptr<XyzTileService> xyz_tile_service;
    XyzTileTab::DialogCallback dialog_callback;
    std::array<pu::ui::elm::TextBlock::Ref, 7> tab_labels;
    std::array<pu::ui::elm::TextBlock::Ref, 9> help_text;
    pu::ui::elm::Rectangle::Ref focus_bar;
    pu::ui::elm::TextBlock::Ref active_number;
    std::function<void()> exit_callback;
    std::unique_ptr<MapCanvas> map_canvas;
    std::unique_ptr<LayerControl> layer_control;
    std::unique_ptr<XyzTileTab> xyz_tile_tab;
};
