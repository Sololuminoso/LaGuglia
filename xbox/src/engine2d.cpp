#include "engine2d.hpp"
#include "sprites.hpp"
#include <cmath>
#include <cstdlib>
#include <cstring>

#if defined(XBOX_BACKEND_UWP)
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Windows.Graphics.Display.h>
#include <winrt/Windows.Gaming.Input.h>
#elif defined(XBOX_BACKEND_SDL2)
#include <SDL.h>
#endif

namespace {

Engine2D* g_engineInstance = NULL;

unsigned char decodeNextChar(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        ++i;
        return c;
    }
    if ((c == 0xC3) && (i + 1 < s.size())) {
        unsigned char c2 = static_cast<unsigned char>(s[i + 1]);
        i += 2;
        return static_cast<unsigned char>(c2 + 0x40);
    }
    if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
        i += 2;
        return '?';
    }
    if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
        i += 3;
        return '?';
    }
    ++i;
    return '?';
}

unsigned int lerpColor(unsigned int c1, unsigned int c2, int num, int den) {
    if (den <= 0) return c1;
    int r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF, b1 = c1 & 0xFF;
    int r2 = (c2 >> 16) & 0xFF, g2 = (c2 >> 8) & 0xFF, b2 = c2 & 0xFF;
    int r = r1 + ((r2 - r1) * num) / den;
    int g = g1 + ((g2 - g1) * num) / den;
    int b = b1 + ((b2 - b1) * num) / den;
    return 0xFF000000u | (static_cast<unsigned int>(r) << 16) |
           (static_cast<unsigned int>(g) << 8) | static_cast<unsigned int>(b);
}

// ============================================================
// BACKEND 1: XBOX ONE / SERIES X|S UWP (Direct3D 11 + Windows.Gaming.Input)
// ============================================================
#if defined(XBOX_BACKEND_UWP)

using Microsoft::WRL::ComPtr;
using namespace winrt::Windows::UI::Core;
using namespace winrt::Windows::UI::ViewManagement;
using namespace winrt::Windows::Gaming::Input;

struct UwpD3DState {
    ComPtr<ID3D11Device1> device;
    ComPtr<ID3D11DeviceContext1> context;
    ComPtr<IDXGISwapChain1> swapChain;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11Texture2D> fbTex;
    ComPtr<ID3D11ShaderResourceView> fbSrv;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11SamplerState> sampler;
    int backbufW;
    int backbufH;
    bool initialized;

    UwpD3DState() : backbufW(1920), backbufH(1080), initialized(false) {}
};

UwpD3DState g_uwp;

const char* g_hlslQuad =
    "Texture2D tex0 : register(t0);\n"
    "SamplerState samp0 : register(s0);\n"
    "struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };\n"
    "VSOut VSMain(uint id : SV_VertexID) {\n"
    "    VSOut o;\n"
    "    o.uv = float2((id << 1) & 2, id & 2);\n"
    "    o.pos = float4(o.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);\n"
    "    return o;\n"
    "}\n"
    "float4 PSMain(VSOut i) : SV_TARGET {\n"
    "    return float4(tex0.Sample(samp0, i.uv).rgb, 1.0);\n"
    "}\n";

bool createUwpRenderTarget() {
    g_uwp.rtv.Reset();
    ComPtr<ID3D11Texture2D> backBuffer;
    if (FAILED(g_uwp.swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)))) return false;
    D3D11_TEXTURE2D_DESC desc = {};
    backBuffer->GetDesc(&desc);
    g_uwp.backbufW = static_cast<int>(desc.Width);
    g_uwp.backbufH = static_cast<int>(desc.Height);
    return SUCCEEDED(g_uwp.device->CreateRenderTargetView(backBuffer.Get(), nullptr, &g_uwp.rtv));
}

bool initUwpD3D() {
    CoreWindow window = CoreWindow::GetForCurrentThread();
    if (!window) return false;

    // Rimuove i bordi overscan TV di Xbox e disattiva il puntatore mouse virtuale
    try {
        ApplicationView::GetForCurrentView().SetDesiredBoundsMode(ApplicationViewBoundsMode::UseCoreWindow);
        window.PointerCursor(nullptr);
    } catch (...) {}

    // Intercetta il tasto B su Xbox evitando che sospenda l'app tornando alla Dashboard
    try {
        SystemNavigationManager::GetForCurrentView().BackRequested(
            [](winrt::Windows::Foundation::IInspectable const&, BackRequestedEventArgs const& args) {
                args.Handled(true);
            });
    } catch (...) {}

    UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0
    };
    ComPtr<ID3D11Device> baseDev;
    ComPtr<ID3D11DeviceContext> baseCtx;
    D3D_FEATURE_LEVEL actualLevel;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
                                 levels, 4, D3D11_SDK_VERSION, &baseDev, &actualLevel, &baseCtx))) {
        return false;
    }
    baseDev.As(&g_uwp.device);
    baseCtx.As(&g_uwp.context);

    ComPtr<IDXGIDevice1> dxgiDev;
    g_uwp.device.As(&dxgiDev);
    dxgiDev->SetMaximumFrameLatency(1);

    ComPtr<IDXGIAdapter> adapter;
    dxgiDev->GetAdapter(&adapter);
    ComPtr<IDXGIFactory2> factory;
    adapter->GetParent(IID_PPV_ARGS(&factory));

    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = 0;
    sd.Height = 0;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.Scaling = DXGI_SCALING_STRETCH;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;

    if (FAILED(factory->CreateSwapChainForCoreWindow(
            g_uwp.device.Get(),
            reinterpret_cast<IUnknown*>(winrt::get_abi(window)),
            &sd, nullptr, &g_uwp.swapChain))) {
        return false;
    }

    if (!createUwpRenderTarget()) return false;

    D3D11_TEXTURE2D_DESC td = {};
    td.Width = Engine2D::VW;
    td.Height = Engine2D::VH;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(g_uwp.device->CreateTexture2D(&td, nullptr, &g_uwp.fbTex))) return false;
    if (FAILED(g_uwp.device->CreateShaderResourceView(g_uwp.fbTex.Get(), nullptr, &g_uwp.fbSrv))) return false;

    ComPtr<ID3DBlob> vsBlob, psBlob, errBlob;
    if (FAILED(D3DCompile(g_hlslQuad, std::strlen(g_hlslQuad), nullptr, nullptr, nullptr,
                          "VSMain", "vs_4_0", 0, 0, &vsBlob, &errBlob))) return false;
    if (FAILED(D3DCompile(g_hlslQuad, std::strlen(g_hlslQuad), nullptr, nullptr, nullptr,
                          "PSMain", "ps_4_0", 0, 0, &psBlob, &errBlob))) return false;

    g_uwp.device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &g_uwp.vs);
    g_uwp.device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &g_uwp.ps);

    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    g_uwp.device->CreateSamplerState(&sampDesc, &g_uwp.sampler);

    g_uwp.initialized = true;
    return true;
}

