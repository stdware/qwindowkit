# Acrylic API and Failure Regressions

`windows.acrylic` uses production agents and delegates, native HWNDs, and the production Win32 window context. Shared builds compile the private context implementation into the test, and static builds link it from Core. The test expects 92 passes with Widgets and Quick, or 90 with Widgets alone, and rejects skips and expected failures. The process timeout is 15 seconds and the CTest timeout 20 seconds, under the desktop lock. All hosts and agents have scoped cleanup. Test execution downloads nothing.

The controlled component cases inject only capability checks and API results. The cases cover enabling, disabling, and removal from both cached boolean states, unavailable APIs, failed reads and writes, failed margin extension and restoration, rollback failure, explicit retry, a foreign prior backdrop, an untouched private accent policy, the latest QWK margins including the Mica extension and negative margins, replay failure, and inner writes, HWND recreation, or context deletion during either API boundary. The cases assert return values, the cache, the operation order, and the simulated platform state. These cases are not acceptance tests on older Windows versions.

The native Widgets and Quick cases exercise official DWM backdrop reads and writes, switching from Mica and Mica Alt, enabling and disabling, and HWND recreation. Separate forced legacy cases call the real `SetWindowCompositionAttribute` entry point. These cases check the accepted payload and successful frame-margin calls, and do not read back the private accent policy. A forced legacy call on a newer Windows build is not an acceptance test on Windows 11 21H2. No test here asserts rendered pixels, transparency or accessibility settings, or physical mouse input.

## Compatibility and Failure Contract

Build 22621 and later use the documented `DWMWA_SYSTEMBACKDROP_TYPE`. Earlier Windows 11 builds keep the private workaround of the project: `WCA_ACCENT_POLICY = 19`, `ACCENT_ENABLE_ACRYLICBLURBEHIND = 4`, luminosity flags `482`, and a zero gradient in `#AABBGGRR` format. Commit `0e9c2e428fb61953fd8f152125897646fe6fd337` introduced the workaround, which later remained only as reference comments. The current implementation restores an executable legacy path and does not reject build 22000 unconditionally. The Mica `1029` enable and disable branches and their enumeration remain intact.

The official DWM path takes a snapshot of the actual backdrop, sets the requested type, and only then applies the margins. A failed margin call rolls the backdrop back. The private API path applies the margins first and restores the previously successful QWK margins if the setter fails. The private policy is never overwritten if the initial margin call fails. The workaround is not gated on `GetWindowCompositionAttribute`, because a native probe by the author of the `safe-fixes` branch on build 26200 rejected an accent-policy read with error 87 while accepting the corresponding setter. That measurement does not establish read support on every Windows version.

All failed operations return false without committing the requested attribute. If the rollback itself fails, the implementation emits a warning and retains the last successful cache value, and the actual backdrop on the official path or the margins on the private path can then differ. A retry with an explicit boolean, especially `false` to disable, repairs the state. Removing an absent cache entry is a no-op in the base class and cannot repair a failed first application. The implementation contains no hidden retry. Margin tracking covers the writes of QWK, not external raw DWM margin calls. Window generations and successful nested margin updates prevent stale tracking writes, successful inner updates of the same key keep priority, and obsolete or deleted contexts receive no rollback. Related material updates also invalidate an outer material update on success or on failed rollback, which prevents the outer update from overwriting newer Mica, Mica Alt, or blur state. [EFFECTS.md](EFFECTS.md) describes the shared reentry contract and the regressions of adjacent effects.

References:

- [Microsoft DWMWINDOWATTRIBUTE](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/ne-dwmapi-dwmwindowattribute)
- [Private Acrylic fallback of Tauri](https://github.com/tauri-apps/window-vibrancy/blob/dev/src/windows.rs)

```sh
cmake --build build --config Release --target tst_acrylic
ctest --test-dir build -C Release -R '^windows.acrylic$' --output-on-failure
```
