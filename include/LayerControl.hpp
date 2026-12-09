#pragma once

#include <pu/Plutonium>
#include <functional>
#include <string>
#include <vector>

class LayerControl {
public:
    struct LayerInfo {
        std::string name;
        std::string url;
        bool visible;
    };
    using DialogCallback = std::function<s32(
        const std::string &, const std::string &, const std::vector<std::string> &, const bool
    )>;

    LayerControl(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    void SetVisible(const bool visible);
    void SetFocused(const bool focused);
    void AddLayer(const std::string &name, const std::string &url, const bool visible = true);
    void ClearLayers();
    void HandleInput(const u64 buttons_down, const pu::ui::TouchPoint touch, DialogCallback dialog);
    void SetChangedCallback(std::function<void()> callback);
    const std::vector<LayerInfo> &GetLayers() const;

private:
    struct Row {
        pu::ui::elm::Rectangle::Ref background;
        pu::ui::elm::Rectangle::Ref marker;
        pu::ui::elm::TextBlock::Ref title;
    };

    void UpdateRows();
    void OpenSelectedDialog(DialogCallback dialog);
    void NotifyChanged();

    pu::ui::Layout &layout;
    s32 x = 0;
    s32 y = 0;
    bool visible = true;
    bool focused = false;
    bool touch_was_down = false;
    u32 selected_index = 0;
    u32 first_visible_index = 0;
    std::function<void()> changed_callback;
    std::vector<pu::ui::elm::Element::Ref> elements;
    std::vector<LayerInfo> layers;
    std::vector<Row> rows;
    pu::ui::elm::TextBlock::Ref empty_state;
    pu::ui::elm::Rectangle::Ref scrollbar_track;
    pu::ui::elm::Rectangle::Ref scrollbar_thumb;
};
