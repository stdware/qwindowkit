# Windows Effect Failure Contract

`windows.effects` runs production Widgets and Quick agents and delegates against real HWNDs. Component cases substitute only the capability and API boundary of the Win32 window context. Shared builds compile that private implementation into the executable, and static builds link it from Core. The test expects 205 passes with Quick, or 204 with Widgets alone, with no skips or expected failures. The process limit is 15 seconds and the CTest limit 20 seconds, and the test holds the desktop resource lock. Scoped hosts clean up their windows. Test execution downloads no dependencies.

## Component Coverage

- Mica, Mica Alt, legacy Mica, blur, dark mode, and border color: enabling and disabling (two colors for border color), both previous states, setter rejection, cache preservation, and explicit retry. Boolean removal is included. Removal of an invalid border color retains the existing rejection behavior.
- Material margin failures, failed restoration, previously successful negative margins, rejection of the first write, and unavailable backdrop capability.
- Successful and failed HWND replay, updates of the same key, HWND replacement, and context deletion during setters and margin calls.
- Cross-material reentry, including Acrylic as caller and callee, failed inner material requests, and failed setters whose callback writes newer extra margins.

These tests assert public results, the cache, and controlled side effects. The legacy Mica cases assert attribute **1029** and four-byte BOOL true and false payloads, and keep the private compatibility route executable. The cases do not constitute acceptance on build 22000.

## Native Coverage and Limits

Widgets and Quick call the real APIs for enabling, disabling, recreation, and switching between Mica, Mica Alt, and Acrylic. Mica, Mica Alt, Acrylic, and dark mode are read back through DWM. Blur checks the policy payload accepted by the real composition setter. Border color checks the payload accepted by the real DWM setter, because on build 26200, measured by the author of the `safe-fixes` branch, the getter returned E_INVALIDARG despite a successful setter. Neither accepted payload checks nor DWM readback establish the correctness of rendered pixels.

No case here verifies physical input, material appearance, theme or accessibility changes, the native branches of Windows 7, 8, and 10, or native Mica 1029 on build 22000. These platform and visual acceptance checks remain separate. The tests require no network, but this suite does not enforce network isolation independently.

## Implementation Boundaries

Mica, Mica Alt, and blur apply the margins before their effect setter. A failed initial margin call leaves the effect untouched. A rejected setter restores the last successfully applied QWK margins, unless a callback applied newer margins. A failed restoration returns false and emits a warning, and no requested value is committed. The previously cached value can then differ from the native margins. Margin tracking cannot account for direct DWM margin writes by an application.

Old Mica retains `_DWMWA_MICA_EFFECT = 1029` for enabling and disabling. Acrylic retains its path with `WCA_ACCENT_POLICY = 19`, state `4`, and luminosity flags `482`. The left-only `QMargins(65536, 0, 0, 0)` material workaround is retained. The `DwmEnableBlurBehindWindow` path for versions before Windows 8 still exists and now checks the HRESULT. Neither private material has a new getter prerequisite.

Dark mode first checks the per-window DWM write, then updates the existing process-wide menu policy and flushes the themes. The app-mode functions return prior policy values, not HRESULT success codes. Border color propagates the failure of the DWM setter directly.

Related material updates share a revision guard. Successful nested updates, and partial state left by a failed nested rollback, supersede an older update, which must not resume or roll back over that work. A rejected inner call with restored state leaves the outer call eligible to commit. A successful newer margin write can also interrupt an older margin call. Interruptions return false and can leave partial native state without a new cached value. Successful inner writes of the same key still take precedence. Replaced HWNDs and deleted contexts receive no further writes. The existing Quick resize workaround completes its restoration while the HWND is current, before the interrupted material request is reported.

A retry with an explicit value after a failure repairs the native state. Removal of an absent cache entry is a no-op in the base class. The implementation introduces no hidden retry, no global effect-selection model, and no exclusive-material cache.

```sh
cmake --build build --config Release --target tst_effects
ctest --test-dir build -C Release -R '^windows.effects$' --output-on-failure
```
