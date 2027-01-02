//! Canonical codes for the local engine's PNG stream. The reader accepts
//! engine output only, never a file or a compressed buffer from a player.
class GRAY_PhoneCodebook
{
	ref array<int> Lookup = {};
	int Width;

	//------------------------------------------------------------------------------------------------
	bool Build(array<int> lengths, int start, int count)
	{
		if (start < 0 || count < 1 || start + count > lengths.Count())
			return false;
		int sizes[16];
		int next[16];
		Width = 1;
		for (int s; s < count; s++)
		{
			int width = lengths[start + s];
			if (width < 0 || width > 15)
				return false;
			if (width > 0)
				sizes[width] = sizes[width] + 1;
			if (width > Width)
				Width = width;
		}
		for (int i = 1; i <= Width; i++)
		{
			next[i] = (next[i - 1] + sizes[i - 1]) << 1;
			if (next[i] + sizes[i] > (1 << i))
				return false;
		}
		int extent = 1 << Width;
		Lookup.Clear();
		Lookup.Resize(extent);
		for (int symbol; symbol < count; symbol++)
		{
			int n = lengths[start + symbol];
			if (!n)
				continue;
			int code = next[n];
			next[n] = code + 1;
			int reversed = 0;
			for (int bit; bit < n; bit++)
			{
				reversed = (reversed << 1) | (code & 1);
				code = code >> 1;
			}
			int step = 1 << n;
			int result = (symbol << 4) | n;
			for (int k = reversed; k < extent; k += step)
				Lookup[k] = result;
		}
		return true;
	}
}

//! Decode only as far as the viewfinder. The local engine writes unfiltered RGB scans.
//! Only samples within all four edges of the active phone glass can become an attachment.
class GRAY_PhoneCapture
{
	protected static const int WINDOW = 32768;
	protected static const int ORDER[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
	protected static const ref array<int> LENGTH = BuildLength();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildLength()
	{
		array<int> values = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
		return values;
	}
	protected static const ref array<int> EXTRA = BuildExtra();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildExtra()
	{
		array<int> values = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
		return values;
	}
	protected ref array<int> m_File = {};
	protected ref array<int> m_Past = {};
	protected ref array<int> m_Scan = {};
	protected ref GRAY_PhoneCodebook m_Literal = new GRAY_PhoneCodebook();
	protected ref GRAY_PhoneCodebook m_Distance = new GRAY_PhoneCodebook();
	protected ref GRAY_PhoneCodebook m_Sizes = new GRAY_PhoneCodebook();
	protected int m_iBytes;
	protected int m_iPos;
	protected int m_iChunkEnd;
	protected int m_iBits;
	protected int m_iBuffer;
	protected int m_iStart;
	protected int m_iEnd;
	protected int m_iStride;
	protected int m_iBPP;
	protected int m_iSkip;
	protected int m_iPitch;
	protected int m_iRaw;
	protected int m_iOut;
	protected int m_iBlocks;
	protected int m_iRow;
	protected bool m_bBlock;
	protected bool m_bLast;
	string Error;
	ref array<int> Pixels = {};
	ref GRAY_PhoneFrame Detail = new GRAY_PhoneFrame();
	protected int m_iDetailRow;


	protected vector m_TL;
	protected vector m_TR;
	protected vector m_BL;
	protected vector m_BR;
	protected int m_iWidth;
	protected int m_iHeight;
	protected int m_iX;
	protected int m_iY;
	protected int m_iRight;
	protected int m_iBottom;

	//------------------------------------------------------------------------------------------------
	string Progress()
	{
		return string.Format("out=%1/%2 z=%3 raw=%4 blocks=%5", m_iOut, m_iEnd, m_iPos, m_iRaw, m_iBlocks);
	}

	//------------------------------------------------------------------------------------------------
	bool Aim(IEntity owner)
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace || !owner.GetAnimation())
			return false;

		vector flip[4];
		TNodeId bone = owner.GetAnimation().GetBoneIndex("i_flip");
		if (!owner.GetAnimation().GetBoneMatrix(bone, flip))
			return false;

