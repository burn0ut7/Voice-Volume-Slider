// What the radio model knows about one call, before it becomes a single quality number.
// Radio values only. Turning them into sound belongs to the receiver and voice work.
// See RADIO-PROPAGATION.md#what-the-model-reports.
class GRAY_LinkReport
{
	static const float ALONE = 200;
	// Speed of light in metres per microsecond.
	static const float LIGHT = 299.792458;
	// A fresh sample of this frequency is required after a pause, teleport or retune.
	bool Ready;
	bool MotionValid;
	// Wanted signal at the set with fading, and everything it has to beat, in dBm.
	float Signal;
	float Floor;
	// Signal over the noise floor, in dB.
	float Margin;
	// Signal above this receiver's opening threshold. Before co-channel capture.
	float OpenMargin;
	// Straight path only. Positive Doppler is closing, independent of the fade rate.
	float FlightUs;
	float DopplerHz;
	// Only available for a completed, enabled terrain reflection search.
	bool SpreadValid;
	float SpreadUs;
	// Spread between the recent peaks and dips, in dB. Zero while both ends stand still.
	float Swing;
	// Dips crossed each second at the current speed of both ends.
	float Rate;
	// Lead over the strongest other caller on the channel, in dB. Negative when the other is stronger.
	float Lead = ALONE;
	// Wanted over all interfering power combined. Equals Lead with only one rival.
	float CarrierInterference = ALONE;
	// The strongest other caller is one this radio cannot decode.
	bool Foreign;
	// Lightning right now, in dBm.
	float Pulse = GRAY_RadioStatic.NONE;
	protected float m_fHigh;
	protected float m_fLow;
	protected float m_fWas = -1;
	protected float m_fPreviousMHz;
	protected float m_fDistance;
	protected vector m_vTx;
	protected vector m_vRx;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Ready = false;
		MotionValid = false;
		SpreadValid = false;
		SpreadUs = 0;
		FlightUs = 0;
		DopplerHz = 0;
		Signal = 0;
		Floor = 0;
		Margin = 0;
		OpenMargin = 0;
		Swing = 0;
		Rate = 0;
		Lead = ALONE;
		CarrierInterference = ALONE;
		Foreign = false;
		Pulse = GRAY_RadioStatic.NONE;
		m_fWas = -1;
	}

	//------------------------------------------------------------------------------------------------
	void Take(GRAY_FieldLink link, vector tx, vector rx, float now)
	{
		if (!link.Ready || link.KHz <= 0)
		{
			Reset();
			return;
		}
		Ready = true;
		GRAY_RadioRealism real = link.Real;
		float mhz = link.KHz * 0.001;
		float fade = 0;
		if (GRAY_RadioRealism.Fading)
			fade = real.Fade;
		Signal = link.ReceivedDbm + real.Power + fade;
		Floor = link.Base;
		if (GRAY_RadioRealism.Noises)
			Floor += real.Noise;
		if (GRAY_RadioSky.Storms)
			Floor += real.Static;
		Margin = Signal - Floor;
		OpenMargin = Margin - GRAY_RadioHardware.OpenAt(link.RxModel);
		Pulse = real.Pulse;
		SpreadValid = GRAY_RadioRealism.Bounces && real.Echo && real.Echo.Current;
		SpreadUs = 0;
		if (SpreadValid)
			SpreadUs = real.Echo.Spread(real.Bounce);
		Move(fade, tx, rx, mhz, now);
	}

	//------------------------------------------------------------------------------------------------
	void Move(float fade, vector tx, vector rx, float mhz, float now)
	{
		float ms = now - m_fWas;
		if (ms == 0 && m_fPreviousMHz == mhz)
			return;
		float distance = vector.Distance(tx, rx);
		FlightUs = distance / LIGHT;
		MotionValid = m_fWas >= 0 && ms > 0 && ms <= 1000 && mhz == m_fPreviousMHz && mhz > 0;
		float speed;
		if (MotionValid)
		{
			speed = (vector.Distance(tx, m_vTx) + vector.Distance(rx, m_vRx)) * 1000 / ms;
			if (speed > 700)
				MotionValid = false;
		}
		if (!MotionValid)
		{
			m_fHigh = fade;
			m_fLow = fade;
			Rate = 0;
			DopplerHz = 0;
		}
		else
		{
			// Range rate gives the direct ray shift. Both ends can also cross a
			// stationary scatter pattern while their separation stays constant.
			DopplerHz = (m_fDistance - distance) * 1000 / ms * mhz / LIGHT;
			Rate += (2 * speed * mhz / LIGHT - Rate) * Math.Min(1, ms / 500);
			float settle = Math.Min(1, ms / 1500);
			m_fHigh = Math.Max(fade, m_fHigh + (fade - m_fHigh) * settle);
			m_fLow = Math.Min(fade, m_fLow + (fade - m_fLow) * settle);
		}
		Swing = m_fHigh - m_fLow;
		m_fWas = now;
		m_fDistance = distance;
		m_fPreviousMHz = mhz;
		m_vTx = tx;
		m_vRx = rx;
	}

	//------------------------------------------------------------------------------------------------
	string Fading()
	{
		if (!GRAY_RadioRealism.Fading)
			return "off";
		if (Swing < 0.1)
			return "steady";
		string text = Swing.ToString(-1, 1) + " dB swings";
		if (Rate >= 0.1)
			text += ", " + Rate.ToString(-1, 1) + " a second";
		return text;
	}

	//------------------------------------------------------------------------------------------------
	string Interference()
	{
		if (Lead >= ALONE)
			return "none";
		string who = "other caller ";
		if (Foreign)
			who = "unknown transmitter ";
		if (Math.AbsFloat(Lead) < 1)
			return who + "equally strong";
		if (Lead > 0)
			return who + Math.Round(Lead).ToString() + " dB weaker";
		return who + Math.Round(-Lead).ToString() + " dB stronger";
	}

#ifdef ENABLE_DIAG
	//------------------------------------------------------------------------------------------------
	// Append only on operator request. Empty values distinguish unavailable from measured zero.
	static string Columns()
	{
		return ",open_margin_db,direct_us,doppler_hz,terrain_rms_us,raw_fade_db,rician_k_db,c_to_i_db" + GRAY_RadioPath.SiteColumns();
	}

	//------------------------------------------------------------------------------------------------
	string Values(GRAY_FieldLink link)
	{
		if (!Ready || !link.Ready)
			return ",,,,,,," + GRAY_RadioPath.EmptySite();
		string extra = string.Format(",%1,%2,", OpenMargin, FlightUs);
		if (MotionValid)
			extra += DopplerHz.ToString();
		extra += ",";
		if (SpreadValid)
			extra += SpreadUs.ToString();
		if (GRAY_RadioRealism.Fading)
			extra += string.Format(",%1,%2", link.Real.RawFade, link.Real.Steady);
		else
			extra += ",,";
		extra += ",";
		if (CarrierInterference < ALONE)
			extra += CarrierInterference.ToString();
		return extra + link.Path.SiteValues();
	}
#endif
}
