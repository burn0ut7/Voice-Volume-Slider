enum GRAY_EMastPort
{
	FREE,
	A,
	B
}

// A mast on the ground that one carried radio at a time can plug into. The radio then sends and
// hears from the top of the mast. See RADIO-PROPAGATION.md#ground-antenna.
[ComponentEditorProps(category: "Voice Slider", description: "Raised antenna for one carried radio")]
class GRAY_GroundAntennaClass : ScriptComponentClass
{
}

class GRAY_GroundAntenna : ScriptComponent
{
	[Attribute("900", UIWidgets.EditBox, "Antenna height above the ground in cm (1 to 1000)")]
	protected int m_iHeightCm;

	[Attribute("-1.8", UIWidgets.EditBox, "Gain in dBi, from -40 to +10, after the loss in the cable")]
	protected float m_fGainDbi;

	[Attribute("20", UIWidgets.EditBox, "Cable length in metres. The run down the mast uses up part of it.")]
	protected float m_fCable;

	[Attribute("", UIWidgets.Object, "Optional feed socket in mast space (+Z out). An i_cable bone takes priority.")]
	ref PointInfo Feed;

	[Attribute("0", UIWidgets.EditBox, "Radius to the cable centre when wrapped around this mast, metres. Zero for a separate feed box.", "0 0.9 0.001")]
	float WrapRadius;

	[Attribute("0 0 0", UIWidgets.Coords, "Optional raised feed cover in metres. X is clearance from the mast axis, Y is half-height and Z is horizontal reach from the outlet.")]
	vector FeedCover;

	[Attribute("0", UIWidgets.ComboBox, "Radio feed required by this cable. Auto includes adapters for all removable antennas.", "", ParamEnumArray.FromEnum(GRAY_ERadioSocket))]
	int Socket;

	[Attribute("0", UIWidgets.ComboBox, "Cable end on a parent retransmission station. Free for standalone masts.", "", ParamEnumArray.FromEnum(GRAY_EMastPort))]
	int Port;

	[Attribute("0", UIWidgets.EditBox, "Lowest supported frequency in kHz. Zero leaves the lower band edge unspecified.")]
	int LowKHz;

	[Attribute("0", UIWidgets.EditBox, "Highest supported frequency in kHz. Zero leaves the upper band edge unspecified.")]
	int HighKHz;

	[RplProp()]
	protected bool m_bTaken;
	protected GRAY_Retransmitter m_Site;

	bool Covers(int khz)
	{
		return khz > 0 && (!LowKHz || khz >= LowKHz) && (!HighKHz || khz <= HighKHz);
	}

	// Only an attached mast listens for damage. A pack-up or deletion
	// also removes the connection without an idle site update loop.
	void Cable(GRAY_Retransmitter site)
	{
		if (!Replication.IsServer() || m_Site == site)
			return;
		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.Cast(GetOwner().FindComponent(SCR_DamageManagerComponent));
		if (damage && m_Site)
			damage.GetOnDamageStateChanged().Remove(Damaged);
		m_Site = site;
		if (damage && site)
			damage.GetOnDamageStateChanged().Insert(Damaged);
		SetTaken(site != null);
	}

	protected void Damaged(EDamageState state)
	{
		if (state == EDamageState.DESTROYED && m_Site)
			m_Site.LostAntenna(this);
	}

