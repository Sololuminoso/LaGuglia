#include "game2d.hpp"

#if defined(XBOX_BACKEND_UWP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>

using namespace winrt;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::UI::Core;

struct XboxAppView : implements<XboxAppView, IFrameworkView> {
    void Initialize(CoreApplicationView const&) {}
    void SetWindow(CoreWindow const& window) {
        window.Activate();
    }
    void Load(hstring const&) {}
    void Run() {
        Game2D game;
        game.run();
    }
    void Uninitialize() {}
};

struct XboxAppViewSource : implements<XboxAppViewSource, IFrameworkViewSource> {
    IFrameworkView CreateView() {
        return make<XboxAppView>();
    }
};

int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    init_apartment();
    CoreApplication::Run(make<XboxAppViewSource>());
    return 0;
}

#else

#if defined(XBOX_BACKEND_SDL2)
#include <SDL.h>
#endif

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    Game2D game;
    game.run();
    return 0;
}

#endif
