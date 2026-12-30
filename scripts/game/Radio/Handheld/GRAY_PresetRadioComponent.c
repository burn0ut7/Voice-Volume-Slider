//! Persistent channel memory on the physical radio. Only deviations from the issued plan replicate.
[EntityEditorProps(category: "Voice Slider/Radio", description: "Single-receiver handheld with banks of presets")]
class GRAY_PresetRadioComponentClass : GRAY_HandheldRadioComponentClass
{
}

class GRAY_PresetRadioComponent : GRAY_HandheldRadioComponent
{
	static const string CHARACTERS = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
	static const int POSITIONS = 16;
	static const int CHANNELS = 256;

	[RplProp()]
	protected int m_iSlot;

	[RplProp()]
	protected ref array<int> m_aChannels = {};

	[RplProp()]
	protected ref array<int> m_aKHz = {};

	[RplProp()]
	protected ref array<int> m_aPower = {};

	[RplProp()]
	protected ref array<int> m_aSquelch = {};

	[RplProp()]
	protected ref array<string> m_aNames = {};

	[RplProp()]
	protected ref array<int> m_aSwitches = {};

	[RplProp()]
	protected ref array<int> m_aAssignments = {};

	[RplProp()]
	protected ref array<string> m_aGroups = {};

	//------------------------------------------------------------------------------------------------
	// Only a newly created radio gets a loadout pass. Never reprogram a
	// dropped radio when somebody equips it, changes groups or takes a slot.
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().Call(FindLoadout);
	}

	protected SCR_ChimeraCharacter Carrier()
	{
		IEntity item = GetOwner();
		while (item)
		{
			SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(item);
			if (body)
				return body;
			InventoryItemComponent inventoryItem = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (!inventoryItem || !inventoryItem.GetParentSlot())
				return null;
			BaseInventoryStorageComponent storage = inventoryItem.GetParentSlot().GetStorage();
			if (!storage || storage.GetOwner() == item)
				return null;
			item = storage.GetOwner();
		}
		return null;
	}

	protected void FindLoadout()
	{
		if (!Replication.IsServer())
			return;
		SCR_ChimeraCharacter body = Carrier();
		if (body)
			GetGame().GetCallqueue().CallLater(ProgramLoadout, 1, false, body);
	}

	// Let native group tuning and optional mission tuning finish first.
	protected void ProgramLoadout(SCR_ChimeraCharacter body)
	{
		if (!Replication.IsServer() || !body || Carrier() != body || !Dial())
			return;
		AIControlComponent control = AIControlComponent.Cast(body.FindComponent(AIControlComponent));
		SCR_AIGroup group;
		if (control && control.GetAIAgent())
			group = SCR_AIGroup.Cast(control.GetAIAgent().GetParentGroup());

		if (!group)
		{
			int id = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body);
			SCR_GroupsManagerComponent groups = SCR_GroupsManagerComponent.GetInstance();
			if (id > 0 && groups)
				group = groups.GetPlayerGroup(id);
		}

		SCR_Faction faction = SCR_Faction.Cast(body.GetFaction());
		if (group && group.GetFaction() != faction)
			group = null;
		int start = -1;
		bool changed;
		if (faction)
			changed = ProgramRows(faction.GRAY_RadioPresets(), body, group, start);
		if (group && ProgramRows(group.GRAY_RadioPresets(), body, group, start))
			changed = true;
		if (ProgramRows(body.GRAY_RadioPresets(), body, group, start))
			changed = true;
		if (!changed)
			return;

		if (start >= 0)
			StartOnMemory(start);
		Replication.BumpMe();
	}

	protected bool ProgramRows(array<ref GRAY_RadioPreset> rows, SCR_ChimeraCharacter body, SCR_AIGroup group, inout int start)
	{
		if (!rows || rows.IsEmpty())
			return false;
		string guid;
		if (GetOwner().GetPrefabData())
			guid = SCR_ConfigHelper.GetGUID(GetOwner().GetPrefabData().GetPrefabName());
		bool changed;
		foreach (GRAY_RadioPreset row : rows)
		{
			if (!row)
				continue;
			if (!row.m_sRadio.IsEmpty() && (guid.IsEmpty() || SCR_ConfigHelper.GetGUID(row.m_sRadio) != guid))
				continue;

			int index = row.m_iChannel - 1;
			if (index < 0 || index >= MemoryCount())
			{
				GRAY_VoiceLog.Warn("preset.channel", "Unsupported preset number " + row.m_iChannel.ToString());
				continue;
			}
			string label = row.m_sName.Trim();
			if (label.IsEmpty())
				label = ChannelName(index);
			label.ToUpper();
			// Preserve the seven-cell issued format for existing loadouts.
			int width = 7;
			if (label.Length() > width)
				width = NameWidth();
			while (label.Length() < width)
				label += " ";
			int khz = row.Resolve(body, group);
			if (!StoreChannel(index, khz, Power(index), label))
			{
				GRAY_VoiceLog.Warn("preset.invalid", string.Format("Skipped memory %1 (%2, %3 kHz). Check name, net and tuning step.", row.m_iChannel, label, khz));
				continue;
			}
			changed = true;
			if (row.m_bStartHere)
				start = index;
		}
		return changed;
	}

	//------------------------------------------------------------------------------------------------
	protected int NameWidth()
	{
		return 7;
	}

	//------------------------------------------------------------------------------------------------
	protected string NameCharacters()
	{
		return CHARACTERS;
	}

	//------------------------------------------------------------------------------------------------
	protected int MemoryCount()
	{
		return CHANNELS;
	}

	protected void StartOnMemory(int index)
	{
		m_iSlot = index;
		Dial().SetFrequency(Frequency(index));
		RefreshHardware(Power(index));
	}

	//------------------------------------------------------------------------------------------------
	BaseTransceiver Dial()
	{
		if (!m_BaseRadioComp || !m_BaseRadioComp.TransceiversCount())
			return null;
		return m_BaseRadioComp.GetTransceiver(0);
	}

	//------------------------------------------------------------------------------------------------
	int Selected()
	{
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	// Disabled detents retain their old channel as -(index + 1), including channel zero.
	protected int SwitchValue(int slot)
	{
		int index = m_aSwitches.Find(slot);
		if (index == -1)
			return slot;
		return m_aAssignments[index];
	}

	//------------------------------------------------------------------------------------------------
	int Mapped(int slot)
	{
		int value = SwitchValue(slot);
		if (value < 0)
			return -value - 1;
		return value;
	}

	//------------------------------------------------------------------------------------------------
	int Assignment(int slot)
	{
		return Math.Max(-1, SwitchValue(slot));
	}

	//------------------------------------------------------------------------------------------------
	int Channel()
	{
		return Assignment(m_iSlot);
	}

	//------------------------------------------------------------------------------------------------
	int Frequency(int channel)
	{
		int i = m_aChannels.Find(channel);
		if (i != -1)
			return m_aKHz[i];
		// The issue plan starts on the US handheld's first net and uses its 200 kHz spacing.
		return 32000 + channel * 200;
	}

	//------------------------------------------------------------------------------------------------
	int ChannelSquelch(int channel)
	{
		int index = m_aChannels.Find(channel);
		if (index < 0)
			return 3;
		return m_aSquelch[index];
	}

	//------------------------------------------------------------------------------------------------
	override int SquelchLevel()
	{
		BaseTransceiver dial = Dial();
		if (dial)
		{
			int channel = LiveChannel(dial.GetFrequency());
			if (channel >= 0)
				return ChannelSquelch(channel);
		}
		return ChannelSquelch(Channel());
	}

	//------------------------------------------------------------------------------------------------
	int Power(int channel)
	{
		int i = m_aChannels.Find(channel);
		if (i != -1)
			return m_aPower[i];
		return 5000;
	}

	//------------------------------------------------------------------------------------------------
	string ChannelName(int channel)
	{
		int i = m_aChannels.Find(channel);
		if (i != -1)
			return m_aNames[i];
		return "CHAN" + (channel + 1).ToString(3);
	}

	//------------------------------------------------------------------------------------------------
	string GroupName(int group)
	{
		if (m_aGroups.IsIndexValid(group) && !m_aGroups[group].IsEmpty())
			return m_aGroups[group];
		return "G" + (group + 1).ToString(2);
	}

	//------------------------------------------------------------------------------------------------
	bool NameValid(string label, int length, bool allowBlank = false)
	{
		if (label.Length() != length || (!allowBlank && label.Trim().IsEmpty()))
			return false;
		string alphabet = NameCharacters();
		for (int i; i < length; i++)
		{
			if (alphabet.IndexOf(label.Substring(i, 1)) < 0)
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool AcceptsPower(int mw)
	{
		return mw == 100 || mw == 500 || mw == 1000 || mw == 3000 || mw == 5000;
	}

	//------------------------------------------------------------------------------------------------
	protected bool StoreChannel(int channel, int khz, int mw, string label)
	{
		BaseTransceiver dial = Dial();
		// Factory labels and older plans use seven characters on both radios.
		if (channel < 0 || channel >= CHANNELS || !AcceptsPower(mw))
			return false;
		if (!NameValid(label, 7) && !NameValid(label, NameWidth()))
			return false;
		if (!dial || !GRAY_FrequencyEntry.OnDial(khz, dial.GetMinFrequency(), dial.GetMaxFrequency(), dial.GetFrequencyResolution()))
			return false;

		int i = m_aChannels.Find(channel);
		if (i == -1)
		{
			m_aChannels.Insert(channel);
			m_aKHz.Insert(khz);
			m_aPower.Insert(mw);
			m_aSquelch.Insert(3);
			m_aNames.Insert(label);
		}
		else
		{
			m_aKHz[i] = khz;
			m_aPower[i] = mw;
			m_aNames[i] = label;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Remap(int slot, int channel)
	{
		if (slot < 0 || slot >= CHANNELS || channel < -1 || channel >= CHANNELS)
			return false;
		// A disabled position is skipped. Leave a selectable position in each bank.
		if (channel == -1)
		{
			int start = slot - slot % POSITIONS;
			bool available;
			for (int p = start; p < start + POSITIONS; p++)
			{
				if (p != slot && Assignment(p) != -1)
					available = true;
			}
			if (!available)
				return false;
			channel = -Mapped(slot) - 1;
		}
		int i = m_aSwitches.Find(slot);
		if (i == -1)
		{
			m_aSwitches.Insert(slot);
			m_aAssignments.Insert(channel);
		}
		else
			m_aAssignments[i] = channel;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	int Available(int group, int position, int direction = 1)
	{
		for (int i; i < POSITIONS; i++)
		{
			position = (position + POSITIONS) % POSITIONS;
			int slot = group * POSITIONS + position;
			if (Assignment(slot) >= 0)
				return slot;
			position += direction;
		}
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	// Resolve each signed step in order on the server. A client may turn several detents
	// before the previous absolute position has replicated back to it.
	void Step(int count)
	{
		Request(GRAY_EPanelCommand.STEP, count);
	}

	//------------------------------------------------------------------------------------------------
	void Select(int slot)
	{
		Request(GRAY_EPanelCommand.PRESET, slot);
	}

	//------------------------------------------------------------------------------------------------
	void SetChannelFrequency(int channel, int khz)
	{
		Request(GRAY_EPanelCommand.FREQUENCY, channel, khz);
	}

	//------------------------------------------------------------------------------------------------
	void SetChannelName(int channel, string name)
	{
		Request(GRAY_EPanelCommand.NAME, channel, 0, name);
	}

	//------------------------------------------------------------------------------------------------
	void SetChannelSquelch(int channel, int level)
	{
		Request(GRAY_EPanelCommand.SQUELCH, channel, level);
		if (channel == Channel())
			m_bMonitor = false;
	}

	//------------------------------------------------------------------------------------------------
	void SetChannelPower(int channel, int mw)
	{
		Request(GRAY_EPanelCommand.POWER, channel, mw);
	}

	//------------------------------------------------------------------------------------------------
	// The physical switch, the memory it addresses and the live transceiver are independent.
	// A direct tune from the VON menu is temporary and never rewrites a memory.
	int LiveChannel(int khz)
	{
		int channel = Channel();
		if (channel >= 0 && Frequency(channel) == khz)
			return channel;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	string LiveLabel(int khz)
	{
		int channel = LiveChannel(khz);
		if (channel < 0)
			return "MANUAL";
		return ChannelName(channel);
	}

	//------------------------------------------------------------------------------------------------
	int LivePower()
	{
		int model;
		int fit = GRAY_Fit(Dial(), model);
		return GRAY_RadioKit.Power(fit, model);
	}

	//------------------------------------------------------------------------------------------------
	void Assign(int slot, int channel)
	{
		Request(GRAY_EPanelCommand.POSITION, slot, channel);
	}

	//------------------------------------------------------------------------------------------------
	void Rename(int group, string name)
	{
		Request(GRAY_EPanelCommand.GROUP, group, 0, name);
	}

	//------------------------------------------------------------------------------------------------
	bool CanRecall()
	{
		return true;
	}

	string WheelPosition()
	{
		return GroupName(m_iSlot / POSITIONS) + " " + (m_iSlot % POSITIONS + 1).ToString(2);
	}

	bool Grouped()
	{
		return true;
	}

	void Recall(int step, bool group)
	{
		if (!Replication.IsServer() || (step != 1 && step != -1) || !CanRecall())
			return;
		int bank = m_iSlot / POSITIONS;
		int position = m_iSlot % POSITIONS;
		if (group)
		{
			int banks = MemoryCount() / POSITIONS;
			bank = (bank + step + banks) % banks;
		}
		else
			position += step;
		m_iSlot = Available(bank, position, step);
		TuneMemory();
		Replication.BumpMe();
	}

	protected void TuneMemory()
	{
		int channel = Channel();
		Dial().SetFrequency(Frequency(channel));
		RefreshHardware(Power(channel));
	}

	//------------------------------------------------------------------------------------------------
	override bool ApplyCommand(SCR_PlayerController pc, int command, int index, int value, string label)
	{
		if (command < GRAY_EPanelCommand.PRESET)
			return super.ApplyCommand(pc, command, index, value, label);

		if (!Replication.IsServer() || !HeldBy(pc) || !Dial() || !m_BaseRadioComp.IsPowered())
			return false;
		bool tune;
		switch (command)
		{
			case GRAY_EPanelCommand.PRESET:
			{
				if (index < 0 || index >= CHANNELS || Assignment(index) < 0)
					return false;
				m_iSlot = index;
				tune = true;
				break;
			}
			case GRAY_EPanelCommand.STEP:
			{
				if (!index || index < -4 || index > 4)
					return false;
				int direction = 1;
				if (index < 0)
					direction = -1;
				for (int i; i < Math.AbsInt(index); i++)
					m_iSlot = Available(m_iSlot / POSITIONS, m_iSlot % POSITIONS + direction, direction);
				tune = true;
				break;
			}
			case GRAY_EPanelCommand.SQUELCH:
			{
				if (index < 0 || index >= CHANNELS || value < 0 || value > 7)
					return false;
				if (m_aChannels.Find(index) < 0 && !StoreChannel(index, Frequency(index), Power(index), ChannelName(index)))
					return false;
				m_aSquelch[m_aChannels.Find(index)] = value;
				break;
			}
			case GRAY_EPanelCommand.FREQUENCY:
			case GRAY_EPanelCommand.NAME:
			case GRAY_EPanelCommand.POWER:
			{
				if (index < 0 || index >= CHANNELS)
					return false;
				int khz = Frequency(index);
				bool listening = index == Channel() && Dial().GetFrequency() == khz;
				int mw = Power(index);
				string name = ChannelName(index);
				if (command == GRAY_EPanelCommand.NAME)
					name = label;
				else if (command == GRAY_EPanelCommand.POWER)
					mw = value;
				else
					khz = value;
				if (!StoreChannel(index, khz, mw, name))
					return false;
				// Editing an inactive memory or its name cannot pull a manually tuned set off net.
				if (command == GRAY_EPanelCommand.POWER && index == Channel())
					RefreshHardware(mw);
				tune = listening && command == GRAY_EPanelCommand.FREQUENCY;
				break;
			}
			case GRAY_EPanelCommand.GROUP:
			{
				if (index < 0 || index >= CHANNELS / POSITIONS || !NameValid(label, 3))
					return false;
				if (m_aGroups.IsEmpty())
					m_aGroups.Resize(CHANNELS / POSITIONS);
				m_aGroups[index] = label;
				break;
			}
			case GRAY_EPanelCommand.POSITION:
			{
				if (!Remap(index, value))
					return false;
				tune = m_iSlot == index;
				if (tune && value < 0)
					m_iSlot = Available(index / POSITIONS, index % POSITIONS + 1);
				break;
			}
			default:
				return false;
		}

		if (tune)
			TuneMemory();
		Replication.BumpMe();
		return true;
	}
}
