-- Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
-- SPDX-License-Identifier: Apache-2.0

-- Returns the fields of a QWindowKit configuration or installation descriptor.
function read(file)
    local data = {}
    for line in io.lines(file) do
        local key, value = line:match("^([^#=]+)=(.*)$")
        if key then
            data[key] = value
        end
    end
    return data
end

-- Returns the CMake configuration or the original name of a custom consumer mode.
function configuration(dir, mode)
    local modes = read(path.join(dir, "configurations.ini"))
    return modes["xmake." .. mode] or mode
end
