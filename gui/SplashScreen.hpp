#pragma once

#include <pu/Plutonium>

class SplashScreen : public pu::ui::Layout {
public:
    SplashScreen();
    PU_SMART_CTOR(SplashScreen)

    void SetProgress(const u32 progress);

private:
    pu::ui::elm::Image::Ref logo;
    pu::ui::elm::Rectangle::Ref progress_fill;
    pu::ui::elm::TextBlock::Ref progress_text;
    pu::ui::elm::TextBlock::Ref status_text;
};
