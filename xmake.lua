-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
-- SPDX-License-Identifier: Apache-2.0

set_xmakever("3.0.0")
set_project("QWindowKit")
set_allowedmodes("debug", "release", "releasedbg", "minsizerel")
set_defaultmode("release")

-- Each entry defines the option default and the corresponding CMake cache key.
local features = {
    widgets = {true, "BUILD_WIDGETS"},
    quick = {false, "BUILD_QUICK"},
    designer_plugin = {false, "BUILD_DESIGNER_PLUGIN"},
    examples = {false, "BUILD_EXAMPLES"},
    tests = {false, "BUILD_TESTS"},
    force_qt_backend = {false, "FORCE_QT_BACKEND"},
    system_borders = {true, "ENABLE_WINDOWS_SYSTEM_BORDERS"}
}
for name, feature in pairs(features) do
    option(name)
        set_default(feature[1])
        set_showmenu(true)
    option_end()
end

-- Qt code generation, compiler flags and installation exports belong to the same CMake tree.
target("qwindowkit")
    set_kind("phony")
    on_load(function (target)
        import("core.project.config")
        local kind = get_config("kind") or "shared"
        assert(kind == "shared" or kind == "static", "QWindowKit requires -k shared or -k static.")
        local dir = path.join(config.builddir(), "qwindowkit", target:plat(), target:arch(), kind, config.mode())
        target:data_set("tree", path.absolute(dir))
    end)

    on_build(function (target)
        import("core.project.config")
        import("core.tool.compiler")
        local cxx = compiler.load("cxx", {target = target})
        local env = {envs = cxx:runenvs()}
        local share = path.join(os.projectdir(), "share")
        local ini = import("qwkini", {rootdir = share})
        local dir = target:data("tree")
        local function cmake_bool(enabled)
            return enabled and "ON" or "OFF"
        end
        local args = {
            "-S", os.projectdir(), "-B", dir, "-G", "Ninja",
            "-DCMAKE_BUILD_TYPE=" .. ini.configuration(share, config.mode()),
            "-DCMAKE_CXX_COMPILER=" .. cxx:program():gsub("\\", "/"),
            "-DCMAKE_PREFIX_PATH=" .. (get_config("qt") or ""),
            "-DQWINDOWKIT_BUILD_STATIC=" .. cmake_bool(get_config("kind") == "static"),
        }
        for name, feature in pairs(features) do
            table.insert(args, "-DQWINDOWKIT_" .. feature[2] .. "=" .. cmake_bool(has_config(name)))
        end
        os.vrunv("cmake", args, env)
        os.vrunv("cmake", {"--build", dir}, env)
    end)

    on_install(function (target)
        os.vrunv("cmake", {"--install", target:data("tree"), "--prefix", path.absolute(target:installdir())})
    end)

    on_clean(function (target)
        local dir = target:data("tree")
        if os.isfile(path.join(dir, "build.ninja")) then
            os.vrunv("cmake", {"--build", dir, "--target", "clean"})
        end
    end)
