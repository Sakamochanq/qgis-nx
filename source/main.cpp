#include <switch.h>
#include <pu/Plutonium>
#include <sys/stat.h>
#include "../gui/MainApplication.hpp"

int main(int argc, char* argv[]) {
    const bool mounted_sdmc = R_SUCCEEDED(fsdevMountSdmc());
    mkdir("sdmc:/switch", 0777);
    mkdir("sdmc:/switch/qgis-nx", 0777);
    mkdir("sdmc:/switch/qgis-nx/cache", 0777);
    mkdir("sdmc:/switch/qgis-nx/import", 0777);
    mkdir("sdmc:/switch/qgis-nx/extract", 0777);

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
    if (mounted_sdmc) fsdevUnmountDevice("sdmc");
    return 0;
}
