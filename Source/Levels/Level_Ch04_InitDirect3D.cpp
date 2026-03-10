//***************************************************************************************
// Level_Ch04_InitDirect3D.cpp
// 
// Demonstrates basic RHI usage - just clearing the screen
//***************************************************************************************

#include "Levels/Level_Ch04_InitDirect3D.hpp"
#include "Core/Application.hpp"

#ifdef HAS_IMGUI
#include <imgui.h>
#endif

namespace Framework
{
    void Level_Ch04_InitDirect3D::OnLoad(Application* app)
    {
        LevelRHI::OnLoad(app);
    }

    void Level_Ch04_InitDirect3D::OnResize(uint32 width, uint32 height)
    {
        // Nothing special needed for this simple demo
    }

    void Level_Ch04_InitDirect3D::Update(const GameTimer& timer)
    {
        // No update logic needed for this demo
    }

    void Level_Ch04_InitDirect3D::Render(const GameTimer& timer)
    {
        auto* ctx = GetContext();
        if (!ctx) return;

        ctx->BeginFrame();
        ctx->Clear(m_ClearColor[0], m_ClearColor[1], m_ClearColor[2], m_ClearColor[3]);
        ctx->ClearDepth();
        ctx->EndFrame();
        ctx->Present();
    }

    void Level_Ch04_InitDirect3D::OnGUI()
    {
#ifdef HAS_IMGUI
        ImGui::Begin("Chapter 4: Initialization");
        ImGui::Text("This demo shows basic RHI initialization.");
        ImGui::Text("The screen is cleared to the color below.");
        ImGui::Separator();
        ImGui::ColorEdit4("Clear Color", m_ClearColor);
        ImGui::End();
#endif
    }

} // namespace Framework
