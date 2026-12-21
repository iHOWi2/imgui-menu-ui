// Android entry point: NativeActivity + EGL + Dear ImGui backends. The UI itself lives in menu.cpp.
#include "imgui.h"
#include "imgui_impl_android.h"
#include "imgui_impl_opengl3.h"
#include "imgload.h"
#include "menu.h"

#include <android/asset_manager.h>
#include <android/log.h>
#include <android/window.h>
#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <cstdint>
#include <vector>

static EGLDisplay g_EglDisplay = EGL_NO_DISPLAY;
static EGLSurface g_EglSurface = EGL_NO_SURFACE;
static EGLContext g_EglContext = EGL_NO_CONTEXT;
static struct android_app* g_App = nullptr;
static bool g_Initialized = false;
static const char g_LogTag[] = "ImGuiMenu";
static std::vector<unsigned char> g_FontData;
static GLuint g_Textures[Menu::ImgCount] = {};

// Pictures the UI can show. A missing file is fine: the UI falls back to its vector drawing.
static const char* const g_ImageFiles[Menu::ImgCount] = {
    "img/background.jpg",   // Menu::ImgBackground
    "img/player.png",       // Menu::ImgPlayer
    "img/weapon.png",       // Menu::ImgWeapon
    "img/logo.png",         // Menu::ImgLogo (optional)
};

static bool ReadAsset(const char* name, std::vector<unsigned char>& out)
{
    out.clear();
    AAsset* asset = AAssetManager_open(g_App->activity->assetManager, name, AASSET_MODE_BUFFER);
    if (!asset)
        return false;
    const off_t len = AAsset_getLength(asset);
    bool ok = false;
    if (len > 0)
    {
        out.resize((size_t)len);
        ok = AAsset_read(asset, out.data(), (size_t)len) == (int)len;
        if (!ok)
            out.clear();
    }
    AAsset_close(asset);
    return ok;
}

static void LoadImages()
{
    GLint maxSize = 2048;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    if (maxSize > 2048)
        maxSize = 2048;                 // plenty for a phone screen, and keeps the memory use low
    std::vector<unsigned char> file;
    for (int i = 0; i < Menu::ImgCount; i++)
    {
        if (!ReadAsset(g_ImageFiles[i], file))
        {
            __android_log_print(ANDROID_LOG_INFO, g_LogTag, "%s is not in the APK", g_ImageFiles[i]);
            continue;
        }
        DecodedImage im;
        if (!DecodeImage(file.data(), (int)file.size(), im, maxSize))
        {
            __android_log_print(ANDROID_LOG_WARN, g_LogTag, "%s could not be decoded", g_ImageFiles[i]);
            continue;
        }
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, im.w, im.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, im.rgba.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        g_Textures[i] = tex;
        Menu::SetImage(i, (ImTextureID)(intptr_t)tex, im.w, im.h);
    }
}

static void FreeImages()
{
    for (int i = 0; i < Menu::ImgCount; i++)
    {
        Menu::SetImage(i, 0, 0, 0);
        if (g_Textures[i])
            glDeleteTextures(1, &g_Textures[i]);
        g_Textures[i] = 0;
    }
}

