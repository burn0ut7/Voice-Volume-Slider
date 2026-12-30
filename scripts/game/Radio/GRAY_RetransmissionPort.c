// Prefab data never stores a running set or reserves a mast. Each placed
// station has two independent runtime ports even when sharing a prefab.
[BaseContainerProps()]
class GRAY_SiteFeed
{
	[Attribute("", UIWidgets.Auto, "Radio electronics, transmit power and installed antenna gain (net of feeder loss)")]
	ref GRAY_RadioKit Kit;

	[Attribute("0 0 0", UIWidgets.Coords, "Local antenna base, metres from the ground-centred site origin")]
	vector Offset;

	[Attribute("900", UIWidgets.EditBox, "Height of the RF reference above this antenna base in cm")]
	int HeightCm;

	[Attribute("", UIWidgets.EditBox, "Optional named GRAY_GroundAntenna. Requires the real cable, gain and height instead of the installed antenna.")]
	string MastName;

	[Attribute("0", UIWidgets.ComboBox, "Require a direct child mast wired to this port instead of a named mast or local mount.", "", ParamEnumArray.FromEnum(GRAY_EMastPort))]
	int Port;

	bool Accepts(int model, GRAY_GroundAntenna mast)
	{
		return mast && Kit && !Kit.FixedAntenna && model != GRAY_RadioHardware.UNKNOWN
			&& (mast.Socket == GRAY_ERadioSocket.AUTO || mast.Socket == Kit.Feed(model, false));
	}
}

class GRAY_RetransmissionPort
{
	BaseTransceiver Dial;
	GRAY_SiteFeed Feed;
	GRAY_GroundAntenna Mast;
	GRAY_Retransmitter Station;
	bool Field;
	vector Origin;
	float Height;
	int Model;
	int Fit;

	//------------------------------------------------------------------------------------------------
	bool Configure(GRAY_Retransmitter station, BaseTransceiver dial, GRAY_SiteFeed data, bool field)
	{
		if (!station || !dial || !data || !data.Kit || data.Kit.Waveform != GRAY_ERadioWaveform.FM_VOICE)
			return false;
		Station = station;
		Field = field;
		Dial = dial;
		Feed = data;
		Model = data.Kit.Resolve(dial);
		if (Model == GRAY_RadioHardware.UNKNOWN)
			return false;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Suitable(IEntity owner, GRAY_GroundAntenna mast)
	{
		if (!owner || !Feed || !Feed.Accepts(Model, mast))
			return false;
		IEntity anchor = mast.GetOwner();
		if (!anchor || (Field && mast.Port) || (!Field && Feed.Port && anchor.GetParent() != owner)
			|| GRAY_Retransmitter.Destroyed(anchor))
			return false;
		return mast.ReachesStation(owner.GetOrigin());
	}

	bool InBand()
	{
		int khz = Dial.GetFrequency();
		if (khz < Dial.GetMinFrequency() || khz > Dial.GetMaxFrequency() || (Mast && !Mast.Covers(khz)))
			return false;
		if (Model == GRAY_RadioHardware.PRC77)
			return GRAY_FrequencyEntry.OnDial(khz, 30000, 75950, 50);
		return true;
	}

	bool Locate(IEntity owner)
	{
		if (!owner || !Feed || !Dial)
			return false;
		if (!Field && !Feed.Port && Feed.MastName.IsEmpty())
		{
			Origin = owner.CoordToParent(Feed.Offset);
			Height = Feed.HeightCm * 0.01;
			Fit = Feed.Kit.Issued(Model, true);
			return Height > 0;
		}

		// A broken, occupied or unplugged required aerial cannot silently
		// become an ideal tower at the original authored position.
		GRAY_GroundAntenna mast = Mast;
		if (!mast)
		{
			if (Field)
				return false;
			if (Feed.Port)
			{
				// A single local hierarchy walk on cable attachment, never a world scan.
				for (IEntity item = owner.GetChildren(); item; item = item.GetSibling())
				{
					GRAY_GroundAntenna found = GRAY_GroundAntenna.Of(item);
					if (found && found.Port == Feed.Port)
					{
						mast = found;
						break;
					}
				}
			}
			else
				mast = GRAY_GroundAntenna.Of(owner.GetWorld().FindEntityByName(Feed.MastName));
			if (!mast || mast.IsTaken())
				return false;
		}
		if (!Suitable(owner, mast))
		{
			Disconnect();
			return false;
		}
		Origin = mast.GetOwner().GetOrigin();
		Height = mast.HeightCm() * 0.01;
		Fit = GRAY_RadioKit.Pack(Feed.Kit.Full(Model), mast.Code());
		if (!Mast)
		{
			Mast = mast;
			Mast.Cable(Station);
			Station.CableChanged();
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Disconnect()
	{
		if (Mast)
		{
			Mast.Cable(null);
			Station.CableChanged();
		}
		Mast = null;
	}

	//------------------------------------------------------------------------------------------------
	vector ReferencePoint()
	{
		return Origin + Vector(0, Height, 0);
	}
}

// One terrain cache per keyed station input. Independent of audience size.
class GRAY_RetransmissionCall
{
	SCR_PlayerController Owner;
	BaseTransceiver Source;
	IEntity Body;
	GRAY_RetransmissionPort Input;
	ref GRAY_FieldLink Link = new GRAY_FieldLink();
	float Next;
	float Signal;
	float Margin;
	bool Open;
	bool SameNet;
	bool Decodable;

	//------------------------------------------------------------------------------------------------
	bool Valid(float now)
	{
		return Owner && Body && Source && Input && Input.Dial && !Input.Dial.IsMuted()
			&& Input.Dial.GetFrequency() == Link.KHz && Source.GetRadio() && Input.Dial.GetRadio()
			&& SameNet == (Source.GetRadio().GetEncryptionKey() == Input.Dial.GetRadio().GetEncryptionKey())
			&& (SameNet || GRAY_RivalMessage.Enabled)
			&& Owner.GRAY_StillKeyed(Source, Body, Link.KHz, now);
	}

	//------------------------------------------------------------------------------------------------
	void Measure(float now)
	{
		Link.TxFit = GRAY_RadioKit.Read(Source, Link.TxModel, Link.TxRack);
		Link.RxFit = Input.Fit;
		Link.RxModel = Input.Model;
		Link.RxRack = true;
		Link.Detail = GRAY_RadioField.PathDetail();
		Link.Measure(Body, Input.Dial.GetRadio().GetOwner(), GRAY_RadioCover.OUTSIDE, now, null, false, Input);
		Next = Link.Due;
		if (!Link.Ready)
		{
			Open = false;
			return;
		}
		if (GRAY_RadioRealism.Any())
			Link.Real.Advance(Body.GetWorld(), Link, Link.Path.Source, Link.Path.Listener, false);
		else
			Link.Real.Reset();
		Signal = Link.SignalDbm();
		Margin = Link.ReceivedDbm + Link.Real.Total - Link.Squelch();
		float hold;
		if (Open)
			hold = GRAY_RadioHardware.SquelchBand(Link.RxModel);
		Open = Margin >= -hold;
	}
}
