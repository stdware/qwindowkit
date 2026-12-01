# Title-Bar Registration Lifetime

`windows.titlebar` uses production Widgets and Quick agents, their real Win32 window context, and visible HWNDs. The test reparents a registered close button and a hit-test exclusion out of their title bar, for Quick in both visual and QObject ownership, and preserves their scene positions. The test then replaces the title bar in three scenarios:

- The old title bar is destroyed while both registered objects remain alive.
- The old title bar remains alive during the replacement and is destroyed later.
- The registered objects are destroyed before the old title bar.

Destroying the current title bar removes it and unsets its registrations, with the signals of a removal, and the destruction of a replaced title bar emits nothing. The assertions cover public queries, signal counts of the setters and of the destruction, a clean state inside the title-change signal, object survival, repeated setters, consecutive replacements, and new valid registrations. `WM_NCHITTEST` checks that a registered button returns `HTCLOSE` and an exclusion returns `HTCLIENT`, and that both positions return `HTCAPTION` after the replacement. The test is a native-message integration test, not a physical mouse input test or a pixel test.

The fixture uses an explicit window position, `SW_SHOWNOACTIVATE`, a bounded exposure wait, and native-message calls. Windows, items, and agents have scoped cleanup. The test expects eight passes with Widgets and Quick, or five with Widgets alone. The existing runner rejects skips and expected failures, with a process deadline of 15 seconds and a CTest deadline of 20 seconds under the desktop resource lock. Test execution uses no network.

`agents.unit` separately uses the production public agents and delegates with an offscreen base context, on every platform. Its independent survivor case does not delete the registered objects before deleting the title bar. A separate first-assignment case checks that the first title bar unsets registrations created before it. The expected pass count of `agents.unit` is defined in `tests/unit/CMakeLists.txt`.

The implementation records whether a title bar has been assigned, independently of its weak pointer. Cleanup occurs on replacement, which retains the existing destruction notification behavior and avoids destruction callbacks from old title bars. The macOS agent setters already retire their registered system-button area when accepting a replacement title bar, including when the pointer to the old title bar has expired, therefore the macOS implementation requires no change.

```sh
cmake --build build --config Release --target tst_windowagents tst_titlebar
ctest --test-dir build -C Release -R '^(agents.unit|windows.titlebar)$' --output-on-failure
```
