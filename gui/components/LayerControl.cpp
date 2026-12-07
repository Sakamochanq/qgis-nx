#include "LayerControl.hpp"

namespace {
    constexpr pu::ui::Color Panel = { 47, 50, 54, 255 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Muted = { 155, 158, 163, 255 };
    constexpr pu::ui::Color Divider = { 83, 85, 88, 255 };
}

LayerControl::LayerControl(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height) {
    using namespace pu::ui::elm;
    auto background = Rectangle::New(x, y, width, height, Panel);
    auto title = TextBlock::New(x + 28, y + 26, "レイヤ");
    title->SetColor(White);
    auto divider = Rectangle::New(x + 20, y + 76, width - 40, 1, Divider);
    auto empty_state = TextBlock::New(x + 28, y + 112, "Not Found");
    empty_state->SetColor(Muted);

    this->elements = { background, title, divider, empty_state };
    for (const auto &element : this->elements) {
        layout.Add(element);
    }
}

void LayerControl::SetVisible(const bool visible) {
    for (const auto &element : this->elements) {
        element->SetVisible(visible);
    }
}
