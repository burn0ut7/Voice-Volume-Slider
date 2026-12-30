//! Record the photographed rectangle of the already visible, frozen viewfinder.
//! No second camera, scene cover or HUD widget is created when the key is pressed.
class GRAY_PhoneShutter
{
	protected IEntity m_Item;
	ref GRAY_PhoneFrame Detail;
	protected ref GRAY_PhoneCapture m_Reader;
	protected string m_sPath;
	protected int m_iStage;
	protected int m_iStart;
	protected int m_iFrame;
	string Error;
	string Data;

	//------------------------------------------------------------------------------------------------
	bool Begin(IEntity owner, GRAY_PhoneCamera camera)
	{
		if (!owner || !camera || System.IsConsoleApp() || !owner.GetAnimation())
			return false;

		camera.Freeze(true);
		m_Item = owner;
		m_iStart = System.GetTickCount();
		m_iFrame = owner.GetWorld().GetFrameNumber();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Discard(string path)
	{
		if (FileIO.FileExists(path))
			FileIO.DeleteFile(path);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearFile()
	{
		if (!m_sPath.IsEmpty() && FileIO.FileExists(m_sPath))
		{
			FileIO.DeleteFile(m_sPath);
			m_sPath = "";
		}
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		ClearFile();
		if (!m_sPath.IsEmpty() && GetGame() && GetGame().GetCallqueue())
		{
			// The engine can finish writing a frame after the user presses Back.
			GetGame().GetCallqueue().CallLater(Discard, 500, false, m_sPath);
			GetGame().GetCallqueue().CallLater(Discard, 3600, false, m_sPath);
		}
		m_Item = null;
		m_Reader = null;
	}

	//------------------------------------------------------------------------------------------------
	bool Step()
	{
		int elapsed = System.GetTickCount(m_iStart);
		if (!m_Item || elapsed > 26500 || GetGame().GetMenuManager().GetTopMenu())
		{
			Error = "CAPTURE CANCELED";
			return true;
		}

		int frame = m_Item.GetWorld().GetFrameNumber();
		if (m_iStage == 0)
		{
			if (frame - m_iFrame < 2)
				return false;
			m_Reader = new GRAY_PhoneCapture();
			if (!m_Reader.Aim(m_Item))
			{
				Error = "CENTER THE PHONE";
				return true;
			}

			string name = string.Format("$profile:V60_%1_%2", System.GetUnixTime(), m_iStart);
			if (FileIO.FileExists(name + ".png") || !System.MakeScreenshot(name))
			{
				Error = "NO STORAGE";
				return true;
			}
			m_sPath = name + ".png";
			m_iStage = 1;
			return false;
		}
		if (m_iStage == 1)
		{
			if (!FileIO.FileExists(m_sPath))
				return false;
			FileHandle file = FileIO.OpenFile(m_sPath, FileMode.READ);
			if (!file)
				return false;
			int length = file.GetLength();
			bool done = false;
			if (length >= 48 && length <= 41943040)
			{
				file.Seek(length - 8);
				int tail;
				if (file.Read(tail, 4) == 4 && tail == 0x444E4549)
					done = true;
			}
			if (!done)
			{
				file.Close();
				if (elapsed < 3600 && length <= 41943040)
					return false;
				Error = "FRAME UNAVAILABLE";
				return true;
			}

			file.Seek(0);
			bool ok = m_Reader.Begin(file);
			file.Close();
			ClearFile();
			if (!ok)
			{
				Error = "FRAME UNAVAILABLE";
				return true;
			}
			m_iStage = 2;
			return false;
		}

		if (!m_Reader.Step())
			return false;
		Error = m_Reader.Error;
		if (Error.IsEmpty())
		{
			Detail = m_Reader.Detail;
			Data = GRAY_PhonePicture.Encode(m_Reader.Pixels);
			if (Data.Length() != GRAY_PhonePicture.BYTES)
				Error = "PHOTO FAILED";
		}
		return true;
	}
}
