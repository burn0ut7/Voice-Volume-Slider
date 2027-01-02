// A request is owned by one endpoint. Ignore late completions if its
// player, room or seat changed during a long break in reception.
class GRAY_FieldCover
{
	protected ref GRAY_RadioCover m_Request;
	protected IEntity m_Body;
	protected float m_Due;
	protected float m_fCabinMHz;
	protected vector m_At;
	int State;
	int Probes;

	void Reset()
	{
		m_Request = null;
		m_Body = null;
		m_Due = 0;
		State = 0;
	}

	int Sample(IEntity body, float now, float mhz = 46, bool rack = false)
	{
		if (body != m_Body || now > m_Due + 600)
			Reset();
		if (!body)
			return 0;
		// A rack and a handheld can share an operator. A mast outside the
		// hull neither needs rays from this seat nor replaces its cached answer.
		if (rack && CompartmentAccessComponent.GetVehicleIn(body))
			return GRAY_RadioCover.OUTSIDE;
		m_Body = body;
		vector pos = body.GetOrigin();
		if (m_Request)
		{
			if (m_Request.State == GRAY_RadioCover.PENDING && now < m_Due + 250)
				return State;
			if (vector.DistanceSq(pos, m_At) < 16)
				State = m_Request.State;
			m_Request = null;
		}
		int kind = GRAY_RadioCover.Kind(State);
		bool retune = m_fCabinMHz != mhz && (kind == GRAY_RadioCover.ROOF || kind == GRAY_RadioCover.EXPOSED);
		if (now >= m_Due || retune)
		{
			m_fCabinMHz = mhz;
			m_Due = now + 400;
			m_At = pos;
			Probes++;
			m_Request = new GRAY_RadioCover();
			m_Request.Probe(body, pos + Vector(0, GRAY_FieldLink.Height(body), 0), false, mhz);
			if (m_Request.State != GRAY_RadioCover.PENDING)
			{
				State = m_Request.State;
				m_Request = null;
			}
		}
		return State;
	}

	static float Loss(int state, BaseWorld world, vector antenna, float mhz)
	{
		if (state == GRAY_RadioCover.ROOM)
			return GRAY_RadioWalls.Loss(world, antenna, mhz);
		return GRAY_RadioCover.Vehicle(state);
	}
}

// Optional receive-side propagation for normal radio VON. Only active
// transmissions are sampled. No discovery traffic or delivery changes.
class GRAY_FieldLink
{
	int Sender;
	int KHz;
	BaseTransceiver Dial;
	GRAY_HandheldRadioComponent PanelReceiver;
	GRAY_ASIPConsole Manpack;
	int TxCode;
	GRAY_SpeakerReceiver Speaker;
	GRAY_MonitorReceiver Monitor;
	// Weak, owned by this receiver's reports. Retunes and expiry still apply.
	GRAY_HardwareHint Report;
	// A complete miss for this sender and dial lasts until Hardware accepts
	// a report for them. Frequency and age are checked on every lookup.
	bool NoReport;
	ref GRAY_RepeatedSignal Repeated;
	float Native;
	// Relative speech amplitude for an authorized, co-channel caller.
	float Share = 1;
	float Last;
	float Due;
	float Surveyed;
	// Noise in the receiver in ordinary countryside, in dBm.
	float Base = -116;
	// Sum of the two installed antenna gains in dB, before angular loss.
	float Antennas;
	// 0 is the original Hybrid ridge fit. 1 is the Site model with ground height
	// above the surroundings, delta-Bullington terrain, woods and towns.
	static const int HYBRID = 0;
	static const int SITE = 1;
	// Use the same terrain model for replicated and predicted transmitters.
	static const int RIDGES = 2;
	static int Model = RIDGES;
	protected int m_Used = -1;
	protected int m_iGearKHz, m_iTxFit, m_iRxFit, m_iTxModel, m_iRxModel;
	protected bool m_bTxRack, m_bRxRack;
	protected float m_fPowerDbm;
	float TerrainLoss;
	int TxModel;
	int RxModel;
	int SpeechMode;
	bool Mesh;
	GRAY_MeshGrant Route;
	int TxFit;
	int RxFit;
	int TxAntenna;
	int RxAntenna;
	float TxLoss;
	float RxLoss;
	// Applied pair loss. Crossed antennas use discrimination in place of
	// the vertical pattern. It does not attenuate diffuse external noise.
	float ElevationLoss;
	protected float m_fUprightLoss;
	GRAY_VerticalCut TxCut;
	GRAY_VerticalCut RxCut;
	bool TxRack;
	bool RxRack;
	// Weak vehicle references, refreshed with the path. Motion and flutter
	// follow the same point without resolving seats on every control tick.
	IEntity TxMount;
	IEntity RxMount;
	vector TxFeed;
	vector RxFeed;
	float PowerMW = 1000;
	float ExcessLoss;
	float TxAGL;
	float RxAGL;
	float HeightGain;
	static const int REFRESH_MS = 250;
	int Detail = 1;
	int Limit = 128;
	float TunedMHz;
	float BuildingLoss;
	// The receiving end's share of it.
	float RxBuilding;
	int TxCover;
	int RxCover;
	float Separation;
	vector LastTx;
	vector LastRx;
	float ReceivedDbm;
	int Measures;
	ref GRAY_FieldCover Transmitter = new GRAY_FieldCover();
	int Reads;
	bool Ready;
	bool Remote;
	float Began;
	float Shown;
	float SampleAge;
	ref GRAY_RadioPath Path = new GRAY_RadioPath();
	// Path effects and listener noise, separate from the dry link budget.
	ref GRAY_RadioRealism Real = new GRAY_RadioRealism();
	ref GRAY_LinkReport Reception = new GRAY_LinkReport();
	// Only valid for an eligible projection during the current control.
	float ProjectedChange;

	// Keep the original menu indices for recorded trials.
	static int Pick(int choice)
	{
		if (choice == 1)
			return HYBRID;
		if (choice == 2)
			return RIDGES;
		return SITE;
	}

	// A trained operator bends the whip back to vertical in every stance, so lying down
	// only lowers it. See RADIO-EXPERIMENTS.md#antennas-and-stance.
	static float Height(IEntity body)
	{
		ChimeraCharacter soldier = ChimeraCharacter.Cast(body);
		if (!soldier && body && body.FindComponent(SCR_RadioComponent))
			return 0.2;
		if (!soldier || !soldier.GetCharacterController())
			return 1.5;
		// The seated character origin follows the seat, not the ground.
		if (GRAY_RadioCabin.Seated(body))
			return GRAY_RadioCabin.HEAD;
		int stance = soldier.GetCharacterController().GetStance();
		if (stance == ECharacterStance.PRONE)
			return 0.38;
		if (stance == ECharacterStance.CROUCH)
			return 1.05;
		return 1.5;
	}

	void Measure(IEntity txBody, IEntity rxBody, int cover, float now, GRAY_HardwareHint hint = null, bool verify = false, GRAY_RetransmissionPort site = null)
	{
		Remote = false;
		SampleAge = 0;
		Surveyed = now;
		Measures++;
		Due = now + REFRESH_MS;
		Limit = 128;
		if (Detail == 0)
		{
			Limit = 64;
			Due = now + 500;
		}
		else if (Detail == 2)
		{
			Limit = 256;
			Due = now + 200;
		}
		BuildingLoss = 0;
		RxBuilding = 0;
		Separation = 0;
		int originCover = Transmitter.Sample(txBody, now, KHz * 0.001, TxRack);
		Ready = false;
		TxMount = null;
		RxMount = null;
		TxFeed = vector.Zero;
		RxFeed = vector.Zero;
		if ((!txBody && (!hint || now >= hint.Expires)) || !rxBody || !Dial || !Dial.GetRadio() || KHz <= 0)
		{
			ReceivedDbm = 0;
			return;
		}
		float tx;
		vector at;
		if (txBody)
		{
			at = txBody.GetOrigin();
			tx = Height(txBody);
		}
		else
		{
			Remote = true;
			SampleAge = now - hint.Sampled;
			at = hint.Locate(rxBody.GetWorld(), now);
			tx = hint.Height;
			originCover = hint.TxCover;
			Transmitter.State = originCover;
		}
		float rx = Height(rxBody);
		vector receiver = rxBody.GetOrigin();
		if (TxRack)
		{
			int txCm = GRAY_VehicleStation.DEFAULT_MOUNT_CM;
			if (txBody)
			{
				at = GRAY_VehicleStation.RackPosition(txBody, txCm, TxMount, TxFeed);
			}
			tx = txCm * 0.01;
			if (hint)
				tx = hint.Height;
			if (GRAY_RadioCover.Kind(originCover) == GRAY_RadioCover.ROOF || GRAY_GroundAntenna.Of(TxMount))
				originCover = GRAY_RadioCover.OUTSIDE;
		}
		if (Monitor)
		{
			receiver = Monitor.Point;
			rx = Monitor.Height;
			cover = Monitor.State;
		}
		else if (site)
		{
			receiver = site.Origin;
			rx = site.Height;
			cover = GRAY_RadioCover.OUTSIDE;
		}
		else if (RxRack)
		{
			int mountCm;
			receiver = GRAY_VehicleStation.RackPosition(rxBody, mountCm, RxMount, RxFeed);
			rx = mountCm * 0.01;
			if (GRAY_GroundAntenna.Of(RxMount))
				cover = GRAY_RadioCover.OUTSIDE;
		}
		// Two handhelds in one cabin hear each other directly.
		if (txBody && !Monitor && !TxRack && !RxRack && GRAY_RadioCover.Vehicle(cover) > 0 && CompartmentAccessComponent.GetVehicleIn(txBody) == CompartmentAccessComponent.GetVehicleIn(rxBody))
		{
			cover = GRAY_RadioCover.OUTSIDE;
			originCover = GRAY_RadioCover.OUTSIDE;
		}
		Evaluate(rxBody.GetWorld(), at, receiver, tx, rx, cover, RxRack, originCover, verify);
	}

