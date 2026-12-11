#include <MapCanvas.hpp>
#include <CrsTransform.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

namespace {
    struct TileDraw {
        pu::sdl2::TextureHandle::Ref texture;
        SDL_Rect destination;
        std::vector<SDL_Vertex> vertices;
        std::vector<int> indices;
    };

    class TileLayerElement : public pu::ui::elm::Element {
    public:
        TileLayerElement(const s32 x, const s32 y, const s32 width, const s32 height)
            : x(x), y(y), width(width), height(height) {}

        s32 GetX() override { return this->x; }
        s32 GetY() override { return this->y; }
        s32 GetWidth() override { return this->width; }
        s32 GetHeight() override { return this->height; }
        void SetTiles(std::vector<TileDraw> tiles) { this->tiles = std::move(tiles); }

        void OnRender(pu::ui::render::Renderer::Ref &, const s32 x, const s32 y) override {
            SDL_Renderer *renderer = pu::ui::render::GetMainRenderer();
            if (!renderer || this->tiles.empty()) return;

            const SDL_bool had_clip = SDL_RenderIsClipEnabled(renderer);
            SDL_Rect previous_clip{};
            SDL_RenderGetClipRect(renderer, &previous_clip);
            const SDL_Rect clip = { x, y, this->width, this->height };
            SDL_RenderSetClipRect(renderer, &clip);
            for (const auto &tile : this->tiles) {
                if (!tile.texture || !tile.texture->Get()) continue;
                if (!tile.vertices.empty() && !tile.indices.empty()) {
                    SDL_RenderGeometry(renderer, tile.texture->Get(), tile.vertices.data(),
                                       static_cast<int>(tile.vertices.size()), tile.indices.data(),
                                       static_cast<int>(tile.indices.size()));
                } else {
                    SDL_Rect destination = tile.destination;
                    destination.x += x;
                    destination.y += y;
                    SDL_RenderCopy(renderer, tile.texture->Get(), nullptr, &destination);
                }
            }
            SDL_RenderSetClipRect(renderer, had_clip ? &previous_clip : nullptr);
        }

        void OnInput(const u64, const u64, const u64, const pu::ui::TouchPoint) override {}

    private:
        s32 x;
        s32 y;
        s32 width;
        s32 height;
        std::vector<TileDraw> tiles;
    };

    constexpr pu::ui::Color CanvasBorder = { 81, 86, 89, 255 };
    constexpr pu::ui::Color CanvasBackground = { 211, 218, 216, 255 };
    constexpr pu::ui::Color Reticle = { 12, 248, 200, 255 };
    constexpr pu::ui::Color StatusText = { 65, 72, 75, 255 };
    constexpr pu::ui::Color LoadingTrack = { 165, 173, 170, 255 };
    constexpr pu::ui::Color LoadingBar = { 12, 170, 140, 255 };
    constexpr std::array<u32, 11> ZoomLevels = { 25, 50, 100, 200, 800, 6400, 12800, 25600, 51200, 102400, 204800};

    size_t CurrentZoomIndex(const u32 zoom_percent) {
        for (size_t i = 0; i < ZoomLevels.size(); i++) {
            if (ZoomLevels[i] == zoom_percent) return i;
        }
        return 2;
    }
}

