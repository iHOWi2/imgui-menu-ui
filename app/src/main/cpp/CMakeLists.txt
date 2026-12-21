cmake_minimum_required(VERSION 3.22.1)
project(imguimenu LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)
set(STB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb)
if(NOT EXISTS ${IMGUI_DIR}/imgui.h OR NOT EXISTS ${STB_DIR}/stb_image.h)
    message(FATAL_ERROR "Dear ImGui or stb_image.h not found in third_party. Run scripts/fetch_deps.sh first.")
endif()

set(GLUE_DIR ${ANDROID_NDK}/sources/android/native_app_glue)

add_library(imguimenu SHARED
    main.cpp
    menu.cpp
    imgload.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_android.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    ${GLUE_DIR}/android_native_app_glue.c
)

target_include_directories(imguimenu PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${STB_DIR}
    ${GLUE_DIR}
)

target_compile_definitions(imguimenu PRIVATE IMGUI_IMPL_OPENGL_ES3)

# NativeActivity looks this symbol up at runtime, keep it in the shared library.
target_link_options(imguimenu PRIVATE -u ANativeActivity_onCreate)

target_link_libraries(imguimenu PRIVATE android EGL GLESv3 log)
