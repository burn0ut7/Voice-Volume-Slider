// What the radio model knows about one call, before it becomes a single quality number.
// Radio values only. Turning them into sound belongs to the receiver and voice work.
// See RADIO-PROPAGATION.md#what-the-model-reports.
class GRAY_LinkReport
{
	// Thermal noise in a 25 kHz channel.
	static const float THERMAL = -130;
	static const float ALONE = 200;
	// Wanted signal at the set with fading, and everything it has to beat, in dBm.
	float Signal;
	float Floor;
	// Signal over the noise floor, in dB.
	float Margin;
	// Spread between the recent peaks and dips, in dB. Zero while both ends stand still.
	float Swing;
	// Dips crossed each second at the current speed of both ends.
	float Rate;
	// Lead over the strongest other caller on the channel, in dB. Negative when the other is stronger.
	float Lead = ALONE;
	// The strongest other caller is one this radio cannot decode.
	bool Foreign;
	// Lightning right now, in dBm.
	float Pulse = GRAY_RadioStatic.NONE;
	protected float m_fHigh;
	protected float m_fLow;
	protected float m_fWas;
	protected vector m_vTx;
	protected vector m_vRx;

	//------------------------------------------------------------------------------------------------
	void Reset()
	{
		Signal = 0;
		Floor = 0;
		Margin = 0;
		Swing = 0;
		Rate = 0;
		Lead = ALONE;
		Foreign = false;
		Pulse = GRAY_RadioStatic.NONE;
		m_fWas = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Take(GRAY_FieldLink link, vector tx, vector rx, float now)
	{
		GRAY_RadioRealism real = link.Real;
		float mhz = link.KHz * 0.001;
		float fade = 0;
		if (GRAY_RadioRealism.Fading)
			fade = real.Fade;
		Signal = link.ReceivedDbm + real.Power + fade;
		Floor = THERMAL + GRAY_RadioRealism.Usual(mhz);
		if (GRAY_RadioRealism.Noises)
			Floor += real.Noise;
		if (GRAY_RadioSky.Storms)
			Floor += real.Static;
		Margin = Signal - Floor;
		Pulse = real.Pulse;
		Move(fade, tx, rx, mhz, now);
	}

	//------------------------------------------------------------------------------------------------
	void Move(float fade, vector tx, vector rx, float mhz, float now)
	{
		float ms = now - m_fWas;
		if (m_fWas <= 0 || ms > 1000 || ms < 0)
		{
			m_fHigh = fade;
			m_fLow = fade;
			Rate = 0;
			ms = 0;
		}
		else if (ms == 0)
			return;
		m_fWas = now;
		if (ms > 0)
		{
			float speed = (vector.DistanceXZ(tx, m_vTx) + vector.DistanceXZ(rx, m_vRx)) * 1000 / ms;
			// A teleport is not a drive.
			if (speed > 700)
				speed = 0;
			// Dips sit about half a wavelength apart.
			Rate += (speed * mhz / 149.896229 - Rate) * Math.Min(1, ms / 500);
			float settle = Math.Min(1, ms / 1500);
			m_fHigh = Math.Max(fade, m_fHigh + (fade - m_fHigh) * settle);
			m_fLow = Math.Min(fade, m_fLow + (fade - m_fLow) * settle);
		}
		Swing = m_fHigh - m_fLow;
		m_vTx = tx;
		m_vRx = rx;
	}

	//------------------------------------------------------------------------------------------------
	string Fading()
	{
		if (!GRAY_RadioRealism.Fading)
			return "off";
		if (Swing < 1)
			return "steady";
		string text = Math.Round(Swing).ToString() + " dB swings";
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
}
