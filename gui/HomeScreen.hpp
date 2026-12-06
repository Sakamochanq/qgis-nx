#pragma once

#include <pu/Plutonium>
#include <array>

class HomeScreen : public pu::ui::Layout {
public:
    HomeScreen();
    PU_SMART_CTOR(HomeScreen)

private:
    void MoveFocus(const s32 offset);
    void ActivateTab(const u32 index);
    void UpdateTabVisuals();

    u32 focused_tab = 0;
    std::array<pu::ui::elm::TextBlock::Ref, 6> tab_labels;
    std::array<pu::ui::elm::TextBlock::Ref, 9> help_text;
    pu::ui::elm::Rectangle::Ref focus_bar;
    pu::ui::elm::TextBlock::Ref active_number;
};
