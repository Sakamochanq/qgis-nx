#include <MapCanvas.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

namespace {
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
    this->tile_status = pu::ui::elm::TextBlock::New(x + 24, y + 47, "");
    this->tile_status->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->tile_status->SetColor(StatusText);
    this->loading_track = pu::ui::elm::Rectangle::New(x + 24, y + 62, 260, 10, LoadingTrack);
    this->loading_bar = pu::ui::elm::Rectangle::New(x + 24, y + 62, 90, 10, LoadingBar);
    this->loading_track->SetVisible(false);
    this->loading_bar->SetVisible(false);
    this->elements = { border, canvas, reticle_horizontal, reticle_vertical,
                       this->view_status, this->tile_status, this->loading_track, this->loading_bar,
                       this->attribution };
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

MapCanvas::~MapCanvas() {
    for (auto &source : this->cached_sources) {
        for (auto &tile : source.tiles) SDL_FreeSurface(tile.surface);
    }
}

void MapCanvas::SetTileBatch(const DownloadedTileBatch &batch) {
    if (batch.width != this->width || batch.height != this->height) return;
    auto found_source = std::find_if(this->cached_sources.begin(), this->cached_sources.end(),
        [&batch](const CachedSource &source) { return source.source == batch.source_key; });
    if (found_source == this->cached_sources.end()) {
        this->cached_sources.push_back({ batch.source_key, batch.zoom, {} });
        found_source = this->cached_sources.end() - 1;
    } else if (found_source->zoom != batch.zoom) {
        for (auto &tile : found_source->tiles) SDL_FreeSurface(tile.surface);
        found_source->tiles.clear();
        found_source->zoom = batch.zoom;
    }
    if (found_source->zoom < 0) return;
    const s32 tile_count = 1 << found_source->zoom;
    for (const auto &tile : batch.tiles) {
        const s32 canonical_x = ((tile.x % tile_count) + tile_count) % tile_count;
        const auto found = std::find_if(found_source->tiles.begin(), found_source->tiles.end(),
            [canonical_x, &tile](const CachedTile &cached) { return cached.x == canonical_x && cached.y == tile.y; });
        if (found != found_source->tiles.end()) continue;
        SDL_RWops *rw = SDL_RWFromConstMem(tile.bytes.data(), static_cast<int>(tile.bytes.size()));
        if (!rw) continue;
        SDL_Surface *source = IMG_Load_RW(rw, 1);
        if (!source) continue;
        found_source->tiles.push_back({ canonical_x, tile.y, source });
    }
    if (found_source->tiles.size() > 128) {
        const size_t remove_count = found_source->tiles.size() - 128;
        for (size_t i = 0; i < remove_count; i++) SDL_FreeSurface(found_source->tiles[i].surface);
        found_source->tiles.erase(found_source->tiles.begin(), found_source->tiles.begin() + remove_count);
    }
    this->RenderCachedTiles(true);
}

void MapCanvas::RenderCachedTiles(const bool force) {
    const u64 now = armGetSystemTick();
    if (!force && this->last_preview_ticks != 0 && armTicksToNs(now - this->last_preview_ticks) < 50'000'000ULL) return;

    const double continuous_zoom = MapTileBaseZoom + std::log2(this->zoom_percent / 100.0);
    if (this->layer_stack.empty()) {
        if (this->tile_image) this->tile_image->SetVisible(false);
        return;
    }
    const double world_size = 256.0 * std::pow(2.0, continuous_zoom);
    const double pan_scale = this->zoom_percent / 100.0;
    const double left = world_size / 2.0 + this->center_x * pan_scale - this->width / 2.0;
    const double top = world_size / 2.0 + this->center_y * pan_scale - this->height / 2.0;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, this->width, this->height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return;
    SDL_FillRect(surface, nullptr, SDL_MapRGBA(surface->format, 211, 218, 216, 255));
    for (auto layer = this->layer_stack.rbegin(); layer != this->layer_stack.rend(); ++layer) {
        if (!layer->second) continue;
        const auto source = std::find_if(this->cached_sources.begin(), this->cached_sources.end(),
            [&layer](const CachedSource &cached) { return cached.source == layer->first; });
        if (source == this->cached_sources.end() || source->tiles.empty() || source->zoom < 0) continue;
        const double tile_size = 256.0 * std::pow(2.0, continuous_zoom - source->zoom);
        const s32 tile_count = 1 << source->zoom;
        const double center_tile = (left + this->width / 2.0) / tile_size;
        for (const auto &tile : source->tiles) {
            const s32 wrapped_copy = static_cast<s32>(std::lround((center_tile - tile.x) / tile_count));
            const s32 display_x = tile.x + wrapped_copy * tile_count;
            SDL_Rect destination = {
                static_cast<int>(std::lround(display_x * tile_size - left)),
                static_cast<int>(std::lround(tile.y * tile_size - top)),
                static_cast<int>(std::lround(tile_size)),
                static_cast<int>(std::lround(tile_size))
            };
            SDL_BlitScaled(tile.surface, nullptr, surface, &destination);
        }
    }
    const auto texture = pu::ui::render::ConvertToTexture(surface);
    if (!texture) return;
    if (!this->tile_image) {
        this->tile_image = pu::ui::elm::Image::New(this->x + 3, this->y + 3, pu::sdl2::TextureHandle::New(texture));
        this->tile_image->SetWidth(this->width);
        this->tile_image->SetHeight(this->height);
        const auto canvas_it = std::find(this->layout.GetElements().begin(), this->layout.GetElements().end(), this->elements[1]);
        if (canvas_it != this->layout.GetElements().end()) {
            this->layout.GetElements().insert(canvas_it + 1, this->tile_image);
        } else {
            this->layout.Add(this->tile_image);
        }
        this->elements.insert(this->elements.begin() + 2, this->tile_image);
    } else {
        this->tile_image->SetImage(pu::sdl2::TextureHandle::New(texture));
    }
    this->tile_image->SetVisible(this->visible);
    this->last_preview_ticks = now;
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
    const double half_width = this->width / (2.0 * tile_pixel_scale);
    const double half_height = this->height / (2.0 * tile_pixel_scale);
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
        const double map_delta = 4.0 * 100.0 / this->zoom_percent;
        this->center_x += move_x * map_delta;
        this->center_y += move_y * map_delta;
        this->center_x = std::fmod(this->center_x + WorldPixels / 2.0, WorldPixels);
        if (this->center_x < 0.0) this->center_x += WorldPixels;
        this->center_x -= WorldPixels / 2.0;
        this->center_y = std::clamp(this->center_y, -WorldPixels / 2.0, WorldPixels / 2.0);
        this->UpdateViewStatus();
    }

