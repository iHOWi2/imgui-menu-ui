// UI clone drawn with Dear ImGui only (ImDrawList + ImGuiIO). No game logic inside.
#pragma once
#include "imgui.h"

namespace Menu
{
    enum Image { ImgBackground, ImgPlayer, ImgWeapon, ImgLogo, ImgCount };

    // Call once after ImGui::CreateContext(). fontData must stay alive while the context lives.
    // Adds the fonts to the atlas for the current UI size.
    void Init(float displayW, float displayH, const void* fontData, int fontDataSize);

    // Gives the UI a texture to draw. Pass tex = 0 to remove it (the UI then draws its vector fallback).
    void SetImage(int slot, ImTextureID tex, int width, int height);

    // True when the UI size changed and the font atlas has to be rebuilt.
    // Check it before ImGui::NewFrame(): call BuildFonts(), then recreate the backend font texture.
    bool FontsDirty();
    void BuildFonts();

    // Call every frame between ImGui::NewFrame() and ImGui::Render().
    void Draw();
}
