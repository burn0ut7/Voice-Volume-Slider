//! Both glass inserts share one RT, never one page. Rows 68 and 69 are UV padding.
class GRAY_PhoneLCD : GRAY_RadioLCD
{
	static const int DARK = 0xFF000203;
	static const int LIT = 0xFF052625;
	static const int REST = 0xFF15190F;

	protected IEntity m_Item;
	protected ref GRAY_PhoneCamera m_Camera;
	protected bool m_bFrozen;
	protected ref GRAY_PhoneShutter m_Shutter;
	protected ref GRAY_PhonePicture m_Photo;
	protected int m_iPhoto;
	protected ref GRAY_ArcadeScreen m_Game;
	protected int m_iFull;
	protected bool m_bQuality;
	protected ref GRAY_PhoneFrame m_Full;
	protected ref GRAY_PhoneTexture m_Texture;
	protected ref GRAY_PhoneFrame m_Incoming;
	protected ref GRAY_PhoneCodec m_Decoder;
	protected bool m_bWorking;
	protected bool m_bLoop;
	protected int m_iTile = -1;
	protected float m_fRetry;
	protected string m_sBuffer;
	protected string m_sMirror;
	protected string m_sFront;
	protected string m_sCover;

	// Only the visible lines travel over the short range panel link. No stored records.
	string VisiblePage(bool open)
	{
		if (open)
			return m_sFront;
		return m_sCover;
	}

	//------------------------------------------------------------------------------------------------
	void Mirror(string data, bool open, bool powered)
	{
		array<string> fields = {};
		// Empty rows and soft keys still occupy a position in the LCD frame.
		data.Split("|", fields, false);
		if (fields.Count() < 4 || fields[1].Length() > 2 || fields[2].Length() > 5 || fields[3].Length() > 19)
			return;
		int bits = fields[1].ToInt();
		bool lit = (bits & 1) != 0;
		bool unread = (bits & 2) != 0;
		m_sMirror = data;
		Viewfinder(open && powered && (bits & 4) != 0, (bits & 8) != 0);
		int photo;
		if (open && powered && fields.Count() == 12 && fields[11].StartsWith("P") && fields[11].Length() > 1 && fields[11].Length() <= 11)
			photo = fields[11].Substring(1, fields[11].Length() - 1).ToInt();
		Picture(photo);
		if (open && powered && fields.Count() == 6 && fields[4] == "G")
		{
			Paint("", "", "", "", -1, "", "", fields[3], fields[2], lit, unread, powered, fields[5]);
			return;
		}
		if (!open || fields.Count() != 12)
		{
			Paint("", "", "", "", -1, "", "", fields[3], fields[2], lit, unread, powered);
			return;
		}
		for (int i = 4; i < 11; i++)
		{
			if (fields[i].Length() > 19)
				return;
		}
		Paint(fields[5], fields[6], fields[7], fields[8], Math.ClampInt(fields[4].ToInt(), -2, 2), fields[9], fields[10], fields[3], fields[2], lit, unread, powered);
	}

	//------------------------------------------------------------------------------------------------
	override bool Open(IEntity owner, ResourceName layout = "{C0D6F60A12B70030}UI/layouts/Radio/V60LCD.layout")
	{
		m_Item = owner;
		m_fDotX = 5.55;
		m_fLeft = 22.5;
		m_fDotY = 5.48;
		m_fTop = 18;
		m_iColumns = 20;
		return super.Open(owner, "{C0D6F60A12B70030}UI/layouts/Radio/V60LCD.layout");
	}

	//------------------------------------------------------------------------------------------------
	override void Close(IEntity owner)
	{
		Abort();
		Picture(0);
		Loop(false);
		StopDeveloping();
		m_Texture = null;
		m_Full = null;
		m_iFull = 0;
		m_bQuality = false;
		m_sMirror = "";
		Viewfinder(false);
		m_Item = null;
		super.Close(owner);
	}