// ============================================================
// BACKEND 2: SDL2 / EMSCRIPTEN (XBOX EDGE BROWSER & CROSS-PLATFORM)
// ============================================================
#elif defined(XBOX_BACKEND_SDL2)

SDL_Window* g_sdlWin = NULL;
SDL_Renderer* g_sdlRen = NULL;
SDL_Texture* g_sdlTex = NULL;
SDL_GameController* g_sdlPad = NULL;

int mapSdlKeyToVk(SDL_Keycode sym) {
    if (sym >= SDLK_a && sym <= SDLK_z) return 'A' + static_cast<int>(sym - SDLK_a);
    if (sym >= SDLK_0 && sym <= SDLK_9) return '0' + static_cast<int>(sym - SDLK_0);
    switch (sym) {
        case SDLK_RETURN:
        case SDLK_KP_ENTER: return VK_RETURN;
        case SDLK_ESCAPE:   return VK_ESCAPE;
        case SDLK_SPACE:    return VK_SPACE;
        case SDLK_TAB:      return VK_TAB;
        case SDLK_UP:       return VK_UP;
        case SDLK_DOWN:     return VK_DOWN;
        case SDLK_LEFT:     return VK_LEFT;
        case SDLK_RIGHT:    return VK_RIGHT;
        case SDLK_F11:      return VK_F11;
        default:            return -1;
    }
}

// ============================================================
// BACKEND 3: WIN32 DESKTOP + DYNAMIC XINPUT (ZERO SDK DEPENDENCY)
// ============================================================
#elif defined(_WIN32)

struct DynXInputGamepad {
    unsigned short wButtons;
    unsigned char  bLeftTrigger;
    unsigned char  bRightTrigger;
    short          sThumbLX;
    short          sThumbLY;
    short          sThumbRX;
    short          sThumbRY;
};

struct DynXInputState {
    unsigned long    dwPacketNumber;
    DynXInputGamepad Gamepad;
};

struct DynXInputVibration {
    unsigned short wLeftMotorSpeed;
    unsigned short wRightMotorSpeed;
};

typedef unsigned long (WINAPI *PFN_XInputGetState)(unsigned long, DynXInputState*);
typedef unsigned long (WINAPI *PFN_XInputSetState)(unsigned long, DynXInputVibration*);

HMODULE g_xinputDll = NULL;
PFN_XInputGetState g_pfnXInputGetState = NULL;
PFN_XInputSetState g_pfnXInputSetState = NULL;
bool g_xinputTriedLoad = false;
int g_activePadIndex = 0;

const unsigned short XI_DPAD_UP        = 0x0001;
const unsigned short XI_DPAD_DOWN      = 0x0002;
const unsigned short XI_DPAD_LEFT      = 0x0004;
const unsigned short XI_DPAD_RIGHT     = 0x0008;
const unsigned short XI_START          = 0x0010;
const unsigned short XI_BACK           = 0x0020;
const unsigned short XI_LEFT_SHOULDER  = 0x0100;
const unsigned short XI_RIGHT_SHOULDER = 0x0200;
const unsigned short XI_A              = 0x1000;
const unsigned short XI_B              = 0x2000;
const unsigned short XI_X              = 0x4000;
const unsigned short XI_Y              = 0x8000;

void loadXInputOnce() {
    if (g_xinputTriedLoad) return;
    g_xinputTriedLoad = true;
    const char* dlls[3] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    for (int i = 0; i < 3; ++i) {
        g_xinputDll = LoadLibraryA(dlls[i]);
        if (g_xinputDll) {
            g_pfnXInputGetState = reinterpret_cast<PFN_XInputGetState>(
                reinterpret_cast<void*>(GetProcAddress(g_xinputDll, "XInputGetState")));
            g_pfnXInputSetState = reinterpret_cast<PFN_XInputSetState>(
                reinterpret_cast<void*>(GetProcAddress(g_xinputDll, "XInputSetState")));
            if (g_pfnXInputGetState) break;
            FreeLibrary(g_xinputDll);
            g_xinputDll = NULL;
        }
    }
}

void setWin32Rumble(float left, float right) {
    if (!g_pfnXInputSetState) return;
    if (left < 0.0f) left = 0.0f;
    if (left > 1.0f) left = 1.0f;
    if (right < 0.0f) right = 0.0f;
    if (right > 1.0f) right = 1.0f;
    DynXInputVibration vib;
    vib.wLeftMotorSpeed = static_cast<unsigned short>(left * 65535.0f);
    vib.wRightMotorSpeed = static_cast<unsigned short>(right * 65535.0f);
    g_pfnXInputSetState(static_cast<unsigned long>(g_activePadIndex), &vib);
}

#endif

} // namespace

