//! Median-cut palette over a 96 by 54 phone frame. Splitting by the widest
//! colour range gives daytime and low-light scenes their own 64 colours.
class GRAY_PhoneSwatch
{
	ref array<int> Members = {};

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneSwatch Split(array<int> pixels)
	{
		if (Members.Count() < 2)
			return null;
		int minR = 255, minG = 255, minB = 255;
		int maxR, maxG, maxB;
		foreach (int index : Members)
		{
			int rgb = pixels[index];
			int r = (rgb >> 16) & 255;
			int g = (rgb >> 8) & 255;
			int b = rgb & 255;
			minR = Math.Min(minR, r);
			minG = Math.Min(minG, g);
			minB = Math.Min(minB, b);
			maxR = Math.Max(maxR, r);
			maxG = Math.Max(maxG, g);
			maxB = Math.Max(maxB, b);
		}
		int shift = 8;
		if (maxR - minR > maxG - minG)
			shift = 16;
		if (maxB - minB > Math.Max(maxG - minG, maxR - minR))
			shift = 0;
		int bins[256];
		foreach (int member : Members)
		{
			int value = (pixels[member] >> shift) & 255;
			bins[value] = bins[value] + 1;
		}
		int half = Members.Count() >> 1;
		int threshold, before;
		while (threshold < 255 && before + bins[threshold] < half)
			before += bins[threshold++];
		GRAY_PhoneSwatch other = new GRAY_PhoneSwatch();
		array<int> dark = {};
		foreach (int entry : Members)
		{
			int component = (pixels[entry] >> shift) & 255;
			if (component < threshold || (component == threshold && before < half))
			{
				if (component == threshold)
					before++;
				dark.Insert(entry);
			}
			else
				other.Members.Insert(entry);
		}
		Members = dark;
		return other;
	}
}

class GRAY_PhonePicture
{
	static const string CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
	static const int WIDTH = 96;
	static const int HEIGHT = 54;
	static const int PALETTE = 64;
	static const int PIXELS = 5184;
	static const int BYTES = 5376;
	static const int FRAGMENT = 448;
	static const int PIECES = 12;

	// Values in a photo are 6-bit display-referred colors. Invert the measured
	// response of the emissive LCD so viewing the picture doesn't tone-map twice.
	protected static const ref array<int> LCD = BuildLcd();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildLcd()
	{
		array<int> values = {
			0, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5,
			5, 5, 6, 6, 7, 7, 8, 8, 8, 9, 9, 10, 10, 11, 12, 12,
			13, 13, 14, 15, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 26, 27,
			29, 31, 33, 35, 38, 41, 45, 49, 54, 60, 67, 76, 89, 106, 133, 168
		};
		return values;
	}
	ref array<int> Colors = {};
	ref array<int> Indices = {};
	int Id;
	string Data;

	//------------------------------------------------------------------------------------------------
	static int Light(int rgb)
	{
		return (LCD[(rgb >> 18) & 63] << 16) | (LCD[(rgb >> 10) & 63] << 8) | LCD[(rgb >> 2) & 63];
	}

