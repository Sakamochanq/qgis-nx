#pragma once

#include <pu/Plutonium>
#include <vector>

class MapCanvas {
public:
    MapCanvas(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    void SetVisible(const bool visible);
    void HandleControllerInput(const u64 buttons_down, const u64 buttons_held);
    s32 GetCenterX() const;
    s32 GetCenterY() const;
    u32 GetZoomPercent() const;

private:
    void UpdateViewStatus();

    std::vector<pu::ui::elm::Element::Ref> elements;
    pu::ui::elm::TextBlock::Ref view_status;
    s32 center_x = 0;
    s32 center_y = 0;
    u32 zoom_percent = 100;
};
