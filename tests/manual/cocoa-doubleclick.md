# Cocoa Title Bar Double-Click Acceptance

## Contract and Static Review

The English and Chinese tutorials document clearing `Qt::WindowMaximizeButtonHint` as the opt-out from maximization. The production Qt fallback context checks the flag before both maximizing and restoring. The Cocoa context once read the same flags but discarded them, which allowed either transition despite the opt-out. The Cocoa guard now uses the flag together with the existing fullscreen check.

The rule is a policy of the QWindowKit custom title bar. It does not mean that the Qt button hint alone forbids every native or programmatic state change. Qt documents the flag as a maximize-button hint, with a separate macOS fullscreen-button hint: [Qt window flags](https://doc.qt.io/qt-6/qt.html#WindowType-enum). Native macOS title bars offer configurable double-click actions: [Apple Desktop & Dock settings](https://support.apple.com/en-nz/guide/mac-help/mchlp1119/mac). The Cocoa event filter of QWindowKit does not consult those preferences. The fix preserves the maximize and restore policy of the filter and honors the documented opt-out.

Both UI modules reach the same Cocoa event filter. `WidgetItemDelegate` reads `QWidget::windowFlags()` and `windowState()` and writes `setWindowState()`. `QuickItemDelegate` reads `QQuickWindow::flags()` and `windowStates()` and writes `setWindowStates()`. The decision has no branch specific to a Qt major version. The existing guards for the left button, the draggable area, fixed size, and fullscreen remain. Only the maximized bit is toggled, and the other state bits are preserved. The new condition introduces no callback, no stored state, no exported symbol, and no change of hook lifetime. The mouse move and release state machine and the native button handlers are unchanged.

## Required Native Acceptance

Status: pending. The automated tests do not exercise real double-click input on the Cocoa QPA.

The acceptance runs on a local macOS desktop with the Cocoa QPA and `QWINDOWKIT_FORCE_QT_WINDOW_CONTEXT=OFF`. Core, Widgets, and Quick are built with a supported Qt 5.15.2 or later configuration and with a supported Qt 6.6.2 or later configuration. The report records the exact macOS, SDK, compiler, and Qt versions, and coverage of another combination is not inferred. Each run exercises a real QWidget with WidgetWindowAgent and a real QQuickWindow with QuickWindowAgent, each with a registered custom title bar.

Each case sets explicit window flags, including `Qt::CustomizeWindowHint` where required, and verifies their readback beforehand. If Qt hides or recreates the window after a flag change, the window is shown again. The initial states are established programmatically, each native transition is allowed to settle, and both the Qt state and the visible geometry are recorded. The input is a real double-click without drag, away from the native traffic-light buttons. A fixed-size case sets equal minimum and maximum sizes on both axes.

| Maximize hint | Initial state | Input, location, constraint | Expected QWindowKit action |
| --- | --- | --- | --- |
| Present | Normal | Left double-click, draggable title | Maximize |
| Present | Maximized | Left double-click, draggable title | Restore |
| Absent | Normal | Left double-click, draggable title | No state change |
| Absent | Maximized | Left double-click, draggable title | No state change |
| Either | Fullscreen | Left double-click, draggable title | No state change |
| Either | Normal | Left double-click, fixed-size window | No state change |
| Either | Normal or maximized | Right or middle double-click | No double-click state toggle |
| Either | Normal or maximized | Left double-click, client area | No state change |
| Either | Normal or maximized | Left double-click, hit-test-visible title child | No state change |
| Either | Normal or maximized | Left double-click, hidden, disabled, or unregistered title | No state change |

The excluded child is an inert item without an application-defined action. Right-button presses can have their own system menu behavior, therefore state changes from them are inspected separately. For eligible cases, two double-clicks must return the window to the initial state with unrelated state bits preserved. The cases are repeated after clearing and re-enabling the flag on the same window, after hide and show, and after any resulting native handle change. All windows are restored or closed between cases, and each transition wait is bounded, for example to five seconds. An unavailable input capability or a timeout is an incomplete or failing case, not a pass.

The cases are repeated with each native title bar double-click preference available on the tested macOS version. The custom title bar must retain the documented QWindowKit policy. The native traffic-light actions must keep working independently. The report captures the state and geometry before and after each row and lists every unavailable case.

The regression is demonstrated by running the two rows without the hint on the parent revision and on the fix with identical setup. The parent revision is expected to toggle the state, and only an actual native run can establish that result. The acceptance remains open until the required native builds and behavior checks pass.
