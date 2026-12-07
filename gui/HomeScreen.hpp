#pragma once

#include <pu/Plutonium>
#include <array>
#include <functional>
#include <memory>
#include "components/LayerControl.hpp"
#include "components/MapCanvas.hpp"
#include "tabs/XyzTileTab.hpp"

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

    u32 focused_tab = 0;
    u32 active_tab = 0;
    bool content_focused = false;
    std::array<pu::ui::elm::TextBlock::Ref, 7> tab_labels;
    std::array<pu::ui::elm::TextBlock::Ref, 9> help_text;
    pu::ui::elm::Rectangle::Ref focus_bar;
    pu::ui::elm::TextBlock::Ref active_number;
    std::function<void()> exit_callback;
    std::unique_ptr<MapCanvas> map_canvas;
    std::unique_ptr<LayerControl> layer_control;
    std::unique_ptr<XyzTileTab> xyz_tile_tab;
};
