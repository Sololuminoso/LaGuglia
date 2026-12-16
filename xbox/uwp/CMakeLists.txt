cmake_minimum_required(VERSION 3.20)
project(LaGugliaXbox LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(XBOX_SOURCES
    ../src/main.cpp
    ../src/engine2d.cpp
    ../src/audio.cpp
    ../src/sprites.cpp
    ../src/data.cpp
    ../src/map2d.cpp
    ../src/game2d.cpp
)

set(XBOX_HEADERS
    ../src/types.hpp
    ../src/engine2d.hpp
    ../src/audio.hpp
    ../src/sprites.hpp
    ../src/data.hpp
    ../src/map2d.hpp
    ../src/game2d.hpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    # Build UWP nativa per Xbox One e Xbox Series X|S (Xbox Dev Mode)
    set(UWP_ASSETS
        Assets/Logo150x150.png
        Assets/Logo44x44.png
        Assets/Wide310x150.png
        Assets/Splash620x300.png
        Assets/StoreLogo.png
    )
    set_property(SOURCE ${UWP_ASSETS} PROPERTY VS_DEPLOYMENT_CONTENT 1)
    set_property(SOURCE ${UWP_ASSETS} PROPERTY VS_DEPLOYMENT_LOCATION "Assets")
    set_property(SOURCE Package.appxmanifest PROPERTY VS_DEPLOYMENT_CONTENT 1)

    add_executable(LaGugliaXbox WIN32
        ${XBOX_SOURCES}
        ${XBOX_HEADERS}
        Package.appxmanifest
        ${UWP_ASSETS}
    )

    target_include_directories(LaGugliaXbox PRIVATE ../src)
    target_compile_definitions(LaGugliaXbox PRIVATE XBOX_BACKEND_UWP UNICODE _UNICODE NOMINMAX)
    if(MSVC)
        target_compile_options(LaGugliaXbox PRIVATE /EHsc /W3 /await)
        set_target_properties(LaGugliaXbox PROPERTIES
            VS_WINDOWS_TARGET_PLATFORM_MIN_VERSION "10.0.17763.0"
        )
    endif()
    target_link_libraries(LaGugliaXbox PRIVATE
        windowsapp
        d3d11
        dxgi
        d3dcompiler
    )
else()
    # Build Windows Desktop x64 con supporto XInput nativo per Controller Xbox
    add_executable(LaGugliaXbox WIN32 ${XBOX_SOURCES} ${XBOX_HEADERS})
    target_include_directories(LaGugliaXbox PRIVATE ../src)
    target_compile_definitions(LaGugliaXbox PRIVATE NOMINMAX)
    if(MSVC)
        target_link_options(LaGugliaXbox PRIVATE "/ENTRY:mainCRTStartup")
    endif()
    target_link_libraries(LaGugliaXbox PRIVATE gdi32 winmm)
endif()