		float width, height;
		workspace.GetScreenSize(width, height);
		m_iWidth = Math.Round(width);
		m_iHeight = Math.Round(height);
		GRAY_PanelProjection projection = new GRAY_PanelProjection();
		projection.Begin(workspace, owner, width, height, 0, vector.Zero);

		// Coordinates in i_flip space from the exported LCD_Main island. The inner
		// screen uses [3..597,3..405] and the viewfinder [12..588,12..336].
		vector origin = flip[3] + flip[0] * 0.00343;
		vector axis = flip[2] * 0.0147297;
		vector top = origin - flip[1] * 0.0440664;
		vector bottom = origin - flip[1] * 0.0261175;
		m_TL = projection.Point(top + axis);
		m_TR = projection.Point(top - axis);
		m_BL = projection.Point(bottom + axis);
		m_BR = projection.Point(bottom - axis);
		return Bounds();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Bounds()
	{
		float width = m_iWidth, height = m_iHeight;
		if (m_TR[0] - m_TL[0] < 56 || m_BL[1] - m_TL[1] < 28 || m_BR[0] - m_BL[0] < 56 || m_BR[1] - m_TR[1] < 28)
			return false;
		m_iX = Math.Floor(Math.Min(m_TL[0], m_BL[0])) - 16;
		m_iY = Math.Floor(Math.Min(m_TL[1], m_TR[1])) - 16;
		m_iRight = Math.Ceil(Math.Max(m_TR[0], m_BR[0])) + 16;
		m_iBottom = Math.Ceil(Math.Max(m_BL[1], m_BR[1])) + 16;
		if (m_iX < 0 || m_iY < 0 || m_iRight >= width || m_iBottom >= height)
			return false;
		return (m_iRight - m_iX) * (m_iBottom - m_iY) <= 2200000;
	}

	//------------------------------------------------------------------------------------------------
	protected int At(int n)
	{
		if (n < 0 || n >= m_iBytes)
		{
			Error = "SHORT FILE";
			return 0;
		}
		return (m_File[n >> 2] >> ((n & 3) << 3)) & 255;
	}

	//------------------------------------------------------------------------------------------------
	protected int Big(int n)
	{
		return (At(n) << 24) | (At(n + 1) << 16) | (At(n + 2) << 8) | At(n + 3);
	}

