//! Detail is optional. Every attachment also has a tiny independent 96 x 54
//! preview, so a slow connection never holds up the inbox or the call channel.
class GRAY_PhoneFrame
{
	static const int BLOCKS = 32;
	static const int PART_LIMIT = 416;
	static const int MAX_PARTS = 1800;
	static const int WIDTHS[5] = {0, 192, 384, 640, 1280};
	static const int HEIGHTS[5] = {0, 108, 216, 360, 720};

	int Level;
	int Width;
	int Height;
	int Frames = 1;
	int Count;
	int Next;
	int Bytes;
	bool Failed;
	ref array<string> Parts = {};
	ref array<int> Pixels = {};

	//------------------------------------------------------------------------------------------------
	bool Setup(int scale, bool allocate = false)
	{
		if (scale < 1 || scale > 24)
			return false;
		Level = scale;
		if (scale <= 4)
		{
			Width = WIDTHS[scale];
			Height = HEIGHTS[scale];
		}
		else
		{
			// At most four seconds at 5 fps. All frames share one texture.
			Frames = scale - 4;
			Width = 128;
			Height = 72 * Frames;
		}
		Count = (Width * Height + BLOCKS * 16 - 1) / (BLOCKS * 16);
		if (allocate)
			Pixels.Resize(Width * Height);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Add(int part, string data)
	{
		if (Failed || part < 0 || part >= Count || part != Parts.Count() || data.Length() < 4 || data.Length() > PART_LIMIT)
			return false;
		Parts.Insert(data);
		Bytes += data.Length();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Ready()
	{
		return Level > 0 && Parts.Count() == Count && !Failed;
	}
}

//! Four by four tiles with a variable length code. Smooth tiles cost four
//! characters. Fine tiles carry two RGB endpoints and a two-bit selector per
//! pixel. The wire format cannot address files or choose arbitrary dimensions.
class GRAY_PhoneCodec
{
	protected static const string TABLE = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
	protected GRAY_PhoneFrame m_Frame;
	protected string m_sBlock;
	protected int m_iPos;
	protected int m_Luma[16];

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneCodec(GRAY_PhoneFrame frame)
	{
		m_Frame = frame;
	}

	//------------------------------------------------------------------------------------------------
	protected string ColorCode(int rgb)
	{
		return TABLE.Substring((rgb >> 18) & 63, 1) + TABLE.Substring((rgb >> 10) & 63, 1) + TABLE.Substring((rgb >> 2) & 63, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected int Offset(int tile)
	{
		int pitch = m_Frame.Width >> 2;
		return (tile / pitch) * m_Frame.Width * 4 + (tile % pitch) * 4;
	}

	//------------------------------------------------------------------------------------------------
	protected string Pack(int tile)
	{
		int p = Offset(tile);
		int low = 1024, high = -1;
		int dark, light, rs, gs, bs;
		array<int> pixels = m_Frame.Pixels;
		int index;
		for (int y; y < 4; y++)
		{
			for (int x; x < 4; x++)
			{
				int v = pixels[p + x];
				int r = (v >> 16) & 255;
				int g = (v >> 8) & 255;
				int b = v & 255;
				rs += r;
				gs += g;
				bs += b;
				int brightness = r + 2 * g + b;
				m_Luma[index++] = brightness;
				if (brightness < low)
				{
					dark = v;
					low = brightness;
				}
				if (brightness > high)
				{
					light = v;
					high = brightness;
				}
			}
			p += m_Frame.Width;
		}

		int range = high - low;
		if (range < 37)
		{
			int mean = (((rs + 8) >> 4) << 16) | (((gs + 8) >> 4) << 8) | ((bs + 8) >> 4);
			return "A" + ColorCode(mean);
		}

		int mask;
		for (int i; i < 16; i++)
		{
			int shade = ((m_Luma[i] - low) * 3 + (range >> 1)) / range;
			mask |= shade << (i * 2);
		}
		string code = "B" + ColorCode(dark) + ColorCode(light);
		for (int bit; bit < 32; bit += 6)
			code += TABLE.Substring((mask >> bit) & 63, 1);
		return code;
	}

	//------------------------------------------------------------------------------------------------
	protected int Read()
	{
		if (m_iPos >= m_sBlock.Length())
		{
			m_Frame.Failed = true;
			return 0;
		}
		int v = TABLE.IndexOf(m_sBlock.Substring(m_iPos++, 1));
		if (v < 0)
		{
			m_Frame.Failed = true;
			return 0;
		}
		return v;
	}

	//------------------------------------------------------------------------------------------------
	protected int ColorValue()
	{
		int rgb;
		for (int i; i < 3; i++)
		{
			int v = Read();
			rgb = (rgb << 8) | (v << 2) | (v >> 4);
		}
		return rgb;
	}

	//------------------------------------------------------------------------------------------------
	protected int Blend(int a, int b)
	{
		// Divide the red and blue channels independently to avoid red carrying into blue.
		int red = ((a >> 16) * 2 + (b >> 16)) / 3;
		int green = (((a >> 8) & 255) * 2 + ((b >> 8) & 255)) / 3;
		int blue = ((a & 255) * 2 + (b & 255)) / 3;
		return (red << 16) | (green << 8) | blue;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Unpack(int tile)
	{
		int p = Offset(tile);
		int mode = Read();
		if (mode > 1)
			return false;
		int colors[4];
		colors[0] = ColorValue();
		int mask;
		if (mode == 1)
		{
			colors[3] = ColorValue();
			colors[1] = Blend(colors[0], colors[3]);
			colors[2] = Blend(colors[3], colors[0]);
			for (int bit; bit < 32; bit += 6)
				mask |= Read() << bit;
		}
		if (m_Frame.Failed)
			return false;

		for (int y; y < 4; y++)
		{
			for (int x; x < 4; x++)
			{
				m_Frame.Pixels[p + x] = colors[mask & 3];
				mask = mask >> 2;
			}
			p += m_Frame.Width;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Run(bool encode, int budget = 2)
	{
		int start = System.GetTickCount();
		if (!m_Frame || m_Frame.Failed)
			return true;
		while (m_Frame.Next < m_Frame.Count)
		{
			int seq = m_Frame.Next;
			m_iPos = 0;
			m_sBlock = "";
			if (!encode)
			{
				if (seq >= m_Frame.Parts.Count())
					return false;
				m_sBlock = m_Frame.Parts[seq];
			}
			int tileCount = (m_Frame.Width * m_Frame.Height) >> 4;
			int stop = Math.Min((seq + 1) * GRAY_PhoneFrame.BLOCKS, tileCount);
			for (int tile = seq * GRAY_PhoneFrame.BLOCKS; tile < stop; tile++)
			{
				if (encode)
					m_sBlock += Pack(tile);
				else if (!Unpack(tile))
				{
					m_Frame.Failed = true;
					return true;
				}
			}
			if ((encode && !m_Frame.Add(seq, m_sBlock)) || (!encode && m_iPos != m_sBlock.Length()))
			{
				m_Frame.Failed = true;
				return true;
			}
			m_Frame.Next++;
			if (System.GetTickCount(start) >= budget)
				break;
		}
		return m_Frame.Next >= m_Frame.Count;
	}
}
