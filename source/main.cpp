#include <switch.h>
#include <pu/Plutonium>
#include "../gui/MainApplication.hpp"

int main(int argc, char* argv[]) {
    auto renderer_opts = pu::ui::render::RendererInitOptions(
        SDL_INIT_EVERYTHING,
        pu::ui::render::RendererHardwareFlags
    );

    renderer_opts.SetPlServiceType(PlServiceType_User);
    renderer_opts.AddDefaultAllSharedFonts();
    renderer_opts.init_romfs = true;
    renderer_opts.init_img = true;
    renderer_opts.sdl_img_flags = IMG_INIT_PNG;
    renderer_opts.AddInputNpadStyleTag(HidNpadStyleSet_NpadStandard);
    renderer_opts.AddInputNpadIdType(HidNpadIdType_Handheld);
    renderer_opts.AddInputNpadIdType(HidNpadIdType_No1);

    auto renderer = pu::ui::render::Renderer::New(renderer_opts);
    auto app = MainApplication::New(renderer);
    app->Load();
    app->Show();
    app->Shutdown();
    return 0;
}
