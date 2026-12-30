# Issued radio presets

In Workbench, load VoiceVolumeSliderDev and put a PRC-148 or PRC-152 in the character's initial inventory. The preset list programs radios already in the loadout. It does not add equipment.

## Where to edit

1. For a faction, select the Faction Manager, expand its factions and select the individual faction entry.
2. For a group, select the placed AI group or edit its prefab.
3. For one role, edit the character prefab used by that role, or select the placed character.

Expand **Radio Presets** and add a **GRAY_RadioPreset** to the array (`m_aGRAYRadioPresets`). Each row defines one memory. The server applies faction rows first, then group rows, then character rows. Later valid entries replace matching channel numbers. Leave the list empty to inherit.

| Field | What to enter |
| --- | --- |
| Radio | Leave blank for all supported handhelds, or pick the exact radio prefab. All matching copies receive the entry. |
| Channel | 1–256 on the PRC-148 or 1–99 on the PRC-152. This is the memory number, independent of frequency. |
| Name | Up to 7 letters, digits, spaces or hyphens on the PRC-148 and 11 on the PRC-152. The PRC-152 also accepts a question mark. Use 7 or fewer shared characters for a common row. Lowercase becomes uppercase. Blank keeps the inherited or factory name. |
| Source | FIXED uses the value below. GROUP uses the assigned group net. FACTION uses the faction radio net. |
| Frequency KHz | For FIXED, enter 49000 for 49.000 MHz, on the radio's tuning grid. |
| Start Here | Select this memory on issue. The last valid checked row wins. With none checked, existing live tuning is left alone. |

## Example

| Scope | Channel | Name | Source | Frequency in kHz | Start Here |
| --- | ---: | --- | --- | ---: | --- |
| US faction | 1 | COMMAND | FACTION | — | Yes |
| US faction | 2 | MED | FIXED | 45250 | No |
| Rifle squad | 3 | SQUAD | GROUP | — | Yes |
| Squad leader character | 86 | EAGLE 1 | FIXED | 50500 | Yes |

The leader starts on EAGLE 1. Other squad members start on SQUAD. Everyone keeps COMMAND and MED. If the group or faction net is unavailable or out of range, the invalid row is skipped. A renamed preset appears in the outgoing voice HUD.

The PRC-148 uses the issued memory's normal bank and position. The PRC-152 recalls a selected start memory in F and keeps quick positions 1–5. The plan is applied once to newly created inventory radios. Dropping, picking up, changing groups or re-equipping an existing radio does not rewrite its memories.

## GC Lobby

Use the faction, original group or resolved slot character prefab. GC Lobby's existing radio list addresses native transceivers. A handheld's many saved memories share one transceiver. Use the Slider list for those memories. An explicit Start Here selection runs after initial group tuning. These settings do not change encryption keys, create nets, or require GC Lobby. Runtime copies of a group that copy only Lobby fields do not inherit Slider's group array. Place shared defaults on the faction or character prefab for those copies.
