#include "game2d.hpp"

#if defined(XBOX_BACKEND_UWP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <memory>
#include <windows.h>
#include <unknwn.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.UI.Core.h>

using namespace winrt;
using namespace Windows::ApplicationModel::Core;
using namespace Windows::ApplicationModel::Activation;
using namespace Windows::UI::Core;

struct XboxAppView : implements<XboxAppView, IFrameworkView> {
    void Initialize(CoreApplicationView const& applicationView) {
        applicationView.Activated({ this, &XboxAppView::OnActivated });
    }

    void SetWindow(CoreWindow const&) {}

    void Load(hstring const&) {}

    void Run() {
        CoreWindow window = CoreWindow::GetForCurrentThread();
        if (window) {
            window.Activate();
        }
        std::unique_ptr<Game2D> game(new Game2D());
        game->run();
    }

    void Uninitialize() {}

private:
    void OnActivated(CoreApplicationView const&, IActivatedEventArgs const&) {
        CoreWindow window = CoreWindow::GetForCurrentThread();
        if (window) {
            window.Activate();
        }
    }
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
    Game2D* game = new Game2D();
    game->run();
    delete game;
    return 0;
}

#endif
