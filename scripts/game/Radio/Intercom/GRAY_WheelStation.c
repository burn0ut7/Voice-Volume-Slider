//! Follow a deliberate G selection through an existing crew connection.
//! Only the server derives the work line from the assigned rack and dial.
//! No selector operation changes the master or grants transmit permission.
modded class SCR_PlayerController
{
	void GRAY_ChooseLine(BaseTransceiver dial)
	{
		IEntity body = GetControlledEntity();
		GRAY_VehicleEndpoint target = GRAY_VehicleEndpoint.From(dial);
		GRAY_VehicleEndpoint box = GRAY_CrewBox.Panel(body);
		if (!target || !box || !body || this != GetGame().GetPlayerController())
			return;
		RplId actor = GRAY_SpeakerReceiver.DeviceId(body);
		RplId panel = GRAY_SpeakerReceiver.DeviceId(box.GetOwner());
		RplId device = GRAY_SpeakerReceiver.DeviceId(target.GetOwner());
		int index = target.DialIndex(dial);
		bool phone = box.Handset() == GRAY_EHandsetPose.HELD;
		if (Replication.IsServer())
			RpcAsk_GRAYWorkLine(actor, panel, device, index, phone);
		else
			Rpc(RpcAsk_GRAYWorkLine, actor, panel, device, index, phone);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_GRAYWorkLine(RplId actor, RplId panel, RplId device, int index, bool phone)
	{
		IEntity body = GetControlledEntity();
		if (!Replication.IsServer() || !body || !actor.IsValid() || !panel.IsValid() || !device.IsValid()
			|| GRAY_SpeakerReceiver.DeviceId(body) != actor || !GRAY_AdmitCrewKnob())
			return;
		GRAY_CheckStation();
		if (!m_GRAYStation || !m_GRAYSeat || m_GRAYOutside || !m_GRAYHeadset || !m_GRAYHeadset.IsPowered()
			|| !m_GRAYStation.HasSupply() || m_GRAYStation.CircularCall() || panel != GRAY_SpeakerReceiver.DeviceId(m_GRAYHeadset.GetOwner()))
			return;
		GRAY_VehicleEndpoint box = GRAY_VehicleEndpoint.From(m_GRAYHeadset.GetTransceiver(0));
		SCR_VoNComponent mic = GRAY_AudioLead.Wearer(body);
		if (!box || !mic || phone != (box.Handset() == GRAY_EHandsetPose.HELD))
			return;
		if (!phone && (!mic.GRAY_PluggedInto(m_GRAYHeadset) || (mic.GRAY_Headgear() & GRAY_AudioLead.LISTEN_ONLY)))
			return;

		int line;
		if (device != panel)
		{
			IEntity owner = GRAY_SpeakerReceiver.Resolve(device);
			if (!owner)
				return;
			GRAY_VehicleEndpoint rack = GRAY_VehicleEndpoint.Cast(owner.FindComponent(GRAY_VehicleEndpoint));
			if (!rack || !rack.Controls(rack.RackUnit()) || !m_GRAYStation.RadioKey(m_GRAYSeat))
				return;
			BaseRadioComponent radio = GRAY_RackAt(rack.Slot());
			if (!radio || !radio.IsPowered() || index < 0 || index >= radio.TransceiversCount() || mic.GRAY_PluggedInto(radio))
				return;
			line = index + 1;
			if (rack.Slot() && m_GRAYRack)
				line += m_GRAYRack.TransceiversCount();
		}
		else if (index != 0)
			return;

		int model = m_GRAYStation.ModelForSeat(m_GRAYSeat);
		GRAY_VehicleComms cabin = m_GRAYStation.Cabin;
		bool shared = phone && cabin && cabin.HasPhoneBox() && !cabin.PhoneAt(m_GRAYSeat) && cabin.LocalPort(body) < 0;
		if (shared)
		{
			if (!GRAY_LavPanel.Controls(m_GRAYStation.GetOwner(), body))
				return;
			model = cabin.CrewBox;
		}
		int control = GRAY_ECrewControl.WORK;
		int position = line;
		if (model == GRAY_ECrewModel.C2298)
		{
			// The second SINCGARS set is wired to C. B is a spare.
			if (line > 2)
				return;
			control = GRAY_ECrewControl.MONITOR;
			if (!line)
				position = 2;
			else if (line == 2)
				position = 4;
		}
		if (!GRAY_CrewBox.Valid(model, control, position) || GRAY_CurrentBox(body, control, position, shared) != box)
			return;
		if (model == GRAY_ECrewModel.C2298 && line)
		{
			// J803 has no radio PTT contact. Make the same physical move as
			// clicking the plug, including the occupied socket and travel checks.
			int bits = box.CrewSettings();
			if (phone)
				bits = box.HandsetSettings(body);
			int jack = GRAY_CrewBox.Value(bits, GRAY_ECrewControl.JACK);
			if (phone && !jack)
			{
				SCR_PlayerController pc = SCR_PlayerController.Cast(this);
				if (!pc.GRAY_CanPatch(actor) || GRAY_MovePhone(body, mic, m_GRAYHeadset, GRAY_EPlugAction.PHONE_RAD) < 0)
					return;
			}
			else if (!phone && jack)
			{
				SCR_PlayerController wearer = SCR_PlayerController.Cast(this);
				if (!wearer.GRAY_CanPatch(actor) || wearer.GRAY_ChangePlug(body, panel, GRAY_EPlugAction.LEAD, mic.GRAY_AudioPort(), mic.GRAY_Headgear()) < 0)
					return;
			}
		}
		if (shared)
			GRAY_AdjustRear(m_GRAYStation.GetOwner(), body, control, 0, position);
		else
		{
			int settings = GRAY_CrewBox.Set(box.CrewSettings(), control, position);
			box.SetCrewSettings(settings);
			m_GRAYStation.Remember(m_GRAYSeat, settings);
		}
		GRAY_CheckStation();
	}
}
