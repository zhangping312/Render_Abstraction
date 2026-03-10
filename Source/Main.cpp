//***************************************************************************************
// Main.cpp
// 
// Application entry point.
//***************************************************************************************

#include "Core/Application.hpp"
#include "Level/LevelManager.hpp"
#include <iostream>

// Available Levels
#include "Levels/Level_Ch04_InitDirect3D.hpp"
#include "Levels/Level_Ch06_Box.hpp"
#include "Levels/Level_Ch06_Box_RHI.hpp"
#include "Levels/Level_Ch23_SkinnedMesh.hpp"

using namespace Framework;

//=============================================================================
// RegisterAllLevels
//=============================================================================
void RegisterAllLevels()
{
    auto& mgr = LevelManager::Instance();

    mgr.RegisterLevel<Level_Ch04_InitDirect3D>(
        "Basic initialization with screen clear (RHI)");

    mgr.RegisterLevel<Level_Ch06_Box>(
        "Box Demo - Native D3D12 (LevelD3D12Native)");

    mgr.RegisterLevel<Level_Ch06_Box_RHI>(
        "Box Demo - RHI (API-agnostic rendering)");

    mgr.RegisterLevel<Level_Ch23_SkinnedMesh>(
        "Skinned Mesh - Native D3D12 (LevelD3D12Native)");
}

//=============================================================================
// AppMain
//=============================================================================
int AppMain(HINSTANCE hInstance)
{
#if defined(DEBUG) || defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    try
    {
        RegisterAllLevels();

        ApplicationConfig config;
        config.Title  = L"Render Abstraction Framework";
        config.Width  = 1280;
        config.Height = 720;
        config.SetDebugLayer(true);

        Application app(hInstance, config);

        auto& levels = LevelManager::Instance().GetRegisteredLevels();
        if (!levels.empty())
        {
            LevelManager::Instance().LoadLevel(levels[0].Name, &app);
        }

        return app.Run();
    }
    catch (DxException& e)
    {
        std::wcerr << L"DxException: " << e.ToString() << std::endl;
        MessageBox(nullptr, e.ToString().c_str(), L"HR Failed", MB_OK);
        return -1;
    }
    catch (std::exception& e)
    {
        std::cerr << "Exception: " << e.what() << std::endl;
        MessageBoxA(nullptr, e.what(), "Exception", MB_OK);
        return -1;
    }
}

//=============================================================================
// Entry Points
//=============================================================================
#if defined(DEBUG) || defined(_DEBUG)
int main(int argc, char* argv[])
{
    std::cout << "=== Render Abstraction Framework ===" << std::endl;
    std::cout << "Left/Right arrows: switch levels" << std::endl;
    std::cout << "ESC: exit" << std::endl;
    std::cout << "====================================" << std::endl;
    return AppMain(GetModuleHandle(nullptr));
}
#else
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE prevInstance, PSTR cmdLine, int showCmd)
{
    return AppMain(hInstance);
}
#endif
