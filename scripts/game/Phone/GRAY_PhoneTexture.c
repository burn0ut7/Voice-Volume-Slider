//! Build a local RGB bitmap from validated pixels. File names, texture headers,
//! dimensions and total file lengths are local constants, never peer-controlled.
class GRAY_PhoneTexture
{
	protected static int s_iTexture;
	protected GRAY_PhoneFrame m_Frame;
	protected ref array<int> m_Colors = {};
	protected int m_iRow;
	protected int m_iWidth;
	protected int m_iHeight;
	protected bool m_bGlass;
	bool Valid;

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneTexture(GRAY_PhoneFrame frame, bool glass)
	{
		m_Frame = frame;
		m_bGlass = glass;
		m_iWidth = frame.Width;
		m_iHeight = frame.Height;
		if (glass && frame.Width > 576)
		{
			m_iWidth = 576;
			m_iHeight = 324;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool Apply(ImageWidget image)
	{
		if (!image)
			return false;
		int w = m_iWidth, h = m_iHeight;
		array<int> header = {
			0x20534444, 124, 0x100F, h, w, w * 4, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 32, 0x40, 0, 32, 0xFF0000,
			0xFF00, 0xFF, 0, 0x1000, 0, 0, 0, 0
		};
		string path = string.Format("$profile:V60Photo_%1_%2.dds", System.GetTickCount(), ++s_iTexture);
		if (FileIO.FileExists(path))
			return false;
		FileHandle file = FileIO.OpenFile(path, FileMode.WRITE);
		if (!file)
			return false;
		int written = file.WriteArray(header, 4);
		if (m_bGlass)
			written += file.WriteArray(m_Colors, 4);
		else
			written += file.WriteArray(m_Frame.Pixels, 4);
		file.Close();
		bool ok;
		if (written == w * h * 4 + 128)
			ok = image.LoadImageTexture(0, path, true, true);
		if (ok)
		{
			image.SetImage(0);
			int actualWidth, actualHeight;
			image.GetImageSize(0, actualWidth, actualHeight);
			ok = actualWidth == w && actualHeight == h;
		}
		FileIO.DeleteFile(path);
		return ok;
	}

	//------------------------------------------------------------------------------------------------
	bool Step(ImageWidget image)
	{
		if (!m_Frame || m_Frame.Failed || m_Frame.Pixels.Count() != m_Frame.Width * m_Frame.Height)
			return true;
		if (m_bGlass)
		{
			if (m_Colors.IsEmpty())
				m_Colors.Resize(m_iWidth * m_iHeight);
			int stamp = System.GetTickCount();
			int width = m_Frame.Width;
			float scale = width * 1.0 / m_iWidth;
			while (m_iRow < m_iHeight)
			{
				int srcY = (m_iRow + 0.5) * scale;
				int row = width * srcY;
				int p = m_iRow * m_iWidth;
				float u = scale * 0.5;
				for (int x; x < m_iWidth; x++)
				{
					int col = u;
					m_Colors[p++] = GRAY_PhonePicture.Light(m_Frame.Pixels[row + col]);
					u += scale;
				}
				m_iRow++;
				if (System.GetTickCount(stamp) >= 2)
					return false;
			}
		}
		Valid = Apply(image);
		return true;
	}
}