	//------------------------------------------------------------------------------------------------
	void Viewfinder(bool active, bool frozen = false)
	{
		if (active && !m_Camera)
		{
			GRAY_PhoneCamera camera = new GRAY_PhoneCamera();
			if (camera.Open(m_Item, m_Glass))
			{
				m_Camera = camera;
				m_Glass.SetEnabled(true);
			}
		}
		if (!m_Camera)
			return;
		if (active)
		{
			m_Camera.Freeze(frozen);
			m_bFrozen = frozen;
			return;
		}
		m_Camera.Close();
		m_Camera = null;
		m_bFrozen = false;
		m_sLastFrame = "";
	}

	//------------------------------------------------------------------------------------------------
	bool Exposing()
	{
		return m_Shutter != null;
	}

	//------------------------------------------------------------------------------------------------
	void Full(int id, GRAY_PhoneFrame image)
	{
		if (id <= 0 || !image || image.Failed)
			return;
		m_iFull = id;
		m_Full = image;
		m_Texture = new GRAY_PhoneTexture(image, true);
		m_bQuality = false;
		m_sLastFrame = "";
	}

	//------------------------------------------------------------------------------------------------
	protected void StopDeveloping()
	{
		if (m_bWorking && GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(DevelopBlocks);
		m_bWorking = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Tile(int index, int count)
	{
		if (!m_Root || !m_Glass)
			return;
		ImageWidget image = ImageWidget.Cast(m_Root.FindAnyWidget("Detail"));
		if (!image)
			return;
		// The engine's default image style stretches a DDS over its whole
		// rectangle. Crop a single frame with a fixed native clipping parent.
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		Widget window = image.GetParent();
		window.SetFlags(WidgetFlags.CLIPCHILDREN);
		FrameSlot.SetPos(window, workspace.DPIUnscale(12), workspace.DPIUnscale(12));
		FrameSlot.SetSize(window, workspace.DPIUnscale(576), workspace.DPIUnscale(324));
		m_Glass.SetEnabled(true);
		FrameSlot.SetSize(image, workspace.DPIUnscale(576), workspace.DPIUnscale(324 * count));
		FrameSlot.SetPos(image, 0, workspace.DPIUnscale(-324 * index));
		m_iTile = index;
		EndFrame();
	}

	//------------------------------------------------------------------------------------------------
	protected void Animate()
	{
		if (!m_bLoop || !m_Full || !m_Glass || m_iFull != m_iPhoto)
			return;
		WorldTimestamp epoch;
		ChimeraWorld world = GetGame().GetWorld();
		int elapsed = world.GetServerTimestamp().DiffMilliseconds(epoch);
		int frame = (elapsed / 200) % m_Full.Frames;
		if (frame != m_iTile)
			Tile(frame, m_Full.Frames);
	}

	//------------------------------------------------------------------------------------------------
	protected void Loop(bool enabled)
	{
		if (m_bLoop == enabled || !GetGame() || !GetGame().GetCallqueue())
			return;
		m_bLoop = enabled;
		m_iTile = -1;
		if (enabled)
		{
			Animate();
			GetGame().GetCallqueue().CallLater(Animate, 200, true);
		}
		else
		{
			GetGame().GetCallqueue().Remove(Animate);
			Tile(0, 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Detail(int id, int level, int part, string data)
	{
		if (id <= 0 || id != m_iPhoto || id == m_iFull || !m_Root)
			return;
		if (part == 0)
		{
			m_Incoming = new GRAY_PhoneFrame();
			if (!m_Incoming.Setup(level, true))
			{
				m_Incoming = null;
				return;
			}
			m_Decoder = new GRAY_PhoneCodec(m_Incoming);
		}
		if (!m_Incoming || m_Incoming.Level != level || !m_Incoming.Add(part, data))
			return;
		if (m_bWorking)
			return;
		m_bWorking = true;
		GetGame().GetCallqueue().CallLater(DevelopBlocks, 16, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void DevelopBlocks()
	{
		if (m_Incoming && m_Decoder && m_Decoder.Run(false, 2))
		{
			if (!m_Incoming.Failed && m_Incoming.Ready())
				Full(m_iPhoto, m_Incoming);
			m_Incoming = null;
			m_Decoder = null;
		}
		if (m_Texture)
		{
			UpdateTexture();
			if (!m_Texture && !m_sMirror.IsEmpty() && m_iPhoto == m_iFull)
				Mirror(m_sMirror, true, true);
		}
		if (!m_Texture && (!m_Incoming || m_Incoming.Next == m_Incoming.Parts.Count()))
			StopDeveloping();
	}

	//------------------------------------------------------------------------------------------------
	void UpdateTexture()
	{
		if (!m_Texture || !m_Root)
			return;
		ImageWidget image = ImageWidget.Cast(m_Root.FindAnyWidget("Detail"));
		if (!image || !m_Texture.Step(image))
			return;
		m_bQuality = m_Texture.Valid;
		m_Texture = null;
		m_sLastFrame = "";
	}

	//------------------------------------------------------------------------------------------------
	bool Take()
	{
		if (!m_Camera || m_Shutter || !m_Root)
			return false;
		m_Shutter = new GRAY_PhoneShutter();
		if (m_Shutter.Begin(m_Item, m_Camera))
		{
			return true;
		}
		Abort();
		return false;
	}

	//------------------------------------------------------------------------------------------------
	void Abort()
	{
		if (m_Shutter)
			m_Shutter.Close();
		m_Shutter = null;
	}

	//------------------------------------------------------------------------------------------------
	bool Develop(out string data, out string error, out GRAY_PhoneFrame detail)
	{
		if (!m_Shutter || !m_Shutter.Step())
			return false;
		detail = m_Shutter.Detail;
		data = m_Shutter.Data;
		error = m_Shutter.Error;
		Abort();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	void Cache(int id, string data)
	{
		GRAY_PhonePicture photo = new GRAY_PhonePicture();
		if (photo.Decode(id, data))
		{
			m_Photo = photo;
			m_sLastFrame = "";
		}
	}

	//------------------------------------------------------------------------------------------------
	void Fragment(int id, int part, string data)
	{
		if (id != m_iPhoto || id <= 0 || data.Length() != GRAY_PhonePicture.FRAGMENT)
			return;
		if (!part)
			m_sBuffer = "";
		if (part < 0 || part >= GRAY_PhonePicture.PIECES || m_sBuffer.Length() != part * GRAY_PhonePicture.FRAGMENT)
			return;
		m_sBuffer += data;
		if (m_sBuffer.Length() == GRAY_PhonePicture.BYTES)
		{
			Cache(id, m_sBuffer);
			m_sBuffer = "";
			if (m_Photo && !m_sMirror.IsEmpty())
				Mirror(m_sMirror, true, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	void Picture(int id)
	{
		bool changed = id != m_iPhoto;
		if (changed)
		{
			if (m_iPhoto > 0 && m_Item && m_iPhoto != m_iFull)
			{
				SCR_PlayerController viewer = SCR_PlayerController.Cast(GetGame().GetPlayerController());
				if (viewer)
					viewer.GRAY_UsePhone(GRAY_V60Component.Cast(m_Item.FindComponent(GRAY_V60Component)), GRAY_EPhoneRequest.PICTURE, 0);
			}
			StopDeveloping();
			Loop(false);
			m_Incoming = null;
			m_Decoder = null;
			m_iPhoto = id;
			m_fRetry = 0;
			m_sBuffer = "";
			m_sLastFrame = "";
		}
		if (id <= 0 || !m_Item || (m_Photo && m_Photo.Id == id && (!changed || m_iFull == id)))
			return;
		float now = GetGame().GetWorld().GetWorldTime();
		if (now < m_fRetry)
			return;
		m_fRetry = now + 1000;
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.GRAY_UsePhone(GRAY_V60Component.Cast(m_Item.FindComponent(GRAY_V60Component)), GRAY_EPhoneRequest.PICTURE, id);
	}

	//------------------------------------------------------------------------------------------------
	protected void Raster()
	{
		if (!m_Photo || m_Photo.Id != m_iPhoto)
		{
			Label("LOADING...", -1, 29);
			return;
		}
		// Reuse the native LCD's batches, grouped by palette entry and row run.
		array<ref TriMeshDrawCommand> buckets = {};
		buckets.Resize(GRAY_PhonePicture.PALETTE);
		float savedX = m_fLeft, savedY = m_fTop;
		float dx = m_fDotX, dy = m_fDotY;
		m_fLeft = 12;
		m_fTop = 12;
		m_fDotX = 6;
		m_fDotY = 6;
		int next;
		for (int y; y < GRAY_PhonePicture.HEIGHT; y++)
		{
			int x = 0;
			while (x < GRAY_PhonePicture.WIDTH)
			{
				int shade = m_Photo.Indices[next++];
				int run = 1;
				while (x + run < GRAY_PhonePicture.WIDTH && m_Photo.Indices[next] == shade)
				{
					run++;
					next++;
				}
				m_Ink = buckets[shade];
				m_iInk = m_Photo.Colors[shade];
				Block(x, y, run, 1);
				buckets[shade] = m_Ink;
				x += run;
			}
		}
		m_fLeft = savedX;
		m_fTop = savedY;
		m_fDotX = dx;
		m_fDotY = dy;
		ColorInk(DARK);
	}

	//------------------------------------------------------------------------------------------------
	void ArcadePixel(int x, int y, int width, int height)
	{
		Block(x, y, width, height);
	}

	//------------------------------------------------------------------------------------------------
	void ColorInk(int ink)
	{
		m_Ink = null;
		m_iInk = ink;
	}

	//------------------------------------------------------------------------------------------------
	// Six-row lowercase keeps case-sensitive link paths readable on the LCD.
	protected static const string EXTRA = "abcdefghijklmnopqrstuvwxyz~;$";
	protected static const ref array<int> EXTRA_BITS = BuildExtraBits();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildExtraBits()
	{
		array<int> values = {
			0x006979, 0x88E99E, 0x007887, 0x117997, 0x0069F7,
			0x34E444, 0x07971E, 0x88E999, 0x404446, 0x20222C,
			0x889CA9, 0xC44446, 0x00ED99, 0x00E999, 0x006996,
			0x0E99E8, 0x079971, 0x00B488, 0x007C3E, 0x04E443,
			0x009997, 0x009996, 0x0099B7, 0x009669, 0x09971E,
			0x00F24F, 0x005A00, 0x040448, 0x47E374
		};
		return values;
	}

	//------------------------------------------------------------------------------------------------
	protected void ExtraGlyph(string ch, int x, int y)
	{
		int index = EXTRA.IndexOf(ch);
		if (index < 0)
			return;
		int bits = EXTRA_BITS[index];
		for (int row; row < 6; row++)
		{
			for (int col; col < 4; col++)
			{
				if ((bits & (1 << (23 - row * 4 - col))) != 0)
					Block(x + col, y + row + 1, 1, 1);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	void Label(string value, int x, int y)
	{
		if (x < 0)
			x = (100 - value.Length() * 5) / 2;
		for (int i; i < value.Length() && x <= 96; i++)
		{
			string ch = value.Substring(i, 1);
			int glyph = GLYPHS.IndexOf(ch);
			if (glyph >= 0)
				Letter(glyph, x, y, false, false);
			else if (ch == ",")
			{
				Block(x + 2, y + 5, 1, 2);
				Block(x + 1, y + 7, 1, 1);
			}
			else if (ch == "'")
				Block(x + 2, y + 1, 1, 2);
			else if (ch == "&")
			{
				Box(x, y + 1, 3, 3, 1);
				Box(x, y + 3, 3, 4, 1);
				Block(x + 3, y + 4, 1, 1);
				Block(x + 3, y + 6, 1, 1);
			}
			else if (ch != " ")
				ExtraGlyph(ch, x, y);
			x += 5;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Paint(string title, string row1, string row2, string row3, int selected, string left, string right, string cover, string time, bool lit, bool unread, bool powered, string game = "")
	{
		string frame = string.Format("%1|%2|%3|%4|%5|%6|%7|%8", title, row1, row2, row3, selected, left, right, cover);
		frame += string.Format("|%1|%2|%3|%4", time, lit, unread, powered);
		if (!game.IsEmpty())
			frame += "|G|" + game;
		if (!m_Glass)
			return;
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		float glassWidth = workspace.DPIUnscale(600);
		if (m_fGlassWidth != glassWidth)
		{
			m_fGlassWidth = glassWidth;
			FrameSlot.SetSize(m_Glass, glassWidth, workspace.DPIUnscale(504));
		}
		else if (frame == m_sLastFrame)
			return;
		m_sLastFrame = frame;
		int flags;
		if (lit)
			flags = 1;
		if (unread)
			flags += 2;
		if (m_Camera)
		{
			flags += 4;
			if (m_bFrozen)
				flags += 8;
		}
		m_sCover = string.Format("|%1|%2|%3", flags, time, GRAY_PhoneText.Clip(cover, 19));
		if (!game.IsEmpty())
			m_sFront = m_sCover + "|G|" + game;
		else
		{
			m_sFront = m_sCover + string.Format("|%1|%2|%3|%4|%5|%6|%7|.", selected, GRAY_PhoneText.Clip(title, 18), GRAY_PhoneText.Clip(row1, 19), GRAY_PhoneText.Clip(row2, 19), GRAY_PhoneText.Clip(row3, 19), left, right);
			if (m_iPhoto > 0)
				m_sFront = m_sFront.Substring(0, m_sFront.Length() - 1) + "P" + m_iPhoto.ToString();
		}
		int bg = REST;
		if (lit && powered)
			bg = LIT;
		if (!powered)
			bg = 0xFF090B06;
		ImageWidget detail = ImageWidget.Cast(m_Root.FindAnyWidget("Detail"));
		bool full = powered && m_iPhoto > 0 && m_iPhoto == m_iFull && m_bQuality && detail;
		if (detail)
		{
			Loop(full && m_Full && m_Full.Frames > 1);
			if (full && !m_bLoop)
				Tile(0, 1);
			else if (full && m_bLoop)
				Animate();
			detail.SetVisible(full);
		}
		BeginFrame(bg, 600, 504);
		if (!powered)
		{
			EndFrame();
			return;
		}
		ColorInk(DARK);
		if (!game.IsEmpty())
		{
			if (!m_Game)
				m_Game = new GRAY_ArcadeScreen();
			m_Game.Draw(this, game, bg);
		}
		else
		{
			for (int i; i < 4; i++)
				Block(2 + i * 2, 7 - i * 2, 1, 2 + i * 2);
			Label(time, -1, 1);
			Box(86, 2, 11, 7, 1);
			Block(97, 4, 1, 3);
			for (int i; i < 3; i++)
				Block(88 + i * 3, 4, 1, 3);
			if (unread)
			{
				Box(69, 2, 10, 7, 1);
				for (int i; i < 4; i++)
				{
					Block(70 + i, 3 + i, 1, 1);
					Block(77 - i, 3 + i, 1, 1);
				}
			}

			title = GRAY_PhoneText.Clip(title, 18);
			int margin = (100 - title.Length() * 5) / 2;
			Block(2, 16, margin - 4, 1);
			Block(102 - margin, 16, margin - 4, 1);
			Label(title, margin, 12);
			string rows[3] = {row1, row2, row3};
			for (int i; i < 3; i++)
			{
				int y = 24 + i * 10;
				if (selected == i)
				{
					Block(2, y - 1, 96, 10);
					ColorInk(bg);
				}
				if (selected == -1)
					Label(GRAY_PhoneText.Clip(rows[i], 19), -1, y);
				else
					Label(GRAY_PhoneText.Clip(rows[i], 18), 5, y);
				if (selected == i)
					ColorInk(DARK);
			}
			if (m_iPhoto > 0 && !full)
				Raster();
			Label(left, 2, 59);
			Label(right, 98 - right.Length() * 5, 59);
			for (int i; i < 3; i++)
				Block(47 + i, 60 + i * 2, 6 - i * 2, 1);
		}

		// The outer glass is one line high. Caller ID takes precedence over notifications.
		// UV rows 70..84 sample y=420..504, independently of the main LCD.
		m_fTop = 440;
		Label(GRAY_PhoneText.Clip(cover, 19), -1, 0);
		m_fTop = 18;
		EndFrame();
		if (m_Camera)
			m_Glass.SetEnabled(true);
	}
}