Engine2D::Engine2D()
    : mouseX(0),
      mouseY(0),
      mouseLeftClicked(false),
      mouseRightClicked(false),
      running(false),
      shakeMag(0),
      elapsedTime(0.0f),
      clientW(VW * 2),
      clientH(VH * 2),
      padConnected(false),
      padMode(true),
      rumbleLeft(0.0f),
      rumbleRight(0.0f),
      rumbleTimer(0.0f),
      padScanCooldown(0) {
    std::memset(framebuffer, 0, sizeof(framebuffer));
    std::memset(keysDown, 0, sizeof(keysDown));
    std::memset(keysJustPressed, 0, sizeof(keysJustPressed));
    std::memset(padDown, 0, sizeof(padDown));
    std::memset(padJustPressed, 0, sizeof(padJustPressed));
    std::memset(padHoldTimer, 0, sizeof(padHoldTimer));
#if defined(_WIN32) && !defined(XBOX_BACKEND_UWP) && !defined(XBOX_BACKEND_SDL2)
    hwnd = NULL;
    hdc = NULL;
    isFullscreen = false;
    windowedStyle = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    std::memset(&windowedRect, 0, sizeof(windowedRect));
    viewX = 0;
    viewY = 0;
    viewW = VW * 2;
    viewH = VH * 2;
    std::memset(&bmi, 0, sizeof(bmi));
#endif
}

Engine2D::~Engine2D() {
    shutdown();
}

#if defined(_WIN32) && !defined(XBOX_BACKEND_UWP) && !defined(XBOX_BACKEND_SDL2)
void Engine2D::recalcViewport() {
    if (clientW < 1) clientW = 1;
    if (clientH < 1) clientH = 1;
    // Mantiene aspect ratio 16:10 (640x400) anche su TV/Monitor 16:9 a schermo intero
    int targetW = clientW;
    int targetH = (clientW * VH) / VW;
    if (targetH > clientH) {
        targetH = clientH;
        targetW = (clientH * VW) / VH;
    }
    viewW = (targetW < 1) ? 1 : targetW;
    viewH = (targetH < 1) ? 1 : targetH;
    viewX = (clientW - viewW) / 2;
    viewY = (clientH - viewH) / 2;
}

void Engine2D::toggleFullscreen() {
    if (!hwnd) return;
    if (!isFullscreen) {
        GetWindowRect(hwnd, &windowedRect);
        windowedStyle = static_cast<DWORD>(GetWindowLongA(hwnd, GWL_STYLE));
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        SetWindowLongA(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(hwnd, HWND_TOP, 0, 0, sw, sh, SWP_FRAMECHANGED);
        isFullscreen = true;
    } else {
        SetWindowLongA(hwnd, GWL_STYLE, windowedStyle);
        SetWindowPos(hwnd, NULL,
                     windowedRect.left, windowedRect.top,
                     windowedRect.right - windowedRect.left,
                     windowedRect.bottom - windowedRect.top,
                     SWP_NOZORDER | SWP_FRAMECHANGED);
        isFullscreen = false;
    }
}

LRESULT CALLBACK Engine2D::wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    Engine2D* eng = g_engineInstance;
    switch (msg) {
        case WM_CLOSE:
        case WM_DESTROY:
            if (eng) eng->running = false;
            PostQuitMessage(0);
            return 0;
        case WM_SIZE:
            if (eng) {
                eng->clientW = LOWORD(lp);
                eng->clientH = HIWORD(lp);
                eng->recalcViewport();
            }
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_KEYDOWN:
            if (eng && wp < 256) {
                if (!(lp & 0x40000000)) {
                    eng->keysJustPressed[wp] = true;
                    if (wp == VK_F11) {
                        eng->toggleFullscreen();
                    }
                    if (wp == VK_LEFT || wp == VK_RIGHT || wp == VK_UP || wp == VK_DOWN ||
                        wp == VK_RETURN || wp == VK_ESCAPE) {
                        eng->padMode = true;
                    }
                }
                eng->keysDown[wp] = true;
            }
            return 0;
        case WM_KEYUP:
            if (eng && wp < 256) {
                eng->keysDown[wp] = false;
            }
            return 0;
        case WM_MOUSEMOVE:
            if (eng) {
                int oldX = eng->mouseX, oldY = eng->mouseY;
                eng->updateMouseCoords(lp);
                if (eng->mouseX != oldX || eng->mouseY != oldY) {
                    eng->padMode = false;
                }
            }
            return 0;
        case WM_LBUTTONDOWN:
            if (eng) {
                eng->updateMouseCoords(lp);
                eng->mouseLeftClicked = true;
                eng->padMode = false;
            }
            return 0;
        case WM_RBUTTONDOWN:
            if (eng) {
                eng->updateMouseCoords(lp);
                eng->mouseRightClicked = true;
                eng->padMode = false;
            }
            return 0;
    }
    return DefWindowProcA(h, msg, wp, lp);
}

void Engine2D::updateMouseCoords(LPARAM lp) {
    int sx = static_cast<short>(LOWORD(lp)) - viewX;
    int sy = static_cast<short>(HIWORD(lp)) - viewY;
    mouseX = (sx * VW) / (viewW > 0 ? viewW : 1);
    mouseY = (sy * VH) / (viewH > 0 ? viewH : 1);
    if (mouseX < 0) mouseX = 0;
    if (mouseX >= VW) mouseX = VW - 1;
    if (mouseY < 0) mouseY = 0;
    if (mouseY >= VH) mouseY = VH - 1;
}
#else
void Engine2D::toggleFullscreen() {
#if defined(XBOX_BACKEND_SDL2)
    if (!g_sdlWin) return;
    Uint32 flags = SDL_GetWindowFlags(g_sdlWin);
    bool fs = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    SDL_SetWindowFullscreen(g_sdlWin, fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
#endif
}
#endif

bool Engine2D::init(const std::string& title) {
    g_engineInstance = this;

#if defined(XBOX_BACKEND_UWP)
    (void)title;
    if (!initUwpD3D()) return false;
    padMode = true;
    running = true;
    return true;

#elif defined(XBOX_BACKEND_SDL2)
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) {
        return false;
    }
    g_sdlWin = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        VW * 2, VH * 2,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );
    if (!g_sdlWin) return false;
    g_sdlRen = SDL_CreateRenderer(g_sdlWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_sdlRen) g_sdlRen = SDL_CreateRenderer(g_sdlWin, -1, SDL_RENDERER_SOFTWARE);
    if (!g_sdlRen) return false;
    SDL_RenderSetLogicalSize(g_sdlRen, VW, VH);
    g_sdlTex = SDL_CreateTexture(g_sdlRen, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, VW, VH);
    if (!g_sdlTex) return false;

    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            g_sdlPad = SDL_GameControllerOpen(i);
            if (g_sdlPad) {
                padConnected = true;
                break;
            }
        }
    }
    padMode = true;
    running = true;
    return true;