	// Isolate the link calculation so field trials can replay the same poses.
	void Evaluate(BaseWorld world, vector a, vector b, float tx, float rx, int cover, bool rack, int originCover = 0, bool fresh = false, GRAY_VerticalCut receiveCut = null)
	{
		Ready = false;
		bool txMoved = a[0] != LastTx[0] || a[2] != LastTx[2];
		bool rxMoved = b[0] != LastRx[0] || b[2] != LastRx[2];
		LastTx = a;
		LastRx = b;
		Separation = vector.Distance(a, b);
		if (rack && GRAY_RadioCover.Kind(cover) == GRAY_RadioCover.ROOF)
			cover = GRAY_RadioCover.OUTSIDE;
		TxCover = originCover;
		RxCover = cover;
		if (KHz <= 0)
			return;
		RxBuilding = GRAY_FieldCover.Loss(cover, world, b + Vector(0, rx, 0), KHz * 0.001);
		BuildingLoss = RxBuilding + GRAY_FieldCover.Loss(originCover, world, a + Vector(0, tx, 0), KHz * 0.001);
		int model = Model;
		bool moved = fresh || model != m_Used;
		if (!moved)
		{
			float tolerance = Math.Clamp(Separation * 0.02, 0.1, 2);
			// At the FM fringe a one-metre step can move the path across squelch.
			if (Math.AbsFloat(ReceivedDbm + Real.Total - Squelch()) <= 3)
				tolerance = Math.Min(tolerance, 1);
			moved = Path.NeedsTerrain(a, b, Limit, tolerance, false);
		}
		m_Used = model;
		bool surfaceChanged;
		if (!moved && txMoved)
			moved = !Path.RefreshEnd(world, a, true, surfaceChanged);
		if (!moved && rxMoved)
			moved = !Path.RefreshEnd(world, b, false, surfaceChanged);
		if (moved)
		{
			Path.UseSite = model != HYBRID;
			Path.Ridges = model == RIDGES;
			Path.Detailed = model == HYBRID;
			Path.Sample(world, a, b, Limit, false);
			Reads++;
		}
		float txY = a[1] + tx;
		float rxY = b[1] + rx;
		bool heights = !moved && (surfaceChanged || Path.Bent() || Path.HeightsChanged(txY, rxY));
		if (moved || heights)
			Path.Analyze(txY, rxY);
		bool coverChanged = !moved && Path.RefreshCover(world);
		bool retune = coverChanged || TunedMHz != KHz * 0.001;
		if (moved || heights || retune)
		{
			TunedMHz = KHz * 0.001;
			Path.Tune(TunedMHz);
			Real.InvalidateGround();
		}
		bool geometry = moved || heights || txMoved || rxMoved || retune;
		if (geometry)
		{
			TxAGL = txY - Path.Ground[0];
			RxAGL = rxY - Path.Ground[Path.Segments];
			if (Path.UseSite && txY == Path.Source[1] && rxY == Path.Listener[1])
				ExcessLoss = Path.LocalGround;
			else
				ExcessLoss = GRAY_RadioPath.FlatGround(TunedMHz, Path.Distance, TxAGL, RxAGL);
			HeightGain = 0;
			if (TxAGL != 1.5 || RxAGL != 1.5)
				HeightGain = GRAY_RadioPath.FlatGround(TunedMHz, Path.Distance, 1.5, 1.5) - ExcessLoss;
			TerrainLoss = Path.Hybrid;
			if (model != HYBRID)
				TerrainLoss = Path.Site;
		}
		UpdateHardware();
		GRAY_VerticalCut txCut = GRAY_Antenna.Cut(TxAntenna);
		if (!receiveCut)
			receiveCut = GRAY_Antenna.Cut(RxAntenna);
		bool changedCut = txCut != TxCut || receiveCut != RxCut;
		if (changedCut)
		{
			TxCut = txCut;
			RxCut = receiveCut;
			Real.InvalidateGround();
		}
		if (geometry || changedCut)
			m_fUprightLoss = GRAY_Antenna.Elevation(Path, TxCut, RxCut);
		ElevationLoss = GRAY_Antenna.PairPattern(TxFit < 0, RxFit < 0, m_fUprightLoss, TunedMHz);
		ReceivedDbm = m_fPowerDbm + Antennas - Path.Free - ExcessLoss - TerrainLoss - BuildingLoss - ElevationLoss;
		Ready = true;
	}

	//------------------------------------------------------------------------------------------------
	// Recompute the nominal link budget on a retune or a change at either
	// terminal. Moving endpoints still update the full path and angular gain.
	protected void UpdateHardware()
	{
		if (m_iGearKHz == KHz && m_iTxFit == TxFit && m_iRxFit == RxFit
			&& m_iTxModel == TxModel && m_iRxModel == RxModel && m_bTxRack == TxRack && m_bRxRack == RxRack)
			return;

		m_iGearKHz = KHz;
		m_iTxFit = TxFit;
		m_iRxFit = RxFit;
		m_iTxModel = TxModel;
		m_iRxModel = RxModel;
		m_bTxRack = TxRack;
		m_bRxRack = RxRack;
		PowerMW = GRAY_RadioKit.Power(TxFit, TxModel);
		TxAntenna = GRAY_RadioKit.Aerial(TxFit, TxModel, TxRack);
		RxAntenna = GRAY_RadioKit.Aerial(RxFit, RxModel, RxRack);
		TxLoss = GRAY_Antenna.Loss(TxAntenna, TunedMHz, TxRack);
		RxLoss = GRAY_Antenna.Loss(RxAntenna, TunedMHz, RxRack);
		Antennas = -TxLoss - RxLoss;
		Base = GRAY_RadioHardware.Thermal(RxModel) + GRAY_RadioRealism.Usual(TunedMHz, RxModel, RxRack, RxLoss);
		m_fPowerDbm = GRAY_RadioHardware.PowerDbm(PowerMW);
	}

	static float Fade(float margin)
	{
		float x = Math.Clamp((margin + 6) / 24, 0, 1);
		return x * x * (3 - 2 * x);
	}

	//------------------------------------------------------------------------------------------------
	// Use the same applied fade as the link report. Receiver noise does
	// not turn another transmitter into a weaker source of interference.
	float SignalDbm()
	{
		float signal = ReceivedDbm + Real.Power;
		if (GRAY_RadioRealism.Fading)
			signal += Real.Fade;
		return signal;
	}

	// A short impulse competes with the instantaneous carrier. Continuous
	// receiver noise belongs in the noise floor, not in that comparison.
	float PulseStrength()
	{
		if (!Ready || Real.Pulse <= GRAY_RadioStatic.NONE)
			return 0;
		return GRAY_RadioStatic.Hit(Real.Pulse, SignalDbm());
	}

	// A voice packet and a background event must listen through the same
	// physical receiver. Keep the device, not a copy of its switch positions.
	void BindReceiver(BaseTransceiver dial, GRAY_SpeakerReceiver speaker = null)
	{
		m_iGearKHz = 0;
		Dial = dial;
		Speaker = speaker;
		SpeechMode = GRAY_RadioKit.SpeechMode(dial, speaker);
		PanelReceiver = GRAY_HandheldRadioComponent.FromDial(dial);
		Manpack = null;
		if (!speaker)
			Manpack = GRAY_ASIPConsole.From(dial);
	}

	//------------------------------------------------------------------------------------------------
	bool Blocked()
	{
		return (Repeated && !Repeated.Live) || (PanelReceiver && PanelReceiver.ReceptionBlocked());
	}

	//------------------------------------------------------------------------------------------------
	// The switch controls analog squelch, never the digital decoder's C/N.
	bool ReadRoute(float now)
	{
		Route = GRAY_MeshReceiver.Find(Sender, Dial, KHz, now);
		if (!Route)
		{
			Ready = false;
			return false;
		}
		if (!Ready)
		{
			SpeechMode = GRAY_ERadioSpeech.DIGITAL_VOICE;
			m_iGearKHz = 0;
			TunedMHz = GRAY_MPU5Plan.AddressCentre(KHz);
			Base = GRAY_MeshPath.Sensitivity(GRAY_MPU5Plan.AddressWidth(KHz));
			Ready = true;
		}
		ReceivedDbm = Base + Route.Margin;
		Reception.Signal = ReceivedDbm;
		return true;
	}

	protected int ReceiverCode()
	{
		if (Speaker)
			return Speaker.ReceiverCode();
		if (Manpack)
			return GRAY_RadioHardware.PanelCode(Manpack.Kind(), Manpack.Controls());
		return RxModel;
	}

	//------------------------------------------------------------------------------------------------
	float OpenAt(bool digital = false)
	{
		if (Manpack || Speaker)
		{
			int code = ReceiverCode();
			if (GRAY_RadioHardware.OpenMonitor(code))
				return 0;
			if (code == GRAY_RadioHardware.FALCON_NOISE || code == GRAY_RadioHardware.FALCON_AM)
			{
				// Five steps about the rated sensitivity. The spacing is a
				// game calibration, not a published detector measurement.
				int level;
				if (Speaker)
					level = Speaker.NoiseLevel();
				else
					level = (Manpack.Circuit() >> 16) & 7;
				return GRAY_RadioHardware.OpenAt(RxModel) + (Math.ClampInt(level, 1, 5) - 3) * 2;
			}
		}
		if (!PanelReceiver || digital || SpeechMode == GRAY_ERadioSpeech.DIGITAL_VOICE)
			return GRAY_RadioHardware.OpenAt(RxModel);
		if (PanelReceiver.Monitor())
			return GRAY_RadioHardware.DetectorAt(TxModel, RxModel);
		return GRAY_RadioHardware.OpenAt(RxModel) + PanelReceiver.SquelchOffset();
	}

	// Received level that opens this receiver in ordinary countryside, in dBm.
	float Squelch(bool digital = false)
	{
		if (Mesh)
			return Base;
		return Base + OpenAt(digital);
	}

	//------------------------------------------------------------------------------------------------
	// An explicit kit chooses the decoder. Stock radios inherit analog FM.
	// Only the diagnostic bench can substitute another default.
	bool DigitalVoice(bool inherited)
	{
		if (SpeechMode == GRAY_ERadioSpeech.DIGITAL_VOICE)
			return true;
		if (SpeechMode == GRAY_ERadioSpeech.ANALOG_FM)
			return false;
		return inherited;
	}

	//------------------------------------------------------------------------------------------------
	// Clarity of the voice out of this receiver, from 0 to 1. The squelch follows the signal over
	// noise, so another transmitter can hold it open while it drowns the voice.
	float Quality(bool digital = false, float lead = 200, GRAY_FMParts parts = null, bool tracking = false)
	{
		if (parts)
			parts.Clear();
		// Isolated bench. An unresolved link cannot establish power.
		if (!Ready || Blocked())
			return 0;
		if (Mesh)
		{
			if (!Route)
				return 0;
			return Route.Quality;
		}
		// The untoned carrier still contributes its full interference power.
		// Unknown/legacy transmitters do not assert tone defeat.
		if (!GRAY_RadioHardware.Compatible(TxCode, ReceiverCode()))
			return 0;
		float level = ReceivedDbm + Real.Total;
		// Digital voice uses the same RF link, with a steeper decode curve.
		if (digital)
		{
			float decoded = Fade(level - Squelch(true));
			if (Repeated)
				return decoded * Repeated.InputQuality();
			return decoded;
		}
		return Recover(level - Base, TxModel, RxModel, lead, parts, tracking, OpenAt(), Repeated);
	}

	//------------------------------------------------------------------------------------------------
	static float Clarity(float carrier, int txModel, int rxModel, float lead = 200, GRAY_FMParts parts = null, bool tracking = false, float adjustment = 0)
	{
		return Recover(carrier, txModel, rxModel, lead, parts, tracking, GRAY_RadioHardware.OpenAt(rxModel) + adjustment);
	}

	//------------------------------------------------------------------------------------------------
	// Capture is solved independently on each frequency. A recovered beat
	// on the uplink is still part of the modulating audio on a clean output.
	float AudibleLead(float outputLead)
	{
		if (Repeated)
			return Math.Min(outputLead, Repeated.InputLead);
		return outputLead;
	}

