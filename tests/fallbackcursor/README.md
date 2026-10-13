# Qt Fallback Cursor Regression

These Windows-only tests select the production `QtWindowContext` through the existing context factory and construct real Widgets and Quick agents with their production delegates. Shared builds compile the unchanged private fallback implementation into the executable, and static builds link the library implementation.

`fallbackcursor.offscreen` is a component test. `fallbackcursor.windows` uses real Windows QPA windows and native handle destruction and recreation. Mouse and leave events are delivered synchronously through the event delivery of Qt. These tests are not physical input tests or cursor pixel tests. Execution requires no network access and no additional dependencies. Both tests enforce a process deadline of 40 seconds, a CTest timeout of 45 seconds, exact pass counts, and no skips or expected failures. RAII destroys all windows and agents, and the Windows test holds the desktop resource lock.

With both modules enabled, each run requires 70 passes: initialization and cleanup, 32 cases per module, two Widgets inheritance cases, and two cases that delete the agent from a QWidget cursor-change callback during takeover and restoration. The cases cover standard shapes, color pixmaps, monochrome bitmaps, hotspots and image content, consecutive edges, release, client area and leave, hide, maximize, constraints, flags, handle recreation, repeated ownership, application writes during ownership, and both destruction orders of host and agent, including an agent owned by the host. True parent inheritance is checked directly with a production `WidgetItemDelegate` and a child widget, because top-level widgets in Qt do not inherit the cursor of their parent. The default top-level test separately checks the restoration of `WA_SetCursor` after the deletion of the agent.

The ownership contract saves the first complete cursor until ownership ends. Application cursor writes during that interval are temporary and do not replace the snapshot. An inherited widget resumes inheritance, including parent changes made during ownership. Quick constraint and state signals restore the cursor immediately. QWidget state and hide events restore the cursor immediately, but the QWidget constraint setters do not emit the QWindow constraint signals, therefore constraints and fixed-size flags are checked again at the next mouse event. Cursor updates otherwise keep the existing behavior of the move and resize state machine of the fallback context. A destroyed host never receives a restored cursor.

The tests run after `tst_fallbackcursor` and `tst_qtwindowcontext` are built:

```sh
ctest --test-dir build -C Release -R "^(fallbackcursor\.|core.qtwindowcontext.unit)" --output-on-failure
```