#elif defined(_WIN32)
    loadXInputOnce();
    HINSTANCE hInst = GetModuleHandleA(NULL);

    WNDCLASSA wc;
    std::memset(&wc, 0, sizeof(wc));
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.lpszClassName = "LaGugliaXboxEditionWndClass";
    RegisterClassA(&wc);

    RECT workArea = {0, 0, 1280, 800};
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &workArea, 0);
    int maxW = workArea.right - workArea.left - 40;
    int maxH = workArea.bottom - workArea.top - 60;

    clientW = VW * 2;
    clientH = VH * 2;
    if (clientW > maxW || clientH > maxH) {
        clientW = (VW * 3) / 2;
        clientH = (VH * 3) / 2;
    }
    recalcViewport();

    RECT rc = {0, 0, clientW, clientH};
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    AdjustWindowRect(&rc, style, FALSE);

    hwnd = CreateWindowExA(
        0,
        "LaGugliaXboxEditionWndClass",
        title.c_str(),
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        NULL, NULL, hInst, NULL
    );
    if (!hwnd) return false;

    hdc = GetDC(hwnd);

    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = VW;
    bmi.bmiHeader.biHeight = -VH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    padMode = true;
    running = true;
    return true;
#else
    (void)title;
    return false;
#endif
}

void Engine2D::shutdown() {
    setRumble(0.0f, 0.0f, 0.0f);

#if defined(XBOX_BACKEND_UWP)
    g_uwp = UwpD3DState();

#elif defined(XBOX_BACKEND_SDL2)
    if (g_sdlPad) {
        SDL_GameControllerClose(g_sdlPad);
        g_sdlPad = NULL;
    }
    if (g_sdlTex) {
        SDL_DestroyTexture(g_sdlTex);
        g_sdlTex = NULL;
    }
    if (g_sdlRen) {
        SDL_DestroyRenderer(g_sdlRen);
        g_sdlRen = NULL;
    }
    if (g_sdlWin) {
        SDL_DestroyWindow(g_sdlWin);
        g_sdlWin = NULL;
    }
    SDL_Quit();

#elif defined(_WIN32)
    setWin32Rumble(0.0f, 0.0f);
    if (hwnd && hdc) {
        ReleaseDC(hwnd, hdc);
        hdc = NULL;
    }
    if (hwnd) {
        DestroyWindow(hwnd);
        hwnd = NULL;
    }
#endif
    g_engineInstance = NULL;
}

void Engine2D::applyPadRawState(const bool rawState[PAD_COUNT], float dt) {
    for (int b = 0; b < PAD_COUNT; ++b) {
        bool wasDown = padDown[b];
        bool nowDown = rawState[b];
        padDown[b] = nowDown;

        if (nowDown && !wasDown) {
            padJustPressed[b] = true;
            padHoldTimer[b] = 0.0f;
            padMode = true;
        } else if (nowDown && wasDown) {
            // Auto-repeat fluido solo per croce direzionale / levetta sinistra
            if (b == PAD_UP || b == PAD_DOWN || b == PAD_LEFT || b == PAD_RIGHT) {
                padHoldTimer[b] += dt;
                if (padHoldTimer[b] >= 0.28f) {
                    padHoldTimer[b] -= 0.13f;
                    padJustPressed[b] = true;
                    padMode = true;
                }
            }
        } else {
            padHoldTimer[b] = 0.0f;
        }
    }
}

void Engine2D::updateRumbleTimer(float dt) {
    if (rumbleTimer > 0.0f) {
        rumbleTimer -= dt;
        if (rumbleTimer <= 0.0f) {
            rumbleTimer = 0.0f;
            rumbleLeft = 0.0f;
            rumbleRight = 0.0f;
#if defined(XBOX_BACKEND_UWP)
            try {
                auto pads = winrt::Windows::Gaming::Input::Gamepad::Gamepads();
                if (pads.Size() > 0) {
                    winrt::Windows::Gaming::Input::GamepadVibration v = {};
                    pads.GetAt(0).Vibration(v);
                }
            } catch (...) {}
#elif defined(XBOX_BACKEND_SDL2)
            if (g_sdlPad) SDL_GameControllerRumble(g_sdlPad, 0, 0, 0);
#elif defined(_WIN32)
            setWin32Rumble(0.0f, 0.0f);
#endif
        }
    }
}

void Engine2D::setRumble(float leftMotor, float rightMotor, float durationSec) {
    if (leftMotor < 0.0f) leftMotor = 0.0f;
    if (leftMotor > 1.0f) leftMotor = 1.0f;
    if (rightMotor < 0.0f) rightMotor = 0.0f;
    if (rightMotor > 1.0f) rightMotor = 1.0f;
    rumbleLeft = leftMotor;
    rumbleRight = rightMotor;
    rumbleTimer = durationSec;

#if defined(XBOX_BACKEND_UWP)
    try {
        auto pads = winrt::Windows::Gaming::Input::Gamepad::Gamepads();
        if (pads.Size() > 0) {
            winrt::Windows::Gaming::Input::GamepadVibration v = {};
            v.LeftMotor = leftMotor;
            v.RightMotor = rightMotor;
            pads.GetAt(0).Vibration(v);
        }
    } catch (...) {}
#elif defined(XBOX_BACKEND_SDL2)
    if (g_sdlPad && durationSec > 0.0f) {
        Uint16 lo = static_cast<Uint16>(leftMotor * 65535.0f);
        Uint16 hi = static_cast<Uint16>(rightMotor * 65535.0f);
        Uint32 ms = static_cast<Uint32>(durationSec * 1000.0f);
        SDL_GameControllerRumble(g_sdlPad, lo, hi, ms);
    }
#elif defined(_WIN32)
    if (padConnected) {
        setWin32Rumble(leftMotor, rightMotor);
    }
#endif
}

