# Native Hit-Test Regression

The test is built with `QWINDOWKIT_BUILD_TESTS=ON` and at least one of Widgets and Quick, and runs with `ctest --test-dir <build> -C Release -R windows.hittest --output-on-failure`. A second build with `QWINDOWKIT_ENABLE_WINDOWS_SYSTEM_BORDERS=OFF` covers the configuration without system borders. The test requires the native Windows QPA and the production Win32 window context, and is not registered if `QWINDOWKIT_FORCE_QT_WINDOW_CONTEXT=ON`.

Each data row starts a separate fixture process with the production window agent. The driver sends time-limited cross-process `WM_NCHITTEST` messages to the real HWND. The checks cover title bars, excluded controls, and client content for windows with a fixed width, a fixed height, both, and neither. For each single-axis constraint, the four edges and the four corners are checked as well.

Quick adds 30 QML transform rows. Each row transforms a title bar, an excluded control, or a system button, either directly or through an ancestor, by enlargement, shrinkage, rotation, nonuniform `transform` scaling, or zero scale. The expected points are calculated independently of the production mapping and include an empty corner inside a rotated bounding rectangle. With both modules enabled, the test has 42 data rows in addition to the Qt Test initialization and cleanup.

`quick.geometry.unit` in `tests/unit` checks the production Quick delegate with items without windows on the offscreen QPA, on every platform. Its 12 cases cover mapped bounding rectangles, mirroring, exact containment, fractional edges, singular transforms, and dynamic changes. That test is a unit test and does not cover native input or rendering.

These tests are native message integration tests. They do not inject mouse input and do not cover actual dragging or resizing, compositor appearance, or the availability of a desktop on GitHub-hosted runners. Fixtures communicate over stdout and require no network or external assets. CTest serializes desktop access through a resource lock. Each fixture has a shutdown deadline, and the driver closes or terminates each child process on failure.
