# Radio equipment and crew stations

On foot, open the voice wheel and highlight the powered radio. Press `-` to step through the available transmitter powers or `=` to change the antenna. The HUD reports the server's choice. Both dials on the same set share the hardware. A better antenna can help you hear a reply. More transmitter power helps only the outgoing call.

Inside a vehicle, the personal radio still uses its own antenna inside the hull. Choose the rack to use an external aerial. Tuning, power and the panel speaker belong to the vehicle radio. Hold **T** for wired crew communication. Your headset switch and listening preferences stay personal. See [Voice routing](VOICE-ROUTING.md#operating-the-equipment) for the controls.

## Setting up a prefab

| Task | Set this first | Optional changes |
| --- | --- | --- |
| Equip a handheld or pack | In `SCR_RadioComponent`, add `m_GRAYRadioKit` under Radio hardware. Choose **Model**. | Set **Antenna** for the issued item. Set **SpareAntennas** only to narrow or customize the supplied list. |
| Install a vehicle radio | On `GRAY_VehicleComms`, choose **RackInstallation**. | **RackAntenna** replaces a compatible external antenna. **RackMountCm** locates its base. **SecondRackRadio** adds a separate set. |
| Wire a crew | Enable **Intercom** and choose **IntercomSet** on the same component. | Keep **Generic** for the original six selectable circuits. **InitialChannel** selects the starting or shared line. |
| Fit custom equipment to a specific endpoint | Put `m_GRAYRackKit` on the rack prefab's `GRAY_VehicleEndpoint`. | This kit takes precedence over the vehicle's installation and antenna. Height still belongs to the vehicle. |

Existing portables need no configuration. Auto follows prefab ancestry. Unknown sets fall back to the 1 W reference. Radio identity, native tuning limits, delivery range, power and antenna are separate. Changing a hardware preset leaves the underlying Reforger channel plan, routing and encryption key alone. The equipment is simulated on existing entities. It does not spawn a visible replacement antenna or consume inventory space or battery charge.

### Portable choices

| Preset | Power in cycling order | Standard antennas |
| --- | --- | --- |
| PRC-68 | 1 W | 71 cm tape, 15 cm short |
| PRC-77 | 2 W | AT-892 tape, AT-271 sectional |
| R-148 | 1 W | 1.5 m whip |
| R-107M | 5 → 1 W | 1.5 m whip |
| RF-10 | 1 W | 1.5 m or 0.5 m whip |
| `PRC148_FM` | 5 → 0.1 → 0.5 → 1 → 3 W | 122 cm VHF blade, 34 cm broadband, 51 cm dual-band |
| `PRC117F_FM` | 10 → 1 → 5 W | 122 cm blade, 265 cm sectional |
| `FM_25_KHZ`, `FM_12_5_KHZ` | 1 W by default | Reference or a specified feed |

The Soviet R-148 and the US AN/PRC-148 are different sets. Both new US presets use the existing wide analog FM receiver and Modern voice family. The digital experiment remains an explicit choice. Neither the name nor the knob grants access to a digital or hopping waveform.

On the RF-10, the penalty for the compact 0.5 m whip depends on the channel. At 46 MHz one short whip costs about **10.3 dB** compared with the 1.5 m whip. At 48 MHz the gap narrows to **6.9 dB**. The [technical manual, fig. 54](https://vu9967.cz/files/technika/rf-10/spoj_21-57-1_rf-10_technicky_popis_1_dil.pdf#page=54) shows both responses against the same dipole. The game uses the measured differences and preserves the 46 MHz long-whip calibration. See the [RF-10 comparison](RADIO-EXPERIMENTS.md#rf-10-whips).

A **socket** represents the connector, matching unit and supported installation. Matching threads alone do not imply a good electrical match. For example, the short broadband antenna physically fits the MBITR feed but is a poor choice at 46 MHz. At that frequency, changing one end from the deployed VHF blade to the 34 cm antenna costs about **23.7 dB** of signal. Going from 0.1 to 5 W gains only **17.0 dB**. The receiving antenna also admits outside noise, so perceived clarity depends on the noise environment.

To issue a particular set of spares, choose the initial antenna and add entries to **SpareAntennas** in the desired order. The server skips duplicate, empty, out-of-range and incompatible choices. An empty list uses the socket's standard set. **FixedAntenna** locks the assembly, including the ground cable. Select `WHIP_CM` for a deployed length or `INSTALLED_DBI` for measured gain after cable losses. A numeric entry represents an assembly already adapted to that radio. [Units and limits](RADIO-PROPAGATION.md#changing-hardware) apply to the issued item and each spare.

A [ground antenna](RADIO-PROPAGATION.md#ground-antenna) chooses the highest-powered compatible active set. Auto on its cable supplies an adapter. A specific **Socket** requires a matching feed. While connected, the mast replaces the carried antenna for both directions. Power changes still work. Unplugging restores the same carried antenna.

### Installed radios

| RackInstallation | Transmitter and standard aerial | Receiver approximation |
| --- | --- | --- |
| Endpoint | Existing endpoint power and generic 3 m whip | Existing dial model |
| VRC-12 low / high | 5 or 35 W, AS-1729/VRC | PRC-77 |
| R-123M | 20 W, 4 m sectional whip | R-107M |
| Mobile | 5 W, 3 m whip | Existing dial model |
| Air FM | 10 W, low-profile blade or optional airborne whip | Existing dial model |
| Amplified FM | 50 W, 3 m whip | FM 25 |

**One or two sets.** A second dial on a radio shares its power switch, RF output, speaker and transmitter. To install a separate transmitter, choose a prefab in **SecondRackRadio**. Leave it empty for a single set. For two single-channel sets use `Radio_VoiceUSSet.et` or `Radio_VoiceEastSet.et` for each. The [command trucks](VOICE-ROUTING.md#base-game-equipment) use this arrangement. Each set starts with the vehicle preset. A kit on one endpoint prefab can give it different electronics, power steps or an antenna.

**Crew controls.** Operators at any authorized seat or exterior radio connection can retune a set, switch the whole set on or off, and select one dial for its loudspeaker. The VRC low and high presets specify the initial position. Press `-` on either dial to alternate between 5 and 35 W. Vehicle antennas stay as installed. A crew change preserves the settings on the same network. Each operator can still change headset level, ear and intercom locally.

**Loudspeaker.** Press `L` on the selected dial. The wheel shows `Rack 1` or `Rack 2` and the shared `SPK` level. Highlight that dial and use **Left Ctrl + wheel** to change the public level. To change your own headset while the speaker is on, make that dial active and use the same control with the pointer in the centre of the wheel. The HUD identifies the speaker or headset. Changing the speaker to the other dial, switching it off and back on, or leaving the vehicle keeps the knob at its last level. Power loss closes the speaker. Turn it on again after repair. Your headset mute stays private. A nearby listener can follow one speaker at a time. When two panels are on in the same vehicle, a validated transmission on one net takes priority over the idle net. The game still checks radio reception and local audibility.

The [AN/VRC-49 relay control](https://www.radionerds.com/images/2/25/TM_11-5820-401-20-1.pdf#page=38) provides an example of two receiver-transmitters working independently with retransmission off. The [RT-524 has a separate speaker switch](https://www.radionerds.com/images/2/25/TM_11-5820-401-20-1.pdf#page=30). Its [keying circuit](https://www.radionerds.com/images/2/25/TM_11-5820-401-20-1.pdf#page=57) mutes the speaker during transmission. The game applies this to the transmitting set in half-duplex mode. The second radio can still receive. These are gameplay installations. The model omits retransmission wiring, cross-muting of auxiliary receivers and receiver desensitization from a transmitter on a nearby frequency.

Ground racks accept a 1.9 m low-profile antenna, a 2.4 m whip, the [3.2 m AS-1729/VRC assembly](https://www.radiomanual.info/schemi/Surplus_Accessories/AS-1729_antenna_broch.pdf#page=2) or one to four 1 m whip sections. Aircraft accept the 37 cm loaded blade or 1.47 m whip. Incompatible choices retain the installation's standard antenna. A portable cannot obtain a vehicle ground plane by selecting a vehicle socket. For an unusual installation use a fixed endpoint kit with an installed gain.

**Shortened R-123M installations.** The standard setup has four sections. To represent a shorter assembly, select `SECTIONAL_3M`, `SECTIONAL_2M` or `SECTIONAL_1M` under **RackAntenna**. The corresponding signal losses relative to the full assembly are 2.5, 6.0 and 12.0 dB at each end. `EMERGENCY_WIRE_3M` represents an improvised lead with approximately 30 dB of loss. It behaves differently from an upright 3 m whip. These choices describe the supplied equipment. Damage does not automatically install the emergency lead.

The M998 has a 2.4 m assembly mounted 1.09 m above the vehicle origin. Those numbers approximate the visible part on the covered and uncovered vehicles. Its electrical response follows the broad trend of the [Comrod VHF30512DB-HG horizontal gain curve](https://www.comrod.com/wp-content/uploads/VHF30512DB-HG.pdf#page=2). This is an electrical proxy, with a smoothed loss of 5.8, 6.2, 5.3 and 1.5 dB at 30, 50, 62 and 76 MHz. The BTR-70 and UH-1H use their first antenna pivots at 2.12 and 3.54 m. Other stock racks keep the 2.60 m estimate when no reliable attachment was found, including the M1025.

### Vehicle power

The radio and wired crew line run with the engine stopped. Both depend on the vehicle supply. A wreck loses communications. On a vehicle with a power component the game uses its power state. Otherwise one surviving battery is enough, as in Reforger's vehicle power logic. A vehicle without either system stays supplied until destroyed.

Loss of supply removes the controls, releases a keyed rack and disconnects exterior cables. It leaves carried radios alone. After repair, a seated operator regains the same dials and tuning. A deliberately switched-off headset or rack stays off. Reconnect exterior cables manually. The model does not calculate voltage sag, alternator noise, charge consumption or starting current.

### Intercom

**Vehicle** and **Aircraft** connect eligible operators to one crew circuit. **R124** gives the BTR-70 driver internal communication and gives the commander and gunner access to the rack. Selecting **Generic** restores the selectable lines and ordinary crew access. Intercom uses the vehicle's own key. Matching channel numbers in nearby vehicles do not join their circuits. This is a wired service, with no aerial, transmitter wattage, terrain path or FM squelch.

Crew stations use a headset. An exterior jack or a rack installed without an intercom uses a handset. An explicitly enabled vehicle loudspeaker uses the panel speaker output. An explicit rack kit can specify a local output. A speaker does not confer transmit access. The existing [server policy and cable checks](VOICE-ROUTING.md#exterior-actions) govern exterior use.

## Model and sources

- The [US Army Armor School reference, §7-11](https://www.radiomanual.info/schemi/Surplus_Handbooks/Armor_communications-electronics_data_ST24-18-1_1973.pdf#page=85) lists the AT-892 tape, the nominal 10 ft AT-271A with its support and the elevated RC-292. The [sectional whip alone](https://mail.prc68.com/I/AT271.shtml) measures about 2.88 m.
- The [Thales MBITR data sheet](https://www.thalesdsi.com/wp-content/uploads/2018/05/MBITR.pdf#page=3) lists the five power positions. The [operator manual](https://electronicsandbooks.com/edt/manual/Hardware/T/Thales/PRC148/anprc148.pdf#page=14) identifies the TNC connection. For gain, the [Thales catalog, p. 22](https://manuals.plus/m/7e3e83d7d820b59cdbd37e0fadc7d915e3ca9cd0ee9f3cefcb44bca813c3eb12.pdf#page=22) gives part-specific values for 1600629-1, 1600500-1 and 1600707-1. These take precedence over differing figures in the older manual.
- The [Harris applications handbook](https://www.armyproperty.com/Resources/Catalogs/Harris-AN-PRC-117F%28C%29.pdf#page=10) describes the blade and spring-mounted sectional. The [AN/PRC-117F specification](https://www.zsis.hr/UserDocsImages/Sigurnost/pdfs/AN_PRC117F.pdf#page=2) gives variable output up to 10 W in low VHF. The game reduces that to three positions. Both antennas use the length estimate. The shared FM receiver is an approximation of this set's sensitivity and test conditions.
- The [Army VRC-12 data](https://www.govinfo.gov/content/pkg/GOVPUB-D101-PURL-LPS25699/pdf/GOVPUB-D101-PURL-LPS25699.pdf#page=195), [installation manual](https://www.radionerds.com/images/2/25/TM_11-5820-401-20-1.pdf#page=19) and [AS-1729 specification](https://landandmaritimeapps.dla.mil/downloads/milspec/docs/mil-dtl-55288/dtl55288.pdf#page=1) support the two nominal outputs and matched dipole. The [R-123M manual](https://djvu.online/file/sydr7daMd6BVN) and [radio equipment text, §6.3](https://vii.sfu-kras.ru/images/pdf/u26_obshhaya-taktika.pdf#page=187) describe a sectional whip and 20 W class radio. Table 1 of the manual gives planning ranges by section count. The [comparison](RADIO-EXPERIMENTS.md#sectional-vehicle-antennas) explains the effective gains and their limits. The optional 50 W installation represents an [amplified vehicle radio](https://www.radionerds.com/images/1/14/TM_11-43.pdf#page=143).
- The [UH-1H communications reference](https://www.radiomanual.info/schemi/Surplus_Handbooks/Armor_communications-electronics_data_ST24-18-1_1973.pdf#page=54) supports the 10 W class. The [Cooper 21-20-47](https://shop.rojone.com/vhf-fm-am-airborne) provides a length reference for an AS-1703 replacement. The game uses the common length model for the airborne whip. The [Cooper 21-50-02](https://shop.rojone.com/broadband-vhf-uhf-airborne-blade-antenna) and [Comrod 1.9 m option](https://www.comrod.com/wp-content/uploads/VHF302600TB-WB.pdf#page=2) supply representative blade and short vehicle response data. These are proxies for installations with no verified in-game gain pattern.
- The [AN/VIC-1 technical manual](https://www.radionerds.com/images/7/7d/TM_11-5830-340-30.pdf#page=8), [UH-1H operator manual, chapter 3](https://milviz.com/Online_products/Manuals/UH-1H_Flight_Manual.pdf#page=91) and [BTR-70 manual, §§14.1–14.2](https://djvu.online/file/LYF7Atjx61JVF) distinguish the crew circuit from external radios and operator stations. The game uses existing talk, receive and volume controls. It omits detailed control-box switch positions, hot microphones and tube warm-up.

**Gain and geometry.** Named response curves interpolate in dB between published points or smoothed approximations. They replace the ordinary whip length and channel corrections. A measured installed gain also replaces those corrections. Whip efficiency, base height, vehicle shielding and the [ground-wave calculation](RADIO-PROPAGATION.md#radio-hardware) each enter once.

For a direct ray between vertical [short dipoles](https://eng.libretexts.org/Bookshelves/Electrical_Engineering/Electro-Optics/Book%3A_Electromagnetics_II_%28Ellingson%29/09%3A_Radiation/9.04%3A_Radiation_from_a_Hertzian_Dipole), pair gain varies as the fourth power of the cosine of elevation. A modeled 12 dB direct-to-scattered ratio limits the overhead penalty to 12.27 dB. The correction fades in over 2–10 m and as the first Fresnel zone clears. It skips blocked rays, practically level paths and horizontal whips. It applies to the wanted signal and interference, leaving the environmental noise floor unchanged. It does not track aircraft bank, vehicle roll or detailed airframe shadowing.

**Polarization.** If one operator deliberately lays a whip flat and the other keeps it upright, the pair loses about 16.5 dB at 46 MHz in either direction. Two parallel, horizontal whips have no modeled mismatch. The game assumes broadside alignment and does not track the bearing of a horizontal whip. Going prone only lowers the mount. A mission or addon can [set the orientation](RADIO-PROPAGATION.md#laying-the-antenna-flat) on the server. The [comparison with measurements](RADIO-EXPERIMENTS.md#polarization-of-two-whips) explains the limits.

See [hardware checks](RADIO-EXPERIMENTS.md#installed-hardware-and-crew-circuits) for evidence and limits.