bool Engine2D::processEvents() {
    std::memset(keysJustPressed, 0, sizeof(keysJustPressed));
    std::memset(padJustPressed, 0, sizeof(padJustPressed));
    mouseLeftClicked = false;
    mouseRightClicked = false;
    const float dt = 0.016f;
    bool rawPad[PAD_COUNT];
    std::memset(rawPad, 0, sizeof(rawPad));

#if defined(XBOX_BACKEND_UWP)
    try {
        auto window = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread();
        if (window) {
            window.Dispatcher().ProcessEvents(
                winrt::Windows::UI::Core::CoreProcessEventsOption::ProcessAllIfPresent);
        }
        auto pads = winrt::Windows::Gaming::Input::Gamepad::Gamepads();
        padConnected = (pads.Size() > 0);
        if (padConnected) {
            auto reading = pads.GetAt(0).GetCurrentReading();
            using winrt::Windows::Gaming::Input::GamepadButtons;
            auto b = reading.Buttons;
            rawPad[PAD_A]     = ((b & GamepadButtons::A) != GamepadButtons::None);
            rawPad[PAD_B]     = ((b & GamepadButtons::B) != GamepadButtons::None);
            rawPad[PAD_X]     = ((b & GamepadButtons::X) != GamepadButtons::None);
            rawPad[PAD_Y]     = ((b & GamepadButtons::Y) != GamepadButtons::None);
            rawPad[PAD_LB]    = ((b & GamepadButtons::LeftShoulder) != GamepadButtons::None);
            rawPad[PAD_RB]    = ((b & GamepadButtons::RightShoulder) != GamepadButtons::None);
            rawPad[PAD_VIEW]  = ((b & GamepadButtons::View) != GamepadButtons::None);
            rawPad[PAD_MENU]  = ((b & GamepadButtons::Menu) != GamepadButtons::None);
            rawPad[PAD_UP]    = ((b & GamepadButtons::DPadUp) != GamepadButtons::None)    || (reading.LeftThumbstickY >  0.48);
            rawPad[PAD_DOWN]  = ((b & GamepadButtons::DPadDown) != GamepadButtons::None)  || (reading.LeftThumbstickY < -0.48);
            rawPad[PAD_LEFT]  = ((b & GamepadButtons::DPadLeft) != GamepadButtons::None)  || (reading.LeftThumbstickX < -0.48);
            rawPad[PAD_RIGHT] = ((b & GamepadButtons::DPadRight) != GamepadButtons::None) || (reading.LeftThumbstickX >  0.48);
        }
    } catch (...) {}

#elif defined(XBOX_BACKEND_SDL2)
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            running = false;
        } else if (ev.type == SDL_CONTROLLERDEVICEADDED) {
            if (!g_sdlPad && SDL_IsGameController(ev.cdevice.which)) {
                g_sdlPad = SDL_GameControllerOpen(ev.cdevice.which);
            }
        } else if (ev.type == SDL_CONTROLLERDEVICEREMOVED) {
            if (g_sdlPad && ev.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_sdlPad))) {
                SDL_GameControllerClose(g_sdlPad);
                g_sdlPad = NULL;
            }
        } else if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
            int vk = mapSdlKeyToVk(ev.key.keysym.sym);
            if (vk >= 0 && vk < 256) {
                keysJustPressed[vk] = true;
                keysDown[vk] = true;
                if (vk == VK_F11) toggleFullscreen();
            }
        } else if (ev.type == SDL_KEYUP) {
            int vk = mapSdlKeyToVk(ev.key.keysym.sym);
            if (vk >= 0 && vk < 256) keysDown[vk] = false;
        } else if (ev.type == SDL_MOUSEMOTION) {
            mouseX = ev.motion.x;
            mouseY = ev.motion.y;
            padMode = false;
        } else if (ev.type == SDL_MOUSEBUTTONDOWN) {
            mouseX = ev.button.x;
            mouseY = ev.button.y;
            if (ev.button.button == SDL_BUTTON_LEFT) mouseLeftClicked = true;
            if (ev.button.button == SDL_BUTTON_RIGHT) mouseRightClicked = true;
            padMode = false;
        }
    }
    padConnected = (g_sdlPad != NULL);
    if (g_sdlPad) {
        Sint16 lx = SDL_GameControllerGetAxis(g_sdlPad, SDL_CONTROLLER_AXIS_LEFTX);
        Sint16 ly = SDL_GameControllerGetAxis(g_sdlPad, SDL_CONTROLLER_AXIS_LEFTY);
        rawPad[PAD_A]     = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_A) != 0;
        rawPad[PAD_B]     = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_B) != 0;
        rawPad[PAD_X]     = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_X) != 0;
        rawPad[PAD_Y]     = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_Y) != 0;
        rawPad[PAD_LB]    = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
        rawPad[PAD_RB]    = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
        rawPad[PAD_VIEW]  = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_BACK) != 0;
        rawPad[PAD_MENU]  = SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_START) != 0;
        rawPad[PAD_UP]    = (SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0)    || (ly < -15500);
        rawPad[PAD_DOWN]  = (SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0)  || (ly >  15500);
        rawPad[PAD_LEFT]  = (SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0)  || (lx < -15500);
        rawPad[PAD_RIGHT] = (SDL_GameControllerGetButton(g_sdlPad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0) || (lx >  15500);
    }