	static float Recover(float carrier, int txModel, int rxModel, float lead, GRAY_FMParts parts, bool tracking, float gate, GRAY_RepeatedSignal repeated = null)
	{
		if (tracking)
			gate -= GRAY_RadioHardware.SquelchBand(rxModel);
		if (carrier < gate)
			return 0;
		float voice = GRAY_RadioHardware.Voice(carrier, txModel, rxModel, lead, parts);
		if (repeated)
			voice = repeated.Combine(voice, parts);
		if (voice < GRAY_RadioHardware.BURIED)
			return 0;
		return Math.Clamp(voice / GRAY_RadioHardware.CLEAN, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	// Two PRC-68s in ordinary countryside at 46 MHz, for the listening benches.
	static float ReferenceNoise(float mhz = 46)
	{
		return GRAY_RadioHardware.Thermal(GRAY_RadioHardware.PRC68) + GRAY_RadioRealism.Usual(mhz, GRAY_RadioHardware.PRC68, false);
	}

	//------------------------------------------------------------------------------------------------
	static float ReferenceSquelch()
	{
		return ReferenceNoise() + GRAY_RadioHardware.OpenAt(GRAY_RadioHardware.PRC68);
	}

	//------------------------------------------------------------------------------------------------
	static float Analog(float dbm)
	{
		return Clarity(dbm - ReferenceNoise(), GRAY_RadioHardware.PRC68, GRAY_RadioHardware.PRC68);
	}
}

// Only the strongest two decodable powers are needed to find the best
// competitor for any caller. An anonymous carrier can never own the dial.
class GRAY_CarrierPair
{
	protected GRAY_FieldLink m_Strongest;
	protected float m_fBest, m_fSecond;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		m_Strongest = null;
		m_fBest = -float.MAX;
		m_fSecond = -float.MAX;
	}

	//------------------------------------------------------------------------------------------------
	void Offer(GRAY_FieldLink row, float level)
	{
		if (level > m_fBest)
		{
			m_fSecond = m_fBest;
			m_fBest = level;
			m_Strongest = row;
		}
		else if (level > m_fSecond)
			m_fSecond = level;
	}

	//------------------------------------------------------------------------------------------------
	float Other(GRAY_FieldLink row, float foreign)
	{
		if (m_Strongest == row)
			return Math.Max(m_fSecond, foreign);
		return Math.Max(m_fBest, foreign);
	}
}

class GRAY_RadioField
{
	// Up to eight *new* paths in one frame, always stop after the first
	// elapsed millisecond. Retain four rows after the channel goes quiet.
	static const int ACQUIRE_PATHS = 8;
	protected static const int RETAIN_LINKS = 4;
	protected static const int MAX_REFRESH = 3;
	protected static const int PRIORITY_METRES = 300;
	protected static const int PRIORITY_LOAD = GRAY_FieldLink.REFRESH_MS / GRAY_RadioResponse.STEP;
	// A route can remain ambiguous after a particular voice has gone quiet.
	static const int RELEASE_MS = 70;
	static const int ROUTE_MS = 150;
	// How long a call may wait silently for its sender's position, in ms.
	static const int GRACE = 750;
	ref array<ref GRAY_FieldLink> Links = {};
	ref GRAY_RadioSignalMeter Meter = new GRAY_RadioSignalMeter();
	ref GRAY_RadioResponse Response = new GRAY_RadioResponse();
	protected ref GRAY_RadioSignalBus m_Bus;
	protected ref GRAY_FieldCover m_Receiver = new GRAY_FieldCover();
	protected float m_LastPacket;
	protected ref map<int, GRAY_FieldLink> m_mRecent = new map<int, GRAY_FieldLink>();
	protected float m_fReclaimAt;
	protected float m_Next;
	protected float m_Tick;
	protected int m_Cursor;
	protected int m_iFirstPath, m_iPriority;
	protected bool m_bBacklog;
	protected bool m_On;
	protected bool m_Quiet;
	protected bool m_Error;
	protected float m_Plain;
	protected BaseTransceiver m_Wire;
	protected float m_fSharedWire;
	protected bool m_bWired;
	protected bool m_bDefaultDigital;
	protected int m_iVoiceWindow = ROUTE_MS;
	protected float m_Retry;
	protected bool m_Late;
	// Senders whose position never arrived. Their speech is not held back again.
	protected ref array<int> m_Unplaced = {};
	protected GRAY_FieldLink m_Owner;
	// A small power reversal can change the voice balance without retuning
	// the shared transmitter EQ. Never use this reference to pick RF power.
	protected GRAY_FieldLink m_Timbre;
	// Co-channel capture belongs to the receiving set.
	ref GRAY_RadioCapture Rivals = new GRAY_RadioCapture();
	protected int m_iChallenger;
	protected float m_fChallengeAt;
	protected float m_fLastChallenge;
	bool Held;
	// Only an acquired, measured analog carrier can use the lower closing threshold.
	bool Tracking;
	int HeldTicks;
	int Cover;
	float Lead;
	int Scans;
	// One outstanding request for this receiver, not a queue per caller.
	protected GRAY_FieldLink m_Verify;
	protected ref GRAY_CarrierPair m_Projected;
	protected ref GRAY_CarrierPair m_Confirmed;
	protected bool m_bEarlyTurn;
	protected bool m_bSpare;
	protected int m_iSampleStart;
#ifdef ENABLE_DIAG
	int RayRequests;
	int RayChecks;
	int RayDeferred;
	int RayExpired;
	int RayCrossings;
	int RaySamples;
	int RayReused;
#endif
	int Fallback;
	int Collisions;
	bool Collision;
	bool Busy;
	protected int m_iRadioCallbacks;
	protected int m_iOverdueCallbacks;
#ifdef ENABLE_DIAG
	ref GRAY_VoiceTrace Trace;
	protected int m_iOverlapControls;
	protected int m_iHandoffs;
#endif

	void GRAY_RadioField()
	{
		m_Bus = new GRAY_RadioSignalBus(true, Meter);
	}

	// Open the radio untreated. Only for voices this field cannot judge.
	void Clear()
	{
		m_Verify = null;
		Tracking = false;
		m_iChallenger = 0;
		Held = false;
		if ((m_On || m_Quiet || m_bWired) && !m_Bus.Restore())
		{
			m_Error = true;
			Busy = false;
		}
		m_bWired = false;
		m_On = false;
		m_Quiet = false;
		m_Owner = null;
		Collision = false;
	}

	// The radio's resting state. The engine can play a packet before the first script tick
	// sees it, so an open bus would let the start and tail of a dead call through.
	void Hush()
	{
		m_Verify = null;
		Tracking = false;
		m_bWired = false;
		m_iChallenger = 0;
		Held = false;
		if (m_Error)
			return;
		if (!m_Quiet && !m_Bus.Mute())
		{
			if (!m_Late)
				GRAY_VoiceLog.Warn("field.mute", "Radio could not be closed between calls. Retrying");
			m_Late = true;
			m_On = false;
			m_Owner = null;
			return;
		}
		m_Quiet = true;
		m_On = false;
		m_Owner = null;
		Collision = false;
	}

	protected bool Waiting(GRAY_FieldLink row, float now)
	{
		// A route waiting for its first terrain slot is not a missing sender.
		// Never use that delay as permission to open an untreated channel.
		return !row.Ready && (row.Due == 0 || (now - row.Began < GRACE && !m_Unplaced.Contains(row.Sender)));
	}

	// True when no current call has a usable signal, on any dial.
	protected bool Dead(float now, bool digital)
	{
		foreach (GRAY_FieldLink row : Links)
		{
			if (now - row.Last >= 150 || Waiting(row, now))
				continue;
			if (!row.Blocked() && (!row.Ready || row.Quality(row.DigitalVoice(digital)) > 0))
				return false;
		}
		return true;
	}

	// Audio may not be ready when the field starts.
	void Rest(float now)
	{
		if (m_Quiet || m_On || m_Error || now < m_Retry)
			return;
		m_Retry = now + 500;
		Hush();
	}

	//------------------------------------------------------------------------------------------------
	static int GameplayMode()
	{
#ifdef ENABLE_DIAG
		int choice = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_FIELD);
		if (choice)
			return choice - 1;
		return GRAY_ListenerSettings.Get().FieldRadio;
#else
		return 1;
#endif
	}

	//------------------------------------------------------------------------------------------------
	static int PathDetail()
	{
#ifdef ENABLE_DIAG
		int choice = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_FIELD_DETAIL);
		if (choice)
			return choice - 1;
#endif
		return GRAY_Features.PathDetail();
	}

	//------------------------------------------------------------------------------------------------
	int VoiceChain()
	{
#ifdef ENABLE_DIAG
		return DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_CHAIN);
#else
		return GRAY_RadioResponse.PreferredChain();
