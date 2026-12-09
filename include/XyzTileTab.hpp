#pragma once

#include <pu/Plutonium>
#include <switch.h>
#include <functional>
#include <string>
#include <vector>

class XyzTileTab {
public:
    using DialogCallback = std::function<s32(
        const std::string &, const std::string &, const std::vector<std::string> &, const bool
    )>;
    using LayerCallback = std::function<void(const std::string &, const std::string &)>;

    XyzTileTab(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    void SetVisible(const bool visible);
    void SetDialogCallback(DialogCallback callback);
    void SetLayerCallback(LayerCallback callback);
    bool HandleInput(const u64 buttons_down, const u64 buttons_held, const pu::ui::TouchPoint touch);

private:
    struct Source {
        std::string name;
        std::string url;
        bool preset;
    };

    struct Row {
        pu::ui::elm::Rectangle::Ref background;
        pu::ui::elm::Rectangle::Ref marker;
        pu::ui::elm::TextBlock::Ref name;
        pu::ui::elm::TextBlock::Ref url;
    };

    void OpenUrlKeyboard();
    void OpenTitleKeyboard();
    void OpenKeyboard(const std::string &header, std::string &value, pu::ui::elm::TextBlock::Ref display, const std::string &placeholder);
    void AddCustomSource();
    void OpenSelectedSourceDialog();
    void RemoveSource(const u32 index);
    void UpdateRows();
    void UpdateFocusVisuals();
    void AddElement(pu::ui::elm::Element::Ref element);

    pu::ui::Layout &layout;
    bool visible = true;
    bool touch_was_down = false;
    u32 selected_index = 0;
    u32 first_visible_index = 0;
    u32 focused_control = 0;
    std::string input_title;
    std::string input_url;
    DialogCallback dialog_callback;
    LayerCallback layer_callback;
    std::vector<Source> sources;
    std::vector<Row> rows;
    std::vector<pu::ui::elm::Element::Ref> static_elements;
    pu::ui::elm::Rectangle::Ref list_panel;
    pu::ui::elm::TextBlock::Ref title_value;
    pu::ui::elm::TextBlock::Ref url_value;
    pu::ui::elm::TextBlock::Ref empty_state;
    pu::ui::elm::Rectangle::Ref title_field;
    pu::ui::elm::Rectangle::Ref url_field;
    pu::ui::elm::Rectangle::Ref add_button;
};
