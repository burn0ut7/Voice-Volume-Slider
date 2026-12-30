# Build a Milky Way app

Make a small compatibility addon that depends on Slider and the mod that supplies your feature. Keep your code, artwork, camera allocation, permissions and network traffic there. Slider provides the phone, app lifecycle, drawing surface, launcher and touch controls. The only built-in apps are ATAK, Compass, Notes and Settings.

## Register an app

Put these classes in your addon's `Scripts/Game` folder. Replace the example namespace with a permanent one of your own. This sample exists only in the guide.

```c
class Studio_FieldApp : GRAY_MWAdaptiveApp
{
    protected string m_sCaption = "Source 1";

    protected void Caption(GRAY_MWCanvas ui, GRAY_MWRect area)
    {
        float x = area.X + area.W * 0.5;
        float y = area.Y + area.H * 0.5;
        ui.Box(area.X, area.Y, area.W, area.H, GRAY_MWCanvas.PANEL, 24);
        ui.Center("Source", x, y - 58, 36, GRAY_MWCanvas.DIM);
        ui.Center(m_sCaption, x, y + 36, 62, GRAY_MWCanvas.CYAN, true, area.W - 52);
    }

    override void DrawPanes(GRAY_MWCanvas ui, GRAY_MWRect first, GRAY_MWRect second)
    {
        Caption(ui, first);
        ui.AppKey(10, "Rename", second.Split(false, 0), true);
        ui.AppKey(20, "Home", second.Split(false, 1));
    }

    override void OnAction(int control)
    {
        if (control == 10)
            EditText(1, "Source name", m_sCaption, 24);
        else if (control == 20)
            OpenApp("slider.home");
    }

    override void OnText(int field, string text, bool saved)
    {
        if (field == 1 && saved && !text.IsEmpty())
        {
            m_sCaption = text;
            Redraw();
        }
    }

    override bool SupportsGlance()
    {
        return true;
    }

    override void OnGlance(GRAY_MWCanvas ui)
    {
        Caption(ui, ui.View().Content(40));
    }
}

class Studio_FieldProvider : GRAY_MWAppProvider
{
    override void Register(GRAY_MWAppCatalog apps)
    {
        apps.Add("studio.field", "Field", Studio_FieldApp, "FD", 0xFF77C7C3);
    }
}
```

The local catalog discovers provider subclasses on first use. Providers and app classes need parameterless construction. Keep `Register` free of side effects. One provider may register several apps. Return values from `Add` tell you about immediate rejection. Duplicate IDs remove every claimant when discovery finishes.

API version 1 accepts `Add(id, title, appType, badge, color, icon, api)`. IDs are 3–96 characters, contain at least one dot between nonempty segments and use lowercase ASCII letters, digits, underscores, hyphens and dots. Slider reserves `slider.`. Titles are 1–64 characters. Pick a short title that fits the dock. The optional icon is an image resource name from your addon. Supply up to two badge characters and an opaque color as a fallback.

Positions persist by ID, so a title or icon can change. Keep the same ID when updating the same app. A missing app leaves an empty space and returns there when available. Deliberately dropping another app in that space swaps the saved positions.

## One layout for both grips

Extend `GRAY_MWAdaptiveApp` and implement `DrawPanes` once. The first pane sits above the second in portrait and to its left in landscape. Override `SplitRatio()` to change the first pane's share. For a full-screen app, override `OnDraw` and use `ui.View().Content(24)` to inset the safe area by 24 units. The two approaches share one app instance, one launcher entry and one set of control IDs.

| Display | Size in logical units | Safe bounds, left/top to right/bottom |
| --- | --- | --- |
| Handheld portrait | 720 × 1560 | (0, 40) to (720, 1520) |
| Handheld landscape | 1560 × 720 | (62, 40) to (1560, 680) |
| Chest display | 1560 × 720 | (62, 28) to (1498, 704) |

- `ui.View().Quarter()` returns 0 in portrait and 1 in camera-left landscape. The system keys share the bottom 40 units with the gesture handle. Opening them leaves the content area and touch transform unchanged. Drawing and touch already use the same upright coordinate system. Leave screen rotation to Slider.
- `OnViewportChanged(view)` runs before the first foreground draw and when a later draw uses a different quarter. Keep selection, drafts and camera ownership in the app. Recompute rectangles as you draw. Rotation alone does not restart the app.
- Use `rect.Split(across, index, fraction, gap)` for two subregions. Set `across` to true for columns, false for rows, and use 0 and 1 as indices. `rect.Fit(16.0 / 9.0)` centres a video rectangle at its original aspect ratio. Use its `X`, `Y`, `W` and `H` for both the feed and its touch zone.
- Existing `GRAY_MWApp` providers keep their portrait units in a fitted panel when the handset turns. To adopt the full width, derive from `GRAY_MWAdaptiveApp` or override `SupportsLandscape()` and return true after adapting the layout.

