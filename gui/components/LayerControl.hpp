#pragma once

#include <pu/Plutonium>
#include <vector>
#include <string>

class LayerControl {
public:
    struct LayerInfo {
        std::string name;
        std::string url;
        bool visible;
    };

    LayerControl(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    void SetVisible(const bool visible);
    void AddLayer(const std::string &name, const std::string &url);
    const std::vector<LayerInfo> &GetLayers() const;

private:
    pu::ui::Layout &layout;
    std::vector<pu::ui::elm::Element::Ref> elements;
    std::vector<LayerInfo> layers;
    pu::ui::elm::TextBlock::Ref empty_state;
    s32 x = 0;
    s32 y = 0;
};
