# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

"""Build and run a standalone Windows application against a relocated installation."""

import argparse
from contextlib import chdir
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


HERE = Path(__file__).resolve().parent


def run(*args, env=None):
    subprocess.run(args, check=True, timeout=300, env=env)


def build_qmake(args, integration, modules, mode):
    env = dict(os.environ, QMAKEPATH=str(integration))
    run('qmake', HERE / 'qmake/consumer.pro', 'CONFIG+=qwk_pure_qml',
        'CONFIG+=' + mode, 'QWK_CONFIGURATION=' + args.config,
        'QWK_MODULES=' + ' '.join(m.lower() for m in modules), env=env)
    run(args.make, env=env)
    return Path('qwk_qmake_consumer.exe')


def build_meson(args, integration, modules, mode):
    shutil.copytree(integration / 'meson', 'subprojects/qwindowkit')
    Path('meson.build').write_text(
        "project('app', 'cpp', default_options: ['cpp_std=c++20'])\n"
        "qwk = subproject('qwindowkit', default_options: ["
        f"'qwk_dir={integration.as_posix()}', 'modules={','.join(modules)}'])\n"
        "executable('app', 'main.cpp', dependencies: qwk.get_variable('qwk_dep'))\n",
        encoding='utf-8')
    buildtype = {'RelWithDebInfo': 'debugoptimized', 'MinSizeRel': 'minsize'}
    run('meson', 'setup', 'build', '--buildtype=' + buildtype.get(args.config, mode))
    run('meson', 'compile', '-C', 'build')
    return Path('build/app.exe')


def build_xmake(args, integration, modules, mode):
    selected = ', '.join(f'"{m}"' for m in modules)
    rule = 'qt.widgetapp' if 'Widgets' in modules else 'qt.quickapp'
    Path('xmake.lua').write_text(
        'set_languages("c++20")\n'
        f'includes("{integration.as_posix()}")\n'
        'target("app")\n    set_targetdir("bin")\n'
        f'    add_rules("{rule}")\n'
        '    add_rules("qwindowkit", {modules = {' + selected + '}})\n'
        '    add_files("main.cpp")\n', encoding='utf-8')
    config = {'RelWithDebInfo': 'releasedbg', 'MinSizeRel': 'minsizerel'}
    # The detached xmake statistics process retained the temporary project directory
    # after the build and prevented its removal on Windows.
    env = dict(os.environ, XMAKE_STATS='false')
    run('xmake', 'f', '-P', '.', '-m', config.get(args.config, mode),
        '--qt=' + env['QTDIR'], env=env)
    run('xmake', 'build', '-P', '.', 'app', env=env)
    return Path('bin/app.exe')


def build_msbuild(args, integration, modules, mode):
    run('msbuild', HERE / 'msbuild/consumer.vcxproj', '/nologo', '/v:minimal',
        '/p:Platform=x64', '/p:Configuration=' + mode.title(),
        '/p:QwkProps=' + str(integration.parent / 'msbuild/QWindowKit.props'),
        '/p:QwkConfiguration=' + args.config, '/p:QwkUseQuick=true',
        '/p:QwkUseWidgets=' + str('Widgets' in modules).lower(),
        '/p:ConsumerSource=' + str(Path('main.cpp').resolve()),
        '/p:OutDir=' + Path.cwd().as_posix() + '/bin/',
        '/p:IntDir=' + Path.cwd().as_posix() + '/obj/')
    return Path('bin/consumer.exe')


BUILDERS = {
    'qmake': build_qmake,
    'meson': build_meson,
    'xmake': build_xmake,
    'msbuild': build_msbuild,
}


def run_consumer(app, prefix):
    # Restrict the staged runtime paths to the application under test.
    env = os.environ.copy()
    for var in ('QML_IMPORT_PATH', 'QML2_IMPORT_PATH'):
        env.pop(var, None)
    env['QT_QUICK_BACKEND'] = 'software'
    env['QT_QPA_PLATFORM'] = 'windows'
    env['PATH'] = str(prefix / 'bin') + os.pathsep + env['PATH']
    run(app.resolve(), env=env)


def consume(args, prefix):
    data = prefix / args.data / 'QWindowKit'
    integration = data / 'integration'
    modules = ['Quick'] if args.quick_only else ['Widgets', 'Quick']
    if args.system != 'qmake':
        src = HERE.parent / 'qmltypes/consumer/import.cpp'
        code = src.read_text(encoding='utf-8')
        if 'Widgets' in modules:
            code = '#define QWK_WIDGET_HOST\n' + code
        Path('main.cpp').write_text(code, encoding='utf-8')
    mode = 'debug' if args.config.lower() == 'debug' else 'release'
    app = BUILDERS[args.system](args, integration, modules, mode)
    run_consumer(app, prefix)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('system', choices=BUILDERS)
    parser.add_argument('prefix', type=Path)
    parser.add_argument('--data', default='share')
    parser.add_argument('--config', default='Release',
                        choices=['Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel'])
    parser.add_argument('--quick-only', action='store_true')
    parser.add_argument('--make', default='nmake')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=Path.cwd()) as tmp:
        prefix = Path(tmp) / 'relocated SDK'
        shutil.copytree(args.prefix, prefix)
        # Meson requires absolute dependency paths outside the consumer source directory.
        project = Path(tmp) / 'consumer'
        project.mkdir()
        with chdir(project):
            consume(args, prefix)


if __name__ == '__main__':
    main()