MapCanvas::MapCanvas(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height)
    : layout(layout) {
    this->x = x;
    this->y = y;
    this->width = width - 6;
    this->height = height - 6;
    auto border = pu::ui::elm::Rectangle::New(x, y, width, height, CanvasBorder);
    auto canvas = pu::ui::elm::Rectangle::New(x + 3, y + 3, width - 6, height - 6, CanvasBackground);
    this->tile_layer = std::make_shared<TileLayerElement>(x + 3, y + 3, width - 6, height - 6);
    const s32 center_x = x + (width / 2);
    const s32 center_y = y + (height / 2);
    auto reticle_horizontal = pu::ui::elm::Rectangle::New(center_x - 16, center_y - 1, 32, 2, Reticle);
    auto reticle_vertical = pu::ui::elm::Rectangle::New(center_x - 1, center_y - 16, 2, 32, Reticle);
    this->view_status = pu::ui::elm::TextBlock::New(0, 0, "X: 0.000, Y: 0.000, Zoom: 100%");
    this->view_status->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->view_status->SetColor(StatusText);
    this->view_status->SetX(x + 24);
    this->view_status->SetY(y + 17);
    this->attribution = pu::ui::elm::TextBlock::New(x + 24, y + height - 40, "");
    this->attribution->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->attribution->SetColor(StatusText);
    this->attribution->SetClampWidth(536);
    this->crs_status = pu::ui::elm::TextBlock::New(x + width - 200, y + height + 48, "EPSG: 3857");
    this->crs_status->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->crs_status->SetColor(pu::ui::Color{ 255, 255, 255, 255 });
    this->tile_status = pu::ui::elm::TextBlock::New(x + 24, y + 47, "");
    this->tile_status->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->tile_status->SetColor(StatusText);
    this->loading_track = pu::ui::elm::Rectangle::New(x + 24, y + 62, 260, 10, LoadingTrack);
    this->loading_bar = pu::ui::elm::Rectangle::New(x + 24, y + 62, 90, 10, LoadingBar);
    this->loading_track->SetVisible(false);
    this->loading_bar->SetVisible(false);
    this->elements = { border, canvas, this->tile_layer, reticle_horizontal, reticle_vertical,
                       this->view_status, this->tile_status, this->loading_track, this->loading_bar,
                       this->attribution, this->crs_status };
    for (const auto &element : this->elements) {
        layout.Add(element);
    }

    constexpr double Longitude = 139.6917;
    constexpr double Latitude = 35.6895;
    constexpr double WorldPixels = 256.0 * (1 << MapTileBaseZoom);
    constexpr double Pi = 3.14159265358979323846;
    const double latitude_radians = Latitude * Pi / 180.0;
    this->center_x = (Longitude + 180.0) / 360.0 * WorldPixels - WorldPixels / 2.0;
    this->center_y = (0.5 - std::log(std::tan(Pi / 4.0 + latitude_radians / 2.0)) / (2.0 * Pi))
                   * WorldPixels - WorldPixels / 2.0;
    this->UpdateViewStatus();
}

MapCanvas::~MapCanvas() = default;

void MapCanvas::SetTileBatch(DownloadedTileBatch batch) {
    if (batch.width != this->width || batch.height != this->height) return;
    for (auto &tile : batch.tiles) {
        this->pending_tiles.push_back({ batch.source_key, batch.zoom, std::move(tile) });
    }
}

void MapCanvas::ProcessOnePendingTile() {
    if (this->pending_tiles.empty()) return;
    PendingTile pending = std::move(this->pending_tiles.front());
    this->pending_tiles.pop_front();

    auto found_source = std::find_if(this->cached_sources.begin(), this->cached_sources.end(),
        [&pending](const CachedSource &source) { return source.source == pending.source_key; });
    if (found_source == this->cached_sources.end()) {
        this->cached_sources.push_back({ pending.source_key, pending.zoom, {} });
        found_source = this->cached_sources.end() - 1;
    } else if (found_source->zoom != pending.zoom) {
        found_source->tiles.clear();
        found_source->zoom = pending.zoom;
        this->render_dirty = true;
    }
    if (found_source->zoom < 0) return;
    const s32 tile_count = 1 << found_source->zoom;
    const s32 canonical_x = ((pending.tile.x % tile_count) + tile_count) % tile_count;
    const auto found = std::find_if(found_source->tiles.begin(), found_source->tiles.end(),
        [canonical_x, &pending](const CachedTile &cached) {
            return cached.x == canonical_x && cached.y == pending.tile.y;
        });
    if (found != found_source->tiles.end()) return;

    SDL_RWops *rw = SDL_RWFromConstMem(pending.tile.bytes.data(), static_cast<int>(pending.tile.bytes.size()));
    if (!rw) return;
    SDL_Surface *surface = IMG_Load_RW(rw, 1);
    if (!surface) return;
    const auto texture = pu::ui::render::ConvertToTexture(surface);
    if (!texture) return;
    found_source->tiles.push_back({ canonical_x, pending.tile.y, pu::sdl2::TextureHandle::New(texture) });
    if (found_source->tiles.size() > 128) found_source->tiles.erase(found_source->tiles.begin());
    this->render_dirty = true;
}

