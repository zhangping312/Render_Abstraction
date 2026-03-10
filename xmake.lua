-- Render Abstraction Framework
-- xmake build configuration

set_project("RenderAbstraction")
set_version("2.0.0")
set_xmakever("2.7.0")

-- C++ Standard
set_languages("c++20")

-- Build modes
add_rules("mode.debug", "mode.release")

-- Platform detection
if is_plat("windows") then
    add_defines("UNICODE", "_UNICODE")
    add_defines("NOMINMAX")
    add_defines("WIN32_LEAN_AND_MEAN")
    add_defines("PLATFORM_WINDOWS")
elseif is_plat("macosx") then
    add_defines("PLATFORM_MACOS")
elseif is_plat("linux") then
    add_defines("PLATFORM_LINUX")
end

-- Vulkan SDK detection (optional)
local vulkan_sdk = os.getenv("VULKAN_SDK")
local has_vulkan = vulkan_sdk ~= nil and os.isdir(vulkan_sdk)

-- ImGui third party library
local imgui_dir = "ThirdParty/imgui"
local has_imgui = os.isdir(imgui_dir)

-- Main target
target("RenderAbstraction")
    set_kind("binary")
    
    -- Source files
    add_files("Source/**.cpp")
    add_headerfiles("Include/**.hpp", "Include/**.h")
    
    -- Exclude unmigrated Level files (still using old Application API)
    -- These need to be migrated to use LevelD3D12Native base class
    remove_files("Source/Levels/Level_Ch07_*.cpp")
    remove_files("Source/Levels/Level_Ch08_*.cpp")
    remove_files("Source/Levels/Level_Ch09_*.cpp")
    remove_files("Source/Levels/Level_Ch10_*.cpp")
    remove_files("Source/Levels/Level_Ch11_*.cpp")
    remove_files("Source/Levels/Level_Ch12_*.cpp")
    remove_files("Source/Levels/Level_Ch13_*.cpp")
    remove_files("Source/Levels/Level_Ch14_*.cpp")
    remove_files("Source/Levels/Level_Ch15_*.cpp")
    remove_files("Source/Levels/Level_Ch16_*.cpp")
    remove_files("Source/Levels/Level_Ch17_*.cpp")
    remove_files("Source/Levels/Level_Ch18_*.cpp")
    remove_files("Source/Levels/Level_Ch19_*.cpp")
    remove_files("Source/Levels/Level_Ch20_*.cpp")
    remove_files("Source/Levels/Level_Ch21_*.cpp")
    remove_files("Source/Levels/Level_Ch22_*.cpp")
    -- Level_Ch23_SkinnedMesh has been migrated to LevelD3D12Native
    
    -- Include directories
    add_includedirs("Include")
    
    -- Link DirectX 12 libraries (Windows)
    if is_plat("windows") then
        add_links("d3d12", "dxgi", "d3dcompiler", "dxguid", "gdi32")
        add_defines("HAS_D3D12")
    end
    
    -- Vulkan support (optional)
    if has_vulkan then
        add_includedirs(path.join(vulkan_sdk, "Include"))
        if is_plat("windows") then
            add_linkdirs(path.join(vulkan_sdk, "Lib"))
            add_links("vulkan-1")
        end
        add_defines("HAS_VULKAN")
        print("Vulkan SDK found: " .. vulkan_sdk)
    end
    
    -- ImGui support
    if has_imgui then
        add_files(imgui_dir .. "/imgui.cpp")
        add_files(imgui_dir .. "/imgui_demo.cpp")
        add_files(imgui_dir .. "/imgui_draw.cpp")
        add_files(imgui_dir .. "/imgui_tables.cpp")
        add_files(imgui_dir .. "/imgui_widgets.cpp")
        add_files(imgui_dir .. "/backends/imgui_impl_win32.cpp")
        add_files(imgui_dir .. "/backends/imgui_impl_dx12.cpp")
        add_includedirs(imgui_dir, imgui_dir .. "/backends")
        add_defines("HAS_IMGUI")
    end
    
    -- Debug/Release defines
    if is_mode("debug") then
        add_defines("_DEBUG")
        set_symbols("debug")
        set_optimize("none")
        if is_plat("windows") then
            add_cxflags("/ZI")
            add_ldflags("/INCREMENTAL")
            add_ldflags("/SUBSYSTEM:CONSOLE")
        end
    else
        add_defines("NDEBUG")
        set_symbols("hidden")
        set_optimize("fastest")
        if is_plat("windows") then
            add_ldflags("/SUBSYSTEM:WINDOWS")
        end
    end
    
    -- Copy assets after build
    after_build(function (target)
        local target_dir = path.directory(target:targetfile())
        local assets_src = path.join(os.projectdir(), "Assets")
        local assets_dst = path.join(target_dir, "Assets")
        
        if os.isdir(assets_src) then
            print("Copying Assets to " .. assets_dst)
            os.cp(assets_src .. "/*", assets_dst)
        end
    end)

target_end()

--
-- Helper tasks
--

-- Clean build files
task("clean-all")
    on_run(function ()
        os.rm("build")
        os.rm(".xmake")
        print("Cleaned all build files.")
    end)
    set_menu {
        usage = "xmake clean-all",
        description = "Clean all build files including .xmake cache"
    }

-- Generate Visual Studio project
task("vs")
    on_run(function ()
        os.exec("xmake project -k vsxmake -m \"debug,release\"")
        print("Visual Studio project generated in vsxmake2022/")
    end)
    set_menu {
        usage = "xmake vs",
        description = "Generate Visual Studio solution"
    }

-- Print build configuration
task("info")
    on_run(function ()
        print("=== Render Abstraction Framework Build Info ===")
        print("Platform: " .. (is_plat("windows") and "Windows" or is_plat("macosx") and "macOS" or "Linux"))
        print("DirectX 12: " .. (is_plat("windows") and "Enabled" or "Not Available"))
        local vulkan_sdk = os.getenv("VULKAN_SDK")
        print("Vulkan: " .. (vulkan_sdk and ("Enabled (" .. vulkan_sdk .. ")") or "Not Found (set VULKAN_SDK)"))
        local imgui_dir = "ThirdParty/imgui"
        print("ImGui: " .. (os.isdir(imgui_dir) and "Enabled" or "Not Found"))
    end)
    set_menu {
        usage = "xmake info",
        description = "Print build configuration info"
    }