### Scrolling in a pane

Use one list per draw. The list needs at least 340 × 240 units. Pass the bottom of the unscrolled content in screen coordinates. Slider supplies the scrollbar, page controls, wheel and drag handling. For example, draw this list inside `DrawPanes` with an array of titles called `rows`.

```c
float offset = ui.AppListIn(second, second.Y + rows.Count() * 120 + 24);
foreach (int index, string title : rows)
    ui.AppRow(100 + index, title, second.Y + 72 + index * 120 - offset);
ui.EndAppList();
```

### Read-only chest view

Return true from `SupportsGlance()` and draw a summary in `OnGlance(ui)`. Stowing pauses the open app. The carrier can draw from that paused instance without launching it, resuming it or sending it input. Use cached values safe to show while paused. Close live feeds in `OnPause`. The chest display has its own landscape viewport and preserves the hand angle. Locked phones keep the carrier closed.

Try the sample by adding **Field** to the dock. Rename the source, rotate while the keyboard is open, save, then stow the phone and look down. The carrier should show your caption. Raise the phone to edit again. Test both changes of orientation, a diagonal grip and the navigation handle before publishing.

## Lifecycle and input

- The phone creates an instance on first open for the local holder. `OnCreate` runs once. `OnResume` runs on each return to the foreground. Use `User()`, `Handset()`, `Callsign()` and `LocationEnabled()` to read the local context.
- Register listeners and acquire resources on resume. Release them in `OnPause`, including when the keyboard, shade, lock screen or another app covers this app. Dismissal and holder replacement also invoke `OnClose`. Avoid keeping the canvas or widgets alive outside the current display.
- `OnUpdate(dt)` runs only in the foreground. Call `Redraw()` after data changes. Redraws rebuild the touch zones. Recreate each active button or zone in `OnDraw`. Use `Notify(text)` for a brief message.
- Keep targets about 100 units tall. Use `ui.AppKey(id, title, rect)` to centre a button in a rectangle.
- `AppButton` and `AppZone(id, x, y, width, height)` send `OnAction(id)`. Pass a final `true` to `AppZone` for raw gestures. Implement `OnTouch(int control, GRAY_EPanelEvent phase, vector position, int wheel)`. Handle PRESS, DRAG, RELEASE, CANCEL and TURN. Store the initial position and value at press, use displacement while held, and restore the original value on cancellation. Drag coordinates can extend outside the glass.
- Portrait apps may keep using `AppList(top, end)` with `AppRow` and `EndAppList`. For a list beside a feed or controls, use `AppListIn` as shown above.
- Return true from `OnBack()` to handle an internal page. The default returns to Home. `OpenApp(id)` queues a foreground change. Built-in destinations are `slider.atak`, `slider.compass`, `slider.notes` and `slider.settings`. Use `slider.home` for the launcher.
- `EditText(field, title, initial, limit)` requests a single line of up to 72 UTF-8 bytes. The handset handles physical keyboard focus, the touch keypad and field limits. Enter confirms and Escape cancels. Only one launch or text request may be pending. Handle the result in `OnText` after resume. Check `saved` before committing changes.

## Native layouts and camera feeds

Use one rectangular surface per draw. `ui.AppLayout(resource, x, y, width, height)` returns the mounted widget or null. Bind meaningful child widgets, including their layout slots. Use app zones over visual controls to receive the same in-world interaction as the rest of the phone.

`ui.CameraView(camera, x, y, width, height, fps)` accepts a valid camera from the supplying mod. Alternatively call `ui.CameraIndex(world, index, x, y, width, height, fps)` for an existing secondary view. The display accepts indices 0–31, rejects the current player view, defaults to 24 fps and clamps to 1–30 fps. Supply coordinates entirely inside the app area. Draw a disconnected state if the call returns false. On loss of signal, access or the camera, request a redraw without the feed. Release your camera when paused. The supplying addon owns camera lifetime, synchronization and every gameplay permission, including validation of remote actions on its server.

See [app callbacks](../scripts/game/MilkyWay/GRAY_MWApp.c), [discovery](../scripts/game/MilkyWay/GRAY_MWAppCatalog.c), [drawing API](../scripts/game/MilkyWay/GRAY_MWCanvas.c), [viewport and rectangles](../scripts/game/MilkyWay/GRAY_MWViewport.c) and [the player guide](MILKY-WAY.md).
