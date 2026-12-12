-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
-- SPDX-License-Identifier: Apache-2.0

local dir = os.scriptdir()

rule("qwindowkit")
    on_load(function (target)
        import("core.project.config")
        local mode = config.mode() or "release"
        local configs = {releasedbg = "relwithdebinfo"}
        local file = path.join(dir, "qwk-" .. (configs[mode] or mode) .. ".ini")
        assert(os.isfile(file), "QWindowKit configuration not installed: " .. file)
        local data = {}
        for line in io.lines(file) do
            local key, value = line:match("^([^=]+)=(.*)$")
            if key then
                data[key] = value
            end
        end
        local prefix = path.join(dir, data.prefix)
        target:add("includedirs", path.join(prefix, data.include))
        local modules = target:extraconf("rules", "qwindowkit", "modules") or {}
        -- Link each initializer once and place Core after the UI archives.
        local selected = {}
        local seen = {Core = true}
        for _, module in ipairs(modules) do
            if not seen[module] then
                table.insert(selected, module)
                seen[module] = true
            end
        end
        table.insert(selected, "Core")
        for _, module in ipairs(selected) do
            local name = "QWK" .. module
            assert(data[name], name .. " is unavailable in this installation.")
            -- The MSVC linker adapter tokenizes an absolute link name at spaces.
            -- Its library directory flag preserves the complete path as one argument.
            if target:is_plat("windows") and data[name]:endswith(".lib") then
                target:add("linkdirs", path.join(prefix, data.lib))
                target:add("links", data[name])
            else
                target:add("links", path.join(prefix, data.lib, data[name]))
            end
            for qt in data[name .. ".qt"]:gmatch("[^;]+") do
                target:add("frameworks", "Qt" .. qt)
            end
            for source in data[name .. ".sources"]:gmatch("[^;]+") do
                target:add("files", path.join(dir, data.init, source))
            end
            local define = data[name .. ".define"]
            if define ~= "" then
                target:add("defines", define)
            end
        end
        for lib in data.system:gmatch("[^;]+") do
            target:add("syslinks", lib)
        end
        for framework in data.frameworks:gmatch("[^;]+") do
            target:add("frameworks", framework)
        end
        target:data_set("qwk.qt", data.qt)
    end)

    after_config(function (target)
        local qt = target:data("qt")
        local version = target:data("qwk.qt")
        assert(qt and qt.sdkver and qt.sdkver:startswith(version .. "."), "QWindowKit requires Qt " .. version .. ".x.")
    end)
rule_end()
