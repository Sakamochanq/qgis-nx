#include "MapCanvas.hpp"
#include <algorithm>
#include <cmath>

namespace {
    constexpr pu::ui::Color CanvasBorder = { 81, 86, 89, 255 };
    constexpr pu::ui::Color CanvasBackground = { 211, 218, 216, 255 };
    constexpr pu::ui::Color Reticle = { 12, 248, 200, 255 };
    constexpr pu::ui::Color StatusText = { 65, 72, 75, 255 };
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
    this->view_status = pu::ui::elm::TextBlock::New(0, 0, "XY: 0, 0 ZM: 100%");
    this->view_status->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->view_status->SetColor(StatusText);
    this->view_status->SetX(x + 20);
    this->view_status->SetY(y + height - 20 - this->view_status->GetHeight());
    this->attribution = pu::ui::elm::TextBlock::New(x + width - 575, y + height - 30, "");
    this->attribution->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->attribution->SetColor(StatusText);
    this->attribution->SetClampWidth(560);
    this->tile_status = pu::ui::elm::TextBlock::New(x + 20, y + 20, "");
    this->tile_status->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->tile_status->SetColor(StatusText);
    this->elements = { border, canvas, reticle_horizontal, reticle_vertical,
                       this->view_status, this->attribution, this->tile_status };
    for (const auto &element : this->elements) {
        layout.Add(element);
    }
}

void MapCanvas::SetTileBatch(const DownloadedTileBatch &batch) {
    if (batch.width != this->width || batch.height != this->height) return;
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, batch.width, batch.height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return;
    SDL_FillRect(surface, nullptr, SDL_MapRGBA(surface->format, 211, 218, 216, 255));
    for (const auto &tile : batch.tiles) {
        SDL_RWops *rw = SDL_RWFromConstMem(tile.bytes.data(), static_cast<int>(tile.bytes.size()));
        if (!rw) continue;
        SDL_Surface *source = IMG_Load_RW(rw, 1);
        if (!source) continue;
        SDL_Rect destination = {
            static_cast<int>(std::lround(tile.x * batch.tile_size - batch.left)),
            static_cast<int>(std::lround(tile.y * batch.tile_size - batch.top)),
            static_cast<int>(std::lround(batch.tile_size)),
            static_cast<int>(std::lround(batch.tile_size))
        };
        SDL_BlitScaled(source, nullptr, surface, &destination);
        SDL_FreeSurface(source);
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
    this->tile_image->SetVisible(true);
    this->tile_status->SetText("");
}

void MapCanvas::SetAttribution(const std::string &text) {
    this->attribution->SetText(text);
}

void MapCanvas::SetTileStatus(const std::string &text) {
    this->tile_status->SetText(text);
}

s32 MapCanvas::GetWidth() const { return this->width; }
s32 MapCanvas::GetHeight() const { return this->height; }

void MapCanvas::HandleControllerInput(const u64 buttons_down, const u64 buttons_held) {
    const s32 move_x = ((buttons_held & HidNpadButton_StickLRight) ? 1 : 0)
                     - ((buttons_held & HidNpadButton_StickLLeft) ? 1 : 0);
    const s32 move_y = ((buttons_held & HidNpadButton_StickLDown) ? 1 : 0)
                     - ((buttons_held & HidNpadButton_StickLUp) ? 1 : 0);

    if (move_x != 0 || move_y != 0) {
        this->center_x += move_x * 4;
        this->center_y += move_y * 4;
        this->UpdateViewStatus();
    }

    if (buttons_down & HidNpadButton_Plus) {
        if (this->zoom_percent < 800) this->zoom_percent += 25;
        this->UpdateViewStatus();
    }
    if (buttons_down & HidNpadButton_Minus) {
        if (this->zoom_percent > 25) this->zoom_percent -= 25;
        this->UpdateViewStatus();
    }
}

void MapCanvas::UpdateViewStatus() {
    this->view_status->SetText(
        "XY: " + std::to_string(this->center_x) + ", " + std::to_string(this->center_y)
        + " ZM: " + std::to_string(this->zoom_percent) + "%"
    );
}

s32 MapCanvas::GetCenterX() const {
    return this->center_x;
}

s32 MapCanvas::GetCenterY() const {
    return this->center_y;
}

u32 MapCanvas::GetZoomPercent() const {
    return this->zoom_percent;
}

void MapCanvas::SetVisible(const bool visible) {
    for (const auto &element : this->elements) {
        element->SetVisible(visible);
    }
}