	//------------------------------------------------------------------------------------------------
	protected bool Chunk(int offset)
	{
		while (offset >= 8 && offset <= m_iBytes - 12)
		{
			int size = Big(offset);
			if (size < 0 || size > m_iBytes - offset - 12)
				return false;
			if (Big(offset + 4) == 0x49444154 && size)
			{
				m_iPos = offset + 8;
				m_iChunkEnd = m_iPos + size;
				return true;
			}
			offset += size + 12;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected int Read(int n)
	{
		while (m_iBits < n)
		{
			if (m_iPos >= m_iChunkEnd && !Chunk(m_iChunkEnd + 4))
			{
				Error = "SHORT DATA";
				return 0;
			}
			m_iBuffer |= At(m_iPos++) << m_iBits;
			m_iBits += 8;
		}
		int v = m_iBuffer & ((1 << n) - 1);
		m_iBuffer = m_iBuffer >> n;
		m_iBits -= n;
		return v;
	}

	//------------------------------------------------------------------------------------------------
	protected int Symbol(GRAY_PhoneCodebook book)
	{
		while (m_iBits < book.Width)
		{
			if (m_iPos >= m_iChunkEnd && !Chunk(m_iChunkEnd + 4))
			{
				Error = "SHORT STREAM";
				return 0;
			}
			m_iBuffer |= At(m_iPos++) << m_iBits;
			m_iBits += 8;
		}
		int packed = book.Lookup[m_iBuffer & ((1 << book.Width) - 1)];
		int take = packed & 15;
		if (!take)
			Error = "BAD CODE";
		m_iBuffer = m_iBuffer >> take;
		m_iBits -= take;
		return packed >> 4;
	}

	//------------------------------------------------------------------------------------------------
	bool Begin(FileHandle file)
	{
		m_iBytes = file.GetLength();
		if (m_iBytes < 48 || m_iBytes > 41943040)
			return false;
		int words = m_iBytes >> 2;
		int bytes = file.ReadArray(m_File, 4, words);
		if (m_File.Count() != words || (bytes != words && bytes != words * 4))
			return false;
		int tail = m_iBytes & 3;
		if (tail)
		{
			int last;
			if (file.Read(last, tail) != tail)
				return false;
			m_File.Insert(last);
		}
		if (Big(0) != 0x89504E47 || Big(12) != 0x49484452 || At(24) != 8 || At(28))
			return false;
		int width = Big(16);
		int height = Big(20);
		if (width != m_iWidth || height != m_iHeight || width > 8192 || height > 8192)
		{
			Error = string.Format("VIEW %1 %2", width, height);
			return false;
		}
		if (At(25) == 2)
			m_iBPP = 3;
		else if (At(25) == 6)
			m_iBPP = 4;
		else
			return false;


		m_iStride = 1 + width * m_iBPP;
		m_iPitch = (m_iRight - m_iX) * m_iBPP;
		m_iStart = m_iY * m_iStride;
		m_iEnd = m_iBottom * m_iStride;
		m_iSkip = 1 + m_iX * m_iBPP;
		m_Past.Resize(WINDOW);
		m_Scan.Resize((m_iBottom - m_iY) * m_iPitch);
		if (!Chunk(8))
			return false;
		int format = Read(8);
		int flags = Read(8);
		return (format & 15) == 8 && !(flags & 32) && Error.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Trees()
	{
		if (m_bLast || ++m_iBlocks > 8192)
			return false;
		m_bLast = Read(1) == 1;
		int type = Read(2);
		if (type == 3)
			return false;
		if (type == 0)
		{
			Read(m_iBits & 7);
			m_iRaw = Read(16);
			int check = Read(16);
			if ((m_iRaw ^ check) != 65535)
				return false;
			return true;
		}
		array<int> lengths = {};
		int literals = 288;
		int distances = 32;
		if (type == 1)
		{
			for (int i; i < 144; i++)
				lengths.Insert(8);
			while (lengths.Count() < 256)
				lengths.Insert(9);
			while (lengths.Count() < 280)
				lengths.Insert(7);
			while (lengths.Count() < 288)
				lengths.Insert(8);
			while (lengths.Count() < 320)
				lengths.Insert(5);
		}
		else
		{
			literals = 257 + Read(5);
			distances = 1 + Read(5);
			int symbols = 4 + Read(4);
			array<int> table = {};
			table.Resize(19);
			for (int j; j < symbols; j++)
				table[ORDER[j]] = Read(3);
			if (!m_Sizes.Build(table, 0, 19))
				return false;
			int count = literals + distances;
			while (lengths.Count() < count)
			{
				int code = Symbol(m_Sizes);
				int run = 1;
				int val = 0;
				if (code < 16)
					val = code;
				else if (code == 16)
				{
					if (lengths.IsEmpty())
						return false;
					val = lengths[lengths.Count() - 1];
					run = 3 + Read(2);
				}
				else if (code == 17)
					run = 3 + Read(3);
				else
					run = 11 + Read(7);
				if (lengths.Count() + run > count || !Error.IsEmpty())
					return false;
				for (int k; k < run; k++)
					lengths.Insert(val);
			}
		}
		m_bBlock = true;
		return m_Literal.Build(lengths, 0, literals) && m_Distance.Build(lengths, literals, distances);
	}

	//------------------------------------------------------------------------------------------------
	//! Keep the 32 KiB dictionary but retain only the small rectangle of LCD scanlines.
	//! Flush it after a batch, instead of doing projection and range tests on every byte.
	protected bool StoreRows(int begin, int finish)
	{
		begin = Math.Max(begin, m_iStart);
		finish = Math.Min(finish, m_iEnd);
		if (finish <= begin)
			return true;

		int row = (begin - m_iStart) / m_iStride;
		int line = m_iStart + row * m_iStride;
		while (line < finish)
		{
			if (line >= begin && m_Past[line & 32767] != 0)
			{
				Error = "SCAN FORMAT";
				return false;
			}
			int first = line + m_iSkip;
			int last = Math.Min(finish, first + m_iPitch);
			int index = row * m_iPitch - first;
			for (int p = Math.Max(begin, first); p < last; p++)
				m_Scan[index + p] = m_Past[p & 32767];

			row++;
			line += m_iStride;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Expand()
	{
		if (!m_bBlock && !m_iRaw)
			return Trees();

		int start = m_iOut;
		int finish = Math.Min(m_iEnd, start + 4096);
		int at = start;
		array<int> past = m_Past;
		if (m_iRaw)
		{
			int size = Math.Min(finish - at, m_iRaw);
			m_iRaw -= size;
			while (size-- > 0)
			{
				past[at & 32767] = Read(8);
				at++;
			}
		}
		else
		{
			array<int> table = m_Literal.Lookup;
			int width = m_Literal.Width;
			int mask = (1 << width) - 1;
			int bits = m_iBits;
			int queue = m_iBuffer;
			int pos = m_iPos;
			int end = m_iChunkEnd;
			array<int> input = m_File;
			while (at < finish)
			{
				while (bits < width)
				{
					if (pos >= end)
					{
						if (!Chunk(end + 4))
							return false;
						pos = m_iPos;
						end = m_iChunkEnd;
					}
					queue |= ((input[pos >> 2] >> ((pos & 3) << 3)) & 255) << bits;
					pos++;
					bits += 8;
				}
				int packed = table[queue & mask];
				int n = packed & 15;
				if (!n)
					return false;
				queue = queue >> n;
				bits -= n;
				int code = packed >> 4;
				if (code < 256)
				{
					past[at & 32767] = code;
					at++;
					continue;
				}
				if (code == 256)
				{
					m_bBlock = false;
					break;
				}
				if (code > 285)
					return false;

				m_iBits = bits;
				m_iBuffer = queue;
				m_iPos = pos;
				int length = LENGTH[code - 257] + Read(EXTRA[code - 257]);
				int d = Symbol(m_Distance);
				if (d >= 30)
					return false;
				int distance = d + 1;
				if (d >= 4)
				{
					int extra = (d >> 1) - 1;
					distance = 1 + ((2 + (d & 1)) << extra) + Read(extra);
				}
				if (distance > at || distance < 1 || !Error.IsEmpty())
					return false;
				bits = m_iBits;
				queue = m_iBuffer;
				pos = m_iPos;
				end = m_iChunkEnd;
				int limit = at + length;
				while (at < limit)
				{
					past[at & 32767] = past[(at - distance) & 32767];
					at++;
				}
			}
			m_iBuffer = queue;
			m_iBits = bits;
			m_iPos = pos;
		}

		m_iOut = at;
		if (at > m_iStart)
			return StoreRows(start, at);
		return true;
	}


	//------------------------------------------------------------------------------------------------
	protected int Pixel(vector point)
	{
		int col = Math.Floor(point[0]) - m_iX;
		int row = Math.Floor(point[1]) - m_iY;
		int p = row * m_iPitch + col * m_iBPP;
		if (col < 0 || col >= m_iRight - m_iX || p < 0 || p + 2 >= m_Scan.Count())
		{
			Error = "BAD FRAMING";
			return 0;
		}
		return (m_Scan[p] << 16) | (m_Scan[p + 1] << 8) | m_Scan[p + 2];
	}

	//------------------------------------------------------------------------------------------------
	//! The cyan LCD border is already on the device. Find it independently on
	//! each edge to account for render interpolation. Reject a hidden screen.
	protected bool Edge(vector a, vector b, vector outward, out float shift)
	{
		int hits;
		int sum;
		for (int i = 1; i <= 12; i++)
		{
			vector start = vector.Lerp(a, b, i / 13.0);
			for (int step = -9; step <= 12; step++)
			{
				float distance = step;
				int rgb = Pixel(start + outward * distance);
				int r = rgb >> 16;
				int g = (rgb >> 8) & 255;
				int blue = rgb & 255;
				if (g < 102 || blue < 102 || g - r < 54 || blue - r < 49 || Math.AbsInt(g - blue) > 28)
					continue;
				hits++;
				sum += step;
				break;
			}
		}
		if (hits < 7)
			return false;

		shift = sum * 1.0 / hits - 0.5;
		return Error.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected bool Register()
	{
		float l, r, t, b;
		if (!Edge(m_TL, m_BL, "-1 0 0", l) || !Edge(m_TR, m_BR, "1 0 0", r))
			return false;
		if (!Edge(m_TL, m_TR, "0 -1 0", t) || !Edge(m_BL, m_BR, "0 1 0", b))
			return false;
		// Inset all samples one further pixel to exclude edge antialiasing.
		int level = 1;
		float size = m_TR[0] - m_TL[0];
		if (size >= 1280)
			level = 4;
		else if (size >= 620)
			level = 3;
		else if (size >= 345)
			level = 2;
		Detail.Setup(level, true);

		m_TL += Vector(1 - l, 1 - t, 0);
		m_TR += Vector(r - 1, 1 - t, 0);
		m_BL += Vector(1 - l, b - 1, 0);
		m_BR += Vector(r - 1, b - 1, 0);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool Row(int y)
	{
		float v = (y + 0.5) / GRAY_PhonePicture.HEIGHT;
		vector left = vector.Lerp(m_TL, m_BL, v);
		vector right = vector.Lerp(m_TR, m_BR, v);
		for (int x; x < GRAY_PhonePicture.WIDTH; x++)
		{
			float u = (x + 0.5) / GRAY_PhonePicture.WIDTH;
			Pixels.Insert(Pixel(vector.Lerp(left, right, u)));
		}
		return Error.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected void Sample(int y)
	{
		float v = (y + 0.5) / Detail.Height;
		vector left = vector.Lerp(m_TL, m_BL, v);
		vector right = vector.Lerp(m_TR, m_BR, v);
		int p = y * Detail.Width;
		vector step = (right - left) * (1.0 / Detail.Width);
		vector source = left + step * 0.5;
		array<int> output = Detail.Pixels;
		array<int> data = m_Scan;
		float px = source[0] - m_iX, py = source[1] - m_iY;
		float dx = step[0], dy = step[1];
		for (int i; i < Detail.Width; i++)
		{
			int row = py;
			int col = px;
			int offset = row * m_iPitch + col * m_iBPP;
			output[p++] = (data[offset] << 16) | (data[offset + 1] << 8) | data[offset + 2];
			px += dx;
			py += dy;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Time-slice decoding so a large game viewport cannot hold up input.
	bool Step()
	{
		int start = System.GetTickCount();
		while (m_iOut < m_iEnd)
		{
			if (!Expand() || !Error.IsEmpty())
			{
				if (Error.IsEmpty())
					Error = "READ ERROR";
				return true;
			}
			if (System.GetTickCount(start) >= 5)
				return false;
		}
		if (m_File)
		{
			m_File = null;
			m_Past = null;
		}
		if (!m_iRow && !Register())
		{
			Error = "HOLD PHONE STEADY";
			return true;
		}
		while (m_iRow < GRAY_PhonePicture.HEIGHT)
		{
			if (!Row(m_iRow++))
			{
				if (Error.IsEmpty())
					Error = "IMAGE ERROR";
				return true;
			}
			if (System.GetTickCount(start) >= 5)
				return false;
		}
		while (m_iDetailRow < Detail.Height)
		{
			Sample(m_iDetailRow++);
			if (System.GetTickCount(start) >= 4)
				return false;
		}
		return true;
	}
}
