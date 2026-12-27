// Reforger drops radio voice beyond the transmitter's range, before the signal
// model runs. Delivery must therefore cover the best path the model could open.
// Two hilltops or an aircraft can open a 1 W link across a whole terrain, so the
// limit is the map, not the set. Squelch still decides what a listener hears.
class GRAY_RadioReach
{
	static const int MOST = 65504;
	// Host cap from VoiceSliderServer.json. Zero covers the map.
	static int Cap;
	protected static BaseWorld s_World;
	protected static int s_Map;

	//------------------------------------------------------------------------------------------------
	static int Metres(BaseWorld world)
	{
		if (Cap > 0)
			return Math.ClampInt(Cap, 100, MOST);
		if (world != s_World || !s_Map)
		{
			vector mins, maxs;
			world.GetBoundBox(mins, maxs);
			mins[1] = 0;
			maxs[1] = 0;
			// Leave room for altitude in the engine's 3D distance check.
			s_Map = Math.ClampInt(Math.Ceil(vector.Distance(mins, maxs) + 1000), 5000, MOST);
			s_World = world;
		}
		return s_Map;
	}

	//------------------------------------------------------------------------------------------------
	// An authored installation may shorten delivery. An endpoint's stored
	// range must never shorten stock coverage or extend the host's cap.
	static int RackMetres(BaseWorld world, int authored)
	{
		int delivery = Metres(world);
		if (authored > 0 && authored < delivery)
			return authored;
		return delivery;
	}

	//------------------------------------------------------------------------------------------------
	static void Apply(BaseRadioComponent radio)
	{
		int range = Metres(radio.GetOwner().GetWorld());
		for (int i = 0; i < radio.TransceiversCount(); i++)
			radio.GetTransceiver(i).SetRange(range);
	}
}

// Carried and deployable sets only. Base stations keep their campaign coverage.
modded class SCR_RadioComponent
{
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (SCR_Global.IsEditMode() || !Replication.IsServer())
			return;
		// SetRange replicates. A radio spawned in play is not registered until init has
		// finished. World radios load before replication starts, so they apply at once.
		if (!Replication.IsRunning())
		{
			GRAY_ApplyReach(owner);
			return;
		}
		GetGame().GetCallqueue().CallLater(GRAY_ApplyReach, 0, false, owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void GRAY_ApplyReach(IEntity owner)
	{
		if (!owner)
			return;
		BaseRadioComponent radio = BaseRadioComponent.Cast(owner.FindComponent(BaseRadioComponent));
		if (radio)
			GRAY_RadioReach.Apply(radio);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(GRAY_ApplyReach);
		super.OnDelete(owner);
	}
}
