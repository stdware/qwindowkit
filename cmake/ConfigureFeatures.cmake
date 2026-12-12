# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Defines the CMake options for the switches exported in qwkconfig.h.
function(qwk_configure_features _out)
    qwk_read_array(_entries features)
    set(_features)
    foreach(_feature IN LISTS _entries)
        string(JSON _name GET "${_feature}" name)
        string(JSON _description GET "${_feature}" description)
        string(JSON _default GET "${_feature}" default)
        option(${_name} "${_description}" "${_default}")
        list(APPEND _features "${_name}")
    endforeach()
    set(${_out} "${_features}" PARENT_SCOPE)
endfunction()
