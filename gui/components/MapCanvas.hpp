#pragma once

#include <pu/Plutonium>
#include <vector>
#include "../../services/XyzTileService.hpp"

class MapCanvas {
public:
    MapCanvas(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    void SetVisible(const bool visible);
    void HandleControllerInput(const u64 buttons_down, const u64 buttons_held);
    void SetTileBatch(const DownloadedTileBatch &batch);
    void SetAttribution(const std::string &text);
    void SetTileStatus(const std::string &text);
    s32 GetWidth() const;
    s32 GetHeight() const;
    s32 GetCenterX() const;
    s32 GetCenterY() const;
    u32 GetZoomPercent() const;

private:
    pu::ui::Layout &layout;
    void UpdateViewStatus();

    std::vector<pu::ui::elm::Element::Ref> elements;
    pu::ui::elm::TextBlock::Ref view_status;
    pu::ui::elm::TextBlock::Ref attribution;
    pu::ui::elm::TextBlock::Ref tile_status;
    pu::ui::elm::Image::Ref tile_image;
    s32 x = 0;
    s32 y = 0;
    s32 width = 0;
    s32 height = 0;
    s32 center_x = 0;
    s32 center_y = 0;
    u32 zoom_percent = 100;
};
