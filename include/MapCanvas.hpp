#pragma once

#include <pu/Plutonium>
#include <string>
#include <utility>
#include <vector>
#include <XyzTileService.hpp>

class MapCanvas {
public:
    MapCanvas(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    ~MapCanvas();
    void SetVisible(const bool visible);
    void HandleControllerInput(const u64 buttons_down, const u64 buttons_held);
    void SetTileBatch(const DownloadedTileBatch &batch);
    void SetLayerStack(const std::vector<std::pair<std::string, bool>> &layers);
    void SetAttribution(const std::string &text);
    void SetTileStatus(const std::string &text);
    void SetTileLoading(const bool loading);
    void UpdateTileLoadingAnimation();
    s32 GetWidth() const;
    s32 GetHeight() const;
    double GetCenterX() const;
    double GetCenterY() const;
    u32 GetZoomPercent() const;
    void SetViewState(const double center_x, const double center_y, const u32 zoom_percent);
    bool HasTileCoverage(const std::string &source_key) const;

private:
    pu::ui::Layout &layout;
    void UpdateViewStatus();
    void RenderCachedTiles(const bool force);

    struct CachedTile {
        s32 x;
        s32 y;
        SDL_Surface *surface;
    };
    struct CachedSource {
        std::string source;
        s32 zoom;
        std::vector<CachedTile> tiles;
    };

    std::vector<pu::ui::elm::Element::Ref> elements;
    pu::ui::elm::TextBlock::Ref view_status;
    pu::ui::elm::TextBlock::Ref attribution;
    pu::ui::elm::TextBlock::Ref tile_status;
    pu::ui::elm::Rectangle::Ref loading_track;
    pu::ui::elm::Rectangle::Ref loading_bar;
    pu::ui::elm::Image::Ref tile_image;
    std::vector<CachedSource> cached_sources;
    std::vector<std::pair<std::string, bool>> layer_stack;
    u64 last_preview_ticks = 0;
    s32 x = 0;
    s32 y = 0;
    s32 width = 0;
    s32 height = 0;
    double center_x = 0.0;
    double center_y = 0.0;
    u32 zoom_percent = 100;
    bool visible = true;
    bool tile_loading = false;
};
