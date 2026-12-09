#include <XyzTileTab.hpp>
#include <algorithm>

namespace {
    constexpr pu::ui::Color Panel = { 47, 50, 54, 255 };
    constexpr pu::ui::Color PanelDark = { 37, 39, 42, 255 };
    constexpr pu::ui::Color White = { 242, 242, 242, 255 };
    constexpr pu::ui::Color Muted = { 155, 158, 163, 255 };
    constexpr pu::ui::Color Divider = { 83, 85, 88, 255 };
    constexpr pu::ui::Color Highlight = { 12, 248, 200, 255 };
    constexpr u32 MaxVisibleRows = 6;
    constexpr s32 RowHeight = 92;
    constexpr s32 RowStep = 108;
}

XyzTileTab::XyzTileTab(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height)
    : layout(layout) {
    using namespace pu::ui::elm;
    auto left_panel = Rectangle::New(x, y, 560, height, Panel);
    auto left_title = TextBlock::New(x + 28, y + 26, "接続");
    left_title->SetColor(White);
    auto left_divider = Rectangle::New(x + 20, y + 76, 520, 1, Divider);
    auto title_label = TextBlock::New(x + 28, y + 108, "タイトル");
    title_label->SetColor(Muted);
    this->title_field = Rectangle::New(x + 24, y + 166, 512, 68, PanelDark);
    this->title_value = TextBlock::New(x + 42, y + 187, "タイトルを入力");
    this->title_value->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->title_value->SetColor(Muted);
    this->title_value->SetClampWidth(475);

    auto url_label = TextBlock::New(x + 28, y + 265, "URL");
    url_label->SetColor(Muted);
    this->url_field = Rectangle::New(x + 24, y + 323, 512, 68, PanelDark);
    this->url_value = TextBlock::New(x + 42, y + 344, "https://.../{z}/{x}/{y}.png");
    this->url_value->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
    this->url_value->SetColor(Muted);
    this->url_value->SetClampWidth(475);
    this->add_button = Rectangle::New(x + 24, y + 431, 512, 76, Highlight);
    auto add_label = TextBlock::New(0, 0, "登録");
    add_label->SetColor(PanelDark);
    add_label->SetX(x + 24 + (512 - add_label->GetWidth()) / 2);
    add_label->SetY(y + 431 + (76 - add_label->GetHeight()) / 2);

    const s32 list_x = x + 595;
    const s32 list_width = width - 595;
    this->list_panel = Rectangle::New(list_x, y, list_width, height, Panel);
    auto list_title = TextBlock::New(list_x + 28, y + 26, "登録済みXYZ");
    list_title->SetColor(White);
    auto list_divider = Rectangle::New(list_x + 20, y + 76, list_width - 40, 1, Divider);
    this->empty_state = TextBlock::New(list_x + 28, y + 112, "Not Found");
    this->empty_state->SetColor(Muted);

    this->static_elements = {
        left_panel, left_title, left_divider, title_label, this->title_field, this->title_value,
        url_label, this->url_field, this->url_value, this->add_button, add_label,
        this->list_panel, list_title, list_divider, this->empty_state
    };
    for (const auto &element : this->static_elements) {
        this->AddElement(element);
    }

    this->sources = {
        { "OpenStreetMap", "https://tile.openstreetmap.org/{z}/{x}/{y}.png", true },
        { "Google Map", "https://mt1.google.com/vt/lyrs=r&x={x}&y={y}&z={z}", true },
        { "地理院タイル（淡色地図）", "https://cyberjapandata.gsi.go.jp/xyz/pale/{z}/{x}/{y}.png", true }
    };
    this->UpdateRows();
    this->UpdateFocusVisuals();

}

void XyzTileTab::AddElement(pu::ui::elm::Element::Ref element) {
    element->SetVisible(this->visible);
    this->layout.Add(element);
}

void XyzTileTab::SetVisible(const bool visible) {
    this->visible = visible;
    for (const auto &element : this->static_elements) element->SetVisible(visible);
    for (const auto &row : this->rows) {
        row.background->SetVisible(visible);
        row.marker->SetVisible(visible && row.marker->GetWidth() > 0);
        row.name->SetVisible(visible);
        row.url->SetVisible(visible);
    }
    this->UpdateRows();
    this->UpdateFocusVisuals();
}

void XyzTileTab::SetDialogCallback(DialogCallback callback) {
    this->dialog_callback = callback;
}

void XyzTileTab::SetLayerCallback(LayerCallback callback) {
    this->layer_callback = callback;
}