#elif defined(_WIN32)
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            running = false;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    if (g_pfnXInputGetState) {
        DynXInputState st;
        std::memset(&st, 0, sizeof(st));
        bool ok = false;
        if (padConnected) {
            ok = (g_pfnXInputGetState(static_cast<unsigned long>(g_activePadIndex), &st) == 0);
            if (!ok) padConnected = false;
        } else {
            if (padScanCooldown <= 0) {
                for (int slot = 0; slot < 4; ++slot) {
                    if (g_pfnXInputGetState(static_cast<unsigned long>(slot), &st) == 0) {
                        g_activePadIndex = slot;
                        padConnected = true;
                        ok = true;
                        break;
                    }
                }
                padScanCooldown = 45; // Scansiona ogni ~0.75s quando nessun pad e' collegato
            } else {
                --padScanCooldown;
            }
        }

        if (ok) {
            unsigned short b = st.Gamepad.wButtons;
            short lx = st.Gamepad.sThumbLX;
            short ly = st.Gamepad.sThumbLY;
            rawPad[PAD_A]     = (b & XI_A) != 0;
            rawPad[PAD_B]     = (b & XI_B) != 0;
            rawPad[PAD_X]     = (b & XI_X) != 0;
            rawPad[PAD_Y]     = (b & XI_Y) != 0;
            rawPad[PAD_LB]    = (b & XI_LEFT_SHOULDER) != 0;
            rawPad[PAD_RB]    = (b & XI_RIGHT_SHOULDER) != 0;
            rawPad[PAD_VIEW]  = (b & XI_BACK) != 0;
            rawPad[PAD_MENU]  = (b & XI_START) != 0;
            rawPad[PAD_UP]    = ((b & XI_DPAD_UP) != 0)    || (ly >  15500);
            rawPad[PAD_DOWN]  = ((b & XI_DPAD_DOWN) != 0)  || (ly < -15500);
            rawPad[PAD_LEFT]  = ((b & XI_DPAD_LEFT) != 0)  || (lx < -15500);
            rawPad[PAD_RIGHT] = ((b & XI_DPAD_RIGHT) != 0) || (lx >  15500);
        }
    }
#endif

    applyPadRawState(rawPad, dt);
    updateRumbleTimer(dt);
    return running;
}