    if (buttons_down & HidNpadButton_Plus) {
        const size_t index = CurrentZoomIndex(this->zoom_percent);
        if (index + 1 < ZoomLevels.size()) this->zoom_percent = ZoomLevels[index + 1];
        this->UpdateViewStatus();
    }
    if (buttons_down & HidNpadButton_Minus) {
        const size_t index = CurrentZoomIndex(this->zoom_percent);
        if (index > 0) this->zoom_percent = ZoomLevels[index - 1];
        this->UpdateViewStatus();
    }
}

void MapCanvas::UpdateViewStatus() {
    constexpr double WorldPixels = 256.0 * (1 << MapTileBaseZoom);
    double x = std::fmod(WorldPixels / 2.0 + this->center_x, WorldPixels);
    if (x < 0) x += WorldPixels;
    const double y = std::clamp(WorldPixels / 2.0 + this->center_y, 0.0, WorldPixels);
    const double longitude = x / WorldPixels * 360.0 - 180.0;
    const double latitude = std::atan(std::sinh(3.14159265358979323846 * (1.0 - 2.0 * y / WorldPixels)))
                          * 180.0 / 3.14159265358979323846;
    char status[96];
    std::snprintf(status, sizeof(status), "X: %.3f, Y: %.3f, Zoom: %u%%", longitude, latitude, this->zoom_percent);
    this->view_status->SetText(status);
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
    if (this->tile_image) this->tile_image->SetVisible(visible);
    this->loading_track->SetVisible(visible && this->tile_loading);
    this->loading_bar->SetVisible(visible && this->tile_loading);
}
