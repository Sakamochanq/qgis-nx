#include <LayerControl.hpp>
#include <algorithm>

namespace {
    constexpr pu::ui::Color Panel = { 47, 50, 54, 185 };
    constexpr pu::ui::Color PanelDark = { 37, 39, 42, 150 };
    constexpr pu::ui::Color PanelFocus = { 57, 64, 67, 185 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Muted = { 155, 158, 163, 255 };
    constexpr pu::ui::Color Highlight = { 12, 248, 200, 255 };
    constexpr pu::ui::Color Divider = { 83, 85, 88, 160 };
    constexpr u32 MaxVisibleRows = 5;
    constexpr s32 RowHeight = 72;
    constexpr s32 RowStep = 82;
}

LayerControl::LayerControl(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height)
    : layout(layout), x(x), y(y) {
    using namespace pu::ui::elm;
    auto background = Rectangle::New(x, y, width, height, Panel);
    auto title = TextBlock::New(x + 28, y + 26, "レイヤ");
    title->SetColor(White);
    auto divider = Rectangle::New(x + 20, y + 76, width - 40, 1, Divider);
    this->empty_state = TextBlock::New(x + 28, y + 112, "Not Found");
    this->empty_state->SetColor(Muted);
    constexpr s32 ScrollTrackTop = 100;
    constexpr s32 ScrollTrackHeight = MaxVisibleRows * RowStep - (RowStep - RowHeight);
    this->scrollbar_track = Rectangle::New(x + width - 13, y + ScrollTrackTop, 4, ScrollTrackHeight, PanelDark);
    this->scrollbar_thumb = Rectangle::New(x + width - 13, y + ScrollTrackTop, 4, ScrollTrackHeight, Highlight);
    this->elements = { background, title, divider, this->empty_state };
    for (const auto &element : this->elements) this->layout.Add(element);
    this->layout.Add(this->scrollbar_track);
    this->layout.Add(this->scrollbar_thumb);
}

void LayerControl::SetVisible(const bool visible) {
    this->visible = visible;
    for (u32 i = 0; i < this->elements.size(); i++) {
        this->elements[i]->SetVisible(visible && (i != 3 || this->layers.empty()));
    }
    this->UpdateRows();
}

void LayerControl::SetFocused(const bool focused) {
    this->focused = focused;
    this->UpdateRows();
}

void LayerControl::AddLayer(const std::string &name, const std::string &url, const bool visible) {
    // New layers go to the top of the stack and therefore have highest priority.
    this->layers.insert(this->layers.begin(), { name, url, visible });
    this->selected_index = 0;
    this->first_visible_index = 0;
    this->empty_state->SetVisible(false);

    if (this->rows.size() < this->layers.size()) {
        using namespace pu::ui::elm;
        const s32 row_x = this->x + 18;
        const s32 row_y = this->y + 100 + static_cast<s32>(this->rows.size()) * RowStep;
        Row row;
        row.background = Rectangle::New(row_x, row_y, 354, RowHeight, PanelDark);
        row.marker = Rectangle::New(row_x, row_y, 5, RowHeight, Highlight);
        row.title = TextBlock::New(row_x + 20, row_y + 20, name);
        row.title->SetColor(White);
        row.title->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
        row.title->SetClampWidth(315);
        for (const auto &element : { std::static_pointer_cast<Element>(row.background),
                                     std::static_pointer_cast<Element>(row.marker),
                                     std::static_pointer_cast<Element>(row.title) }) {
            element->SetVisible(false);
            this->layout.Add(element);
        }
        this->rows.push_back(row);
    }
    this->UpdateRows();
    this->NotifyChanged();
}

void LayerControl::ClearLayers() {
    this->layers.clear();
    this->selected_index = 0;
    this->first_visible_index = 0;
    this->UpdateRows();
    this->NotifyChanged();
}

void LayerControl::HandleInput(const u64 buttons_down, const pu::ui::TouchPoint touch, DialogCallback dialog) {
    if (buttons_down & HidNpadButton_Up) {
        if (this->selected_index > 0) this->selected_index--;
        this->UpdateRows();
    }
    if (buttons_down & HidNpadButton_Down) {
        if (this->selected_index + 1 < this->layers.size()) this->selected_index++;
        this->UpdateRows();
    }
    if (buttons_down & HidNpadButton_A) this->OpenSelectedDialog(dialog);

    const bool touch_down = !touch.IsEmpty();
    if (touch_down && !this->touch_was_down) {
        for (u32 i = this->first_visible_index; i < this->layers.size() && i < this->first_visible_index + MaxVisibleRows; i++) {
            const auto &background = this->rows[i].background;
            if (background->IsVisible() && touch.HitsRegion(background->GetX(), background->GetY(),
                                                            background->GetWidth(), background->GetHeight())) {
                this->selected_index = i;
                this->UpdateRows();
                this->OpenSelectedDialog(dialog);
                break;
            }
        }
    }
    this->touch_was_down = touch_down;
}

void LayerControl::SetChangedCallback(std::function<void()> callback) {
    this->changed_callback = callback;
}

const std::vector<LayerControl::LayerInfo> &LayerControl::GetLayers() const {
    return this->layers;
}

void LayerControl::OpenSelectedDialog(DialogCallback dialog) {
    if (!dialog || this->selected_index >= this->layers.size()) return;
    const LayerInfo current = this->layers[this->selected_index];
    const std::vector<std::string> options = {
        current.visible ? "非表示" : "表示",
        "上へ移動",
        "下へ移動",
        "削除",
        "キャンセル"
    };
    const s32 selection = dialog(current.name, "", options, true);
    if (selection == 0) {
        this->layers[this->selected_index].visible = !current.visible;
        this->UpdateRows();
        this->NotifyChanged();
    } else if (selection == 1 && this->selected_index > 0) {
        std::swap(this->layers[this->selected_index], this->layers[this->selected_index - 1]);
        this->selected_index--;
        this->UpdateRows();
        this->NotifyChanged();
    } else if (selection == 2 && this->selected_index + 1 < this->layers.size()) {
        std::swap(this->layers[this->selected_index], this->layers[this->selected_index + 1]);
        this->selected_index++;
        this->UpdateRows();
        this->NotifyChanged();
    } else if (selection == 3) {
        this->layers.erase(this->layers.begin() + this->selected_index);
        if (this->selected_index >= this->layers.size() && this->selected_index > 0) this->selected_index--;
        this->first_visible_index = std::min(this->first_visible_index, this->selected_index);
        this->UpdateRows();
        this->NotifyChanged();
    }
}

void LayerControl::NotifyChanged() {
    if (this->changed_callback) this->changed_callback();
}

void LayerControl::UpdateRows() {
    const u32 max_first = this->layers.size() > MaxVisibleRows ? this->layers.size() - MaxVisibleRows : 0;
    if (this->selected_index < this->first_visible_index) this->first_visible_index = this->selected_index;
    if (this->selected_index >= this->first_visible_index + MaxVisibleRows) {
        this->first_visible_index = this->selected_index - MaxVisibleRows + 1;
    }
    this->first_visible_index = std::min(this->first_visible_index, max_first);
    this->empty_state->SetVisible(this->visible && this->layers.empty());
    constexpr s32 ScrollTrackTop = 100;
    constexpr s32 ScrollTrackHeight = MaxVisibleRows * RowStep - (RowStep - RowHeight);
    const bool scrollable = this->layers.size() > MaxVisibleRows;
    this->scrollbar_track->SetVisible(this->visible && scrollable);
    this->scrollbar_thumb->SetVisible(this->visible && scrollable);
    if (scrollable) {
        const s32 thumb_height = std::max<s32>(36, ScrollTrackHeight * MaxVisibleRows / this->layers.size());
        const u32 max_first = this->layers.size() - MaxVisibleRows;
        const s32 thumb_offset = (ScrollTrackHeight - thumb_height) * this->first_visible_index / max_first;
        this->scrollbar_thumb->SetY(this->y + ScrollTrackTop + thumb_offset);
        this->scrollbar_thumb->SetHeight(thumb_height);
    }

    for (u32 i = 0; i < this->rows.size(); i++) {
        const bool row_exists = i < this->layers.size();
        const u32 slot = row_exists && i >= this->first_visible_index ? i - this->first_visible_index : MaxVisibleRows;
        const bool row_visible = this->visible && row_exists && slot < MaxVisibleRows;
        const s32 row_y = this->y + 100 + static_cast<s32>(slot) * RowStep;
        auto &row = this->rows[i];
        row.background->SetY(row_y);
        row.marker->SetY(row_y);
        row.title->SetY(row_y + 20);
        row.background->SetVisible(row_visible);
        row.marker->SetVisible(row_visible);
        row.title->SetVisible(row_visible);
        if (!row_exists) continue;
        row.background->SetColor(this->focused && i == this->selected_index ? PanelFocus : PanelDark);
        row.marker->SetColor(this->layers[i].visible ? Highlight : Muted);
        row.title->SetText(this->layers[i].name);
        row.title->SetColor(this->layers[i].visible ? White : Muted);
    }
}