void Engine2D::present() {
    int ox = 0;
    int oy = 0;
    if (shakeMag > 0) {
        ox = (std::rand() % (shakeMag * 2 + 1)) - shakeMag;
        oy = (std::rand() % (shakeMag * 2 + 1)) - shakeMag;
        --shakeMag;
    }

#if defined(XBOX_BACKEND_UWP)
    if (!g_uwp.initialized) return;

    // Controlla eventuale cambio risoluzione TV (1080p / 4K)
    try {
        auto window = winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread();
        if (window) {
            auto bounds = window.Bounds();
            auto disp = winrt::Windows::Graphics::Display::DisplayInformation::GetForCurrentView();
            float dpi = disp.LogicalDpi();
            int w = static_cast<int>((bounds.Width * dpi) / 96.0f + 0.5f);
            int h = static_cast<int>((bounds.Height * dpi) / 96.0f + 0.5f);
            if (w > 0 && h > 0 && (w != g_uwp.backbufW || h != g_uwp.backbufH)) {
                g_uwp.rtv.Reset();
                g_uwp.swapChain->ResizeBuffers(2, static_cast<UINT>(w), static_cast<UINT>(h),
                                               DXGI_FORMAT_B8G8R8A8_UNORM, 0);
                createUwpRenderTarget();
            }
        }
    } catch (...) {}

    g_uwp.context->UpdateSubresource(g_uwp.fbTex.Get(), 0, nullptr, framebuffer, VW * 4, 0);

    const float clearBlack[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    ID3D11RenderTargetView* rtv = g_uwp.rtv.Get();
    g_uwp.context->OMSetRenderTargets(1, &rtv, nullptr);
    g_uwp.context->ClearRenderTargetView(rtv, clearBlack);

    int targetW = g_uwp.backbufW;
    int targetH = (g_uwp.backbufW * VH) / VW;
    if (targetH > g_uwp.backbufH) {
        targetH = g_uwp.backbufH;
        targetW = (g_uwp.backbufH * VW) / VH;
    }
    D3D11_VIEWPORT vp = {};
    vp.TopLeftX = static_cast<float>((g_uwp.backbufW - targetW) / 2 + ox * 2);
    vp.TopLeftY = static_cast<float>((g_uwp.backbufH - targetH) / 2 + oy * 2);
    vp.Width = static_cast<float>(targetW);
    vp.Height = static_cast<float>(targetH);
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    g_uwp.context->RSSetViewports(1, &vp);

    g_uwp.context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_uwp.context->VSSetShader(g_uwp.vs.Get(), nullptr, 0);
    g_uwp.context->PSSetShader(g_uwp.ps.Get(), nullptr, 0);
    ID3D11ShaderResourceView* srv = g_uwp.fbSrv.Get();
    ID3D11SamplerState* samp = g_uwp.sampler.Get();
    g_uwp.context->PSSetShaderResources(0, 1, &srv);
    g_uwp.context->PSSetSamplers(0, 1, &samp);
    g_uwp.context->Draw(3, 0);

    g_uwp.swapChain->Present(1, 0);

#elif defined(XBOX_BACKEND_SDL2)
    if (!g_sdlRen || !g_sdlTex) return;
    SDL_UpdateTexture(g_sdlTex, NULL, framebuffer, VW * 4);
    SDL_SetRenderDrawColor(g_sdlRen, 0, 0, 0, 255);
    SDL_RenderClear(g_sdlRen);
    SDL_Rect dst = {ox, oy, VW, VH};
    SDL_RenderCopy(g_sdlRen, g_sdlTex, NULL, &dst);
    SDL_RenderPresent(g_sdlRen);

#elif defined(_WIN32)
    if (!hdc) return;
    if (viewX > 0 || viewY > 0) {
        HBRUSH blk = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        if (viewY > 0) {
            RECT rTop = {0, 0, clientW, viewY};
            RECT rBot = {0, viewY + viewH, clientW, clientH};
            FillRect(hdc, &rTop, blk);
            FillRect(hdc, &rBot, blk);
        }
        if (viewX > 0) {
            RECT rLeft = {0, 0, viewX, clientH};
            RECT rRight = {viewX + viewW, 0, clientW, clientH};
            FillRect(hdc, &rLeft, blk);
            FillRect(hdc, &rRight, blk);
        }
    }
    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchDIBits(
        hdc,
        viewX + ox, viewY + oy, viewW, viewH,
        0, 0, VW, VH,
        framebuffer, &bmi, DIB_RGB_COLORS, SRCCOPY
    );
#endif
}

void Engine2D::sleepFrame(int ms) {
#if defined(XBOX_BACKEND_UWP)
    // Present(1, 0) sincronizza gia' a 60Hz VSync sulla TV Xbox
#elif defined(XBOX_BACKEND_SDL2)
#ifndef __EMSCRIPTEN__
    SDL_Delay(static_cast<Uint32>(ms));
#endif
#elif defined(_WIN32)
    Sleep(static_cast<DWORD>(ms));
#endif
    elapsedTime += static_cast<float>(ms) / 1000.0f;
}

bool Engine2D::isKeyDown(int vk) const {
    if (vk < 0 || vk >= 256) return false;
    return keysDown[vk];
}

bool Engine2D::wasKeyPressed(int vk) const {
    if (vk < 0 || vk >= 256) return false;
    return keysJustPressed[vk];
}

bool Engine2D::isPadDown(PadButton b) const {
    if (b < 0 || b >= PAD_COUNT) return false;
    return padDown[b];
}

bool Engine2D::wasPadPressed(PadButton b) const {
    if (b < 0 || b >= PAD_COUNT) return false;
    return padJustPressed[b];
}

bool Engine2D::navLeft() const {
    return wasPadPressed(PAD_LEFT) || wasKeyPressed(VK_LEFT);
}

bool Engine2D::navRight() const {
    return wasPadPressed(PAD_RIGHT) || wasKeyPressed(VK_RIGHT);
}

bool Engine2D::navUp() const {
    return wasPadPressed(PAD_UP) || wasKeyPressed(VK_UP);
}

bool Engine2D::navDown() const {
    return wasPadPressed(PAD_DOWN) || wasKeyPressed(VK_DOWN);
}

bool Engine2D::navConfirm() const {
    return wasPadPressed(PAD_A) || wasKeyPressed(VK_RETURN);
}

bool Engine2D::navCancel() const {
    return wasPadPressed(PAD_B) || wasKeyPressed(VK_ESCAPE);
}

bool Engine2D::navInspect() const {
    return wasPadPressed(PAD_X) || wasKeyPressed('X');
}

bool Engine2D::navSecondary() const {
    return wasPadPressed(PAD_Y) || wasKeyPressed('Y');
}

int Engine2D::drawPadBadge(int x, int y, PadButton b, const std::string& actionText,
                           unsigned int textCol) {
    int curX = x;
    if (b == PAD_A || b == PAD_B || b == PAD_X || b == PAD_Y) {
        unsigned int bg = Pal::XBOX_A_COL;
        unsigned int fg = Pal::WHITE;
        std::string ch = "A";
        if (b == PAD_B) { bg = Pal::XBOX_B_COL; ch = "B"; }
        else if (b == PAD_X) { bg = Pal::XBOX_X_COL; ch = "X"; }
        else if (b == PAD_Y) { bg = Pal::XBOX_Y_COL; fg = Pal::BLACK; ch = "Y"; }

        fillCircle(curX + 5, y + 4, 5, bg);
        drawCircle(curX + 5, y + 4, 5, Pal::WHITE);
        drawText(curX + 3, y + 1, ch, fg, 1);
        curX += 13;
    } else {
        std::string tag = "PAD";
        if (b == PAD_LB) tag = "LB";
        else if (b == PAD_RB) tag = "RB";
        else if (b == PAD_VIEW) tag = "VIEW";
        else if (b == PAD_MENU) tag = "MENU";
        else if (b == PAD_UP || b == PAD_DOWN || b == PAD_LEFT || b == PAD_RIGHT) tag = "D-PAD";

        int tw = textWidth(tag, 1) + 6;
        fillRect(curX, y - 1, tw, 11, Pal::DARK_GRAY);
        drawRect(curX, y - 1, tw, 11, Pal::SILVER);
        drawText(curX + 3, y + 1, tag, Pal::WHITE, 1);
        curX += tw + 3;
    }

    if (!actionText.empty()) {
        drawText(curX, y + 1, actionText, textCol, 1);
        curX += textWidth(actionText, 1) + 10;
    }
    return curX;
}

bool Engine2D::pointInRect(int px, int py, int x, int y, int w, int h) const {
    return px >= x && px < x + w && py >= y && py < y + h;
}

bool Engine2D::mouseInRect(int x, int y, int w, int h) const {
    if (padMode) return false;
    return pointInRect(mouseX, mouseY, x, y, w, h);
}

void Engine2D::clear(unsigned int col) {
    for (int i = 0; i < VW * VH; ++i) {
        framebuffer[i] = col;
    }
}

void Engine2D::setPixel(int x, int y, unsigned int col) {
    if (x < 0 || x >= VW || y < 0 || y >= VH) return;
    framebuffer[y * VW + x] = col;
}

void Engine2D::fillRect(int x, int y, int w, int h, unsigned int col) {
    if (w <= 0 || h <= 0) return;
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > VW) ? VW : (x + w);
    int y1 = (y + h > VH) ? VH : (y + h);
    for (int py = y0; py < y1; ++py) {
        unsigned int* row = &framebuffer[py * VW];
        for (int px = x0; px < x1; ++px) {
            row[px] = col;
        }
    }
}

