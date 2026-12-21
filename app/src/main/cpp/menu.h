// UI clone drawn with Dear ImGui only (ImDrawList + ImGuiIO). No game logic inside.
#pragma once

namespace Menu
{
    // Call once after ImGui::CreateContext(). fontData must stay alive while the context lives.
    void Init(float displayW, float displayH, const void* fontData, int fontDataSize);

    // Call every frame between ImGui::NewFrame() and ImGui::Render().
    void Draw();
}
