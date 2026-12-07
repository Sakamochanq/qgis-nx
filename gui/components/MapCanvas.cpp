#include "MapCanvas.hpp"

namespace {
    constexpr pu::ui::Color CanvasBorder = { 81, 86, 89, 255 };
    constexpr pu::ui::Color CanvasBackground = { 211, 218, 216, 255 };
    constexpr pu::ui::Color Reticle = { 12, 248, 200, 255 };
    constexpr pu::ui::Color StatusText = { 65, 72, 75, 255 };
}

MapCanvas::MapCanvas(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height) {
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
    this->elements = { border, canvas, reticle_horizontal, reticle_vertical, this->view_status };
    for (const auto &element : this->elements) {
        layout.Add(element);
    }
}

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
