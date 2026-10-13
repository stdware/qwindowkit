# Installed CMake Package Contracts

`buildsystems.qtmajor` generates the production configuration template with Qt 5 and Qt 6 build metadata, for both shared and static packages. Twelve fresh consumer caches test the matching major version alone, both major versions with the wrong one first, and only the wrong major version. The consumers start with a conflicting `QT_VERSION_MAJOR`. The assertions check the selected major version, the public targets, and the Qt 6 private targets required for static links. Configurations with only the wrong major version must fail during the lookup of the matching Qt package.

The Qt packages and export targets in this matrix are discovery substitutes. The matrix does not compile or link Qt 5 binaries, does not check ABI compatibility, and does not require two Qt installations. The ordinary `buildsystems.cmake` test compiles and links a separate consumer against the real staged installation and the local Qt toolchain. Test execution is offline. Each configuration has a timeout of 30 seconds, and CTest limits the matrix to 420 seconds.

```sh
ctest --test-dir build -C Release -R '^buildsystems\.(qtmajor|cmake)$' --output-on-failure --no-tests=error
```

The package records its build-time major version as `QWindowKit_QT_VERSION_MAJOR` and requests the Qt targets of that version directly. The package does not require consumers to use the same Qt patch version and does not select Qt 5 or Qt 6 again from the search paths of the consumer.

The installed component names are `Core`, `Widgets`, and `Quick`, which are case-sensitive. `QWindowKit_AVAILABLE_COMPONENTS` lists the modules built into the installation. Missing required or unknown components reject the package before the Qt lookup, with a diagnostic that names the missing and the installed components. Missing optional components, including installed modules whose Qt dependencies are not found, have a false `QWindowKit_<Component>_FOUND` and do not reject usable required modules. Without a component selection, the configuration resolves the dependencies of every installed module. With an explicit selection, consumers link only the requested and found components, because the common export file still declares all installed targets.

`buildsystems.components.*` configures independent C++ consumers against the real staged installation. Its nine cases cover all present modules, the default selection, Core alone, missing and unknown required components, missing optional components, a quiet failure, a successful lookup after a failure, and a missing optional Qt dependency. Successful consumers link the selected libraries and are not executed. Failures of required components must be normal configuration errors with the diagnostic of the package, not timeouts. Each configuration has a timeout of 120 seconds and each build a timeout of 240 seconds, and CTest limits each case to 420 seconds. The fixture locates the installed configuration directly, therefore custom library directories such as `lib64` work on Windows as well.

These tests are intended to run in separate build trees with Core only, Core and Widgets, and Core and Quick, to exercise real missing modules, and with all modules enabled. Shared and static builds use the same cases. All installable targets must be built before the tests run. Static Quick installations also require the generated target of the QML resource object.

```sh
ctest --test-dir build -C Release -R '^buildsystems\.(qtmajor|components\.|cmake)' --output-on-failure --no-tests=error
```

These tests are package discovery and compile and link checks. They do not test window behavior, QML runtime registration, binary compatibility across Qt major versions, or platforms and toolchains absent from the machine that runs them.
