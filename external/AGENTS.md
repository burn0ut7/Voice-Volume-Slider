# Voice Volume Slider Dev

Branch dev uses VoiceVolumeSliderDev (647C19ACB69E7915). The original Workshop addon ends in 7914. Never load both builds together. They share resources, classes and profile settings.

Use `$reforger` and direct Reforger MCP calls. No computer control. Slider depends only on Reforger. Keep GC and ACE dependencies out.

## Where to start

- **Radio simulation** — Start with [Radio architecture](RADIO-ARCHITECTURE.md) for propagation, hardware and voice processing. Keep decisions, priorities and [test status](RADIO-ARCHITECTURE.md#test-status) there. Grade performance and realism separately. Link each pass or failure to its test and scope in [Radio experiments](RADIO-EXPERIMENTS.md). Reopen affected results when behavior changes.
- **Game integration** — Use [Stock radio rollout](RADIO-ROLLOUT.md) for equipment coverage, access, performance checks and release gates. Keep the two private audit projects and all recordings outside Slider.
- **External retransmission** — Use [Field stations](RADIO-RETRANSMISSION.md) for antenna cabling, the A/B controller, receiver ownership and mission events. Scripted radio messages cannot verify audible VoN.
- **Resuming radio research** — If `../../RadioAcousticsLab/RESUME.md` exists locally, use it to find the current test owner, unfinished checks and private evidence.
- **Voice routing and integration** — Read the relevant section of [Voice routing](VOICE-ROUTING.md) for listener controls, vehicle communications, Babel and spectator behavior. Historical experiments in both references can describe superseded behavior.

Files below are under `scripts/game` unless noted.

- `GRAY_Features.c` loads host policy from `$profile:VoiceSliderServer.json`. `GRAY_ListenerSettings.c` stores local preferences in `VoiceSlider.json`. One player gain covers direct and radio. The slider ends at 200%, typed values at 500%.
- `GRAY_VoiceSlider.c` mixes locally. Volume and ears follow the receiving **transceiver** across retunes. A replicated headset caller has a separate stereo return. Callers without a usable body marker still share one return, which also limits individual gain and Babel.
- `GRAY_SpeakerGain.c` encodes per-body state in `IsInPlayerVehicle` before receive callbacks. Keep its encoding synchronized with `sounds/VON/GRAY_Slider.acp` and its signals. Preserve foreign markers. Use true zero graph gain. Native mute can strand direct speech until radio traffic resumes it. Keep `GRAY_VoiceIndicators.c` aligned with audibility.
- `GRAY_Language.c` defaults Babel off. Empty character lists inherit faction languages. Nonempty lists replace unless Add to faction languages is checked. GC Lobby limits Babel to matches. Spectators bypass it both ways. Avoid the legacy GC Babel graph.
- `GRAY_SpectatorVoice.c` provides opt-in radio. Lobby owns phases, bodies and channel UI. Spectators hear living players. Living players must never hear spectator proximity speech.
- `GRAY_VoiceTransmission.c` owns push-to-talk tones. Volume changes and spectator speech stay silent. GC Core suppresses ACE's separate cues when Slider is present. Outside Core, ACE controls its own sounds.
- `Radio/` also handles vehicle endpoints and background audio. Keep racks and intercom out of inventory. Relay bounded event data only while radio PTT is held, including mic silence. Clients play filtered samples. Unknown modded sounds have limited coverage.

## Verification

Restart Workbench if graph changes seem stale. Test nearby direct plus radio, beyond replication, and spectator transitions. Mute the sender in Windows and listen on Workbench. Mixer readings alone cannot verify sound. Keep test helpers outside the addon. Use rate-limited `GRAY_VoiceLog.Warn` with fixed keys.