void Engine2D::fillGradientV(int x, int y, int w, int h, unsigned int topCol, unsigned int botCol) {
    if (w <= 0 || h <= 0) return;
    int x0 = (x < 0) ? 0 : x;
    int y0 = (y < 0) ? 0 : y;
    int x1 = (x + w > VW) ? VW : (x + w);
    int y1 = (y + h > VH) ? VH : (y + h);
    for (int py = y0; py < y1; ++py) {
        unsigned int c = lerpColor(topCol, botCol, py - y, h);
        unsigned int* row = &framebuffer[py * VW];
        for (int px = x0; px < x1; ++px) {
            row[px] = c;
        }
    }
}

void Engine2D::drawRect(int x, int y, int w, int h, unsigned int col) {
    if (w <= 0 || h <= 0) return;
    fillRect(x, y, w, 1, col);
    fillRect(x, y + h - 1, w, 1, col);
    fillRect(x, y, 1, h, col);
    fillRect(x + w - 1, y, 1, h, col);
}

void Engine2D::drawLine(int x0, int y0, int x1, int y1, unsigned int col) {
    int dx = std::abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    while (true) {
        setPixel(x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void Engine2D::fillCircle(int cx, int cy, int r, unsigned int col) {
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy <= r * r) {
                setPixel(cx + dx, cy + dy, col);
            }
        }
    }
}

void Engine2D::drawCircle(int cx, int cy, int r, unsigned int col) {
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        setPixel(cx + x, cy + y, col);
        setPixel(cx + y, cy + x, col);
        setPixel(cx - y, cy + x, col);
        setPixel(cx - x, cy + y, col);
        setPixel(cx - x, cy - y, col);
        setPixel(cx - y, cy - x, col);
        setPixel(cx + y, cy - x, col);
        setPixel(cx + x, cy - y, col);
        ++y;
        if (err < 0) err += 2 * y + 1;
        else { --x; err += 2 * (y - x) + 1; }
    }
}

void Engine2D::drawUndertaleBox(int x, int y, int w, int h,
                                unsigned int borderCol,
                                unsigned int fillCol) {
    fillRect(x, y, w, h, fillCol);
    drawRect(x, y, w, h, borderCol);
    if (w > 4 && h > 4) {
        drawRect(x + 1, y + 1, w - 2, h - 2, borderCol);
    }
}

void Engine2D::drawOrnatePanel(int x, int y, int w, int h,
                               unsigned int borderCol,
                               unsigned int fillCol) {
    fillRect(x, y, w, h, fillCol);
    drawRect(x, y, w, h, borderCol);
    if (w > 6 && h > 6) {
        drawRect(x + 2, y + 2, w - 4, h - 4, Pal::DARK_GRAY);
        fillRect(x, y, 4, 4, borderCol);
        fillRect(x + w - 4, y, 4, 4, borderCol);
        fillRect(x, y + h - 4, 4, 4, borderCol);
        fillRect(x + w - 4, y + h - 4, 4, 4, borderCol);
    }
}

void Engine2D::drawButton(int x, int y, int w, int h, const std::string& label,
                          bool hovered, bool enabled, unsigned int accent) {
    unsigned int border = enabled ? (hovered ? Pal::YELLOW : accent) : Pal::GRAY;
    unsigned int bg = (hovered && enabled) ? Pal::DARK_BLUE : Pal::PANEL_BG;
    drawUndertaleBox(x, y, w, h, border, bg);
    unsigned int textCol = enabled ? (hovered ? Pal::YELLOW : accent) : Pal::GRAY;
    int tw = textWidth(label, 1);
    int tx = x + (w - tw) / 2;
    int ty = y + (h - 7) / 2;
    drawText(tx, ty, label, textCol, 1);
}

void Engine2D::drawSprite(int x, int y, const char** rows, int w, int h,
                          int scale, bool flipX, unsigned int flashCol) {
    for (int sy = 0; sy < h; ++sy) {
        const char* line = rows[sy];
        for (int sx = 0; sx < w; ++sx) {
            char ch = line[flipX ? (w - 1 - sx) : sx];
            unsigned int col = Sprites::paletteColor(ch);
            if (col == Pal::TRANSPARENT_COL) continue;
            if (flashCol != 0) col = flashCol;
            if (scale == 1) {
                setPixel(x + sx, y + sy, col);
            } else {
                fillRect(x + sx * scale, y + sy * scale, scale, scale, col);
            }
        }
    }
}

int Engine2D::textWidth(const std::string& text, int scale) const {
    int count = 0;
    size_t i = 0;
    while (i < text.size()) {
        decodeNextChar(text, i);
        ++count;
    }
    if (count == 0) return 0;
    return (count * 6 - 1) * scale;
}

void Engine2D::drawText(int x, int y, const std::string& text,
                        unsigned int col, int scale) {
    int cx = x;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char ch = decodeNextChar(text, i);
        if (ch == '\n') {
            cx = x;
            y += 9 * scale;
            continue;
        }
        const unsigned char* glyph = Sprites::getGlyph5x7(ch);
        for (int colIdx = 0; colIdx < 5; ++colIdx) {
            unsigned char bits = glyph[colIdx];
            for (int rowIdx = 0; rowIdx < 7; ++rowIdx) {
                if (bits & (1 << rowIdx)) {
                    if (scale == 1) {
                        setPixel(cx + colIdx, y + rowIdx, col);
                    } else {
                        fillRect(cx + colIdx * scale, y + rowIdx * scale, scale, scale, col);
                    }
                }
            }
        }
        cx += 6 * scale;
    }
}

void Engine2D::drawTextCentered(int cx, int y, const std::string& text,
                                unsigned int col, int scale) {
    int w = textWidth(text, scale);
    drawText(cx - w / 2, y, text, col, scale);
}
