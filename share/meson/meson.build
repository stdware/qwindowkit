# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

project('qwindowkit', 'cpp', meson_version: '>=1.1')

dir = get_option('qwk_dir')
if not import('fs').is_absolute(dir)
    error('qwk_dir requires the absolute path to the installed integration directory.')
endif
keyval = import('keyval')
configs = keyval.load(dir / 'configurations.ini')
mode = get_option('buildtype')
config = configs.get('meson.' + mode, mode).to_lower()
data = keyval.load(dir / ('qwk-' + config + '.ini'))
prefix = dir / data['prefix']

# Link the selected UI modules before Core for linkers that scan static archives once.
links = []
sources = []
defines = []
qt_modules = []
modules = []
foreach module : get_option('modules')
    if module not in modules
        modules += module
    endif
endforeach
foreach module : modules + ['Core']
    name = 'QWK' + module
    if not data.has_key(name)
        error(name + ' is unavailable in this installation.')
    endif
    links += prefix / data['lib'] / data[name]
    foreach qt_module : data[name + '.qt'].split(';')
        if qt_module not in qt_modules
            qt_modules += qt_module
        endif
    endforeach
    if data[name + '.define'] != ''
        defines += '-D' + data[name + '.define']
    endif
    if data[name + '.sources'] != ''
        foreach source : data[name + '.sources'].split(';')
            sources += dir / data['init'] / source
        endforeach
    endif
endforeach

cpp = meson.get_compiler('cpp')
deps = []
if data['system'] != ''
    foreach lib : data['system'].split(';')
        deps += cpp.find_library(lib)
    endforeach
endif
if data['frameworks'] != ''
    deps += dependency('appleframeworks', modules: data['frameworks'].split(';'))
endif
qt = dependency('qt6', modules: qt_modules)
if not qt.version().startswith(data['qt'] + '.')
    error('QWindowKit requires Qt ' + data['qt'] + '.x.')
endif
qwk_dep = declare_dependency(include_directories: include_directories(prefix / data['include']),
                             compile_args: defines, link_args: links, sources: sources,
                             dependencies: deps + [qt])