static void Init(struct android_app* app)
{
    if (g_Initialized)
        return;

    g_App = app;
    ANativeWindow_acquire(g_App->window);

    // EGL / OpenGL ES 3
    {
        g_EglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (g_EglDisplay == EGL_NO_DISPLAY)
            __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "%s", "eglGetDisplay() returned EGL_NO_DISPLAY");
        if (eglInitialize(g_EglDisplay, 0, 0) != EGL_TRUE)
            __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "%s", "eglInitialize() failed");

        const EGLint egl_attributes[] = { EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_NONE };
        EGLint num_configs = 0;
        if (eglChooseConfig(g_EglDisplay, egl_attributes, nullptr, 0, &num_configs) != EGL_TRUE)
            __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "%s", "eglChooseConfig() failed");
        if (num_configs == 0)
            __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "%s", "eglChooseConfig() returned 0 matching configs");

        EGLConfig egl_config;
        eglChooseConfig(g_EglDisplay, egl_attributes, &egl_config, 1, &num_configs);
        EGLint egl_format;
        eglGetConfigAttrib(g_EglDisplay, egl_config, EGL_NATIVE_VISUAL_ID, &egl_format);
        ANativeWindow_setBuffersGeometry(g_App->window, 0, 0, egl_format);

        const EGLint egl_context_attributes[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
        g_EglContext = eglCreateContext(g_EglDisplay, egl_config, EGL_NO_CONTEXT, egl_context_attributes);
        if (g_EglContext == EGL_NO_CONTEXT)
            __android_log_print(ANDROID_LOG_ERROR, g_LogTag, "%s", "eglCreateContext() returned EGL_NO_CONTEXT");

        g_EglSurface = eglCreateWindowSurface(g_EglDisplay, egl_config, g_App->window, nullptr);
        eglMakeCurrent(g_EglDisplay, g_EglSurface, g_EglSurface, g_EglContext);
        eglSwapInterval(g_EglDisplay, 1);
    }

    // Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    ImGui_ImplAndroid_Init(g_App->window);
    ImGui_ImplOpenGL3_Init("#version 300 es");

    if (g_FontData.empty() && !ReadAsset("fonts/Inter-Medium.ttf", g_FontData))
        __android_log_print(ANDROID_LOG_WARN, g_LogTag, "%s", "fonts/Inter-Medium.ttf is missing, using the built-in font");
    Menu::Init((float)ANativeWindow_getWidth(g_App->window), (float)ANativeWindow_getHeight(g_App->window),
               g_FontData.empty() ? nullptr : g_FontData.data(), (int)g_FontData.size());
    LoadImages();

    g_Initialized = true;
}

static void MainLoopStep()
{
    if (!g_Initialized || g_EglDisplay == EGL_NO_DISPLAY)
        return;
    ImGuiIO& io = ImGui::GetIO();

    // The UI size was changed in the palette: bake the fonts again at the new size.
    if (Menu::FontsDirty())
    {
        Menu::BuildFonts();
        ImGui_ImplOpenGL3_DestroyFontsTexture();
        ImGui_ImplOpenGL3_CreateFontsTexture();
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame();
    ImGui::NewFrame();

    Menu::Draw();

    ImGui::Render();
    glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    eglSwapBuffers(g_EglDisplay, g_EglSurface);
}

static void Shutdown()
{
    if (!g_Initialized)
        return;

    FreeImages();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplAndroid_Shutdown();
    ImGui::DestroyContext();

    if (g_EglDisplay != EGL_NO_DISPLAY)
    {
        eglMakeCurrent(g_EglDisplay, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (g_EglContext != EGL_NO_CONTEXT)
            eglDestroyContext(g_EglDisplay, g_EglContext);
        if (g_EglSurface != EGL_NO_SURFACE)
            eglDestroySurface(g_EglDisplay, g_EglSurface);
        eglTerminate(g_EglDisplay);
    }

    g_EglDisplay = EGL_NO_DISPLAY;
    g_EglContext = EGL_NO_CONTEXT;
    g_EglSurface = EGL_NO_SURFACE;
    ANativeWindow_release(g_App->window);

    g_Initialized = false;
}

static void handleAppCmd(struct android_app* app, int32_t appCmd)
{
    switch (appCmd)
    {
    case APP_CMD_INIT_WINDOW:
        Init(app);
        break;
    case APP_CMD_TERM_WINDOW:
        Shutdown();
        break;
    default:
        break;
    }
}

static int32_t handleInputEvent(struct android_app* /*app*/, AInputEvent* inputEvent)
{
    if (!g_Initialized)
        return 0;
    return ImGui_ImplAndroid_HandleInputEvent(inputEvent);
}

void android_main(struct android_app* app)
{
    app->onAppCmd = handleAppCmd;
    app->onInputEvent = handleInputEvent;
    ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_FULLSCREEN | AWINDOW_FLAG_KEEP_SCREEN_ON, 0);

    while (true)
    {
        int out_events;
        struct android_poll_source* out_data;

        // Blocks while the app has no window, polls without waiting while it renders.
        while (ALooper_pollOnce(g_Initialized ? 0 : -1, nullptr, &out_events, (void**)&out_data) >= 0)
        {
            if (out_data != nullptr)
                out_data->process(app, out_data);

            if (app->destroyRequested != 0)
            {
                Shutdown();
                return;
            }
        }

        MainLoopStep();
    }
}