#endif
	}

	// A single crew circuit can color speech, but never runs the RF solver.
	// Concurrent radio or a second terminal requires the shared plain path.
	void Intercom(float now, BaseTransceiver dial = null)
	{
		if (m_Error)
			return;
		if (m_bWired && now >= m_Plain)
		{
			Clear();
			if (m_Error)
				return;
		}
		if (now < m_Plain && m_Wire != dial)
			m_fSharedWire = now + ROUTE_MS;
		m_Wire = dial;
		m_Plain = now + ROUTE_MS;
		Busy = true;
		if (!dial || now < m_fSharedWire || now - m_LastPacket < ROUTE_MS)
		{
			Clear();
			return;
		}
		if (m_bWired)
			return;
		if (m_Quiet || m_On)
			Clear();
		if (m_Error || VoiceChain() != GRAY_RadioResponse.HARDWARE)
			return;
		m_bWired = true;
		if (!m_Bus.Wired(GRAY_RadioKit.Intercom(dial), GRAY_RadioKit.Listen(dial, 0)))
		{
			Clear();
			GRAY_VoiceLog.Warn("field.intercom", "Wired audio unavailable, using the shared voice path");
		}
	}

	// Retire existing traffic on a newly keyed physical set at the key edge.
	// Other radios and an active wire keep their own receive state.
	void Inhibit(GRAY_RadioDuplex policy, float now)
	{
		float latest = now - ROUTE_MS;
		bool changed;
		foreach (GRAY_FieldLink row : Links)
		{
			if (policy.BlocksDial(row.Dial))
			{
				row.Shown = 0;
				if (now - row.Last < ROUTE_MS)
				{
					row.Last = now - ROUTE_MS;
					changed = true;
				}
			}
			else
				latest = Math.Max(latest, row.Last);
		}
		if (!changed)
			return;
		m_LastPacket = latest;
		m_Next = now;
		m_iChallenger = 0;
		Held = false;
		Collision = false;
		Rivals.Reset();
		if (now < m_Plain)
			return;
		if (now - latest >= RELEASE_MS)
		{
			Meter.Count(0);
			Hush();
			Busy = false;
		}
		else if (m_Owner && policy.BlocksDial(m_Owner.Dial))
			Clear();
	}

	// True while this call can be heard. Hold briefly so a fading call does not blink.
	bool Passes(int sender, BaseTransceiver dial, int freq, float now)
	{
		if (m_Error)
			return true;
		foreach (GRAY_FieldLink row : Links)
		{
			if (row.Sender != sender || row.Dial != dial || row.KHz != freq)
				continue;
			if (row.Blocked())
				return false;
			// Let the native display time out a finished call that was heard.
			if (now - row.Last >= 150)
				return row.Shown > 0;
			bool open = false;
			if (m_On && row == m_Owner)
				open = Response.Open;
			else if (m_On)
			{
				GRAY_FieldLink known = row;
				float share = ShareFor(sender, dial, freq, now, known);
				if (GRAY_RadioCapture.Suppressed(share))
					return false;
				open = row.Ready && row.Quality(Response.Digital) > 0;
			}
			else if (!m_Quiet)
				open = !row.Ready || row.Quality(row.DigitalVoice(m_bDefaultDigital)) > 0;
			if (open)
				row.Shown = now;
			return row.Shown > 0 && now - row.Shown < 400;
		}
		return false;
	}

	// Readouts need a measured path. A filter-only call has no valid dBm.
	GRAY_FieldLink Heard()
	{
		if (m_On && m_Owner && m_Owner.Ready)
			return m_Owner;
		return null;
	}

	protected ref array<ref GRAY_HardwareHint> m_Hints = {};
	protected ref GRAY_FieldCover m_SpeakerCover;

	//------------------------------------------------------------------------------------------------
	void Hardware(int sender, BaseTransceiver dial, int freq, int equipment, vector position, vector speed, WorldTimestamp stamp, float now, float delay, int fit = 0)
	{
		if (delay >= GRAY_HardwareHint.LIFE)
			return;
		GRAY_HardwareHint hint;
		// Keep reports that arrived before speech. A new identity can
		// reclaim a stale report, but never a current antenna fit.
		for (int i = m_Hints.Count() - 1; i >= 0; i--)
		{
			GRAY_HardwareHint item = m_Hints[i];
			if (item.Sender == sender && item.Dial == dial)
			{
				hint = item;
				break;
			}
			if (!item.Dial || now >= item.Expires)
				m_Hints.Remove(i);
		}
		if (!hint)
		{
			hint = new GRAY_HardwareHint();
			m_Hints.Insert(hint);
		}
		if (!hint.Accept(freq, equipment, position, speed, stamp, now, delay, fit))
			return;
		hint.Sender = sender;
		hint.Dial = dial;
		foreach (GRAY_FieldLink row : Links)
		{
			if (row.Sender != sender || row.Dial != dial)
				continue;
			row.NoReport = false;
			if (row.KHz == freq
				&& (!row.Ready || row.TxModel != hint.Model || row.TxCode != hint.TxCode || row.TxRack != hint.Rack || row.TxFit != hint.Fit))
				row.Due = 0;
		}
	}

	//------------------------------------------------------------------------------------------------
	// The recorder flags packets waiting beyond the grace period for their
	// first solve. Missing-position fallback has its own counter.
	void CallbackTotals(out int delivered, out int overdue)
	{
		delivered = m_iRadioCallbacks;
		overdue = m_iOverdueCallbacks;
	}

	//------------------------------------------------------------------------------------------------
	protected void ContinueCall(GRAY_FieldLink row, float quality, float now)
	{
		if (!row.Ready && row.Due == 0 && now - row.Began >= GRACE)
			m_iOverdueCallbacks++;
		row.Native = Math.Clamp(quality, 0, 1);
		row.Last = now;
	}

	//------------------------------------------------------------------------------------------------
	// A large collision must not leave a permanent cost on the next call.
	// Retain one batch for reuse. Reclaim on traffic so idle has no timer.
	protected void Reclaim(float now)
	{
		m_fReclaimAt = now + GRAY_HardwareHint.LIFE;
		for (int i = Links.Count() - 1; i >= 0 && Links.Count() > RETAIN_LINKS; i--)
		{
			GRAY_FieldLink old = Links[i];
			if (now - old.Last < GRAY_HardwareHint.LIFE)
				continue;
			if (m_mRecent.Get(old.Sender) == old)
				m_mRecent.Remove(old.Sender);
			Links.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Observe(int sender, BaseTransceiver dial, int freq, float quality, float now, GRAY_SpeakerReceiver speaker = null, GRAY_RepeatedSignal repeated = null)
	{
		if (m_Error || sender <= 0 || !dial || !dial.GetRadio() || freq <= 0)
			return;
		m_iRadioCallbacks++;
		Busy = true;
		// A new arrival can beat the next idle control tick. Do not inherit a
		// stale latch or the old voice attack just because the dial still matches.
		if (m_On && now - m_LastPacket >= RELEASE_MS)
		{
			m_Owner = null;
			Tracking = false;
		}
		m_LastPacket = now;
		if (m_bWired)
			Clear();
		if (now >= m_fReclaimAt && Links.Count() > RETAIN_LINKS)
			Reclaim(now);
		GRAY_FieldLink entry;
		GRAY_FieldLink active;
		if (!speaker)
		{
			GRAY_FieldLink current = m_mRecent.Get(sender);
			if (current && current.Sender == sender && current.Dial == dial
				&& current.KHz == freq && current.Repeated == repeated && now - current.Last < ROUTE_MS)
			{
				ContinueCall(current, quality, now);
				return;
			}
		}
		foreach (GRAY_FieldLink row : Links)
		{
			// The held dial and its dropped replacement are one radio.
			// A stale row otherwise bypasses the filters as a mixed call.
			if (speaker && !row.Speaker && now - row.Last < ROUTE_MS && speaker.Replaces(row.Dial, row.KHz))
				row.Last = now - ROUTE_MS;
			if (now - row.Last >= ROUTE_MS)
				entry = row;
			else if (row.Sender == sender && row.Dial == dial && row.KHz == freq)
			{
				// A hardware change cannot inherit the old transmitter origin.
				if (row.Repeated != repeated)
				{
					row.Last = now - ROUTE_MS;
					entry = row;
					continue;
				}
				active = row;
				// A speaker may replace a later held row as well.
				if (!speaker)
					break;
			}
		}
		if (active)
		{
			ContinueCall(active, quality, now);
			return;
		}
		if (!entry)
		{
			entry = new GRAY_FieldLink();
			Links.Insert(entry);
		}
		if (m_Owner == entry)
			m_Owner = null;
		if (m_Timbre == entry)
			m_Timbre = null;
		if (m_Verify == entry)
			m_Verify = null;
		entry.Share = 1;
		entry.Transmitter.Reset();
		entry.Real.Reset();
		entry.Reception.Reset();
		entry.TxModel = GRAY_RadioHardware.UNKNOWN;
		entry.TxRack = false;
		entry.TxMount = null;
		entry.RxMount = null;
		entry.TxFit = 0;
		entry.RxFit = GRAY_RadioKit.Read(dial, entry.RxModel, entry.RxRack);
		entry.BindReceiver(dial, speaker);
		entry.PowerMW = 1000;
		if (entry.Sender != sender && m_mRecent.Get(entry.Sender) == entry)
			m_mRecent.Remove(entry.Sender);
		m_mRecent.Set(sender, entry);
		entry.Sender = sender;
		entry.TxCode = GRAY_RadioHardware.UNKNOWN;
		entry.Monitor = GRAY_MonitorReceiver.Cast(speaker);
		entry.Report = null;
		entry.NoReport = false;
		entry.Repeated = repeated;
		if (repeated)
			repeated.Route = entry;
		entry.KHz = freq;
		entry.Mesh = GRAY_MeshReceiver.Routed(dial, freq);
		entry.Route = null;
		entry.Native = Math.Clamp(quality, 0, 1);
		entry.Ready = false;
		entry.Remote = false;
		entry.Shown = 0;
		entry.Began = now;
		entry.Last = now;
		entry.Due = 0;
		if (entry.Mesh)
			entry.ReadRoute(now);
	}

	//------------------------------------------------------------------------------------------------
	protected GRAY_HardwareHint HintFor(GRAY_FieldLink row, float now)
	{
		// A retransmission uses the transmitting antenna at the site even when
		// the original talker's character is replicated beside this player.
		if (row.Repeated)
			return row.Repeated;
		// One report object per (sender, dial), updated in place by Hardware.
		GRAY_HardwareHint found = row.Report;
		if (!found || found.Sender != row.Sender || found.Dial != row.Dial)
		{
			if (row.NoReport)
				return null;
			row.Report = null;
			foreach (GRAY_HardwareHint hint : m_Hints)
			{
				if (hint.Sender == row.Sender && hint.Dial == row.Dial)
				{
					row.Report = hint;
					break;
				}
			}
			found = row.Report;
			// Only live voice rows receive Hardware notifications. A silent
			// return keeps its own link and must check again at playback.
			if (!found && m_mRecent.Get(row.Sender) == row)
				row.NoReport = true;
		}
		if (found && found.KHz == row.KHz && found.Expires > now)
			return found;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	// A silent PTT can carry background audio. Use a separate cached path,
	// never insert a synthetic talker into the active voice list.
	void SampleReturn(GRAY_FieldLink row, IEntity body, float now)
	{
		if (GRAY_MeshReceiver.Routed(row.Dial, row.KHz))
		{
			row.Mesh = true;
			row.ReadRoute(now);
			return;
		}
		GRAY_HardwareHint hardware = HintFor(row, now);
		if (now < row.Due && (!hardware || (hardware.Model == row.TxModel && hardware.TxCode == row.TxCode && hardware.Fit == row.TxFit && hardware.Rack == row.TxRack && row.Ready)))
		{
			// A silent PTT wakes this path only for a real relay event.
			// Follow the same cached plane with no periodic relay task.
			if (row.Ready && row.Real.Ground && row.Real.Ground.Fitted && body)
			{
				vector source, listener;
				Antennas(row, GetGame().GetPlayerManager(), body.GetOrigin(), now, source, listener);
				row.Real.Ground.Track(row.Path, source, listener);
				float value;
				if (GRAY_RadioRealism.GroundReflection())
					value = row.Real.Ground.Value;
				if (value != row.Real.Lobe)
					row.Real.ApplyGround(row, value);
			}
			return;
		}
		row.Detail = PathDetail();
		IEntity tx = GetGame().GetPlayerManager().GetPlayerControlledEntity(row.Sender);
		if (GRAY_RadioRealism.Any())
			GRAY_RadioSky.Update(body.GetWorld(), body.GetOrigin());
		MeasureLink(row, tx, body, hardware, now);
		if (row.Ready && GRAY_RadioRealism.Any())
			row.Real.Advance(body.GetWorld(), row, row.Path.Source, row.Path.Listener, false);
		else
			row.Real.Reset();
	}

	//------------------------------------------------------------------------------------------------
	protected void MeasureLink(GRAY_FieldLink row, IEntity tx, IEntity body, GRAY_HardwareHint hardware, float now, bool verify = false)
	{
		if (row == m_Verify)
			m_Verify = null;
		row.TxCode = GRAY_RadioHardware.UNKNOWN;
		if (row.Repeated)
			tx = null;
		row.TxModel = GRAY_RadioHardware.UNKNOWN;
		row.TxRack = false;
		row.TxFit = 0;
		if (hardware)
		{
			row.TxCode = hardware.TxCode;
			row.TxModel = hardware.Model;
			row.TxRack = hardware.Rack;
			row.TxFit = hardware.Fit;
		}
		row.RxFit = GRAY_RadioKit.Read(row.Dial, row.RxModel, row.RxRack);
		int reads = row.Reads;
		row.Monitor = GRAY_MonitorReceiver.Cast(row.Speaker);
		if (row.Monitor)
		{
			row.SpeechMode = row.Monitor.PanelSpeech();
			row.Measure(tx, body, row.Monitor.State, now, hardware, verify);
		}
		else if (row.Speaker)
		{
			IEntity anchor = row.Speaker.Anchor();
			if (!m_SpeakerCover)
				m_SpeakerCover = new GRAY_FieldCover();
			int state = m_SpeakerCover.Sample(anchor, now, row.KHz * 0.001, row.RxRack);
			row.Measure(tx, anchor, state, now, hardware, verify);
			if (!row.RxRack)
				row.RxMount = anchor;
		}
		else
		{
			// Evaluate the actual dial, even with a speaker or a second
			// frequency at the head of the list.
			Cover = m_Receiver.Sample(body, now, row.KHz * 0.001, row.RxRack);
			row.Measure(tx, body, Cover, now, hardware, verify);
		}
		Scans += row.Reads - reads;
	}

	//------------------------------------------------------------------------------------------------
	// A cold path uses exactly the normal link budget and terrain solver. Spend
	// otherwise idle frames finishing a burst without advancing audio or capture.
	protected void Acquire(IEntity body, float now, int window, int detail, int used, int started)
	{
		m_bBacklog = false;
		int count = Links.Count();
		for (int i = 0; i < count; i++)
		{
			if (m_iFirstPath >= count)
				m_iFirstPath = 0;
			GRAY_FieldLink row = Links[m_iFirstPath];
			m_iFirstPath++;
			if (row.Mesh || row.Ready || row.Due != 0 || now - row.Last >= window)
				continue;
			if (used && (used >= ACQUIRE_PATHS || System.GetTickCount(started) > 0))
			{
				m_iFirstPath--;
				m_bBacklog = true;
				return;
			}
			row.Detail = detail;
			IEntity tx = GetGame().GetPlayerManager().GetPlayerControlledEntity(row.Sender);
			MeasureLink(row, tx, body, HintFor(row, now), now);
			used++;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool RefreshLink(GRAY_FieldLink row, IEntity body, float now, bool verify = false)
	{
		if (row.Mesh)
			return false;
		IEntity tx = GetGame().GetPlayerManager().GetPlayerControlledEntity(row.Sender);
		GRAY_HardwareHint hardware = HintFor(row, now);
		if (row.Repeated)
			tx = null;
		if (verify && (!body || (!tx && !hardware)))
			return false;
		if (!verify && now < row.Due)
		{
			// Fast movers can spend the same early refresh budget on either side
			// of body replication. A fresh body always supersedes the estimate.
			if (!body || (!tx && !hardware))
				return false;
			vector origin;
			if (tx && row.TxMount)
				origin = GRAY_VehicleStation.RackOrigin(row.TxMount, row.TxFeed);
			else if (tx)
				origin = tx.GetOrigin();
			else
				origin = hardware.Predict(now);
			vector listener = body.GetOrigin();
			if (row.Monitor)
				listener = row.Monitor.Point;
			else if (row.RxMount)
				listener = GRAY_VehicleStation.RackOrigin(row.RxMount, row.RxFeed);
			if (row.Ready && row.Remote == (tx == null) && vector.DistanceSq(origin, row.LastTx) < 36 && vector.DistanceSq(listener, row.LastRx) < 36)
				return false;
		}
		MeasureLink(row, tx, body, hardware, now, verify);
#ifdef ENABLE_DIAG
		if (verify)
			RayChecks++;
#endif
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// A dedicated cursor protects the current carrier and nearby changes. A
	// six-metre move is at least 2% of a 300 m link. Neither distance nor
	// priority changes power, reception eligibility or the terrain detail.
	protected bool Priority(GRAY_FieldLink row)
	{
		if (row == m_Owner || row.Due == 0 || !row.Ready || row.Separation <= PRIORITY_METRES)
			return true;
		if (m_Owner && row.Reception.Signal >= m_Owner.Reception.Signal - GRAY_RadioCapture.WINDOW_DB)
			return true;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected int RefreshPaths(IEntity body, float now, int window, int detail, float early, bool priority, int budget, int started)
	{
		int cursor = m_Cursor;
		if (priority)
			cursor = m_iPriority;
		int used;
		int count = Links.Count();
		for (int i = 0; i < count; i++)
		{
			cursor = (cursor + 1) % count;
			GRAY_FieldLink row = Links[cursor];
			if (row.Mesh || now - row.Last >= window || (!row.Ready && row.Due == 0))
				continue;
			if (row.Detail != detail)
			{
				row.Detail = detail;
				row.Due = 0;
			}
			if (now < row.Due - early || (priority && !Priority(row)))
				continue;
			if (!RefreshLink(row, body, now))
				continue;
			used++;
			if (used >= budget || System.GetTickCount(started) > 0)
				break;
		}
		if (priority)
			m_iPriority = cursor;
		else
			m_Cursor = cursor;
		return used;
	}

	//------------------------------------------------------------------------------------------------
	protected void Sample(IEntity body, float now, int window = ROUTE_MS)
	{
		m_bSpare = false;
		int detail = PathDetail();
		float early = 125;
		if (detail == 0)
			early = 300;
		else if (detail == 2)
			early = 100;
		int started = System.GetTickCount();
		m_iSampleStart = started;
		if (m_bBacklog)
		{
			// The bus waits for its first complete capture. Until then, do
			// not spend the start budget measuring the same path twice.
			int used;
			if (m_On && m_Owner && now - m_Owner.Last < window && now >= m_Owner.Due)
			{
				m_Owner.Detail = detail;
				if (RefreshLink(m_Owner, body, now))
					used++;
			}
			Acquire(body, now, window, detail, used, started);
			return;
		}

		// Revisit all routes twice per prediction horizon. Reserve an
		// extra turn for a nearby or competing signal on crowded dials.
		float step = GRAY_RadioResponse.STEP;
		if (m_On && Meter.Active > PRIORITY_LOAD)
			step = Math.Max(step, now - m_Tick);
		int turns = Math.Ceil(Meter.Active * (2 * step / GRAY_HardwareHint.HORIZON));
		turns = Math.ClampInt(turns, 1, MAX_REFRESH);
		bool bonus = Meter.Active > PRIORITY_LOAD;
		// A deferred boundary may use the priority turn. With only one
		// turn, never borrow consecutive turns from the ordinary cursor.
		GRAY_FieldLink pending = m_Verify;
		m_Verify = null;
		bool previous = m_bEarlyTurn;
		m_bEarlyTurn = false;
		if (pending && (!previous || bonus || turns > 1) && pending.Ready && now - pending.Last < window
			&& pending.Real.Ground && pending.Real.Ground.Projected && GRAY_RadioRealism.GroundReflection())
		{
			pending.Detail = detail;
			if (RefreshLink(pending, body, now, true))
			{
				m_bEarlyTurn = true;
				if (bonus)
					bonus = false;
				else
					turns--;
				if (turns == 0)
					return;
				// Consecutive checks can consume every turn on a crowded
				// dial. Keep the check. Give the normal cursor one more
				// clock tick for due paths only, within its original turns.
				// Even when both ticks are spent it advances one due path.
				if (System.GetTickCount(started) > 0)
				{
					if (previous)
						RefreshPaths(body, now, window, detail, 0, false, turns, started + 1);
					return;
				}
			}
		}
#ifdef ENABLE_DIAG
		if (pending && !m_bEarlyTurn)
			RayExpired++;
#endif
		int refreshed = RefreshPaths(body, now, window, detail, early, false, turns, started);
		if (refreshed == turns && bonus && System.GetTickCount(started) == 0)
			m_bSpare = RefreshPaths(body, now, window, detail, early, true, 1, started) == 0;
		else
			m_bSpare = refreshed < turns;
	}

	// Per-body RF rejection is meaningful only on this receiver, on this
	// frequency and inside the current voice window. Never compare dials.
	float ShareFor(int sender, BaseTransceiver dial, int freq, float now, inout GRAY_FieldLink known)
	{
		if (!Collision || !m_Owner || now - m_Owner.Last >= m_iVoiceWindow || m_Owner.Dial != dial || m_Owner.KHz != freq)
		{
			known = null;
			return 1;
		}
		if (m_Owner.Sender == sender)
		{
			known = m_Owner;
			return m_Owner.Share;
		}
		// A row can be recycled on a retune or a new caller. Only reuse a
		// weak reference while the full live radio identity still matches.
		if (known && known.Sender == sender && known.Ready && known.Dial == dial && known.KHz == freq && now - known.Last < m_iVoiceWindow)
			return known.Share * m_Owner.Share;

		foreach (GRAY_FieldLink row : Links)
		{
			if (row.Sender == sender && row.Ready && row.Dial == dial && row.KHz == freq && now - row.Last < m_iVoiceWindow)
			{
				known = row;
				return row.Share * m_Owner.Share;
			}
		}
		known = null;
		return 1;
	}

	// Only diagnostic readers need a second carrier comparison in decibels.
	float LostBy(int sender, BaseTransceiver dial, int freq, float now, out float share = 1)
	{
		GRAY_FieldLink other;
		share = ShareFor(sender, dial, freq, now, other);
		if (!other || other == m_Owner)
			return 0;
		return Math.Max(0, m_Owner.SignalDbm() - other.SignalDbm());
	}

	protected ref array<ref GRAY_Rival> m_aRivals = {};

	//------------------------------------------------------------------------------------------------
	void Rival(int tag, BaseTransceiver dial, int freq, float dbm, float now)
	{
		GRAY_Rival entry;
		for (int i = m_aRivals.Count() - 1; i >= 0; i--)
		{
			if (m_aRivals[i].Tag == tag && m_aRivals[i].Dial == dial)
				entry = m_aRivals[i];
			else if (now >= m_aRivals[i].Expires)
				m_aRivals.Remove(i);
		}
		if (dbm <= GRAY_RivalMessage.SILENT)
		{
			if (entry)
				m_aRivals.RemoveItem(entry);
			return;
		}
		if (!entry)
		{
			entry = new GRAY_Rival();
			entry.Tag = tag;
			entry.Dial = dial;
			m_aRivals.Insert(entry);
		}
		entry.KHz = freq;
		entry.Dbm = dbm;
		entry.Expires = now + GRAY_Rival.LIFE;
	}

	//------------------------------------------------------------------------------------------------
	// Sum the powers of all other transmitters seen by this front end.
	// Each anonymous tag is one transmitter; no voice, name or location.
	protected void Interference(GRAY_FieldLink best, int active, float now, bool enabled)
	{
		Rivals.Reset();
		best.Reception.Lead = GRAY_LinkReport.ALONE;
		best.Reception.CarrierInterference = GRAY_LinkReport.ALONE;
		best.Reception.Foreign = false;
		best.Share = 1;
		Lead = 0;
		bool clash = enabled && active > 1;
		if (clash && !Collision)
			Collisions++;
		Collision = clash;
		if (!enabled || !best.Ready)
			return;

		// The control tick sampled all eligible links after motion and fade.
		// Direct bench calls can still supply a raw link without a report.
		float wanted = best.Reception.Signal;
		if (!best.Reception.Ready)
			wanted = best.SignalDbm();
		if (clash)
		{
			// Fit only delivered voices on this front end. A foreign carrier
			// can spoil the demodulation, but never contributes speech.
			float total = 1;
			float amplitude;
			if (!Response.Digital)
				amplitude = GRAY_RadioCapture.Voltage(best.ReceivedDbm + best.Real.Total - best.Base);
			foreach (GRAY_FieldLink row : Links)
			{
				if (row == best || !row.Ready || now - row.Last >= m_iVoiceWindow || row.Dial != best.Dial || row.KHz != best.KHz)
					continue;
				float signal = row.Reception.Signal;
				if (!row.Reception.Ready)
					signal = row.SignalDbm();
				Rivals.Add(signal, row.Sender);
				row.Reception.Lead = signal - wanted;
				if (Response.Digital)
					row.Share = 1 - GRAY_RadioCapture.Rejected(wanted - signal);
				else
				{
					row.Share = GRAY_RadioCapture.Relative(amplitude, wanted - signal);
					total += row.Share;
				}
			}
			// Equal carriers share one speech budget. Keep the DSP's existing
			// breakup, and never amplify voices merely because more arrived.
			best.Share = 1 / total;
			if (Rivals.Count)
				Lead = wanted - Rivals.Strongest;
		}
		if (!m_aRivals.IsEmpty())
		{
			float local = GRAY_Antenna.Loss(0, best.TunedMHz) - best.RxLoss - best.RxBuilding;
			for (int i = m_aRivals.Count() - 1; i >= 0; i--)
			{
				GRAY_Rival item = m_aRivals[i];
				if (now >= item.Expires)
					m_aRivals.Remove(i);
				else if (item.Dial == best.Dial && item.KHz == best.KHz)
					Rivals.Add(item.Dbm + local);
			}
		}
		Rivals.Resolve(wanted);
		best.Reception.Lead = Rivals.Lead;
		best.Reception.CarrierInterference = Rivals.Ratio;
		best.Reception.Foreign = Rivals.Count > 0 && !Rivals.Other;
	}

	//------------------------------------------------------------------------------------------------
	// Only for the digital demo. FM works from the hardware in GRAY_RadioHardware.Voice.
	static float Drown(float lead)
	{
		return Capture(lead) * Math.Clamp(1 + lead / GRAY_RadioCapture.WINDOW_DB, 0, 1);
	}

	static float Capture(float lead)
	{
		// Legacy digital demo retains 16% clarity at a tie.
		return 0.16 + 0.84 * GRAY_RadioCapture.Rejected(lead);
	}

	//------------------------------------------------------------------------------------------------
	bool ControlDue(float now)
	{
		return Busy && !m_Error && (now >= m_Next || m_bBacklog);
	}

	//------------------------------------------------------------------------------------------------
	void Update(IEntity body, float now, bool digital)
	{
		if (!ControlDue(now))
			return;
		int start = System.GetTickCount();
		m_bBacklog = false;
		if (now < m_Next)
		{
			if (body && now - m_LastPacket < RELEASE_MS && now >= m_Plain)
				Acquire(body, now, m_iVoiceWindow, PathDetail(), 0, start);
			Meter.Work(start);
			return;
		}
		m_Next = now + GRAY_RadioResponse.STEP;
#ifdef ENABLE_DIAG
		int before = Meter.Controls;
#endif
		Run(body, now, digital);
		Meter.Work(start);
#ifdef ENABLE_DIAG
		if (Trace)
		{
			// Only state 1 is a new successful set of audio controls.
			int state;
			if (m_Error)
				state = 4;
			else if (m_Quiet)
				state = 2;
			else if (m_On && Meter.Controls != before)
				state = 1;
			else if (m_On)
				state = 3;
			GRAY_VoiceTick tick = Trace.Record(now, this, state, m_iHandoffs);
			tick.PacketAge = now - m_LastPacket;
			tick.Intercom = now < m_Plain;
			tick.ChallengeMs = -1;
			if (Held && m_iChallenger)
				tick.ChallengeMs = now - m_fChallengeAt;
			m_Bus.LastGains(tick.SentVoice, tick.SentNoise);
		}
#endif
	}

	//------------------------------------------------------------------------------------------------
	// Motion follows the same antenna anchors for voice and for an
	// intermittent relay event, including seats and public speakers.
	protected void Antennas(GRAY_FieldLink row, PlayerManager players, vector listener, float now, out vector tx, out vector rx)
	{
		tx = row.LastTx;
		IEntity sender;
		if (!row.Repeated)
			sender = players.GetPlayerControlledEntity(row.Sender);
		if (sender && row.TxMount)
			tx = GRAY_VehicleStation.RackOrigin(row.TxMount, row.TxFeed);
		else if (sender)
			tx = sender.GetOrigin();
		else
		{
			GRAY_HardwareHint report = HintFor(row, now);
			if (report)
				tx = report.Motion(now);
		}
		rx = listener;
		if (row.Monitor)
			rx = row.Monitor.Point;
		else if (row.RxMount)
			rx = GRAY_VehicleStation.RackOrigin(row.RxMount, row.RxFeed);
		tx[1] = tx[1] + (row.Path.Source[1] - row.LastTx[1]);
		rx[1] = rx[1] + (row.Path.Listener[1] - row.LastRx[1]);
	}

	//------------------------------------------------------------------------------------------------
	// Runs every control tick, because a fast listener crosses a fade in a tenth of a second.
	protected bool Embellish(IEntity body, float now, int window = ROUTE_MS)
	{
		bool projected;
		bool any = GRAY_RadioRealism.Any() && body;
		bool reflection = any && GRAY_RadioRealism.GroundReflection();
		bool reduced = any && GRAY_RadioRealism.Fading && !GRAY_RadioRealism.FullFlutter();
		PlayerManager players = GetGame().GetPlayerManager();
		vector listener;
		BaseWorld world;
		if (body)
		{
			listener = body.GetOrigin();
			world = body.GetWorld();
		}
		foreach (GRAY_FieldLink row : Links)
		{
			if (row.Mesh)
				continue;
			if (!any && (row.Real.Total != 0 || row.Real.Power != 0 || row.Real.Ear))
				row.Real.Reset();
			if (now - row.Last >= window)
				continue;
			if (!body)
			{
				// A missing listener cannot supply a new motion report.
				if (row.Ready)
					row.Reception.Signal = row.SignalDbm();
				continue;
			}
			if (!row.Ready)
			{
				if (row.Reception.Ready)
					row.Reception.Reset();
				continue;
			}
			vector tx, rx;
			Antennas(row, players, listener, now, tx, rx);
			if (any)
			{
				row.Real.AdvanceWithPolicy(world, row, tx, rx, reflection, reduced);
				GRAY_GroundRay ground = row.Real.Ground;
				if (ground && ground.Projected && ground.Value != ground.Confirmed && row.Surveyed < now)
				{
					// Compare the same instant for capture and squelch. Recompute on
					// every control, even when only noise or the fade policy changed.
					row.ProjectedChange = row.Real.ProjectionWithPolicy(row, reduced);
					projected = true;
				}
#ifdef ENABLE_DIAG
				if (ground && ground.Fitted)
				{
					if (row.Surveyed == now)
						RaySamples++;
					else
						RayReused++;
				}
#endif
			}
			row.Reception.Lead = GRAY_LinkReport.ALONE;
			row.Reception.CarrierInterference = GRAY_LinkReport.ALONE;
			row.Reception.Foreign = false;
			row.Reception.Take(row, tx, rx, now, row.DigitalVoice(m_bDefaultDigital));
		}
		return projected;
	}

	//------------------------------------------------------------------------------------------------
	// Compare the same contest twice, with and without this movement.
	// Take both snapshots before refreshing either link. Two simultaneous
	// small changes can reverse the winner even if neither could alone.
	protected float Candidates(GRAY_FieldLink route, float now)
	{
		if (!m_Projected)
		{
			m_Projected = new GRAY_CarrierPair();
			m_Confirmed = new GRAY_CarrierPair();
		}
		m_Projected.Reset();
		m_Confirmed.Reset();
		GRAY_FieldLink receiver;
		foreach (GRAY_FieldLink row : Links)
		{
			if (!row.Ready || now - row.Last >= m_iVoiceWindow || row.Dial != route.Dial || row.KHz != route.KHz)
				continue;
			receiver = row;
			float level = row.Reception.Signal;
			m_Projected.Offer(row, level);
			GRAY_GroundRay ray = row.Real.Ground;
			if (ray && ray.Projected && ray.Value != ray.Confirmed && row.Surveyed < now)
				level -= row.ProjectedChange;
			m_Confirmed.Offer(row, level);
		}
		float foreign = -float.MAX;
		if (m_aRivals.IsEmpty() || !receiver)
			return foreign;
		float local = GRAY_Antenna.Loss(0, receiver.TunedMHz) - receiver.RxLoss - receiver.RxBuilding;
		foreach (GRAY_Rival item : m_aRivals)
		{
			if (item.Dial == route.Dial && item.KHz == route.KHz && now < item.Expires)
				foreign = Math.Max(foreign, item.Dbm + local);
		}
		return foreign;
	}

	//------------------------------------------------------------------------------------------------
	// Estimate only the strongest interferer here. Final quality uses the
	// normal receiver with all of the admitted powers.
	protected static float DecodeAt(float gate, float lead)
	{
		float strength = GRAY_FieldLink.Fade(gate);
		if (lead >= GRAY_RadioCapture.REJECTION_DB)
			return strength;
		return strength * Drown(lead);
	}

	//------------------------------------------------------------------------------------------------
	// At a boundary compare with the last measured return, keeping the
	// current noise, body, power and flutter. Uncertainty requests a look
	// ahead only. It cannot open the receiver or change capture by itself.
	protected int RayRisk(GRAY_FieldLink row, GRAY_GroundRay ray, float rival, float priorRival, bool tracking)
	{
		float delta = row.ProjectedChange;
		bool digital = row.DigitalVoice(m_bDefaultDigital);
		float gate = row.ReceivedDbm + row.Real.Total - row.Squelch(digital);
		float lead = GRAY_LinkReport.ALONE;
		float prior = GRAY_LinkReport.ALONE;
		if (rival > -float.MAX)
		{
			lead = row.Reception.Signal - rival;
			prior = row.Reception.Signal - delta - priorRival;
		}
		float threshold;
		bool above;
		if (digital)
		{
			// A new digital owner starts with a closed decoder.
			threshold = GRAY_RadioResponse.DIGITAL_OPEN;
			if (m_On && m_Owner == row && Response.Digital && Response.Open)
				threshold = GRAY_RadioResponse.DIGITAL_FLOOR;
			above = DecodeAt(gate, lead) >= threshold;
			if (above != (DecodeAt(gate - delta, prior) >= threshold))
				return GRAY_GroundRay.GATE;
		}
		else
		{
			if (tracking)
				gate += GRAY_RadioHardware.SquelchBand(row.RxModel);
			if ((gate >= 0) != (gate - delta >= 0))
				return GRAY_GroundRay.GATE;
		}
		float margin = Math.AbsFloat(gate);
		if (rival > -float.MAX)
		{
			if ((lead >= 0) != (prior >= 0) || (lead > 0) != (prior > 0))
				return GRAY_GroundRay.CAPTURE;
			margin = Math.Min(margin, Math.AbsFloat(lead));
			if (!digital && m_Timbre && Response.Open)
			{
				float ahead = Math.AbsFloat(lead);
				float before = Math.AbsFloat(prior);
				if ((ahead >= GRAY_RadioCapture.HOLD_DB) != (before >= GRAY_RadioCapture.HOLD_DB)
					|| (ahead >= GRAY_RadioCapture.WINDOW_DB) != (before >= GRAY_RadioCapture.WINDOW_DB))
					return GRAY_GroundRay.CAPTURE;
			}
		}
		if (ray.LeftPatch())
			return GRAY_GroundRay.PATCH;
		int reason = GRAY_GroundRay.NEAR;
		float width = GRAY_RadioCapture.HOLD_DB * 0.5;
		if (ray.Leaving)
		{
			width = GRAY_RadioCapture.HOLD_DB;
			reason = GRAY_GroundRay.PATCH;
		}
		else
		{
			if (!digital && margin >= width)
				return 0;
			width = Math.Min(width, ray.Uncertainty(row.Path));
		}
		if (!digital)
		{
			if (margin < width)
				return reason;
			return 0;
		}
		// Digital level is monotonic in wanted power. Probe just the edge
		// toward the active decision. Power and lead change together.
		if (width <= 0)
			return 0;
		if (Math.AbsFloat(lead) < width)
			return reason;
		if (above)
			width = -width;
		if (above != (DecodeAt(gate + width, lead + width) >= threshold))
			return reason;
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	// Only entered for a moving, eligible reflected signal. Late requests
	// get at most one reserved turn on the next control, after cold starts.
	protected void VerifyRays(IEntity body, GRAY_FieldLink route, float now, bool interference)
	{
		bool contest = interference && (Meter.Active > 1 || !m_aRivals.IsEmpty());
		float foreign = -float.MAX;
		if (contest)
			foreign = Candidates(route, now);
		bool tracking = Tracking && m_On && m_Owner && !Response.Digital && Response.Chain == GRAY_RadioResponse.HARDWARE
			&& m_Owner.Dial == route.Dial && m_Owner.KHz == route.KHz && now - m_Owner.Last < RELEASE_MS;
		int priority;
		foreach (GRAY_FieldLink row : Links)
		{
			GRAY_GroundRay ray = row.Real.Ground;
			if (!row.Ready || !ray || !ray.Projected || ray.Value == ray.Confirmed || row.Surveyed >= now || now - row.Last >= m_iVoiceWindow)
				continue;
			float rival = -float.MAX;
			float prior = -float.MAX;
			if (contest)
			{
				rival = m_Projected.Other(row, foreign);
				prior = m_Confirmed.Other(row, foreign);
			}
			int risk = RayRisk(row, ray, rival, prior, tracking);
			if (!risk)
				continue;
#ifdef ENABLE_DIAG
			RayRequests++;
			if (risk >= GRAY_GroundRay.GATE)
				RayCrossings++;
#endif
			if (risk > priority || (risk == priority && row.Surveyed < m_Verify.Surveyed))
			{
				m_Verify = row;
				priority = risk;
			}
		}
		if (!priority)
			return;
		// Leave both carriers at the same instant while a check waits.
		// Rolling either one back to its surveyed power can erase a
		// short opening or reverse a real capture. Track rejects motion
		// outside the measured surface before these comparisons.
		GRAY_FieldLink check = m_Verify;
		if (m_bSpare && System.GetTickCount(m_iSampleStart) == 0 && RefreshLink(check, body, now, true))
		{
			if (check.Ready)
			{
				vector tx = check.Path.Source;
				vector rx = check.Path.Listener;
				check.Real.Advance(body.GetWorld(), check, tx, rx, false);
				check.Reception.Take(check, tx, rx, now, check.DigitalVoice(m_bDefaultDigital));
			}
			else
				check.Reception.Reset();
		}
#ifdef ENABLE_DIAG
		else
			RayDeferred++;
#endif
	}

	// Hold the current electronics through a near tie. Use actual power for
	// receiver quality even when the selected sender is temporarily weaker.
	protected bool HoldOwner(GRAY_FieldLink candidate, float advantage, float now)
	{
		if (advantage >= GRAY_RadioCapture.WINDOW_DB)
		{
			m_iChallenger = 0;
			return false;
		}
		if (advantage < GRAY_RadioCapture.HOLD_DB)
		{
			m_iChallenger = 0;
			return true;
		}
		if (m_iChallenger != candidate.Sender || now - m_fLastChallenge > GRAY_RadioCapture.ACQUIRE_MS + GRAY_RadioResponse.STEP)
		{
			m_iChallenger = candidate.Sender;
			m_fChallengeAt = now;
		}
		m_fLastChallenge = now;
		return now - m_fChallengeAt < GRAY_RadioCapture.ACQUIRE_MS;
	}

	//------------------------------------------------------------------------------------------------
	protected void Run(IEntity body, float now, bool digital)
	{
		m_bDefaultDigital = digital;
		Held = false;
		// The inactive graph now has zero carrier. A new packet re-arms
		// Busy even if it reuses a row within the overlap window.
		if (now - m_LastPacket >= RELEASE_MS)
		{
			Meter.Count(0);
			if (now < m_Plain)
			{
				if (!m_bWired || !m_Wire)
					Clear();
				return;
			}
			m_Wire = null;
			Hush();
			Busy = false;
			return;
		}
		// One shared bus can only process a single receiver and channel.
		// Check the route once before sampling either endpoint or the terrain.
		int chain = Response.Chain;
		if (!m_On)
			chain = VoiceChain();
		m_iVoiceWindow = ROUTE_MS;
		if (chain == GRAY_RadioResponse.HARDWARE)
			m_iVoiceWindow = RELEASE_MS;
		GRAY_FieldLink best;
		GRAY_FieldLink route;
		bool bypass = now < m_Plain;
		int active;
		foreach (GRAY_FieldLink row : Links)
		{
			float age = now - row.Last;
			if (age >= ROUTE_MS)
				continue;
			if (row.Mesh && !row.ReadRoute(now))
			{
				row.Last = now - ROUTE_MS;
				continue;
			}
			// Keep the mixed-dial safety window even when a stale sender
			// no longer contributes power or competes for the receiver.
			if (!route)
				route = row;
			else if ((!route.Mesh || !row.Mesh) && (route.Dial != row.Dial || route.KHz != row.KHz))
				bypass = true;
			if (age >= m_iVoiceWindow)
				continue;
			active++;
			if (!row.Ready && row.Due == 0)
				m_bBacklog = true;
			if (!best || (row.Mesh && best.Mesh && row.Route.Margin < best.Route.Margin))
				best = row;
		}
		Meter.Count(active);
		Busy = active > 0 || now < m_Plain;
		if (best && !bypass)
		{
			BaseTransceiver dial = best.Dial;
			bypass = !dial || !dial.GetRadio() || dial.GetFrequency() != best.KHz || dial.IsMuted() || !dial.GetRadio().IsPowered();
		}
		if (!best || bypass)
		{
			m_Verify = null;
			if (bypass)
				Fallback++;
			// Do not resume a long overlap using an expired position.
			foreach (GRAY_FieldLink skipped : Links)
			{
				if (skipped.Mesh)
					continue;
				if (now >= skipped.Due)
					skipped.Ready = false;
				if (skipped.Due == 0 && now - skipped.Last < ROUTE_MS)
					m_bBacklog = true;
			}
			// Keep intercom open. Other mixed routes still need
			// their individual levels for the dead-call gate.
			if (best && now >= m_Plain)
			{
				Sample(body, now);
				Embellish(body, now);
			}
			else
				m_bBacklog = false;
			if (now < m_Plain || !Dead(now, digital))
				Clear();
			else
				Hush();
			return;
		}
		// This route has only one receiver. A locally inhibited handset must
		// also stay quiet when the distant sender has no position yet.
		if (best.Blocked())
		{
			m_bBacklog = false;
			Hush();
			return;
		}
		// Establish the sky before computing the first path of a call.
#ifdef ENABLE_DIAG
		GRAY_RadioRealism.Switches();
#endif
		bool projected;
		if (!best.Mesh)
		{
			if (body && GRAY_RadioRealism.Any())
				GRAY_RadioSky.Update(body.GetWorld(), body.GetOrigin());
			else
				GRAY_RadioPath.Bend = GRAY_RadioPath.ORDINARY;
			Sample(body, now, m_iVoiceWindow);
			projected = Embellish(body, now, m_iVoiceWindow);
		}
		// Missing geometry has to get a chance to resolve on every eligible tick.
		bool interference = !best.Mesh && GRAY_Features.Enabled(GRAY_Features.RADIO_INTERFERENCE);
		if (projected)
			VerifyRays(body, best, now, interference);
		// Embellish just filled Reception for each active, ready link.
		// Use its instantaneous signal here and in the capture sum.
		float top = best.Reception.Signal;
		GRAY_FieldLink pending;
		if (!best.Ready)
			pending = best;
		if (active > 1 && !pending && !best.Mesh)
		{
			foreach (GRAY_FieldLink rival : Links)
			{
				if (now - rival.Last >= m_iVoiceWindow || rival == best)
					continue;
				if (!rival.Ready)
				{
					pending = rival;
					break;
				}
				float power = rival.Reception.Signal;
				if (power > top)
				{
					best = rival;
					top = power;
				}
			}
		}
		if (pending)
		{
			m_iChallenger = 0;
			// The sender's position usually follows the first packet by one round trip.
			// A lost position keeps the last treatment for as long.
			if (Waiting(pending, now))
			{
				if (!m_On || !m_Owner || now - m_Owner.Last >= m_iVoiceWindow)
					Hush();
				return;
			}
			if (!m_Unplaced.Contains(pending.Sender))
				m_Unplaced.Insert(pending.Sender);
			Fallback++;
			if (active > 1)
			{
				Clear();
				return;
			}
			// An unplaced single call still has a real receiving dial.
			// Keep its voice chain, without inventing propagation or static.
		}
		foreach (GRAY_FieldLink placed : Links)
		{
			if (!placed.Ready || now - placed.Last >= m_iVoiceWindow)
				continue;
			placed.Began = now;
			if (!m_Unplaced.IsEmpty())
				m_Unplaced.RemoveItem(placed.Sender);
		}
		digital = best.DigitalVoice(digital);
		bool sameFM = m_On && m_Owner && !digital && !Response.Digital && Response.Chain == GRAY_RadioResponse.HARDWARE
			&& m_Owner.Dial == best.Dial && m_Owner.KHz == best.KHz && now - m_Owner.Last < ROUTE_MS;
		bool tracking = sameFM && Tracking && best.Ready && now - m_Owner.Last < RELEASE_MS;
		if (interference && sameFM && m_Timbre && m_Timbre != best && m_Timbre.Ready && Response.Open
			&& m_Timbre.Dial == best.Dial && m_Timbre.KHz == best.KHz && now - m_Timbre.Last < RELEASE_MS
			&& m_Timbre.ReceivedDbm + m_Timbre.Real.Total >= m_Timbre.Squelch())
		{
			Held = HoldOwner(best, top - m_Timbre.Reception.Signal, now);
			if (Held)
				HeldTicks++;
		}
		else
			m_iChallenger = 0;
		if (!Held)
			m_Timbre = best;

		// Changing decoder on the same route must restart its gate too.
		if (m_Owner != best || !m_On || digital != Response.Digital)
		{
			if (!Held)
				m_iChallenger = 0;
#ifdef ENABLE_DIAG
			if (m_On && m_Owner && m_Owner != best)
				m_iHandoffs++;
#endif
			// A capture on the same receiver should not restart its gate attack.
			if (!sameFM)
			{
				Response.Start(GRAY_RadioHardware.VoiceFamily(best.RxModel), digital, 1, true, 0, chain);
				Response.PowerFM = !digital;
				if (chain == GRAY_RadioResponse.HARDWARE)
				{
					int output;
#ifdef ENABLE_DIAG
					output = DiagMenu.GetValue(SCR_DebugMenuID.GRAY_RADIO_OUTPUT);
#endif
					Response.Circuit.Output = GRAY_RadioKit.Listen(best.Dial, output);
					// Vary artifacts between calls without touching the global RNG.
					// A capture on the same dial keeps this receiver's clock.
					int stamp = Math.Round(now);
					Response.Circuit.Seed = (stamp + best.KHz + best.Sender * 313) & 65535;
				}
				m_Tick = now;
			}
			m_Owner = best;
			m_On = true;
			m_Quiet = false;
		}
		Interference(best, active, now, interference);
		float q;
		GRAY_FMParts parts;
		if (Response.Chain == GRAY_RadioResponse.HARDWARE)
		{
			Response.TxModel = m_Timbre.TxModel;
			Response.RxModel = best.RxModel;
			Response.Profile = GRAY_RadioHardware.VoiceFamily(best.RxModel);
			if (!digital)
			{
				GRAY_LinkReport reception = best.Reception;
				Response.Circuit.Motion = 0;
				Response.Circuit.BelowGate = 0;
				if (best.Ready && reception.Ready)
				{
					if (reception.MotionValid)
						Response.Circuit.Movement(reception.Swing, reception.Rate);
					float headroom = reception.OpenMargin;
					if (tracking)
						headroom += GRAY_RadioHardware.SquelchBand(best.RxModel);
					Response.Circuit.BelowGate = Math.Clamp(-headroom / 6.0, 0, 1);
				}
				parts = Response.Circuit.Parts;
			}
		}
		if (best.Ready)
			q = best.Quality(digital, best.Reception.CarrierInterference, parts, tracking);
		else
		{
			if (parts)
				parts.Clear();
			// An unresolved second leg cannot turn a relay into a clear bypass.
			if (!best.Repeated)
				q = 1;
		}
		if (digital && best.Ready && best.Reception.CarrierInterference < GRAY_LinkReport.ALONE)
			q *= Drown(best.Reception.CarrierInterference);
		int ms = Math.ClampInt(now - m_Tick, 0, 100);
		m_Tick = now;
		// The first equipment report may arrive after speech starts. Pick up
		// the sender's model without restarting the gate or the receiver EQ.
		Response.TxProfile = GRAY_RadioHardware.VoiceFamily(m_Timbre.TxModel);
		Response.Tick(q, ms, best.AudibleLead(best.Reception.Lead));
		Tracking = !digital && Response.Chain == GRAY_RadioResponse.HARDWARE && best.Ready && Response.Open && (tracking || q > 0);
		if (!best.Ready)
			Response.Noise = 0;
		else if (best.Real.Pulse > GRAY_RadioStatic.NONE)
			Response.Hit(best.PulseStrength());
		if (!m_Bus.Apply(Response))
		{
			Clear();
			m_Error = true;
			Busy = false;
			GRAY_VoiceLog.Warn("field.audio", "Radio field processing disabled after an audio control error");
		}
#ifdef ENABLE_DIAG
		else if (active > 1)
			m_iOverlapControls++;
#endif
	}
#ifdef ENABLE_DIAG
	string CaptureStats()
	{
		return string.Format("Held %1 ticks    Handoffs %2    Overlap %3    Late path %4", HeldTicks, m_iHandoffs, m_iOverlapControls, m_iOverdueCallbacks);
	}

	//------------------------------------------------------------------------------------------------
	void Export(float now)
	{
		if (Replication.IsServer())
			PrintFormat("GRAY radio interference: %1", GRAY_RivalQueue.Stats());
		string file = "$profile:RadioHardwareV16.csv";
		bool header = !FileIO.FileExists(file);
		FileHandle outFile = FileIO.OpenFile(file, FileMode.APPEND);
		if (!outFile)
		{
			GRAY_VoiceLog.Warn("field.export", "Cannot open RadioHardwareV16.csv");
			return;
		}
		if (header)
			outFile.WriteLine("world_ms,age_ms,khz,native_q,ready,range_m,terrain_db,free_db,excess_db,tx_model,rx_model,q,mode,profile,active,peak,overlap,collisions,lead_db,bypass_ticks,terrain_reads,writes,failed,peak_ms,tx_cover,rx_cover,total_cover_db,link_q,tx_mw,updates,tx_probes,rx_probes,fm_dbm,fm_squelch_dbm,tx_rack,rx_rack,interval_cap,predicted_tx,tx_agl_m,rx_agl_m,height_gain_db,model,woods_db,town_db,tx_above_site_m,rx_above_site_m,water_gain_db,submerged_db,fade_db,bounce_db,lobe_db,noise_db,realism_db,curved,bend,soak_db,static_db,pulse_dbm,rain,wet,hour,strikes,tx_sample_age_ms,signal_dbm,floor_dbm,margin_db,swing_db,dips_per_s,rival_lead_db,tx_antenna,rx_antenna,tx_loss_db,rx_loss_db,chain,bursts,gaps,lost_ms,controls,skipped,work_ms,mic_mix,emphasis,grain,noise_tilt,soft_ms,drives_bus,radio_callbacks,overdue_callbacks,overlap_controls,handoffs,hold_active,held_ticks,tx_family,voice_gain,noise_gain,clip_mix" + GRAY_RadioCircuit.Columns() + GRAY_LinkReport.Columns());
		foreach (GRAY_FieldLink row : Links)
		{
			// The hardware CSV describes a single direct path. Mesh costs
			// and topology have a separate server recording.
			if (row.Mesh)
				continue;
			string line = string.Format("%1,%2,%3,%4,%5,", now, now-row.Last, row.KHz, row.Native, row.Ready);
			if (row.Ready)
			{
				line += string.Format("%1,%2,%3,",row.Path.Distance,row.TerrainLoss,row.Path.Free);
				// Keep V16 excess_db comparable with older captures.
				line += string.Format("%1,%2,%3,",row.ExcessLoss + GRAY_RadioHardware.PAIR_LOSS,row.TxModel,row.RxModel);
			}
			else
				line += ",,,,,,";
			line += string.Format("%1,%2,%3,%4,%5,%6,", Response.Input,Response.Digital,Response.Profile,Meter.Active,Meter.MaxActive,Meter.Overlaps);
			line += string.Format("%1,%2,%3,%4,%5,%6,%7,",Collisions,Lead,Fallback,Scans,Meter.Writes,Meter.Failed,Meter.PeakWork);
			GRAY_FieldCover receiver = m_Receiver;
			if (row.Speaker && m_SpeakerCover)
				receiver = m_SpeakerCover;
			line += string.Format("%1,%2,%3,%4,%5,%6,%7,%8,",GRAY_RadioCover.Kind(row.TxCover),GRAY_RadioCover.Kind(row.RxCover),row.BuildingLoss,row.Quality(Response.Digital),row.PowerMW,row.Measures,row.Transmitter.Probes,receiver.Probes);
			if (row.Ready)
				line += row.ReceivedDbm.ToString();
			line += string.Format(",%1,%2,%3,%4,%5", row.Squelch(), row.TxRack, row.RxRack, row.Limit, row.Remote);
			if (row.Ready)
				line += string.Format(",%1,%2,%3", row.TxAGL, row.RxAGL, row.HeightGain) + string.Format(",%1,%2,%3,%4,%5", GRAY_FieldLink.Model, row.Path.Woods, row.Path.Town, row.Path.TxClear, row.Path.RxClear) + string.Format(",%1,%2", row.Path.WaterGain, row.Path.Submerged);
			else
				line += ",,,,,,,,,,";
			line += string.Format(",%1,%2,%3,%4,%5", row.Real.Fade, row.Real.Bounce, row.Real.Lobe, row.Real.Noise, row.Real.Total);
			line += string.Format(",%1,%2,%3,%4,%5", GRAY_RadioPath.Curved, GRAY_RadioPath.Bend, row.Real.Air, row.Real.Static, row.Real.Pulse) + string.Format(",%1,%2,%3,%4", GRAY_RadioSky.Rain, GRAY_RadioSky.Wet, GRAY_RadioSky.Hour, GRAY_RadioSky.Strikes);
			line += "," + row.SampleAge.ToString();
			if (row.Ready && row.Reception.Ready)
				line += string.Format(",%1,%2,%3,%4,%5,%6", row.Reception.Signal, row.Reception.Floor, row.Reception.Margin, row.Reception.Swing, row.Reception.Rate, row.Reception.Lead);
			else
				line += ",,,,,,";
			if (row.Ready)
				line += string.Format(",%1,%2,%3,%4", row.TxAntenna, row.RxAntenna, row.TxLoss, row.RxLoss);
			else
				line += ",,,,";
			line += string.Format(",%1,%2,%3,%4,%5,%6,%7", Response.Chain, Response.Bursts, Response.Gaps, Response.LostMs, Meter.Controls, Meter.Skipped, Meter.WorkMs);
			line += string.Format(",%1,%2,%3,%4,%5", Response.Dynamics, Response.Emphasis, Response.Grain, Response.StaticMix, Response.SoftMs);
			line += string.Format(",%1,%2,%3,%4,%5", m_On && m_Owner == row, m_iRadioCallbacks, m_iOverdueCallbacks, m_iOverlapControls, m_iHandoffs);
			line += string.Format(",%1,%2,%3,%4,%5,%6", Held, HeldTicks, Response.TxProfile, Response.Voice, Response.Noise, Response.Clip);
			outFile.WriteLine(line + Response.Circuit.Values() + row.Reception.Values(row));
		}
		outFile.Close();
		if (!GRAY_RayLog.Save(now, null, this))
			GRAY_VoiceLog.Warn("field.rays", "Cannot open RadioReflectionsV2.csv");
		if (Trace && !Trace.Save(now))
			GRAY_VoiceLog.Warn("field.trace", "Cannot open RadioVoiceTraceV2.csv");
	}
#endif
}