	//------------------------------------------------------------------------------------------------
	static bool Legal(string data)
	{
		if (data.Length() != FRAGMENT)
			return false;
		for (int i; i < FRAGMENT; i++)
		{
			if (!CHARS.Contains(data.Substring(i, 1)))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static string Encode(array<int> pixels)
	{
		if (!pixels || pixels.Count() != PIXELS)
			return "";
		array<ref GRAY_PhoneSwatch> colors = {};
		GRAY_PhoneSwatch first = new GRAY_PhoneSwatch();
		for (int n; n < PIXELS; n++)
			first.Members.Insert(n);
		colors.Insert(first);
		for (int size = 1; size < PALETTE; size *= 2)
		{
			for (int part; part < size; part++)
			{
				GRAY_PhoneSwatch next = colors[part].Split(pixels);
				if (!next)
					return "";
				colors.Insert(next);
			}
		}
		array<int> labels = {};
		labels.Resize(PIXELS);
		string result;
		foreach (int label, GRAY_PhoneSwatch group : colors)
		{
			int r = 0, g = 0, b = 0;
			foreach (int member : group.Members)
			{
				int value = pixels[member];
				r += (value >> 16) & 255;
				g += (value >> 8) & 255;
				b += value & 255;
				labels[member] = label;
			}
			int div = group.Members.Count() * 4;
			if (!div)
				return "";
			result += CHARS.Substring(r / div, 1) + CHARS.Substring(g / div, 1) + CHARS.Substring(b / div, 1);
		}
		string row;
		foreach (int k, int index : labels)
		{
			row += CHARS.Substring(index, 1);
			if (row.Length() == WIDTH)
			{
				result += row;
				row = "";
			}
		}
		return result;
	}

	//------------------------------------------------------------------------------------------------
	bool Decode(int id, string input)
	{
		if (input.Length() != BYTES)
			return false;
		Colors.Clear();
		Indices.Clear();
		int pos;
		for (int i; i < PALETTE; i++)
		{
			int color = 0xFF;
			for (int j; j < 3; j++)
			{
				int channel = CHARS.IndexOf(input.Substring(pos++, 1));
				if (channel < 0)
					return false;
				color = (color << 8) | LCD[channel];
			}
			Colors.Insert(color);
		}
		while (pos < BYTES)
		{
			int label = CHARS.IndexOf(input.Substring(pos++, 1));
			if (label < 0)
				return false;
			Indices.Insert(label);
		}
		Id = id;
		Data = input;
		return true;
	}
}

//! One partial transfer per item, in order on the reliable channel. A new
//! sender or timeout cannot complete the previous owner's partial image.
class GRAY_PhoneFilm
{
	protected string m_sPending;
	protected SCR_PlayerController m_Author;
	protected float m_fDeadline;
	protected float m_fNext;
	int Last;
	protected ref map<int, string> m_Images = new map<int, string>();
	protected ref map<int, ref GRAY_PhoneAttachment> m_Detail = new map<int, ref GRAY_PhoneAttachment>();

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneAttachment Original(int id)
	{
		return m_Detail.Get(id);
	}

	//------------------------------------------------------------------------------------------------
	GRAY_PhoneAttachment Attachment(GRAY_PhoneLine line, int id)
	{
		GRAY_PhoneAttachment original = Original(id);
		if (original)
			return original;
		foreach (GRAY_PhoneMessage message : line.Inbox)
		{
			if (message.Id == id)
				return message.Detail;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	string Get(GRAY_PhoneLine line, int id)
	{
		if (id <= 0)
			return "";
		string value = m_Images.Get(id);
		if (!value.IsEmpty())
			return value;
		foreach (GRAY_PhoneMessage msg : line.Inbox)
		{
			if (msg.Id == id)
				return msg.Photo;
		}
		return "";
	}

	//------------------------------------------------------------------------------------------------
	void Upload(SCR_PlayerController pc, GRAY_PhoneLine line, int part, string text, float now)
	{
		if (part < 0 || part >= GRAY_PhonePicture.PIECES || !GRAY_PhonePicture.Legal(text))
			return;
		if (!part)
		{
			if (now < m_fNext)
				return;
			m_fNext = now + 1100;
			m_sPending = "";
			m_Author = pc;
			m_fDeadline = now + 8000;
		}
		if (pc != m_Author || now > m_fDeadline || m_sPending.Length() != part * GRAY_PhonePicture.FRAGMENT)
			return;
		m_sPending += text;
		if (m_sPending.Length() != GRAY_PhonePicture.BYTES)
			return;
		if (m_Images.Count() >= 8)
		{
			int oldest = m_Images.GetKey(0);
			m_Detail.Remove(oldest);
			m_Images.Remove(oldest);
		}
		Last = ++line.Serial;
		m_Images.Set(Last, m_sPending);
		GRAY_PhoneAttachment original = new GRAY_PhoneAttachment();
		original.Author = pc;
		original.Deadline = now + 180000;
		m_Detail.Set(Last, original);
		m_sPending = "";
		m_Author = null;
		pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.SAVED, Last, 0);
	}

	//------------------------------------------------------------------------------------------------
	void Download(SCR_PlayerController pc, GRAY_PhoneLine line, int id)
	{
		string data = Get(line, id);
		if (data.Length() != GRAY_PhonePicture.BYTES)
			return;
		pc.GRAY_GetDetail(line, id, Attachment(line, id));
		for (int i; i < GRAY_PhonePicture.PIECES; i++)
			pc.GRAY_PhoneReply(line, GRAY_EPhoneReply.PICTURE, id, i, data.Substring(i * GRAY_PhonePicture.FRAGMENT, GRAY_PhonePicture.FRAGMENT));
	}

	//------------------------------------------------------------------------------------------------
	string List()
	{
		string ids;
		for (int i = m_Images.Count() - 1; i >= 0; i--)
			ids += m_Images.GetKey(i).ToString() + "|";
		return ids;
	}
}
