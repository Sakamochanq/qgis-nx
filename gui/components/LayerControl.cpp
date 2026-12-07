#include "LayerControl.hpp"

namespace {
    constexpr pu::ui::Color Panel = { 47, 50, 54, 255 };
    constexpr pu::ui::Color PanelDark = { 37, 39, 42, 255 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Muted = { 155, 158, 163, 255 };
    constexpr pu::ui::Color Divider = { 83, 85, 88, 255 };
    constexpr pu::ui::Color Highlight = { 12, 248, 200, 255 };
}

LayerControl::LayerControl(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height)
    : layout(layout) {
    this->x = x;
    this->y = y;
    using namespace pu::ui::elm;
    auto background = Rectangle::New(x, y, width, height, Panel);
    auto title = TextBlock::New(x + 28, y + 26, "レイヤ");
    title->SetColor(White);
    auto divider = Rectangle::New(x + 20, y + 76, width - 40, 1, Divider);
    this->empty_state = TextBlock::New(x + 28, y + 112, "Not Found");
    this->empty_state->SetColor(Muted);

    this->elements = { background, title, divider, this->empty_state };
    for (const auto &element : this->elements) {
        layout.Add(element);
    }
}

void LayerControl::AddLayer(const std::string &name, const std::string &url) {
    constexpr s32 RowHeight = 76;
    constexpr s32 RowStep = 86;
    constexpr u32 MaxRows = 8;
    const u32 index = this->layers.size();
    this->layers.push_back({ name, url, true });
    this->empty_state->SetVisible(false);

    if (index >= MaxRows) return;
    using namespace pu::ui::elm;
    const s32 row_x = this->x + 18;
    const s32 row_y = this->y + 100 + static_cast<s32>(index) * RowStep;
    auto background = Rectangle::New(row_x, row_y, 354, RowHeight, PanelDark);
    auto marker = Rectangle::New(row_x, row_y, 5, RowHeight, Highlight);
    auto layer_name = TextBlock::New(row_x + 20, row_y + 9, name);
    layer_name->SetColor(White);
    layer_name->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    layer_name->SetClampWidth(315);
    auto layer_url = TextBlock::New(row_x + 20, row_y + 43, url);
    layer_url->SetColor(Muted);
    layer_url->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    layer_url->SetClampWidth(315);
    for (const auto &element : { std::static_pointer_cast<Element>(background),
                                 std::static_pointer_cast<Element>(marker),
                                 std::static_pointer_cast<Element>(layer_name),
                                 std::static_pointer_cast<Element>(layer_url) }) {
        element->SetVisible(this->elements.front()->IsVisible());
        this->layout.Add(element);
        this->elements.push_back(element);
    }
}

void LayerControl::SetVisible(const bool visible) {
    for (const auto &element : this->elements) element->SetVisible(visible);
    this->empty_state->SetVisible(visible && this->layers.empty());
}

const std::vector<LayerControl::LayerInfo> &LayerControl::GetLayers() const {
    return this->layers;
}
