//! Explicit local imports only. Paste and confirmation run on the person holding
//! the phone. The server receives neither a URL nor a path to open.
class GRAY_PhoneImport
{
	protected static const string ROOT = "$profile:V60Media/";
	protected static const int TIMEOUT = 26000;
	protected int m_iStart;
	protected int m_iCheck;
	protected string m_sTicket;
	protected bool m_bLocal;
	string Link;
	string Site;
	string Error;
	bool Tone;
	string Sound;
	ref GRAY_PhoneFrame Frame;

	//------------------------------------------------------------------------------------------------
	static bool Available()
	{
		EPlatform p = System.GetPlatform();
		return p == EPlatform.WINDOWS || p == EPlatform.WINDOWS_HANDHELD;
	}

	//------------------------------------------------------------------------------------------------
	protected string Read(string path, int maximum = 64)
	{
		if (!FileIO.FileExists(path))
			return "";
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);
		if (!file)
			return "";
		string line;
		if (file.GetLength() <= maximum)
			file.ReadLine(line);
		file.Close();
		line.TrimInPlace();
		return line;
	}

	//------------------------------------------------------------------------------------------------
	bool Prepare(string value, bool tone, bool disk = false)
	{
		Tone = tone;
		m_bLocal = disk;
		Site = "LOCAL FILE";
		if (disk)
			return true;
		value.TrimInPlace();
		string lower = value;
		lower.ToLower();
		if (!lower.StartsWith("https://") || value.Length() <= 8 || value.Length() > 2048 || value.Contains(" ") || value.Contains("\n") || value.Contains("\r") || value.Contains("\\"))
		{
			Error = "PUBLIC HTTPS ONLY";
			return false;
		}
		string host = lower.Substring(8, lower.Length() - 8);
		int end = host.IndexOf("/");
		if (end > 0)
			host = host.Substring(0, end);
		if (end == 0 || !host.Contains(".") || host.Contains("@") || host.Contains("?") || host.Contains("#") || host.Contains("|"))
		{
			Error = "CHECK LINK";
			return false;
		}
		Link = value;
		Site = host;
		Site.ToUpper();
		if (tone && (host == "soundcloud.com" || host.EndsWith(".soundcloud.com") || host.EndsWith(".sndcdn.com")))
		{
			Error = "USE AUDIO FILE";
			return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool Start()
	{
		if (!Available())
		{
			Error = "PC IMPORT ONLY";
			return false;
		}
		if (m_bLocal)
			return true;
		string heartbeat = Read(ROOT + "ready.txt");
		int stamp;
		if (!heartbeat.IsEmpty())
			stamp = heartbeat.ToInt();
		int now = System.GetUnixTime();
		if (stamp <= 0 || Math.AbsInt(now - stamp) > 9)
		{
			Error = "OPEN V60 IMPORTER";
			return false;
		}
		m_iStart = System.GetTickCount();
		m_sTicket = ROOT + string.Format("%1_%2_%3", now, m_iStart, Math.RandomInt(100000, 99999999));
		if (FileIO.FileExists(m_sTicket + ".req") || FileIO.FileExists(m_sTicket + ".out") || FileIO.FileExists(m_sTicket + ".dat"))
		{
			Error = "TRY AGAIN";
			m_sTicket = "";
			return false;
		}
		FileHandle request = FileIO.OpenFile(m_sTicket + ".req", FileMode.WRITE);
		if (!request)
		{
			Error = "NO STORAGE";
			return false;
		}
		if (Tone)
			request.WriteLine("tone");
		else
			request.WriteLine("photo");
		request.WriteLine(Link);
		request.WriteLine("END");
		request.Close();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool GetImage(string path)
	{
		if (!FileIO.FileExists(path))
			return false;
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);
		if (!file)
			return false;
		int version, detail;
		GRAY_PhoneFrame image = new GRAY_PhoneFrame();
		bool valid = file.Read(version, 4) == 4 && version == 1 && file.Read(detail, 4) == 4 && image.Setup(detail);
		int count = image.Width * image.Height;
		if (valid && file.GetLength() == 8 + count * 4)
		{
			int length = file.ReadArray(image.Pixels, 4, count);
			if (length == count * 4 && image.Pixels.Count() == count)
				Frame = image;
		}
		file.Close();
		return Frame != null;
	}

	//------------------------------------------------------------------------------------------------
	string Preview()
	{
		if (!Frame)
			return "";
		array<int> pixels = {};
		int w = Frame.Width;
		for (int y; y < GRAY_PhonePicture.HEIGHT; y++)
		{
			int v = (2 * y + 1) * Frame.Height / (2 * GRAY_PhonePicture.HEIGHT * Frame.Frames);
			for (int x; x < GRAY_PhonePicture.WIDTH; x++)
			{
				int u = (2 * x + 1) * w / (2 * GRAY_PhonePicture.WIDTH);
				pixels.Insert(Frame.Pixels[v * w + u]);
			}
		}
		return GRAY_PhonePicture.Encode(pixels);
	}

	//------------------------------------------------------------------------------------------------
	bool Step()
	{
		string path;
		if (m_bLocal)
		{
			path = ROOT + "local_photo.dat";
			if (Tone)
				path = ROOT + "local_tone.dat";
		}
		else
		{
			int elapsed = System.GetTickCount(m_iStart);
			if (elapsed < m_iCheck)
				return false;
			m_iCheck = elapsed + 150;
			string response = Read(m_sTicket + ".out");
			if (response.IsEmpty() && elapsed < TIMEOUT)
				return false;
			if (response != "OK")
			{
				Error = GRAY_PhoneText.Clean(response, 18);
				if (Error.IsEmpty())
					Error = "IMPORT TIMEOUT";
				Close();
				return true;
			}
			path = m_sTicket + ".dat";
		}
		if (!FileIO.FileExists(path))
			Error = "NO LOCAL FILE";
		else if (Tone)
		{
			Sound = Read(path, GRAY_PhoneTone.MAX_BYTES);
			if (!GRAY_PhoneTone.Valid(Sound))
				Error = "BAD SOUND";
		}
		else if (!GetImage(path))
			Error = "BAD IMAGE";
		Close();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		if (m_sTicket.IsEmpty())
			return;
		array<string> endings = {".req", ".out", ".dat"};
		foreach (string ext : endings)
		{
			if (FileIO.FileExists(m_sTicket + ext))
				FileIO.DeleteFile(m_sTicket + ext);
		}
		m_sTicket = "";
	}
}
