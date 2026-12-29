# Build a Milky Way app

Make a small compatibility addon that depends on Slider and the mod that supplies your feature. Keep your code, artwork, camera allocation, permissions and network traffic there. Slider provides the phone, app lifecycle, drawing surface, launcher and touch controls. The only built-in apps are ATAK, Compass, Notes and Settings.

## Register an app

Put these classes in your addon's `Scripts/Game` folder. Replace the example namespace with a permanent one of your own. This sample exists only in the guide.

```c
class Studio_FieldApp : GRAY_MWApp
{
    protected string m_sCaption = "Source 1";

    override void OnDraw(GRAY_MWCanvas ui)
    {
        ui.Label("Source", 48, 154, 48, GRAY_MWCanvas.WHITE, true);
        ui.Label(m_sCaption, 48, 295, 40, GRAY_MWCanvas.CYAN, false, 0, 618);
        ui.AppButton(10, "Rename", 44, 395, 632, true);
        ui.AppButton(20, "Home", 44, 535, 632);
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

## Lifecycle and input

- The phone creates an instance on first open for the local holder. `OnCreate` runs once. `OnResume` runs on each return to the foreground. Use `User()`, `Handset()`, `Callsign()` and `LocationEnabled()` to read the local context.
- Register listeners and acquire resources on resume. Release them in `OnPause`, including when the keyboard, shade, lock screen or another app covers this app. Dismissal and holder replacement also invoke `OnClose`. Avoid keeping the canvas or widgets alive outside the current display.
- `OnUpdate(dt)` runs only in the foreground. Call `Redraw()` after data changes. Redraws rebuild the touch zones. Recreate each active button or zone in `OnDraw`. Use `Notify(text)` for a brief message.
- Coordinates are in panel units. The glass is 720 × 1560 and the usable app area is x 0–720 and y 68–1458. The operating system owns the top and bottom strips. Favor targets roughly 100 units tall.
- `AppButton` and `AppZone(id, x, y, width, height)` send `OnAction(id)`. Pass a final `true` to `AppZone` for raw gestures. Implement `OnTouch(int control, GRAY_EPanelEvent phase, vector position, int wheel)`. Handle PRESS, DRAG, RELEASE, CANCEL and TURN. Store the initial position and value at press, use displacement while held, and restore the original value on cancellation. Drag coordinates can extend outside the glass.
- For a scrolling page, call `float offset = ui.AppList(230, 260 + rows.Count() * 128)`, draw `ui.AppRow(id, title, 310 + index * 128 - offset)` for each row, then call `ui.EndAppList()`. Use a single list per page. The second argument is the bottom of the unscrolled content in panel coordinates. The shell supplies a thumb, page controls and drag handling.
- Return true from `OnBack()` to handle an internal page. The default returns to Home. `OpenApp(id)` queues a foreground change. Built-in destinations are `slider.atak`, `slider.compass`, `slider.notes` and `slider.settings`. Use `slider.home` for the launcher.
- `EditText(field, title, initial, limit)` requests up to 72 characters. Only one launch or text request may be pending. Handle the result in `OnText` after resume. Check `saved` before committing changes.

## Native layouts and camera feeds

Use one rectangular surface per draw. `ui.AppLayout(resource, x, y, width, height)` returns the mounted widget or null. Bind meaningful child widgets, including their layout slots. Use app zones over visual controls to receive the same in-world interaction as the rest of the phone.

`ui.CameraView(camera, x, y, width, height, fps)` accepts a valid camera from the supplying mod. Alternatively call `ui.CameraIndex(world, index, x, y, width, height, fps)` for an existing secondary view. The display accepts indices 0–31, rejects the current player view, defaults to 24 fps and clamps to 1–30 fps. Supply coordinates entirely inside the app area. Draw a disconnected state if the call returns false. On loss of signal, access or the camera, request a redraw without the feed. Release your camera when paused. The supplying addon owns camera lifetime, synchronization and every gameplay permission, including validation of remote actions on its server.

See [app callbacks](../scripts/game/MilkyWay/GRAY_MWApp.c), [discovery](../scripts/game/MilkyWay/GRAY_MWAppCatalog.c), [drawing API](../scripts/game/MilkyWay/GRAY_MWCanvas.c) and [the player guide](MILKY-WAY.md).
