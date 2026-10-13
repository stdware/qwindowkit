# Widgets border lifetime regression

`widgetborder.lifetime` exercises the production Windows Widgets border handler and the shared event dispatcher through the context factory. A recording context requests the Windows 10 workaround on every Windows version and counts calls of `drawWindows10BorderNative()`. The offscreen Qt platform keeps execution independent of the desktop. The test is a component test: it does not verify the automatic workaround selection on Windows 10, native message delivery, or GDI and DWM pixels.

Thirteen cases cover UpdateRequest and Expose delivery, consuming filters, deletion of only the agent, deletion of the window with or without its agent, nested deletion, and deletion of the agent in the event handler of the widget. Assertions check event delivery counts, draw counts, object lifetimes, and the suppression of later shared filters. Normal delivery draws once, and destruction prevents the final draw. A receiver that survives the destruction of the agent still receives its event.

Each case runs in its own child process, therefore a lifetime failure cannot corrupt later cases. The standard runner `tests/unit/RunTest.cmake` requires all 15 Qt Test passes, including initialization and cleanup, rejects skips, and limits the suite to 30 seconds inside the CTest timeout of 45 seconds. Each child has bounded start, completion and kill waits. The test requires Widgets, Windows system borders and Qt Test, and it uses no network, desktop input or system setting.

```sh
cmake --build build --config Release --target tst_widgetborder --parallel 4
ctest --test-dir build -C Release -R '^widgetborder.lifetime$' --output-on-failure --no-tests=error
```

The companion suite `core.dispatchlifetime.unit` checks the destruction and the immediate address reuse of shared and native dispatchers, including nested callbacks, on every platform.

The test originates from commit `d70f354` of the `safe-fixes` branch. The port to `main` replaces the former draw hook with `drawWindows10BorderNative()`. The ported test has not been run, because the development machine of the port runs macOS.
