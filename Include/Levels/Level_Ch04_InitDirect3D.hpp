//***************************************************************************************
// Level_Ch04_InitDirect3D.hpp
// 
// Chapter 4: Direct3D Initialization Demo
// Demonstrates basic initialization with a clear color using RHI.
//***************************************************************************************

#pragma once

#include "Level/LevelRHI.hpp"

namespace Framework
{
    class Level_Ch04_InitDirect3D : public LevelRHI
    {
    public:
        Level_Ch04_InitDirect3D() = default;
        ~Level_Ch04_InitDirect3D() override = default;

        void OnLoad(Application* app) override;
        void OnResize(uint32 width, uint32 height) override;

        void Update(const GameTimer& timer) override;
        void Render(const GameTimer& timer) override;
        void OnGUI() override;

        LEVEL_CLASS_TYPE(Level_Ch04_InitDirect3D)
        
        const char* GetDescription() const override 
        { 
            return "Chapter 4: Initialization - Basic setup with clear color"; 
        }

    private:
        float m_ClearColor[4] = { 0.1f, 0.1f, 0.2f, 1.0f };
    };

} // namespace Framework