	override void OnDelete(IEntity owner)
	{
		if (m_Site && GetGame() && GetGame().GetWorld())
			m_Site.LostAntenna(this);
		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_GroundAntenna Of(IEntity mast)
	{
		if (!mast)
			return null;
		return GRAY_GroundAntenna.Cast(mast.FindComponent(GRAY_GroundAntenna));
	}

	//------------------------------------------------------------------------------------------------
	int HeightCm()
	{
		return Math.ClampInt(m_iHeightCm, 1, 1000);
	}

	//------------------------------------------------------------------------------------------------
	int Code()
	{
		float gain = Math.Clamp(m_fGainDbi, -GRAY_Antenna.MAX_LOSS, -GRAY_Antenna.MIN_LOSS);
		return GRAY_Antenna.Custom(GRAY_EAntenna.INSTALLED_DBI, gain);
	}

	//------------------------------------------------------------------------------------------------
	// A fixed installation consumes the actual run down the mast plus
	// the cable from its foot to the set. No operator reach allowance.
	bool ReachesStation(vector point)
	{
		float span = m_fCable - HeightCm() * 0.01;
		return span >= 0 && vector.DistanceSq(point, GetOwner().GetOrigin()) <= span * span;
	}

	// Metres an operator can walk from the foot of the mast.
	float Reach()
	{
		return Math.Max(2, m_fCable - HeightCm() * 0.01);
	}

	//------------------------------------------------------------------------------------------------
	bool IsTaken()
	{
		return m_bTaken;
	}

	//------------------------------------------------------------------------------------------------
	void SetTaken(bool taken)
	{
		if (!Replication.IsServer() || m_bTaken == taken)
			return;
		m_bTaken = taken;
		Replication.BumpMe();
	}
}

modded class SCR_RadioComponent
{
	// Weak, authority only. Both the mast and the derived kit layer update this source.
	GRAY_RadioSpeaker GRAY_ActiveSpeaker;

	// Antenna code of the mast this radio is plugged into, or zero.
	[RplProp()]
	protected int m_iGRAYMast;
	[RplProp()]
	protected int m_iGRAYMastLow;
	[RplProp()]
	protected int m_iGRAYMastHigh;

	bool GRAY_MastCovers(int khz)
	{
		return !m_iGRAYMast || ((!m_iGRAYMastLow || khz >= m_iGRAYMastLow) && (!m_iGRAYMastHigh || khz <= m_iGRAYMastHigh));
	}

	//------------------------------------------------------------------------------------------------
	void GRAY_SetMast(int code, GRAY_GroundAntenna antenna = null)
	{
		if (!Replication.IsServer())
			return;
		int low, high;
		if (antenna)
		{
			low = antenna.LowKHz;
			high = antenna.HighKHz;
		}
		if (m_iGRAYMast == code && m_iGRAYMastLow == low && m_iGRAYMastHigh == high)
			return;
		m_iGRAYMast = code;
		m_iGRAYMastLow = low;
		m_iGRAYMastHigh = high;
		if (GRAY_ActiveSpeaker)
			GRAY_ActiveSpeaker.ReadHardware();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	int GRAY_Mast()
	{
		return m_iGRAYMast;
	}
}

modded class SCR_VoNComponent
{
	[RplProp(onRplName: "GRAY_MastChanged")]
	protected RplId m_GRAYMastId = RplId.Invalid();

	// Retain the selected set across retunes. A hidden inventory item may not
	// stream to observers, who can still see the lead going to the carrier.
	[RplProp()]
	protected RplId m_GRAYFeedRadio = RplId.Invalid();

	[RplProp()]
	protected vector m_vGRAYFeedTurn;
	protected ref GRAY_LeadTether m_GRAYFeedTether;
	protected vector m_vGRAYFeedSocket;

	protected IEntity m_GRAYMastUser;
	protected SCR_RadioComponent m_GRAYMastRadio;
	protected GRAY_GroundAntenna m_GRAYMastAntenna;

	//------------------------------------------------------------------------------------------------
	protected void GRAY_MastChanged()
	{
		SCR_VoNComponent.Cast(this).GRAY_LeadsChanged();
	}

	//------------------------------------------------------------------------------------------------
	IEntity GRAY_MastEntity()
	{
		if (m_GRAYMastId == RplId.Invalid())
			return null;
		RplComponent node = RplComponent.Cast(Replication.FindItem(m_GRAYMastId));
		if (!node)
			return null;
		return node.GetEntity();
	}

	//------------------------------------------------------------------------------------------------
	// Use current transmitter output, not the inventory slot or radio name.
	static SCR_RadioComponent GRAY_MastChoice(IEntity body, int socket = 0)
	{
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(body);
		if (!gadgets)
			return null;
		SCR_VoNComponent voice = SCR_VoNComponent.Cast(body.FindComponent(SCR_VoNComponent));
		array<SCR_GadgetComponent> items = {};
		items.Copy(gadgets.GetGadgetsByType(EGadgetType.RADIO));
		items.InsertAll(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK));
		SCR_RadioComponent best;
		int most;
		foreach (SCR_GadgetComponent item : items)
		{
			SCR_RadioComponent radio = SCR_RadioComponent.Cast(item);
			if (!radio)
				continue;
			BaseRadioComponent device = BaseRadioComponent.Cast(radio.GetOwner().FindComponent(BaseRadioComponent));
			if (!device || !device.IsPowered() || device.TransceiversCount() < 1)
				continue;
			int model;
			int fit = radio.GRAY_Fit(device.GetTransceiver(0), model);
			if (radio.GRAY_Mast() && (!voice || voice.m_GRAYMastRadio != radio))
				continue;
			if (!radio.GRAY_AcceptsMast(model, socket))
				continue;
			int power = GRAY_RadioKit.Power(fit, model);
			if (power <= most)
				continue;
			most = power;
			best = radio;
		}
		return best;
	}

	//------------------------------------------------------------------------------------------------
	bool GRAY_PlugMast(IEntity body, GRAY_GroundAntenna mast)
	{
		if (!Replication.IsServer() || !body || !mast || mast.Port || mast.IsTaken() || GRAY_Retransmitter.Destroyed(mast.GetOwner()))
			return false;
		SCR_RadioComponent radio = GRAY_MastChoice(body, mast.Socket);
		RplComponent node = RplComponent.Cast(mast.GetOwner().FindComponent(RplComponent));
		if (!radio || !node || node.Id() == RplId.Invalid())
			return false;
		GRAY_UnplugMast();
		m_GRAYMastUser = body;
		m_GRAYMastRadio = radio;
		m_GRAYMastAntenna = mast;
		m_GRAYMastId = node.Id();
		m_GRAYFeedRadio = GRAY_SpeakerReceiver.DeviceId(radio.GetOwner());
		vector socket[4];
		float barrel;
		if (GRAY_LeadOutlet.Mast(mast.GetOwner(), socket, barrel))
		{
			m_vGRAYFeedSocket = socket[3];
			m_GRAYFeedTether = new GRAY_LeadTether(mast.GetOwner(), body, barrel);
		}
		if (!GRAY_MastHolds())
		{
			GRAY_UnplugMast();
			return false;
		}
		mast.SetTaken(true);
		radio.GRAY_SetMast(mast.Code(), mast);
		GRAY_MastChanged();
		Replication.BumpMe();
		GetGame().GetCallqueue().CallLater(GRAY_CheckMast, 250, true);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	// Only the person currently carrying the cable can hand it over.
	bool GRAY_GiveMast(GRAY_GroundAntenna mast)
	{
		if (!Replication.IsServer() || !mast || mast != m_GRAYMastAntenna || !mast.IsTaken() || !GRAY_MastHolds())
			return false;
		GRAY_UnplugMast();
		return true;
	}

	void GRAY_UnplugMast()
	{
		if (!Replication.IsServer() || m_GRAYMastId == RplId.Invalid())
			return;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(GRAY_CheckMast);
		if (m_GRAYMastRadio)
			m_GRAYMastRadio.GRAY_SetMast(0);
		if (m_GRAYMastAntenna)
			m_GRAYMastAntenna.SetTaken(false);
		m_GRAYMastUser = null;
		m_GRAYMastRadio = null;
		m_GRAYMastAntenna = null;
		m_GRAYMastId = RplId.Invalid();
		m_GRAYFeedRadio = RplId.Invalid();
		m_GRAYFeedTether = null;
		m_vGRAYFeedTurn = vector.Zero;
		GRAY_MastChanged();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	// The cable comes off when the operator walks too far, dies, boards a vehicle, drops the
	// radio, or the mast is destroyed.
	protected bool GRAY_MastHolds()
	{
		if (!m_GRAYMastUser || !m_GRAYMastRadio || !m_GRAYMastAntenna)
			return false;
		IEntity body = m_GRAYMastUser;
		IEntity holder = m_GRAYMastRadio.GetOwner();
		while (holder && holder != body)
			holder = holder.GetParent();
		if (!holder || CompartmentAccessComponent.GetVehicleIn(body))
			return false;
		if (GRAY_Retransmitter.Destroyed(m_GRAYMastAntenna.GetOwner()))
			return false;
		ChimeraCharacter character = ChimeraCharacter.Cast(body);
		if (!character || !character.GetCharacterController() || character.GetCharacterController().GetLifeState() == ECharacterLifeState.DEAD)
			return false;
		IEntity mast = m_GRAYMastAntenna.GetOwner();
		float reach = m_GRAYMastAntenna.Reach();
		if (vector.Distance(body.GetOrigin(), mast.GetOrigin()) > reach)
			return false;
		if (!m_GRAYFeedTether)
			return true;
		vector at = mast.CoordToParent(m_vGRAYFeedSocket);
		vector carried = character.EyePosition() - "0 0.42 0";
		if (m_GRAYFeedTether.Measure(body.GetWorld(), at, carried) > reach)
			return false;
		vector turn = m_GRAYFeedTether.State();
		if (turn != m_vGRAYFeedTurn)
		{
			m_vGRAYFeedTurn = turn;
			Replication.BumpMe();
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_CheckMast()
	{
		if (!GRAY_MastHolds())
			GRAY_UnplugMast();
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		GRAY_UnplugMast();
		super.OnDelete(owner);
	}
}

class GRAY_GroundAntennaAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	protected SCR_VoNComponent Voice(IEntity user)
	{
		if (!user)
			return null;
		return SCR_VoNComponent.Cast(user.FindComponent(SCR_VoNComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected bool Plugged(IEntity user)
	{
		SCR_VoNComponent voice = Voice(user);
		return voice && voice.GRAY_MastEntity() == GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Connect radio to antenna";
		PlayerController pc = GetGame().GetPlayerController();
		if (pc && Plugged(pc.GetControlledEntity()))
			outName = "Disconnect radio from antenna";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		SCR_VoNComponent voice = Voice(user);
		GRAY_GroundAntenna mast = GRAY_GroundAntenna.Of(GetOwner());
		return voice && mast && !mast.Port && !voice.GRAY_ExternalStation() && !CompartmentAccessComponent.GetVehicleIn(user)
			&& !GRAY_SpectatorVoice.Active(user) && !GRAY_Retransmitter.Destroyed(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!CanBeShownScript(user))
			return false;
		if (Plugged(user))
			return true;
		if (GRAY_GroundAntenna.Of(GetOwner()).IsTaken())
		{
			SetCannotPerformReason("In use");
			return false;
		}
		if (SCR_VoNComponent.GRAY_MastChoice(user, GRAY_GroundAntenna.Of(GetOwner()).Socket))
			return true;
		SetCannotPerformReason("No compatible powered radio");
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !CanBeShownScript(pUserEntity))
			return;
		SCR_VoNComponent voice = Voice(pUserEntity);
		if (Plugged(pUserEntity))
			voice.GRAY_UnplugMast();
		else
			voice.GRAY_PlugMast(pUserEntity, GRAY_GroundAntenna.Of(pOwnerEntity));
	}

	//------------------------------------------------------------------------------------------------
	override bool CheckOnServerFirstScript()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