bool XyzTileTab::HandleInput(const u64 buttons_down, const u64 buttons_held, const pu::ui::TouchPoint touch) {
    const u32 last_focus = 2 + static_cast<u32>(this->sources.size());
    bool escape_to_sidebar = false;
    if (buttons_down & HidNpadButton_Up) {
        if (this->focused_control > 0) this->focused_control--;
        if (this->focused_control >= 3) this->selected_index = this->focused_control - 3;
        this->UpdateRows();
        this->UpdateFocusVisuals();
    }
    if (buttons_down & HidNpadButton_Down) {
        if (this->focused_control < 2) this->focused_control++;
        else if (this->focused_control == 2 && !this->sources.empty()) this->focused_control = 3 + this->selected_index;
        else if (this->focused_control >= 3 && this->focused_control < last_focus) this->focused_control++;
        if (this->focused_control >= 3) this->selected_index = this->focused_control - 3;
        this->UpdateRows();
        this->UpdateFocusVisuals();
    }
    if (buttons_down & HidNpadButton_Right) {
        if (this->focused_control < 3 && !this->sources.empty()) {
            this->focused_control = 3 + this->selected_index;
            this->UpdateFocusVisuals();
        }
    }
    if (buttons_down & HidNpadButton_Left) {
        if (this->focused_control >= 3) {
            this->focused_control = this->selected_index == 0 ? 0 : (this->selected_index == 1 ? 1 : 2);
            this->UpdateFocusVisuals();
        } else {
            escape_to_sidebar = true;
        }
    }
    if (buttons_down & HidNpadButton_A) {
        switch (this->focused_control) {
            case 0: this->OpenTitleKeyboard(); break;
            case 1: this->OpenUrlKeyboard(); break;
            case 2: this->AddCustomSource(); break;
            default: this->OpenSelectedSourceDialog(); break;
        }
    }

    const bool touch_down = !touch.IsEmpty();
    if (touch_down && !this->touch_was_down) {
        for (u32 i = 0; i < this->rows.size(); i++) {
            if (this->rows[i].background->IsVisible() && touch.HitsRegion(
                    this->rows[i].background->GetX(),
                    this->rows[i].background->GetY(),
                    this->rows[i].background->GetWidth(),
                    this->rows[i].background->GetHeight())) {
                this->selected_index = i;
                this->focused_control = 3 + i;
                this->UpdateRows();
                this->UpdateFocusVisuals();
                this->OpenSelectedSourceDialog();
                break;
            }
        }

        const s32 base_x = this->static_elements[0]->GetX();
        const s32 base_y = this->static_elements[0]->GetY();
        if (touch.HitsRegion(base_x + 24, base_y + 166, 512, 68)) {
            this->focused_control = 0;
            this->UpdateFocusVisuals();
            this->OpenTitleKeyboard();
        } else if (touch.HitsRegion(base_x + 24, base_y + 323, 512, 68)) {
            this->focused_control = 1;
            this->UpdateFocusVisuals();
            this->OpenUrlKeyboard();
        } else if (touch.HitsRegion(base_x + 24, base_y + 431, 512, 76)) {
            this->focused_control = 2;
            this->UpdateFocusVisuals();
            this->AddCustomSource();
        }
    }
    this->touch_was_down = touch_down;
    (void)buttons_held;
    return escape_to_sidebar;
}

void XyzTileTab::UpdateFocusVisuals() {
    const pu::ui::Color focused = { 57, 64, 67, 255 };
    this->title_field->SetColor(this->focused_control == 0 ? focused : PanelDark);
    this->url_field->SetColor(this->focused_control == 1 ? focused : PanelDark);
    this->add_button->SetColor(this->focused_control == 2 ? White : Highlight);
    this->list_panel->SetColor(this->focused_control >= 3 ? focused : Panel);
}

void XyzTileTab::OpenUrlKeyboard() {
    this->OpenKeyboard("Custom XYZ tile URL", this->input_url, this->url_value, "https://.../{z}/{x}/{y}.png");
}

void XyzTileTab::OpenTitleKeyboard() {
    this->OpenKeyboard("Custom XYZ title", this->input_title, this->title_value, "タイトルを入力");
}

void XyzTileTab::OpenKeyboard(const std::string &header, std::string &value,
                              pu::ui::elm::TextBlock::Ref display, const std::string &placeholder) {
    SwkbdConfig config;
    if (R_FAILED(swkbdCreate(&config, 0))) return;
    swkbdConfigMakePresetDefault(&config);
    swkbdConfigSetHeaderText(&config, header.c_str());
    swkbdConfigSetGuideText(&config, header == "Custom XYZ tile URL" ? "Use {z}, {x}, and {y} in the tile URL" : "");
    swkbdConfigSetOkButtonText(&config, "Done");
    swkbdConfigSetStringLenMax(&config, 512);
    if (!value.empty()) {
        swkbdConfigSetInitialText(&config, value.c_str());
    }

    char output[2048] = {};
    const Result result = swkbdShow(&config, output, sizeof(output));
    swkbdClose(&config);
    if (R_SUCCEEDED(result) && output[0] != '\0') {
        value = output;
        display->SetText(value);
        display->SetColor(White);
    } else if (R_SUCCEEDED(result)) {
        value.clear();
        display->SetText(placeholder);
        display->SetColor(Muted);
    }
}

