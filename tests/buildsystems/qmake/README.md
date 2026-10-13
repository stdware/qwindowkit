# qmake Installation and Reconfiguration

`buildsystems.qmake` builds and links a consumer against the installed enabled modules, including Quick. The consumer references the exported meta-object of each selected module. The test is not a GUI or runtime test.

If both Widgets and Quick are available, the nine `buildsystems.qmake.reconfigure.*` tests use one isolated, real QWindowKit build tree under the current test binary directory:

1. `prepare`: configures all modules with tests and examples disabled.
2. `build_core`, `build_widgets`, `build_quick`: build each library in dependency order, with a separate deadline for each cold build.
3. `all`: installs and consumes all modules.
4. `core`: disables both optional modules, then installs and consumes Core.
5. `widgets`: enables Widgets alone, then installs and consumes Core and Widgets.
6. `quick`: switches to Quick alone, then installs and consumes Core and Quick.
7. `restored`: enables both modules again, then installs and consumes all modules.

Each transition reconfigures and builds in the same directory, with a new install prefix and a new consumer build directory. Stale Widgets and Quick `.pri` files must still exist in the library build output after both modules are disabled, therefore deleting the output directory cannot make the regression pass. The installed `.pri` file names must match the enabled targets exactly, and library artifacts must be present only for enabled modules. Every transition builds and links a real qmake consumer.

The fixture uses nested custom installation paths for data, libraries, binaries, and headers. The fixture inherits the Qt installation, the generator and compiler, the StyleAgent setting, the shared or static setting, and the Debug or Release configuration of the parent build. Installed libraries, headers, and install rules come from the production project, without substitute libraries or copies of install scripts. Test execution downloads nothing, and network isolation is not enforced independently.

CTest fixtures order the stages and prevent later stages from running after a prerequisite fails. A resource lock prevents parallel modification of the test tree. Each cold library build stage has a limit of 330 seconds, and each other stage a limit of 540 seconds. Configuration, build, installation, and consumer operations also have explicit subprocess deadlines. The tests use no retries and no skip on failure. Only `prepare` cleans the dedicated test run directory, after resolving its path. Transitions preserve all historical library build outputs. Existing user installation prefixes are never cleaned. Removal of files of disabled modules from an already populated installation prefix is outside the install contract.

The tests run from the developer environment of the compiler:

```sh
ctest --test-dir build -C Release -L reconfigure --output-on-failure --no-tests=error
```

A repetition with Debug, or with a parent configured with `QWINDOWKIT_BUILD_STATIC=ON`, exercises the matching library names, definitions, and static dependencies.