void MapCanvas::RenderCachedTiles(const bool force) {
    if (!force && !this->render_dirty) return;

    const double continuous_zoom = MapTileBaseZoom + std::log2(this->zoom_percent / 100.0);
    if (this->layer_stack.empty()) {
        std::static_pointer_cast<TileLayerElement>(this->tile_layer)->SetTiles({});
        this->tile_layer->SetVisible(false);
        this->render_dirty = false;
        return;
    }
    const double world_size = 256.0 * std::pow(2.0, continuous_zoom);
    const double pan_scale = this->zoom_percent / 100.0;
    const double left = world_size / 2.0 + this->center_x * pan_scale - this->width / 2.0;
    const double top = world_size / 2.0 + this->center_y * pan_scale - this->height / 2.0;
    std::vector<TileDraw> draws;
    for (auto layer = this->layer_stack.rbegin(); layer != this->layer_stack.rend(); ++layer) {
        if (!layer->second) continue;
        const auto source = std::find_if(this->cached_sources.begin(), this->cached_sources.end(),
            [&layer](const CachedSource &cached) { return cached.source == layer->first; });
        if (source == this->cached_sources.end() || source->tiles.empty() || source->zoom < 0) continue;
        const double tile_size = 256.0 * std::pow(2.0, continuous_zoom - source->zoom);
        const s32 tile_count = 1 << source->zoom;
        const double center_tile = (left + this->width / 2.0) / tile_size;
        if (this->crs == "EPSG:3857") {
            for (const auto &tile : source->tiles) {
                const s32 wrapped_copy = static_cast<s32>(std::lround((center_tile - tile.x) / tile_count));
                const s32 display_x = tile.x + wrapped_copy * tile_count;
                draws.push_back({ tile.texture, {
                    static_cast<s32>(std::lround(display_x * tile_size - left)),
                    static_cast<s32>(std::lround(tile.y * tile_size - top)),
                    static_cast<s32>(std::lround(tile_size)),
                    static_cast<s32>(std::lround(tile_size))
                }, {}, {} });
            }
            continue;
        }

        constexpr double EarthRadius = 6378137.0;
        constexpr double WorldMeters = 2.0 * 3.14159265358979323846 * EarthRadius;
        constexpr double WorldPixels = 256.0 * (1 << MapTileBaseZoom);
        constexpr s32 MeshSteps = 8;
        const Coordinate center_mercator = {
            this->center_x / WorldPixels * WorldMeters,
            -this->center_y / WorldPixels * WorldMeters
        };
        Coordinate projected_center{};
        Coordinate projected_x{};
        Coordinate projected_y{};
        if (!CrsTransform::Transform(center_mercator, "EPSG:3857", this->crs, projected_center) ||
            !CrsTransform::Transform({ center_mercator.x + 1.0, center_mercator.y }, "EPSG:3857", this->crs, projected_x) ||
            !CrsTransform::Transform({ center_mercator.x, center_mercator.y + 1.0 }, "EPSG:3857", this->crs, projected_y)) {
            continue;
        }
        const double units_x = std::hypot(projected_x.x - projected_center.x, projected_x.y - projected_center.y);
        const double units_y = std::hypot(projected_y.x - projected_center.x, projected_y.y - projected_center.y);
        if (units_x <= 0.0 || units_y <= 0.0) continue;
        const double meters_per_screen_pixel = WorldMeters / WorldPixels * 100.0 / this->zoom_percent;
        const double projected_per_screen_pixel_x = units_x * meters_per_screen_pixel;
        const double projected_per_screen_pixel_y = units_y * meters_per_screen_pixel;
        for (const auto &tile : source->tiles) {
            const s32 wrapped_copy = static_cast<s32>(std::lround((center_tile - tile.x) / tile_count));
            const s32 display_x = tile.x + wrapped_copy * tile_count;
            const size_t grid_size = static_cast<size_t>(MeshSteps + 1) * (MeshSteps + 1);
            std::vector<SDL_FPoint> positions(grid_size);
            std::vector<bool> valid(grid_size, false);
            for (s32 gy = 0; gy <= MeshSteps; gy++) {
                for (s32 gx = 0; gx <= MeshSteps; gx++) {
                    const double u = static_cast<double>(gx) / MeshSteps;
                    const double v = static_cast<double>(gy) / MeshSteps;
                    const Coordinate source_point = {
                        ((display_x + u) / tile_count - 0.5) * WorldMeters,
                        (0.5 - (tile.y + v) / tile_count) * WorldMeters
                    };
                    Coordinate projected{};
                    const size_t index = static_cast<size_t>(gy) * (MeshSteps + 1) + gx;
                    if (!CrsTransform::Transform(source_point, "EPSG:3857", this->crs, projected)) continue;
                    const double px = this->x + 3.0 + this->width / 2.0
                                    + (projected.x - projected_center.x) / projected_per_screen_pixel_x;
                    const double py = this->y + 3.0 + this->height / 2.0
                                    - (projected.y - projected_center.y) / projected_per_screen_pixel_y;
                    if (!std::isfinite(px) || !std::isfinite(py) || std::abs(px) > 100000.0 || std::abs(py) > 100000.0) continue;
                    positions[index] = { static_cast<float>(px), static_cast<float>(py) };
                    valid[index] = true;
                }
            }
            TileDraw draw{};
            draw.texture = tile.texture;
            draw.indices.reserve(MeshSteps * MeshSteps * 6);
            draw.vertices.reserve(MeshSteps * MeshSteps * 4);
            for (s32 gy = 0; gy < MeshSteps; gy++) {
                for (s32 gx = 0; gx < MeshSteps; gx++) {
                    const size_t i00 = static_cast<size_t>(gy) * (MeshSteps + 1) + gx;
                    const size_t i10 = i00 + 1;
                    const size_t i01 = i00 + MeshSteps + 1;
                    const size_t i11 = i01 + 1;
                    if (!valid[i00] || !valid[i10] || !valid[i01] || !valid[i11]) continue;
                    const float u0 = static_cast<float>(gx) / MeshSteps;
                    const float u1 = static_cast<float>(gx + 1) / MeshSteps;
                    const float v0 = static_cast<float>(gy) / MeshSteps;
                    const float v1 = static_cast<float>(gy + 1) / MeshSteps;
                    const int base = static_cast<int>(draw.vertices.size());
                    draw.vertices.push_back({ positions[i00], { 255, 255, 255, 255 }, { u0, v0 } });
                    draw.vertices.push_back({ positions[i10], { 255, 255, 255, 255 }, { u1, v0 } });
                    draw.vertices.push_back({ positions[i11], { 255, 255, 255, 255 }, { u1, v1 } });
                    draw.vertices.push_back({ positions[i01], { 255, 255, 255, 255 }, { u0, v1 } });
                    draw.indices.insert(draw.indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
                }
            }
            if (!draw.indices.empty()) draws.push_back(std::move(draw));
        }
    }
    auto tile_layer = std::static_pointer_cast<TileLayerElement>(this->tile_layer);
    tile_layer->SetTiles(std::move(draws));
    this->tile_layer->SetVisible(this->visible && !this->layer_stack.empty());
    this->render_dirty = false;
    this->tile_status->SetText("");
}

bool MapCanvas::HasTileCoverage(const std::string &source_key) const {
    const auto source = std::find_if(this->cached_sources.begin(), this->cached_sources.end(),
        [&source_key](const CachedSource &cached) { return cached.source == source_key; });
    if (source == this->cached_sources.end() || source->tiles.empty() || source->zoom < 0) return false;
    const double continuous_zoom = MapTileBaseZoom + std::log2(this->zoom_percent / 100.0);
    const s32 wanted_zoom = static_cast<s32>(std::lround(continuous_zoom));
    if (wanted_zoom != source->zoom) return false;

    const s32 tile_count = 1 << source->zoom;
    const double native_world = 256.0 * tile_count;
    const double pan_scale = std::pow(2.0, source->zoom - MapTileBaseZoom);
    const double center_x = native_world / 2.0 + this->center_x * pan_scale;
    const double center_y = native_world / 2.0 + this->center_y * pan_scale;
    const double tile_pixel_scale = std::pow(2.0, continuous_zoom - source->zoom);
    const double coverage_scale = this->GetTileCoverageScale();
    const double half_width = this->width * coverage_scale / (2.0 * tile_pixel_scale);
    const double half_height = this->height * coverage_scale / (2.0 * tile_pixel_scale);
    const s32 first_x = static_cast<s32>(std::floor((center_x - half_width) / 256.0));
    const s32 last_x = static_cast<s32>(std::floor((center_x + half_width - 1) / 256.0));
    const s32 first_y = static_cast<s32>(std::floor((center_y - half_height) / 256.0));
    const s32 last_y = static_cast<s32>(std::floor((center_y + half_height - 1) / 256.0));
    for (s32 y = first_y; y <= last_y; y++) {
        if (y < 0 || y >= tile_count) continue;
        for (s32 x = first_x; x <= last_x; x++) {
            const s32 canonical_x = ((x % tile_count) + tile_count) % tile_count;
            const bool found = std::any_of(source->tiles.begin(), source->tiles.end(),
                [canonical_x, y](const CachedTile &tile) { return tile.x == canonical_x && tile.y == y; });
            if (!found) return false;
        }
    }
    return true;
}

bool MapCanvas::HasPendingTiles() const {
    return !this->pending_tiles.empty();
}

void MapCanvas::SetLayerStack(const std::vector<std::pair<std::string, bool>> &layers) {
    this->layer_stack = layers;
    this->RenderCachedTiles(true);
}

void MapCanvas::SetAttribution(const std::string &text) {
    if (text.empty()) {
        this->attribution->SetText("");
        return;
    }
    const std::time_t now = std::time(nullptr);
    std::tm local_time = {};
    localtime_r(&now, &local_time);
    char year[16];
    std::snprintf(year, sizeof(year), "%04d", local_time.tm_year + 1900);
    this->attribution->SetText(std::string(year) + " © " + text);
}

void MapCanvas::SetCrs(const std::string &auth_id) {
    if (!CrsTransform::IsSupported(auth_id)) return;
    this->crs = auth_id;
    this->crs_status->SetText(auth_id);
    this->UpdateViewStatus();
}

double MapCanvas::GetTileCoverageScale() const {
    return this->crs == "EPSG:3857" ? 1.0 : 1.75;
}

void MapCanvas::SetTileStatus(const std::string &text) {
    this->tile_status->SetText(text);
}

void MapCanvas::SetTileLoading(const bool loading) {
    this->tile_loading = loading;
    this->tile_status->SetText("");
    this->loading_track->SetVisible(loading && this->visible);
    this->loading_bar->SetVisible(loading && this->visible);
}

void MapCanvas::UpdateTileLoadingAnimation() {
    this->ProcessOnePendingTile();
    if (this->render_dirty) this->RenderCachedTiles(false);
    if (!this->tile_loading) return;
    constexpr u64 CycleNanoseconds = 1'200'000'000ULL;
    constexpr s32 TrackWidth = 260;
    constexpr s32 BarWidth = 90;
    const u64 phase = armTicksToNs(armGetSystemTick()) % CycleNanoseconds;
    const u64 half_cycle = CycleNanoseconds / 2;
    const u64 progress = phase <= half_cycle ? phase : CycleNanoseconds - phase;
    const s32 offset = static_cast<s32>((progress * (TrackWidth - BarWidth)) / half_cycle);
    this->loading_bar->SetX(this->x + 24 + offset);
}

s32 MapCanvas::GetWidth() const { return this->width; }
s32 MapCanvas::GetHeight() const { return this->height; }

void MapCanvas::HandleControllerInput(const u64 buttons_down, const u64 buttons_held) {
    const s32 move_x = ((buttons_held & HidNpadButton_StickLRight) ? 1 : 0)
                     - ((buttons_held & HidNpadButton_StickLLeft) ? 1 : 0);
    const s32 move_y = ((buttons_held & HidNpadButton_StickLDown) ? 1 : 0)
                     - ((buttons_held & HidNpadButton_StickLUp) ? 1 : 0);

    if (move_x != 0 || move_y != 0) {
        constexpr double WorldPixels = 256.0 * (1 << MapTileBaseZoom);
        constexpr double EarthRadius = 6378137.0;
        constexpr double WorldMeters = 2.0 * 3.14159265358979323846 * EarthRadius;
        Coordinate center_mercator = { this->center_x / WorldPixels * WorldMeters,
                                       -this->center_y / WorldPixels * WorldMeters };
        Coordinate center_projected{};
        Coordinate projected_x{};
        Coordinate projected_y{};
        if (CrsTransform::Transform(center_mercator, "EPSG:3857", this->crs, center_projected) &&
            CrsTransform::Transform({ center_mercator.x + 1.0, center_mercator.y }, "EPSG:3857", this->crs, projected_x) &&
            CrsTransform::Transform({ center_mercator.x, center_mercator.y + 1.0 }, "EPSG:3857", this->crs, projected_y)) {
            const double units_x = std::hypot(projected_x.x - center_projected.x, projected_x.y - center_projected.y);
            const double units_y = std::hypot(projected_y.x - center_projected.x, projected_y.y - center_projected.y);
            const double meters_per_step = 4.0 * WorldMeters / WorldPixels * 100.0 / this->zoom_percent;
            center_projected.x += move_x * meters_per_step * units_x;
            center_projected.y -= move_y * meters_per_step * units_y;
            Coordinate updated_mercator{};
            if (CrsTransform::Transform(center_projected, this->crs, "EPSG:3857", updated_mercator)) {
                this->center_x = updated_mercator.x / WorldMeters * WorldPixels;
                this->center_y = -updated_mercator.y / WorldMeters * WorldPixels;
            }
        }
        this->center_x = std::fmod(this->center_x + WorldPixels / 2.0, WorldPixels);
        if (this->center_x < 0.0) this->center_x += WorldPixels;
        this->center_x -= WorldPixels / 2.0;
        this->center_y = std::clamp(this->center_y, -WorldPixels / 2.0, WorldPixels / 2.0);
        this->UpdateViewStatus();
    }

    if (buttons_down & HidNpadButton_ZL) {
        const size_t index = CurrentZoomIndex(this->zoom_percent);
        if (index + 1 < ZoomLevels.size()) this->zoom_percent = ZoomLevels[index + 1];
        this->UpdateViewStatus();
    }
    if (buttons_down & HidNpadButton_ZR) {
        const size_t index = CurrentZoomIndex(this->zoom_percent);
        if (index > 0) this->zoom_percent = ZoomLevels[index - 1];
        this->UpdateViewStatus();
    }
}

void MapCanvas::UpdateViewStatus() {
    constexpr double WorldPixels = 256.0 * (1 << MapTileBaseZoom);
    constexpr double EarthRadius = 6378137.0;
    constexpr double WorldMeters = 2.0 * 3.14159265358979323846 * EarthRadius;
    double x = std::fmod(WorldPixels / 2.0 + this->center_x, WorldPixels);
    if (x < 0) x += WorldPixels;
    const double y = std::clamp(WorldPixels / 2.0 + this->center_y, 0.0, WorldPixels);
    const Coordinate mercator = {
        (x / WorldPixels - 0.5) * WorldMeters,
        (0.5 - y / WorldPixels) * WorldMeters
    };
    Coordinate center{};
    char status[128];
    if (CrsTransform::Transform(mercator, "EPSG:3857", this->crs, center)) {
        const bool geographic = this->crs == "EPSG:4326" || this->crs == "EPSG:4612" || this->crs == "EPSG:6668";
        std::snprintf(status, sizeof(status), geographic
            ? "X: %.6f, Y: %.6f, Zoom: %u%%"
            : "X: %.3f, Y: %.3f, Zoom: %u%%", center.x, center.y, this->zoom_percent);
    } else {
        std::snprintf(status, sizeof(status), "X: ---, Y: ---, Zoom: %u%%", this->zoom_percent);
    }
    this->view_status->SetText(status);
    this->render_dirty = true;
    this->RenderCachedTiles(false);
}

double MapCanvas::GetCenterX() const {
    return this->center_x;
}

double MapCanvas::GetCenterY() const {
    return this->center_y;
}

u32 MapCanvas::GetZoomPercent() const {
    return this->zoom_percent;
}

void MapCanvas::SetViewState(const double center_x, const double center_y, const u32 zoom_percent) {
    constexpr double WorldPixels = 256.0 * (1 << MapTileBaseZoom);
    this->center_x = std::fmod(center_x + WorldPixels / 2.0, WorldPixels);
    if (this->center_x < 0.0) this->center_x += WorldPixels;
    this->center_x -= WorldPixels / 2.0;
    this->center_y = std::clamp(center_y, -WorldPixels / 2.0, WorldPixels / 2.0);
    const auto nearest_zoom = std::min_element(ZoomLevels.begin(), ZoomLevels.end(), [zoom_percent](const u32 a, const u32 b) {
        return std::abs(static_cast<s64>(a) - zoom_percent) < std::abs(static_cast<s64>(b) - zoom_percent);
    });
    this->zoom_percent = *nearest_zoom;
    this->UpdateViewStatus();
}

void MapCanvas::SetVisible(const bool visible) {
    this->visible = visible;
    for (const auto &element : this->elements) {
        element->SetVisible(visible);
    }
    this->view_status->SetVisible(visible && this->info_visible);
    this->loading_track->SetVisible(visible && this->tile_loading);
    this->loading_bar->SetVisible(visible && this->tile_loading);
}

void MapCanvas::SetInfoVisible(const bool visible) {
    this->info_visible = visible;
    this->view_status->SetVisible(this->visible && this->info_visible);
}
