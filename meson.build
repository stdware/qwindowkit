# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

project('QWindowKit', 'cpp', meson_version: '>=1.1',
        default_options: ['buildtype=release', 'default_library=shared'])

if meson.is_cross_build()
    error('Cross-compilation requires the CMake entry point and the Qt toolchain file.')
endif
if get_option('default_library') == 'both'
    error('Static and shared libraries require separate build directories.')
endif

# Qt generates the QML registrar, resource objects and installation exports in the CMake tree.
# Only CMake tracks the dependencies of these outputs, including those of optional modules.
cmake = find_program('cmake', version: '>=3.21')
tree = meson.current_build_dir() / 'cmake-build'
configs = import('keyval').load('share/configurations.ini')
mode = 'meson.' + get_option('buildtype')
if not configs.has_key(mode)
    error('Unsupported Meson build type for QWindowKit: ' + get_option('buildtype'))
endif
args = [
    '-S', meson.current_source_dir(), '-B', tree, '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=' + configs[mode],
    '-DCMAKE_CXX_COMPILER=' + ';'.join(meson.get_compiler('cpp').cmd_array()),
    '-DCMAKE_INSTALL_PREFIX=' + get_option('prefix'),
    '-DCMAKE_PREFIX_PATH=' + ';'.join(get_option('cmake_prefix_path')),
    '-DQWINDOWKIT_BUILD_STATIC=' + (get_option('default_library') == 'static').to_string('ON', 'OFF'),
    '-DQWINDOWKIT_FORCE_QT_BACKEND=' + get_option('force_qt_backend').to_string('ON', 'OFF'),
    '-DQWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS=' + get_option('system_borders').to_string('ON', 'OFF'),
]
foreach dir : ['bindir', 'libdir', 'includedir', 'datadir']
    args += '-DCMAKE_INSTALL_' + dir.to_upper() + '=' + get_option(dir)
endforeach
foreach feature : ['widgets', 'quick', 'designer_plugin', 'examples', 'tests']
    args += '-DQWINDOWKIT_BUILD_' + feature.to_upper() + '=' + get_option(feature).to_string('ON', 'OFF')
endforeach
result = run_command(cmake, args, check: false)
if result.returncode() != 0
    error(result.stdout() + result.stderr())
endif

driver = files('cmake/MesonBuild.cmake')
custom_target('qwindowkit', output: 'qwindowkit.stamp', build_by_default: true,
              build_always_stale: true, console: true,
              command: [cmake, '-DTREE=' + tree, '-DSTAMP=@OUTPUT@', '-P', driver])
meson.add_install_script(cmake, '-DTREE=' + tree, '-P', driver)
