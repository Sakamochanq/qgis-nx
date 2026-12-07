#pragma once

#include <pu/Plutonium>
#include <vector>

class LayerControl {
public:
    LayerControl(pu::ui::Layout &layout, const s32 x, const s32 y, const s32 width, const s32 height);
    void SetVisible(const bool visible);

private:
    std::vector<pu::ui::elm::Element::Ref> elements;
};