void XyzTileTab::AddCustomSource() {
    if (this->input_url.empty()) return;
    const std::string name = this->input_title.empty()
        ? "カスタムXYZ " + std::to_string(this->sources.size())
        : this->input_title;
    this->sources.push_back({ name, this->input_url, false });
    this->input_title.clear();
    this->input_url.clear();
    this->title_value->SetText("タイトルを入力");
    this->title_value->SetColor(Muted);
    this->url_value->SetText("https://.../{z}/{x}/{y}.png");
    this->url_value->SetColor(Muted);
    this->selected_index = this->sources.size() - 1;
    this->focused_control = 2 + static_cast<u32>(this->sources.size());
    this->UpdateRows();
    this->UpdateFocusVisuals();
    this->UpdateFocusVisuals();
}

void XyzTileTab::OpenSelectedSourceDialog() {
    if (!this->dialog_callback || this->selected_index >= this->sources.size()) return;
    const auto &source = this->sources[this->selected_index];
    std::vector<std::string> options = { "レイヤへ追加" };
    if (!source.preset) options.push_back("リストから削除");
    options.push_back("キャンセル");

    const s32 selection = this->dialog_callback(
        source.name,
        source.url,
        options,
        true
    );
    if (selection == 0 && this->layer_callback) {
        this->layer_callback(source.name, source.url);
    } else if (!source.preset && selection == 1) {
        this->RemoveSource(this->selected_index);
    }
}

void XyzTileTab::RemoveSource(const u32 index) {
    if (index >= this->sources.size() || this->sources[index].preset) return;
    auto &layout_elements = this->layout.GetElements();
    const auto &row = this->rows[index];
    const std::array<pu::ui::elm::Element::Ref, 4> row_elements = {
        row.background, row.marker, row.name, row.url
    };
    for (const auto &element : row_elements) {
        layout_elements.erase(std::remove(layout_elements.begin(), layout_elements.end(), element), layout_elements.end());
    }
    this->rows.erase(this->rows.begin() + index);
    this->sources.erase(this->sources.begin() + index);
    if (this->selected_index >= this->sources.size() && !this->sources.empty()) {
        this->selected_index = this->sources.size() - 1;
    }
    this->UpdateRows();
}

void XyzTileTab::UpdateRows() {
    using namespace pu::ui::elm;
    const s32 list_x = this->list_panel->GetX();
    const s32 list_y = this->list_panel->GetY();
    const s32 row_x = list_x + 20;
    const s32 row_width = this->list_panel->GetWidth() - 40;
    const u32 max_first = this->sources.size() > MaxVisibleRows ? this->sources.size() - MaxVisibleRows : 0;
    if (this->selected_index < this->first_visible_index) this->first_visible_index = this->selected_index;
    if (this->selected_index >= this->first_visible_index + MaxVisibleRows) {
        this->first_visible_index = this->selected_index - MaxVisibleRows + 1;
    }
    if (this->first_visible_index > max_first) this->first_visible_index = max_first;

    while (this->rows.size() < this->sources.size()) {
        const u32 index = this->rows.size();
        const s32 y = list_y + 100 + static_cast<s32>(index) * RowStep;
        Row row;
        row.background = Rectangle::New(row_x, y, row_width, RowHeight, PanelDark);
        row.marker = Rectangle::New(row_x, y, 5, RowHeight, Highlight);
        row.name = TextBlock::New(row_x + 22, y + 12, "");
        row.url = TextBlock::New(row_x + 22, y + 52, "");
        row.name->SetColor(White);
        row.url->SetColor(Muted);
        row.name->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
        row.url->SetFont(pu::ui::GetDefaultFont(pu::ui::DefaultFontSize::Small));
        row.name->SetClampWidth(row_width - 45);
        row.url->SetClampWidth(row_width - 45);
        for (const auto &element : { std::static_pointer_cast<Element>(row.background),
                                     std::static_pointer_cast<Element>(row.marker),
                                     std::static_pointer_cast<Element>(row.name),
                                     std::static_pointer_cast<Element>(row.url) }) {
            this->AddElement(element);
        }
        this->rows.push_back(row);
    }

    for (u32 i = 0; i < this->sources.size(); i++) {
        const u32 visible_slot = i >= this->first_visible_index ? i - this->first_visible_index : MaxVisibleRows;
        const bool row_visible = visible_slot < MaxVisibleRows;
        const s32 y = list_y + 100 + static_cast<s32>(visible_slot) * RowStep;
        auto &row = this->rows[i];
        row.background->SetY(y);
        row.marker->SetY(y);
        row.name->SetY(y + 12);
        row.url->SetY(y + 52);
        row.name->SetText(this->sources[i].name);
        row.url->SetText(this->sources[i].url);
        row.marker->SetVisible(this->visible && row_visible && i == this->selected_index);
        row.background->SetVisible(this->visible && row_visible);
        row.name->SetVisible(this->visible && row_visible);
        row.url->SetVisible(this->visible && row_visible);
    }
    this->empty_state->SetVisible(this->visible && this->sources.empty());
}
