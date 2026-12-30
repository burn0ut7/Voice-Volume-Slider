//! Physical soft keys and rocker events use the same path for mouse, controller and nearby hand motion.
class GRAY_PhoneConsole : GRAY_PhoneMenu
{
	protected bool m_bChooseRecipient;
	protected bool m_bBackPage;
	protected bool m_bSending;
	protected int m_iListKind = -1;
	protected int m_iMainCursor;
	protected int m_iPageStart;
	protected float m_fMenuDeadline;
	protected float m_fIgnoreEnter;
	protected string m_sUpload;
	protected int m_iPiece;
	protected ref GRAY_PhoneFrame m_Fine;
	protected float m_fCaptureDeadline;
	protected float m_fMotorStart = -1000;
	protected bool m_bMessagePulse;

	//------------------------------------------------------------------------------------------------
	void GRAY_PhoneConsole(GRAY_V60Component device, GRAY_PhoneLCD lcd)
	{
		m_Device = device;
		m_LCD = lcd;
		Wake();
		m_fNextSync = m_fNow + 400;
		m_fLight = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Close()
	{
		EndImport();
		m_Keyboard.Close();
		m_LCD = null;
		m_Device = null;
	}

	//------------------------------------------------------------------------------------------------
	bool Active()
	{
		return m_bReady && m_bPowered && m_iState == GRAY_EPhoneCall.CONNECTED;
	}

	//------------------------------------------------------------------------------------------------
	bool Muted()
	{
		return m_bMuted;
	}

	//------------------------------------------------------------------------------------------------
	bool CanConnect()
	{
		return m_bReady && m_bPowered && m_bAllowLink && !m_bLinked && m_iState == GRAY_EPhoneCall.IDLE;
	}

	//------------------------------------------------------------------------------------------------
	bool Speaker()
	{
		return m_bSpeaker;
	}

	//------------------------------------------------------------------------------------------------
	bool Powered()
	{
		return m_bPowered;
	}

	//------------------------------------------------------------------------------------------------
	bool Buzzing()
	{
		if (!m_bPowered || m_iStyle != GRAY_EPhoneStyle.VIBRATE)
			return false;
		if (!m_bMessagePulse && !m_bAlarm && m_iState != GRAY_EPhoneCall.RINGING)
			return false;

		// Follow the two motor bursts in buzz.wav from the actual arrival of this pulse.
		float elapsed = m_fNow - m_fMotorStart;
		return elapsed < 380 || (elapsed >= 522 && elapsed < 902);
	}

	//------------------------------------------------------------------------------------------------
	protected void ProcessCapture()
	{
		if (!m_bPowered || !m_bOpen || m_iState != GRAY_EPhoneCall.IDLE)
		{
			Go(GRAY_EPhonePage.HOME);
			return;
		}
		if (m_fNow >= m_fCaptureDeadline)
		{
			Go(GRAY_EPhonePage.CAMERA);
			Notify("SAVE TIMEOUT");
			return;
		}
		if (m_sUpload.IsEmpty())
		{
			string data, error;
			if (!m_LCD.Develop(data, error, m_Fine))
				return;
			if (!error.IsEmpty())
			{
				Go(GRAY_EPhonePage.CAMERA);
				Notify(error);
				return;
			}
			m_sUpload = data;
			m_iPiece = 0;
		}
		if (m_iPiece < GRAY_PhonePicture.PIECES)
		{
			int part = m_iPiece++;
			Ask(GRAY_EPhoneRequest.UPLOAD, part, "", m_sUpload.Substring(part * GRAY_PhonePicture.FRAGMENT, GRAY_PhonePicture.FRAGMENT));
		}
	}

	//------------------------------------------------------------------------------------------------
	bool GameKeys()
	{
		return m_Arcade && m_bOpen && m_bPowered && m_iState == GRAY_EPhoneCall.IDLE && !m_bAlarm && m_fNotice <= m_fNow;
	}

	//------------------------------------------------------------------------------------------------
	protected void NewGame()
	{
		if (m_iCursor == GRAY_PhoneArcade.VAULT)
			m_Arcade = new GRAY_VaultRun();
		else if (m_iCursor == GRAY_PhoneArcade.SNAKE)
			m_Arcade = new GRAY_HandsetSnake();
		else
			m_Arcade = new GRAY_SkyPatrol();
		m_Arcade.Select(m_iCursor, m_Device.PersonalBest(m_iCursor));
		Go(GRAY_EPhonePage.PLAY_GAME);
	}

	//------------------------------------------------------------------------------------------------
	void Tick(bool inspecting)
	{
		m_fNow = GetGame().GetWorld().GetWorldTime();
		if (m_Arcade)
		{
			if (!inspecting || !GameKeys() || GetGame().GetMenuManager().GetTopMenu())
				m_Arcade.Pause();
			else if (m_Arcade.Tick(m_fNow))
			{
				m_Device.PersonalBest(m_Arcade.Kind(), m_Arcade.Best());
				m_fNextFrame = 0;
			}
		}
		if (m_iPage == GRAY_EPhonePage.IMPORT_WAIT)
			ProcessImport();
		if (m_bSavingTone && m_fNow >= m_fMenuDeadline)
		{
			m_bSavingTone = false;
			Notify("SAVE TIMEOUT");
		}
		if (m_iPage == GRAY_EPhonePage.DEVELOPING)
			ProcessCapture();
		m_LCD.UpdateTexture();
		if (!m_bReady && m_fNow >= m_fNextSync)
		{
			m_fNextSync = m_fNow + 1250;
			Ask(GRAY_EPhoneRequest.SYNC);
		}
		if (m_Keyboard.Active())
		{
			m_Keyboard.Tick(m_fNow);
			m_fLight = m_fNow + 10000;
			if (!m_Keyboard.Active())
				m_fIgnoreEnter = m_fNow + 170;
		}
		if (m_bWaiting && m_fNow > m_fMenuDeadline)
		{
			Go(GRAY_EPhonePage.HOME);
			Notify("NO RESPONSE");
		}
		if (m_fNow < m_fNextFrame)
			return;
		m_fNextFrame = m_fNow + 100;
		Paint();
	}

	//------------------------------------------------------------------------------------------------
	protected void Fetch(int kind, int start = 0, bool reverse = false)
	{
		m_iListKind = kind;
		m_iPageStart = Math.Max(0, start);
		m_bWaiting = true;
		m_bBackPage = reverse;
		m_fMenuDeadline = m_fNow + 3000;
		Ask(kind, m_iPageStart);
	}

	//------------------------------------------------------------------------------------------------
	protected void Rows(int kind, int count, int start, string data)
	{
		if (m_iListKind != kind || !m_bWaiting)
			return;
		m_bWaiting = false;
		m_iTotal = count;
		m_iOffset = start;
		m_Rows.Clear();
		m_Items.Clear();
		if (kind == GRAY_EPhoneRequest.BOOK && start == 0 && !m_bChooseRecipient && !m_bAddMember)
		{
			m_Items.Insert("[NEW ENTRY]");
			m_Rows.Insert(new GRAY_PhoneRow("", "", -1));
		}
		array<string> entries = {};
		data.Split(";", entries, false);
		foreach (string entry : entries)
		{
			array<string> parts = {};
			entry.Split("|", parts, false);
			if (parts.Count() != 3)
				continue;
			m_Rows.Insert(new GRAY_PhoneRow(parts[0], parts[1], parts[2].ToInt()));
			if (kind == GRAY_EPhoneRequest.HISTORY)
				m_Items.Insert(GRAY_PhoneText.Clip(parts[1], 1) + " " + GRAY_PhoneText.DisplayNumber(parts[0]));
			else
				m_Items.Insert(parts[1]);
		}
		m_iCursor = 0;
		if (m_bBackPage)
			m_iCursor = Math.Max(0, m_Items.Count() - 1);
		m_iFirst = 0;
	}

	//------------------------------------------------------------------------------------------------
	void Receive(int kind, int arg, int count, string a, string b, string c)
	{
		m_fNow = GetGame().GetWorld().GetWorldTime();
		m_fNextFrame = 0;
		switch (kind)
		{
			case GRAY_EPhoneReply.MOTOR:
				m_fMotorStart = m_fNow;
				m_bMessagePulse = arg == 0;
				break;
			case GRAY_EPhoneReply.GROUPS:
				if (m_iPage != GRAY_EPhonePage.GROUPS)
					return;
				m_bWaiting = false;
				m_Items.Clear();
				m_GroupIds.Clear();
				m_Items.Insert("[NEW GROUP]");
				m_GroupIds.Insert(0);
				array<string> groups = {};
				a.Split(";", groups, true);
				foreach (string item : groups)
				{
					array<string> pair = {};
					item.Split("|", pair, false);
					if (pair.Count() == 2)
					{
						m_Items.Insert(pair[1]);
						m_GroupIds.Insert(pair[0].ToInt());
					}
				}
				break;

			case GRAY_EPhoneReply.GROUP:
				if (m_iPage != GRAY_EPhonePage.GROUPS || !m_GroupIds.IsIndexValid(m_iCursor) || m_GroupIds[m_iCursor] != arg)
					return;
				m_bWaiting = false;
				m_Group = new GRAY_PhoneGroup();
				if (!m_Group.Parse(m_sNumber, a))
				{
					Notify("CHECK MEMBERS");
					return;
				}
				m_Group.Id = arg;
				if (m_bGroupPicker)
				{
					m_bGroupTarget = true;
					Go(GRAY_EPhonePage.GROUP_SEND);
				}
				else
					Go(GRAY_EPhonePage.GROUP_ACTIONS);
				break;

			case GRAY_EPhoneReply.GROUP_SENT:
				m_bSending = false;
				m_sDraft = "";
				m_sTarget = "";
				Go(GRAY_EPhonePage.HOME);
				Notify(string.Format("SENT TO %1 OF %2", arg, count));
				break;
			case GRAY_EPhoneReply.SAVED:
				if (m_iPage == GRAY_EPhonePage.DEVELOPING && arg > 0 && m_sUpload.Length() == GRAY_PhonePicture.BYTES)
				{
					m_iPhoto = arg;
					m_bFromAlbum = false;
					m_LCD.Cache(arg, m_sUpload);
					if (m_Fine)
					{
						m_LCD.Full(arg, m_Fine);
						SCR_PlayerController sender = SCR_PlayerController.Cast(GetGame().GetPlayerController());
						if (sender)
							sender.GRAY_PostPhoto(m_Device, arg, m_Fine);
					}
					m_Fine = null;
					Go(GRAY_EPhonePage.STILL);
				}
				break;

			case GRAY_EPhoneReply.ALBUM:
				if (m_iPage != GRAY_EPhonePage.ALBUM)
					return;
				m_bWaiting = false;
				m_Album.Clear();
				m_Items.Clear();
				a.Split("|", m_Album, true);
				foreach (string number : m_Album)
					m_Items.Insert("PICTURE " + number);
				break;

			case GRAY_EPhoneReply.SETTINGS:
				m_iStyle = arg & 3;
				m_iTone = (arg >> 4) & 15;
				m_bPowered = (arg & 256) != 0;
				m_bEasy = (arg & 512) != 0;
				m_bLinked = (arg & 1024) != 0;
				m_bAllowLink = (arg & 2048) != 0;
				m_bMuted = (arg & 4096) != 0;
				m_bSpeaker = (arg & 32768) != 0;
				m_bLocalTime = (arg & 65536) != 0;
				m_bHasTone = (arg & 131072) != 0;
				m_iAlarm = c.ToInt() - 1;
				m_bAlarm = (arg & 262144) != 0;
				if (m_bAlarm)
				{
					m_Keyboard.Close();
					Wake();
				}
				m_iUnread = count;
				m_iMissed = a.ToInt();
				m_Tones.Clear();
				b.Split("|", m_Tones, true);
				if (!m_bPowered)
					Go(GRAY_EPhonePage.HOME);
				break;

			case GRAY_EPhoneReply.STATUS:
				m_bReady = true;
				m_sNumber = a;
				m_sPeer = b;
				m_iToken = arg;
				int split = c.IndexOf("|");
				m_sCaller = "";
				if (split >= 0)
				{
					m_fStarted = m_fNow - 1000 * c.Substring(0, split).ToInt();
					if (c.Length() > split + 1)
						m_sCaller = c.Substring(split + 1, c.Length() - split - 1);
				}
				if (count != m_iState)
				{
					Wake();
					m_Keyboard.Close();
					m_fNotice = 0;
					if (count == GRAY_EPhoneCall.IDLE && !m_Arcade && m_iState != GRAY_EPhoneCall.RINGING)
						Go(GRAY_EPhonePage.HOME);
				}
				m_iState = count;
				break;

			case GRAY_EPhoneReply.NOTICE:
				if (a == "RINGTONE SAVED" && m_iPage == GRAY_EPhonePage.TONE_PREVIEW)
					Go(GRAY_EPhonePage.TONES);
				if (a == "WAIT A MOMENT")
					m_bSavingTone = false;
				if (a == "GROUP SAVED" || a == "GROUP DELETED")
					Go(GRAY_EPhonePage.GROUPS);
				if (a == "MESSAGE SENT")
				{
					m_sDraft = "";
					m_sTarget = "";
					Go(GRAY_EPhonePage.HOME);
				}
				if (a == "CONTACT SAVED" || a == "CONTACT DELETED")
					Go(GRAY_EPhonePage.BOOK);
				if (a == "MESSAGE DELETED")
					Go(GRAY_EPhonePage.INBOX);
				m_bSending = false;
				Wake();
				Notify(a);
				break;

			case GRAY_EPhoneReply.PAGE:
				Rows(arg, count, a.ToInt(), b);
				break;
			case GRAY_EPhoneReply.MESSAGE:
				if (m_iPage != GRAY_EPhonePage.INBOX)
					break;
				m_sTarget = a;
				m_iMessage = arg;
				m_iPhoto = 0;
				if (count == GRAY_PhonePicture.BYTES)
					m_iPhoto = arg;
				m_sBody = b;
				m_sConversation = "";
				m_sWhen = c;
				int marker = c.IndexOf("|");
				if (marker > 0)
				{
					m_sWhen = c.Substring(0, marker);
					m_sConversation = c.Substring(marker + 1, c.Length() - marker - 1);
				}
				Go(GRAY_EPhonePage.READ);
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	void Fold(bool open)
	{
		m_bOpen = open;
		Wake();
		if (open)
			return;
		if (m_Arcade)
			m_Arcade.Pause();
		m_Keyboard.Close();
		if (m_iState == GRAY_EPhoneCall.CONNECTED || m_iState == GRAY_EPhoneCall.DIALING)
			Ask(GRAY_EPhoneRequest.END_CALL, m_iToken);
		m_fLight = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void Go(int next, int selected = 0)
	{
		if (next != GRAY_EPhonePage.PLAY_GAME)
			m_Arcade = null;
		if (m_Import && next != GRAY_EPhonePage.IMPORT_WAIT && next != GRAY_EPhonePage.IMPORT_REVIEW && next != GRAY_EPhonePage.TONE_PREVIEW)
			EndImport();
		m_Keyboard.Close();
		if (m_iPage == GRAY_EPhonePage.DEVELOPING)
		{
			m_Fine = null;
			m_LCD.Abort();
			m_sUpload = "";
		}
		if (next == GRAY_EPhonePage.HOME || next == GRAY_EPhonePage.COMPOSE || next == GRAY_EPhonePage.MESSAGES || next == GRAY_EPhonePage.CAMERA)
			m_iAttached = 0;
		if (next == GRAY_EPhonePage.HOME || next == GRAY_EPhonePage.MESSAGES || next == GRAY_EPhonePage.READ || next == GRAY_EPhonePage.CAMERA || next == GRAY_EPhonePage.STILL)
		{
			m_bGroupTarget = false;
			m_bGroupPicker = false;
			m_bReplyAll = false;
			m_bAddMember = false;
		}
		if (next == GRAY_EPhonePage.RECIPIENT && (m_bGroupTarget || m_bReplyAll))
			next = GRAY_EPhonePage.GROUP_SEND;
		m_iPage = next;
		m_iCursor = selected;
		m_iFirst = 0;
		m_iLine = 0;
		m_fNotice = 0;
		m_bWaiting = false;
		m_iListKind = -1;
		m_Items.Clear();
		m_fNextFrame = 0;
		switch (next)
		{
			case GRAY_EPhonePage.CAMERA_OPTIONS:
				m_Items = {"TAKE PHOTO", "ALBUM"};
				if (GRAY_PhoneImport.Available())
				{
					m_Items.InsertAt("PASTE IMAGE", 0);
					m_Items.InsertAt("LOCAL FILE", 1);
				}
				break;
			case GRAY_EPhonePage.GROUPS:
				m_bWaiting = true;
				m_fMenuDeadline = m_fNow + 3000;
				Ask(GRAY_EPhoneRequest.GROUPS);
				break;
			case GRAY_EPhonePage.GROUP_ACTIONS:
				m_Items = {"NEW MESSAGE", "EDIT MEMBERS", "RENAME", "DELETE GROUP"};
				break;
			case GRAY_EPhonePage.GROUP_NAME:
				m_Edit.Begin(m_Group.Name, GRAY_PhoneGroup.MAX_LABEL);
				if (m_bEasy)
					m_Keyboard.Open(m_Edit, "Group name");
				break;
			case GRAY_EPhonePage.GROUP_EDIT:
				m_Items = {"ADD NUMBER", "ADD FROM BOOK", "SAVE GROUP"};
				foreach (string member : m_Group.Members)
					m_Items.Insert("- " + GRAY_PhoneText.DisplayNumber(member));
				break;
			case GRAY_EPhonePage.GROUP_NUMBER:
				m_sDial = "";
				break;
			case GRAY_EPhonePage.ALBUM:
				m_bWaiting = true;
				m_fMenuDeadline = m_fNow + 3000;
				Ask(GRAY_EPhoneRequest.ALBUM);
				break;
			case GRAY_EPhonePage.HOME:
				m_bChooseRecipient = false;
				m_sDial = "";
				break;
			case GRAY_EPhonePage.MAIN:
				m_Items = {"RECENT CALLS", "PHONEBOOK", "MESSAGES", "RING STYLES", "CAMERA", "ALARM", "GAMES", "SETTINGS"};
				break;
			case GRAY_EPhonePage.GAMES:
				for (int slot; slot < 3; slot++)
					m_Items.Insert(GRAY_PhoneArcade.TITLES[slot]);
				break;
			case GRAY_EPhonePage.ALARM:
				m_Items = {"SET ALARM"};
				if (m_iAlarm >= 0)
					m_Items.Insert("TURN OFF");
				break;
			case GRAY_EPhonePage.SET_ALARM:
				m_sAlarm = "";
				break;
			case GRAY_EPhonePage.BOOK:
				Fetch(GRAY_EPhoneRequest.BOOK);
				break;
			case GRAY_EPhonePage.ENTRY:
				m_Items = {"CALL", "SEND MESSAGE", "SAVE CONTACT"};
				if (m_iReturn == GRAY_EPhonePage.BOOK && m_Rows.IsIndexValid(m_iReturnCursor) && !m_Rows[m_iReturnCursor].Id)
				{
					m_Items[2] = "EDIT NAME";
					m_Items.Insert("DELETE");
				}
				break;
			case GRAY_EPhonePage.NEW_NUMBER:
				m_sDial = "";
				break;
			case GRAY_EPhonePage.NEW_NAME:
				m_Edit.Begin(m_sName, GRAY_PhoneText.MAX_NAME);
				if (m_bEasy)
					m_Keyboard.Open(m_Edit, "Contact name");
				break;
			case GRAY_EPhonePage.MESSAGES:
				m_Items = {"CREATE MESSAGE", "INBOX"};
				if ((System.GetPlatform() == EPlatform.WINDOWS || System.GetPlatform() == EPlatform.WINDOWS_HANDHELD))
					m_Items.Insert("PASTE LINK");
				m_Items.Insert("TEXT GROUPS");
				m_Items.Insert("PICTURES");
				break;
			case GRAY_EPhonePage.MESSAGE_OPTIONS:
				m_Items = {"REPLY"};
				if (!m_sConversation.IsEmpty())
					m_Items.Insert("REPLY ALL");
				if (GRAY_PhoneImport.Available() && !GRAY_PhoneText.Link(m_sBody).IsEmpty())
				{
					m_Items.Insert("COPY LINK");
					if (GRAY_PhoneText.ImageLink(m_sBody))
						m_Items.Insert("VIEW IMAGE");
				}
				m_Items.Insert("DELETE");
				break;
			case GRAY_EPhonePage.EDIT_OPTIONS:
				m_Items = {"CONTINUE"};
				if ((System.GetPlatform() == EPlatform.WINDOWS || System.GetPlatform() == EPlatform.WINDOWS_HANDHELD))
					m_Items.Insert("PASTE LINK");
				m_Items.Insert("SEND TO");
				break;
			case GRAY_EPhonePage.INBOX:
				Fetch(GRAY_EPhoneRequest.INBOX);
				break;
			case GRAY_EPhonePage.HISTORY:
				Fetch(GRAY_EPhoneRequest.HISTORY);
				break;
			case GRAY_EPhonePage.COMPOSE:
				m_Edit.Begin(m_sDraft, GRAY_PhoneText.MAX_SMS);
				if (m_bEasy)
					m_Keyboard.Open(m_Edit, "New message");
				break;
			case GRAY_EPhonePage.RECIPIENT:
				m_sDial = m_sTarget;
				break;
			case GRAY_EPhonePage.STYLES:
				m_Items = {"ALERT", "RING TONE"};
				break;
			case GRAY_EPhonePage.PROFILE:
				for (int i; i < 4; i++)
					m_Items.Insert(STYLES[i]);
				m_iCursor = m_iStyle;
				break;
			case GRAY_EPhonePage.TONES:
				m_Items.Copy(m_Tones);
				if (m_bHasTone)
					m_Items.Insert("SAVED TONE");
				if (GRAY_PhoneImport.Available())
				{
					m_Items.Insert("PASTE TONE");
					m_Items.Insert("LOCAL FILE");
				}
				m_iCursor = m_iTone;
				if (m_iTone == GRAY_PhoneTone.CUSTOM)
					m_iCursor = m_Tones.Count();
				break;
			case GRAY_EPhonePage.SETTINGS:
				m_Items = {"TEXT ENTRY", "CLOCK", "MY NUMBER"};
				break;
			case GRAY_EPhonePage.INPUT:
				m_Items = {"MULTI-TAP", "EASY TYPING"};
				if (m_bEasy)
					m_iCursor = 1;
				break;
			case GRAY_EPhonePage.CLOCK:
				m_Items = {"MISSION TIME", "LOCAL TIME"};
				if (m_bLocalTime)
					m_iCursor = 1;
				break;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Scroll(int direction)
	{
		if (direction == 0)
			return;
		if (m_iPage == GRAY_EPhonePage.HOME)
		{
			Go(GRAY_EPhonePage.BOOK);
			return;
		}
		if (m_iPage == GRAY_EPhonePage.READ)
		{
			m_iLine = Math.ClampInt(m_iLine + direction, 0, Math.Max(0, (m_sBody.Length() + 17) / 18 - 3));
			return;
		}
		if (m_iPage == GRAY_EPhonePage.COMPOSE || m_iPage == GRAY_EPhonePage.NEW_NAME || m_iPage == GRAY_EPhonePage.GROUP_NAME)
		{
			m_Edit.Commit();
			return;
		}
		if (m_Items.IsEmpty() || m_bWaiting)
			return;
		int next = m_iCursor + direction;
		if (m_iListKind >= 0)
		{
			if (next >= m_Items.Count() && m_iOffset + GRAY_PhoneText.PAGE_SIZE < m_iTotal)
			{
				Fetch(m_iListKind, m_iOffset + GRAY_PhoneText.PAGE_SIZE);
				return;
			}
			if (next < 0 && m_iOffset > 0)
			{
				Fetch(m_iListKind, m_iOffset - GRAY_PhoneText.PAGE_SIZE, true);
				return;
			}
			if (next < 0 && m_iTotal > GRAY_PhoneText.PAGE_SIZE)
			{
				Fetch(m_iListKind, m_iTotal - 1, true);
				return;
			}
			if (next >= m_Items.Count() && m_iOffset)
			{
				Fetch(m_iListKind);
				return;
			}
		}
		m_iCursor = (next + m_Items.Count()) % m_Items.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected void Back()
	{
		switch (m_iPage)
		{
			case GRAY_EPhonePage.PLAY_GAME:
				Go(GRAY_EPhonePage.GAMES, m_Arcade.Kind());
				break;
			case GRAY_EPhonePage.SET_ALARM:
				if (!m_sAlarm.IsEmpty())
					m_sAlarm = m_sAlarm.Substring(0, m_sAlarm.Length() - 1);
				else
					Go(GRAY_EPhonePage.ALARM);
				break;
			case GRAY_EPhonePage.CAMERA_OPTIONS:
				Go(GRAY_EPhonePage.CAMERA);
				break;
			case GRAY_EPhonePage.IMPORT_REVIEW:
			case GRAY_EPhonePage.IMPORT_WAIT:
			case GRAY_EPhonePage.TONE_PREVIEW:
				if (!m_bSavingTone)
					BackFromMedia();
				break;
			case GRAY_EPhonePage.GROUPS:
				if (m_bGroupPicker)
					Go(GRAY_EPhonePage.RECIPIENT);
				else
					Go(GRAY_EPhonePage.MESSAGES);
				break;
			case GRAY_EPhonePage.GROUP_ACTIONS:
			case GRAY_EPhonePage.GROUP_EDIT:
				Go(GRAY_EPhonePage.GROUPS);
				break;
			case GRAY_EPhonePage.GROUP_DELETE:
				Go(GRAY_EPhonePage.GROUP_ACTIONS);
				break;
			case GRAY_EPhonePage.GROUP_NAME:
				if (!m_Edit.Value.IsEmpty())
					m_Edit.Backspace();
				else
					Go(GRAY_EPhonePage.GROUPS);
				break;
			case GRAY_EPhonePage.GROUP_NUMBER:
				if (!m_sDial.IsEmpty())
					m_sDial = m_sDial.Substring(0, m_sDial.Length() - 1);
				else
					Go(GRAY_EPhonePage.GROUP_EDIT);
				break;
			case GRAY_EPhonePage.GROUP_SEND:
				if (m_bGroupPicker)
				{
					m_bGroupTarget = false;
					Go(GRAY_EPhonePage.GROUPS);
				}
				else
					Go(GRAY_EPhonePage.COMPOSE);
				break;
			case GRAY_EPhonePage.CAMERA:
				Go(GRAY_EPhonePage.ALBUM);
				break;
			case GRAY_EPhonePage.STILL:
				if (m_bFromAlbum)
					Go(GRAY_EPhonePage.ALBUM);
				else if (m_bImported)
					BackFromMedia();
				else
					Go(GRAY_EPhonePage.CAMERA);
				break;
			case GRAY_EPhonePage.DEVELOPING:
			case GRAY_EPhonePage.ALBUM:
				Go(GRAY_EPhonePage.CAMERA);
				break;
			case GRAY_EPhonePage.HOME:
				Go(GRAY_EPhonePage.BOOK);
				break;
			case GRAY_EPhonePage.COMPOSE:
			case GRAY_EPhonePage.NEW_NAME:
				if (!m_Edit.Value.IsEmpty())
					m_Edit.Backspace();
				else if (m_iPage == GRAY_EPhonePage.NEW_NAME)
					Go(GRAY_EPhonePage.BOOK);
				else
					Go(GRAY_EPhonePage.MESSAGES);
				break;
			case GRAY_EPhonePage.NEW_NUMBER:
			case GRAY_EPhonePage.RECIPIENT:
			case GRAY_EPhonePage.DIAL:
				if (!m_sDial.IsEmpty())
					m_sDial = m_sDial.Substring(0, m_sDial.Length() - 1);
				else if (m_iPage == GRAY_EPhonePage.RECIPIENT && m_iAttached > 0)
					Go(GRAY_EPhonePage.STILL);
				else if (m_iPage == GRAY_EPhonePage.RECIPIENT)
					Go(GRAY_EPhonePage.COMPOSE);
				else if (m_iPage == GRAY_EPhonePage.NEW_NUMBER)
					Go(GRAY_EPhonePage.BOOK);
				else
					Go(GRAY_EPhonePage.HOME);
				break;
			case GRAY_EPhonePage.BOOK:
				if (m_bAddMember)
				{
					m_bAddMember = false;
					Go(GRAY_EPhonePage.GROUP_EDIT);
				}
				else if (m_bChooseRecipient)
				{
					m_bChooseRecipient = false;
					Go(GRAY_EPhonePage.RECIPIENT);
				}
				else
					Go(GRAY_EPhonePage.HOME);
				break;
			case GRAY_EPhonePage.MESSAGE_OPTIONS:
				Go(GRAY_EPhonePage.READ);
				break;
			case GRAY_EPhonePage.EDIT_OPTIONS:
				Go(GRAY_EPhonePage.COMPOSE);
				break;
			case GRAY_EPhonePage.READ:
				Go(GRAY_EPhonePage.INBOX);
				break;
			case GRAY_EPhonePage.INBOX:
				Go(GRAY_EPhonePage.MESSAGES, 1);
				break;
			case GRAY_EPhonePage.ENTRY:
				Go(m_iReturn);
				break;
			case GRAY_EPhonePage.DELETE_CONTACT:
				Go(GRAY_EPhonePage.ENTRY);
				break;
			case GRAY_EPhonePage.DELETE_SMS:
				Go(GRAY_EPhonePage.READ);
				break;
			case GRAY_EPhonePage.TONES:
			case GRAY_EPhonePage.PROFILE:
				Go(GRAY_EPhonePage.STYLES);
				break;
			case GRAY_EPhonePage.INPUT:
			case GRAY_EPhonePage.CLOCK:
				Go(GRAY_EPhonePage.SETTINGS);
				break;
			case GRAY_EPhonePage.ALARM:
			case GRAY_EPhonePage.GAMES:
			case GRAY_EPhonePage.SETTINGS:
				Go(GRAY_EPhonePage.MAIN, m_iMainCursor);
				break;
			case GRAY_EPhonePage.HISTORY:
			case GRAY_EPhonePage.STYLES:
				Go(GRAY_EPhonePage.MAIN);
				break;
			default:
				Go(GRAY_EPhonePage.HOME);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CallNumber(string number)
	{
		if (number.IsEmpty())
			Go(GRAY_EPhonePage.HISTORY);
		else
			Ask(GRAY_EPhoneRequest.CALL, 0, number);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChooseRow()
	{
		if (!m_Rows.IsIndexValid(m_iCursor) || m_bWaiting)
			return;
		GRAY_PhoneRow entry = m_Rows[m_iCursor];
		if (entry.Id == -1)
		{
			Go(GRAY_EPhonePage.NEW_NUMBER);
			return;
		}
		if (m_bAddMember)
		{
			m_bAddMember = false;
			AddMember(entry.Number);
			return;
		}
		if (m_bChooseRecipient)
		{
			m_bChooseRecipient = false;
			m_sTarget = entry.Number;
			Go(GRAY_EPhonePage.RECIPIENT);
			return;
		}
		// SEND honours the displayed row action. Never dial while opening an SMS or viewing a number.
		if (m_iPage == GRAY_EPhonePage.INBOX)
		{
			Ask(GRAY_EPhoneRequest.READ_SMS, entry.Id);
			return;
		}
		m_iReturnCursor = m_iCursor;
		m_iReturn = m_iPage;
		m_sTarget = entry.Number;
		m_sName = entry.Label;
		Go(GRAY_EPhonePage.ENTRY);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddMember(string number)
	{
		if (!m_Group)
			return;
		bool added = m_Group.Add(m_sNumber, number);
		Go(GRAY_EPhonePage.GROUP_EDIT);
		if (!added)
		{
			if (m_Group.Members.Contains(number))
				Notify("ALREADY IN GROUP");
			else if (m_Group.Members.Count() == GRAY_PhoneGroup.MAX_PEOPLE)
				Notify("GROUP FULL");
			else
				Notify("CHECK NUMBER");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SelectGroup()
	{
		if (!m_GroupIds.IsIndexValid(m_iCursor))
			return;
		int id = m_GroupIds[m_iCursor];
		if (!id)
		{
			m_Group = new GRAY_PhoneGroup();
			Go(GRAY_EPhonePage.GROUP_NAME);
			return;
		}
		m_bWaiting = true;
		m_fMenuDeadline = m_fNow + 3000;
		Ask(GRAY_EPhoneRequest.GROUP, id);
	}

	//------------------------------------------------------------------------------------------------
	protected void EditGroup()
	{
		if (m_iCursor == 0)
			Go(GRAY_EPhonePage.GROUP_NUMBER);
		else if (m_iCursor == 1)
		{
			m_bAddMember = true;
			Go(GRAY_EPhonePage.BOOK);
		}
		else if (m_iCursor == 2)
		{
			if (m_Group.Members.Count() < 2)
				Notify("ADD 2 MEMBERS");
			else
				Ask(GRAY_EPhoneRequest.SAVE_GROUP, m_Group.Id, "", m_Group.Pack());
		}
		else if (m_Group.Members.IsIndexValid(m_iCursor - 3))
		{
			m_Group.Members.RemoveOrdered(m_iCursor - 3);
			Go(GRAY_EPhonePage.GROUP_EDIT, m_iCursor - 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Next(bool sendKey)
	{
		if (m_bWaiting)
			return;
		switch (m_iPage)
		{
			case GRAY_EPhonePage.CAMERA_OPTIONS:
				if (m_Items[m_iCursor] == "PASTE IMAGE")
					Review(System.ImportFromClipboard(), false);
				else if (m_Items[m_iCursor] == "LOCAL FILE")
					Review("", false, true);
				else if (m_Items[m_iCursor] == "ALBUM")
					Go(GRAY_EPhonePage.ALBUM);
				else
					Go(GRAY_EPhonePage.CAMERA);
				break;
			case GRAY_EPhonePage.IMPORT_REVIEW:
				ImportMedia();
				break;
			case GRAY_EPhonePage.TONE_PREVIEW:
				UseTone();
				break;
			case GRAY_EPhonePage.GROUPS:
				SelectGroup();
				break;
			case GRAY_EPhonePage.GROUP_ACTIONS:
				if (m_iCursor == 0)
				{
					m_sDraft = "";
					m_sTarget = "";
					m_bGroupTarget = true;
					Go(GRAY_EPhonePage.COMPOSE);
				}
				else if (m_iCursor == 1)
					Go(GRAY_EPhonePage.GROUP_EDIT);
				else if (m_iCursor == 2)
					Go(GRAY_EPhonePage.GROUP_NAME);
				else
					Go(GRAY_EPhonePage.GROUP_DELETE);
				break;
			case GRAY_EPhonePage.GROUP_NAME:
				m_Group.Name = GRAY_PhoneText.Clean(m_Edit.Value, GRAY_PhoneGroup.MAX_LABEL);
				m_Group.Name.TrimInPlace();
				if (m_Group.Name.IsEmpty())
					Notify("NAME REQUIRED");
				else
					Go(GRAY_EPhonePage.GROUP_EDIT);
				break;
			case GRAY_EPhonePage.GROUP_EDIT:
				EditGroup();
				break;
			case GRAY_EPhonePage.GROUP_NUMBER:
				AddMember(m_sDial);
				break;
			case GRAY_EPhonePage.GROUP_DELETE:
				Ask(GRAY_EPhoneRequest.REMOVE_GROUP, m_Group.Id);
				break;
			case GRAY_EPhonePage.GROUP_SEND:
				if (!m_bSending || m_fNow > m_fMenuDeadline)
				{
					m_bSending = true;
					m_fMenuDeadline = m_fNow + 2500;
					if (m_bReplyAll)
						Ask(GRAY_EPhoneRequest.REPLY_GROUP, m_iAttached, m_iMessage.ToString(), m_sDraft);
					else
						Ask(GRAY_EPhoneRequest.SEND_GROUP, m_iAttached, m_Group.Id.ToString(), m_sDraft);
				}
				break;
			case GRAY_EPhonePage.HOME:
				if (sendKey)
					Go(GRAY_EPhonePage.HISTORY);
				else
					Go(GRAY_EPhonePage.MESSAGES);
				break;
			case GRAY_EPhonePage.DIAL:
				if (sendKey)
					CallNumber(m_sDial);
				else if (!m_sDial.IsEmpty())
				{
					m_sName = "";
					m_sTarget = m_sDial;
					Go(GRAY_EPhonePage.NEW_NAME);
				}
				break;
			case GRAY_EPhonePage.CAMERA:
				m_bImported = false;
				if (m_LCD.Take())
				{
					m_fCaptureDeadline = m_fNow + 30900;
					Go(GRAY_EPhonePage.DEVELOPING);
				}
				else
					Notify("CAMERA NOT READY");
				break;
			case GRAY_EPhonePage.ALBUM:
				if (m_Album.IsIndexValid(m_iCursor))
				{
					m_bFromAlbum = true;
					m_iPhoto = m_Album[m_iCursor].ToInt();
					Go(GRAY_EPhonePage.STILL);
				}
				break;
			case GRAY_EPhonePage.STILL:
				m_iAttached = m_iPhoto;
				m_sDraft = "";
				m_sTarget = "";
				Go(GRAY_EPhonePage.RECIPIENT);
				break;
			case GRAY_EPhonePage.MAIN:
				m_iMainCursor = m_iCursor;
				switch (m_iCursor)
				{
					case 0: Go(GRAY_EPhonePage.HISTORY); break;
					case 1: Go(GRAY_EPhonePage.BOOK); break;
					case 2: Go(GRAY_EPhonePage.MESSAGES); break;
					case 3: Go(GRAY_EPhonePage.STYLES); break;
					case 4: Go(GRAY_EPhonePage.CAMERA); break;
					case 5: Go(GRAY_EPhonePage.ALARM); break;
					case 6: Go(GRAY_EPhonePage.GAMES); break;
					case 7: Go(GRAY_EPhonePage.SETTINGS); break;
				}
				break;
			case GRAY_EPhonePage.GAMES:
				NewGame();
				break;
			case GRAY_EPhonePage.ALARM:
				if (!m_iCursor)
					Go(GRAY_EPhonePage.SET_ALARM);
				else
				{
					Go(GRAY_EPhonePage.HOME);
					Ask(GRAY_EPhoneRequest.ALARM, -1);
				}
				break;
			case GRAY_EPhonePage.SET_ALARM:
				if (m_sAlarm.Length() != 4)
				{
					Notify("ENTER HHMM");
					break;
				}
				int hours = m_sAlarm.Substring(0, 2).ToInt();
				int minutes = m_sAlarm.Substring(2, 2).ToInt();
				if (hours > 23 || minutes > 59)
				{
					Notify("CHECK TIME");
					break;
				}
				Go(GRAY_EPhonePage.HOME);
				Ask(GRAY_EPhoneRequest.ALARM, hours * 60 + minutes);
				break;
			case GRAY_EPhonePage.BOOK:
			case GRAY_EPhonePage.HISTORY:
			case GRAY_EPhonePage.INBOX:
				ChooseRow();
				break;
			case GRAY_EPhonePage.ENTRY:
				if (m_iCursor == 0)
					CallNumber(m_sTarget);
				else if (m_iCursor == 1)
				{
					m_sDraft = "";
					Go(GRAY_EPhonePage.COMPOSE);
				}
				else if (m_iCursor == 2)
				{
					if (m_iReturn == GRAY_EPhonePage.HISTORY)
						m_sName = "";
					Go(GRAY_EPhonePage.NEW_NAME);
				}
				else
					Go(GRAY_EPhonePage.DELETE_CONTACT);
				break;
			case GRAY_EPhonePage.NEW_NUMBER:
				if (!GRAY_PhoneText.Number(m_sDial))
				{
					Notify("ENTER NUMBER");
					return;
				}
				m_sTarget = m_sDial;
				m_sName = "";
				Go(GRAY_EPhonePage.NEW_NAME);
				break;
			case GRAY_EPhonePage.NEW_NAME:
				Ask(GRAY_EPhoneRequest.ADD_CONTACT, 0, m_sTarget, m_Edit.Value);
				break;
			case GRAY_EPhonePage.DELETE_CONTACT:
				Ask(GRAY_EPhoneRequest.REMOVE_CONTACT, 0, m_sTarget);
				break;
			case GRAY_EPhonePage.MESSAGE_OPTIONS:
				if (m_Items[m_iCursor] == "VIEW IMAGE")
					Review(GRAY_PhoneText.Link(m_sBody), false);
				else if (m_Items[m_iCursor] == "COPY LINK")
				{
					string link = GRAY_PhoneText.Link(m_sBody);
					if (!link.IsEmpty())
					{
						System.ExportToClipboard(link);
						Go(GRAY_EPhonePage.READ);
						Notify("LINK COPIED");
					}
				}
				else if (m_Items[m_iCursor] == "DELETE")
					Go(GRAY_EPhonePage.DELETE_SMS);
				else
				{
					m_bReplyAll = m_Items[m_iCursor] == "REPLY ALL";
					m_sDraft = "";
					Go(GRAY_EPhonePage.COMPOSE);
				}
				break;
			case GRAY_EPhonePage.EDIT_OPTIONS:
				if (m_Items[m_iCursor] == "PASTE LINK")
					PasteLink();
				else if (m_Items[m_iCursor] == "SEND TO" && !m_sDraft.IsEmpty())
					Go(GRAY_EPhonePage.RECIPIENT);
				else
					Go(GRAY_EPhonePage.COMPOSE);
				break;
			case GRAY_EPhonePage.MESSAGES:
				if (m_Items[m_iCursor] == "PICTURES")
					Go(GRAY_EPhonePage.CAMERA_OPTIONS);
				else if (m_Items[m_iCursor] == "TEXT GROUPS")
					Go(GRAY_EPhonePage.GROUPS);
				else if (m_Items[m_iCursor] == "PASTE LINK")
				{
					m_sDraft = "";
					m_sTarget = "";
					PasteLink();
				}
				else if (m_iCursor == 1)
					Go(GRAY_EPhonePage.INBOX);
				else
				{
					m_sDraft = "";
					m_sTarget = "";
					Go(GRAY_EPhonePage.COMPOSE);
				}
				break;
			case GRAY_EPhonePage.COMPOSE:
				if (m_Edit.Value.IsEmpty())
				{
					Notify("EMPTY MESSAGE");
					return;
				}
				m_sDraft = m_Edit.Value;
				Go(GRAY_EPhonePage.RECIPIENT);
				break;
			case GRAY_EPhonePage.RECIPIENT:
				if (m_sDial.IsEmpty())
				{
					m_bChooseRecipient = true;
					Go(GRAY_EPhonePage.BOOK);
				}
				else if (!m_bSending || m_fNow > m_fMenuDeadline)
				{
					m_bSending = true;
					m_fMenuDeadline = m_fNow + 2500;
					Ask(GRAY_EPhoneRequest.SEND_SMS, m_iAttached, m_sDial, m_sDraft);
				}
				break;
			case GRAY_EPhonePage.READ:
				if (!m_sConversation.IsEmpty() || !GRAY_PhoneText.Link(m_sBody).IsEmpty())
					Go(GRAY_EPhonePage.MESSAGE_OPTIONS);
				else
				{
					m_sDraft = "";
					Go(GRAY_EPhonePage.COMPOSE);
				}
				break;
			case GRAY_EPhonePage.DELETE_SMS:
				Ask(GRAY_EPhoneRequest.DELETE_SMS, m_iMessage);
				break;
			case GRAY_EPhonePage.STYLES:
				if (m_iCursor)
					Go(GRAY_EPhonePage.TONES);
				else
					Go(GRAY_EPhonePage.PROFILE);
				break;
			case GRAY_EPhonePage.PROFILE:
				int chosen = m_iCursor;
				Ask(GRAY_EPhoneRequest.STYLE, chosen);
				Go(GRAY_EPhonePage.STYLES);
				Notify(STYLES[chosen]);
				break;
			case GRAY_EPhonePage.TONES:
				ChooseTone();
				break;
			case GRAY_EPhonePage.SETTINGS:
				switch (m_iCursor)
				{
					case 0: Go(GRAY_EPhonePage.INPUT); break;
					case 1: Go(GRAY_EPhonePage.CLOCK); break;
					case 2: Notify(GRAY_PhoneText.DisplayNumber(m_sNumber)); break;
				}
				break;
			case GRAY_EPhonePage.INPUT:
				Ask(GRAY_EPhoneRequest.EASY_TEXT, m_iCursor);
				Go(GRAY_EPhonePage.SETTINGS);
				break;
			case GRAY_EPhonePage.CLOCK:
				Ask(GRAY_EPhoneRequest.CLOCK, m_iCursor);
				Go(GRAY_EPhonePage.HOME);
				break;
		}
	}

	protected void SilencePreview()
	{
		if (m_Preview != AudioHandle.Invalid && !AudioSystem.IsSoundPlayed(m_Preview))
			AudioSystem.TerminateSoundFadeOut(m_Preview, true, 32);
		m_Preview = AudioHandle.Invalid;
	}

	//------------------------------------------------------------------------------------------------
	protected void EndImport()
	{
		SilencePreview();
		if (m_Import)
			m_Import.Close();
		m_Import = null;
		m_bSavingTone = false;
	}

	//------------------------------------------------------------------------------------------------
	protected void Review(string source, bool tone, bool disk = false)
	{
		if (!GRAY_PhoneImport.Available())
			return;
		EndImport();
		m_Import = new GRAY_PhoneImport();
		if (!m_Import.Prepare(source, tone, disk))
		{
			Notify(m_Import.Error);
			EndImport();
			return;
		}
		m_iMediaBack = m_iPage;
		m_iMediaCursor = m_iCursor;
		m_iMediaMsg = m_iPhoto;
		Go(GRAY_EPhonePage.IMPORT_REVIEW);
	}

	//------------------------------------------------------------------------------------------------
	protected void BackFromMedia()
	{
		m_iPhoto = m_iMediaMsg;
		Go(m_iMediaBack, m_iMediaCursor);
	}

	//------------------------------------------------------------------------------------------------
	protected void ImportMedia()
	{
		if (!m_Import)
			return;
		if (!m_Import.Start())
		{
			string problem = m_Import.Error;
			BackFromMedia();
			Notify(problem);
			return;
		}
		Go(GRAY_EPhonePage.IMPORT_WAIT);
	}

	//------------------------------------------------------------------------------------------------
	protected void PreviewTone()
	{
		SilencePreview();
		if (m_Import && !m_bSavingTone)
		{
			m_Preview = GRAY_PhoneTone.Play(m_Import.Sound, m_Device.ReceiverPosition(), false);
			if (m_Preview == AudioHandle.Invalid)
				Notify("CANNOT PREVIEW");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UseTone()
	{
		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (m_bSavingTone || !pc || !m_Import)
			return;
		SilencePreview();
		if (!pc.GRAY_PostTone(m_Device, m_Import.Sound))
		{
			Notify("TRY AGAIN");
			return;
		}
		m_bSavingTone = true;
		m_fMenuDeadline = m_fNow + 7500;
	}

	//------------------------------------------------------------------------------------------------
	protected void ProcessImport()
	{
		if (!m_bOpen || !m_bPowered || m_iState != GRAY_EPhoneCall.IDLE || !m_Import)
		{
			EndImport();
			Go(GRAY_EPhonePage.HOME);
			return;
		}
		m_fLight = m_fNow + 10000;
		if (!m_Import.Step())
			return;
		if (!m_Import.Error.IsEmpty())
		{
			string problem = m_Import.Error;
			BackFromMedia();
			Notify(problem);
			return;
		}
		if (m_Import.Tone)
		{
			Go(GRAY_EPhonePage.TONE_PREVIEW);
			PreviewTone();
			return;
		}
		m_sUpload = m_Import.Preview();
		if (m_sUpload.Length() != GRAY_PhonePicture.BYTES)
		{
			BackFromMedia();
			Notify("BAD IMAGE");
			return;
		}
		m_bImported = true;
		m_Fine = m_Import.Frame;
		m_iPiece = 0;
		m_fCaptureDeadline = m_fNow + 10500;
		Go(GRAY_EPhonePage.DEVELOPING);
	}

	//------------------------------------------------------------------------------------------------
	protected void ChooseTone()
	{
		if (!m_Items.IsIndexValid(m_iCursor))
			return;
		string label = m_Items[m_iCursor];
		if (m_iCursor < m_Tones.Count())
		{
			Ask(GRAY_EPhoneRequest.TONE, m_iCursor);
			Notify(label);
		}
		else if (label == "PASTE TONE")
			Review(System.ImportFromClipboard(), true);
		else if (label == "LOCAL FILE")
			Review("", true, true);
		else if (label == "SAVED TONE")
		{
			Ask(GRAY_EPhoneRequest.TONE, GRAY_PhoneTone.CUSTOM);
			Notify("CUSTOM TONE");
		}
	}
	//------------------------------------------------------------------------------------------------
	//! Clipboard access happens only on the explicit Paste link action.
	//! Keep the recipient step even when the clipboard holds a valid URL.
	protected void PasteLink()
	{
		string pasted = System.ImportFromClipboard();
		pasted.TrimInPlace();
		if (pasted.Length() > GRAY_PhoneText.MAX_SMS)
		{
			Notify("LINK TOO LONG");
			return;
		}
		string link = GRAY_PhoneText.Link(pasted);
		if (link.IsEmpty() || link != pasted)
		{
			Notify("INVALID LINK");
			return;
		}
		string value = m_sDraft;
		if (!value.IsEmpty() && !value.EndsWith(" "))
			value += " ";
		if (value.Length() + link.Length() > GRAY_PhoneText.MAX_SMS)
		{
			Notify("LINK TOO LONG");
			return;
		}
		m_sDraft = value + link;
		Go(GRAY_EPhonePage.COMPOSE);
	}

	//------------------------------------------------------------------------------------------------
	protected void MenuKey()
	{
		if (m_iPage == GRAY_EPhonePage.CAMERA)
			Go(GRAY_EPhonePage.CAMERA_OPTIONS);
		else if (m_iPage == GRAY_EPhonePage.TONE_PREVIEW)
			PreviewTone();
		else if (m_iPage == GRAY_EPhonePage.STILL)
			Next(false);
		else if (m_iPage == GRAY_EPhonePage.GROUP_NUMBER)
		{
			m_bAddMember = true;
			Go(GRAY_EPhonePage.BOOK);
		}
		else if (m_iPage == GRAY_EPhonePage.RECIPIENT)
		{
			m_bChooseRecipient = true;
			Go(GRAY_EPhonePage.BOOK);
		}
		else if (m_iPage == GRAY_EPhonePage.READ)
			Go(GRAY_EPhonePage.MESSAGE_OPTIONS);
		else if (m_iPage == GRAY_EPhonePage.COMPOSE && !m_bEasy)
		{
			m_Edit.Commit();
			m_sDraft = m_Edit.Value;
			Go(GRAY_EPhonePage.EDIT_OPTIONS);
		}
		else if (m_iPage == GRAY_EPhonePage.COMPOSE || m_iPage == GRAY_EPhonePage.NEW_NAME || m_iPage == GRAY_EPhonePage.GROUP_NAME)
		{
			if (m_bEasy)
				m_Keyboard.Open(m_Edit, "Motovola V60");
			else
				m_Edit.Commit();
		}
		else if (m_iPage == GRAY_EPhonePage.MAIN || m_iPage == GRAY_EPhonePage.ENTRY || m_iPage == GRAY_EPhonePage.GAMES)
			Next(false);
		else
			Go(GRAY_EPhonePage.MAIN);
	}

	//------------------------------------------------------------------------------------------------
	protected void KeyTone(int id)
	{
		if (m_iStyle >= GRAY_EPhoneStyle.VIBRATE || m_iState != GRAY_EPhoneCall.IDLE)
			return;
		if (id <= 9)
			GRAY_PhoneSound.Cue("KEY_" + id.ToString(), m_Device.ReceiverPosition());
		else if (id == GRAY_EPhoneKey.STAR)
			GRAY_PhoneSound.Cue("KEY_STAR", m_Device.ReceiverPosition());
		else if (id == GRAY_EPhoneKey.HASH)
			GRAY_PhoneSound.Cue("KEY_HASH", m_Device.ReceiverPosition());
		else
			GRAY_PhoneSound.Cue("CLICK", m_Device.ReceiverPosition());
	}

	//------------------------------------------------------------------------------------------------
	void Press(int id, int delta)
	{
		Wake();
		if (m_Keyboard.Active() || m_fNow < m_fIgnoreEnter)
			return;
		if (id == GRAY_EPhoneKey.POWER)
		{
			if (m_bPowered)
				Ask(GRAY_EPhoneRequest.POWER, 0);
			else
				Ask(GRAY_EPhoneRequest.POWER, 1);
			return;
		}
		if (!m_bPowered || !m_bReady)
			return;
		if (m_iState != GRAY_EPhoneCall.IDLE)
		{
			if (m_iState == GRAY_EPhoneCall.RINGING && (id == GRAY_EPhoneKey.SEND || id == GRAY_EPhoneKey.RIGHT || id == GRAY_EPhoneKey.SMART))
				Ask(GRAY_EPhoneRequest.ANSWER, m_iToken);
			else if (m_iState == GRAY_EPhoneCall.CONNECTED && (id == GRAY_EPhoneKey.LEFT || id == GRAY_EPhoneKey.VOICE))
				Ask(GRAY_EPhoneRequest.MUTE, m_iToken);
			else if (m_iState == GRAY_EPhoneCall.CONNECTED && (id == GRAY_EPhoneKey.RIGHT || id == GRAY_EPhoneKey.SMART || id == GRAY_EPhoneKey.MENU))
				Ask(GRAY_EPhoneRequest.SPEAKER, m_iToken);
			else if (id == GRAY_EPhoneKey.END || id == GRAY_EPhoneKey.RIGHT || id == GRAY_EPhoneKey.LEFT)
				Ask(GRAY_EPhoneRequest.END_CALL, m_iToken);
			return;
		}
		if (m_bAlarm)
		{
			if (id == GRAY_EPhoneKey.LEFT)
				Ask(GRAY_EPhoneRequest.ALARM, -2);
			else if (id == GRAY_EPhoneKey.RIGHT || id == GRAY_EPhoneKey.END || id == GRAY_EPhoneKey.SMART)
				Ask(GRAY_EPhoneRequest.ALARM, -1);
			return;
		}
		KeyTone(id);
		if (m_fNow < m_fNotice)
		{
			m_fNotice = 0;
			if (id == GRAY_EPhoneKey.RIGHT)
				return;
		}
		if (id == GRAY_EPhoneKey.VOLUME || id == GRAY_EPhoneKey.SMART)
		{
			int style = (m_iStyle + 1) % 4;
			if (id == GRAY_EPhoneKey.VOLUME)
				style = Math.ClampInt(m_iStyle - delta, 0, 3);
			Ask(GRAY_EPhoneRequest.STYLE, style);
			Notify(STYLES[style]);
		}
		else if (id == GRAY_EPhoneKey.VOICE)
			Go(GRAY_EPhonePage.MESSAGES);
		else if (id == GRAY_EPhoneKey.END)
			Go(GRAY_EPhonePage.HOME);
		else if (m_Arcade && id != GRAY_EPhoneKey.LEFT)
		{
			if (id == GRAY_EPhoneKey.SCROLL)
			{
				if (delta > 0)
					id = 2;
				else
					id = 8;
			}
			m_Arcade.Key(id, m_fNow);
		}
		else if (id == GRAY_EPhoneKey.SCROLL)
			Scroll(-delta);
		else if (id == GRAY_EPhoneKey.MENU)
			MenuKey();
		else if (id == GRAY_EPhoneKey.LEFT)
			Back();
		else if (id == GRAY_EPhoneKey.RIGHT || id == GRAY_EPhoneKey.SEND)
			Next(id == GRAY_EPhoneKey.SEND);
		else if (id >= 0 && id <= GRAY_EPhoneKey.HASH)
		{
			if (m_iPage == GRAY_EPhonePage.COMPOSE || m_iPage == GRAY_EPhonePage.NEW_NAME || m_iPage == GRAY_EPhonePage.GROUP_NAME)
			{
				m_Edit.Tap(id, m_fNow);
				return;
			}
			if (id == GRAY_EPhoneKey.HASH && m_iPage == GRAY_EPhonePage.RECIPIENT)
			{
				m_bGroupPicker = true;
				m_sTarget = m_sDial;
				Go(GRAY_EPhonePage.GROUPS);
				return;
			}
			if (id > 9)
				return;
			if (m_iPage == GRAY_EPhonePage.SET_ALARM)
			{
				if (m_sAlarm.Length() < 4)
					m_sAlarm += id.ToString();
				return;
			}
			if (m_iPage == GRAY_EPhonePage.HOME)
				Go(GRAY_EPhonePage.DIAL);
			if (m_iPage == GRAY_EPhonePage.GROUP_NUMBER || m_iPage == GRAY_EPhonePage.DIAL || m_iPage == GRAY_EPhonePage.NEW_NUMBER || m_iPage == GRAY_EPhonePage.RECIPIENT)
			{
				if (m_sDial.Length() < GRAY_PhoneText.MAX_NUMBER)
					m_sDial += id.ToString();
			}
			else if (id > 0 && id <= m_Items.Count())
			{
				m_iCursor = id - 1;
				Next(false);
			}
		}
	}

}
