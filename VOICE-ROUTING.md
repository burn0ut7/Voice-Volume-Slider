# Voice routing investigation

Reforger 1.9.0.42. Standalone prototype. The original slider is preserved at tag `slider-pre-routing-20261222` (9423e2f). No Lobby changes are needed for this experiment.

## What the player controls

* T + wheel selects Direct off, 10 m, 50 m (default), or 100 m. These are playback limits. The server must already be delivering speech. At or beyond the selected range the direct gain is exactly zero.
* In the VON menu use left Ctrl + wheel or left shoulder + D-pad up/down for received radio volume, 0–100% in tens. This affects every radio on this listener together. Zero silences the voice and noise bus. Nearby direct speech is independent. The separate roger beep and raw event are outside this control.
* Direct off leaves radio transmission available. Neither control stops microphone capture or guarantees that other clients never receive packets. For silence across both paths both must be closed. Already queued audio, replication latency and the 100 ms local refresh can delay transitions.

## Why zero could get stuck

The old OnReceive wrote a single WCS_VonRange for all talkers. A distant speaker could zero the mix for everyone. The next packet needed to reach the same callback to undo it. Missing remote bodies skipped both the update and inherited callback. Increasing the level also called ResetVON.

In the local game Ghidra analysis, 0x1402A2AD0 checks the sender record and packet count. It optionally updates position from the character, then calls 0x1407EE060 before dispatching the script event via 0x1402A42A0. A false return skips the callback. A muted receiver can take a separate path to the event without playback. Counting callbacks cannot establish audibility.

0x1407EE060 samples source inputs via 0x1407EE780 and appends data. With its +0x71 flag clear, it can return false when the audio handle query at 0x14090A450 falls below a threshold. 0x140143680 initializes that threshold to pow(10, -3). The query reaches a cached audio calculation at 0x140E78CC0. This supports a callback feedback failure. It does not prove that one specific mixer gain always drives that query. The prototype never uses 0.001 as an audible floor.

The controller now updates remote player gains from the player registry independently of callback delivery. It releases owned markers when a body changes or leaves. The direct signal converter defaults to zero. Two sets of 21 small offsets near the endpoints of IsInPlayerVehicle encode gain per character. These values are control data only. They preserve the nearest boolean endpoint and avoid Babel's marker pair. The radio slider writes a separate shared variable on input, after the voice and noise mix. There is no social mute, capture reset or OnReceive override.

## Audience limits

The dedicated server registers Rpc_SendVoiceData at 0x140280610. Its handler 0x140282780 iterates other players, compares squared distance to a component radius squared, and adds nearby VoN components. Eligible radio modes additionally construct a radio message and use spatial routing before dispatching the resulting entries via 0x1402821B0. Those addresses are build-specific static analysis, with no binary modifications.

The generated VoNComponent API exposes capture, communication method, transmit radio and notification callbacks. No recipient list, packet veto, decoded samples or per-stream playback handle was found. BaseTransceiver and BaseRadioComponent expose native frequency, range, power, key and mute controls. RadioSpatialSystem documents the server spatial cache. A missing replicated character can remove the signal source even when the receiver still has a sender record and radio path. Native stream inputs may retain previous values on source loss. The default-zero converter protects an unmarked input, not a stale one.

For actual group delivery, use dedicated tuned transceivers for each audience and enforce membership where the server controls radio configuration. Preserve native power, range and key checks. Keep the direct path in the design even during radio transmission. Frequency separation alone is not access control. A universal frequency plus a client mixer cannot guarantee selective delivery or reliable individual filtering beyond character replication. Do not force every character to replicate just for voice.

Babel and this slider both need the character VoN Filename and the same carrier signal. Keep them separate during evaluation. For integration use one graph and one owner encoding gain and language together. Test vehicle transitions and any competing signal writers first. An engine-provided per-stream input keyed by sender ID or a server recipient filter would remove the main limitations.

## Evidence and multiplayer acceptance

Workbench loaded the slider test world in edit mode, reloaded scripts and resolved the controller component, audio project and all four profile distances. Reload also logged an unrelated reference to the unloaded Babel world and a PacejkaPlotTool leak. Offline checks covered all 42 signal intervals in float32, six unmarked/foreign inputs, audio connections and the distance recovery model. These are not live voice measurements.

Use three clients on a dedicated server with the slider alone. Record isolated voice output or meter it before ambient mix. Require zero signal for the muted path after buffers drain, including push-to-talk release. A quiet residual fails.

1. Hold direct continuously and cycle 50 → 10 → off → 10 → 50 at 5 m. Verify recovery without releasing PTT. Walk out and back at each range.
2. Overlap a muted and audible speaker. Reverse packet order and swap profiles. The audible voice must remain unchanged.
3. Separate the radio sender beyond direct range. Cycle radio 100 → 0 → 100 during one transmission. Repeat beyond character replication, then return, respawn and change vehicles.
4. At close range mute each path separately and then both. Test held speech and release. Repeat with different radio frequencies, power off and a user-muted player. Compare with vanilla.
5. Check frame cost at mission population. Reject deployment on stale audio, gain flutter, marker interference with vehicle sounds or cross-speaker leakage.
