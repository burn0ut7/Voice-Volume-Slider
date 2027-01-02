//! Custom ringers are short companded mono samples. Only the validated
//! alphabet crosses the network. The playback WAV is assembled locally.
class GRAY_PhoneTone
{
	static const int CUSTOM = 15;
	static const int MAX_BYTES = 22400;
	static const int CHUNK = 448;
	static const ref array<int> LEVEL = BuildLevel();

	//////////////////////////////////////////////////////////////////////////////////////////////////
	protected static ref array<int> BuildLevel()
	{
		array<int> values = {0, 43, 93, 149, 214, 288, 373, 470, 581, 707, 852, 1018, 1207, 1424, 1671, 1955, 2279, 2649, 3073, 3557, 4111, 4744, 5469, 6297, 7245, 8328, 9567, 10984, 11020, 11020, 11020, 11020};
		return values;
	}
	protected static int s_iNext;
	int Key;
	string Data;

	//------------------------------------------------------------------------------------------------
	static bool Valid(string text)
	{
		if (text.Length() < CHUNK || text.Length() > MAX_BYTES || text.Length() % CHUNK)
			return false;
		for (int n; n < text.Length(); n += CHUNK)
		{
			if (!GRAY_PhonePicture.Legal(text.Substring(n, CHUNK)))
				return false;
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static void Drop(string path)
	{
		if (FileIO.FileExists(path))
			FileIO.DeleteFile(path);
	}

	//------------------------------------------------------------------------------------------------
	static AudioHandle Play(string data, vector pos, bool soft)
	{
		if (System.IsConsoleApp() || data.Length() < CHUNK || data.Length() > MAX_BYTES)
			return AudioHandle.Invalid;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera)
			return AudioHandle.Invalid;

		vector view[4];
		camera.GetWorldTransform(view);
		float radius = GRAY_PhoneAlerts.Radius(GRAY_EPhoneStyle.LOUD);
		if (soft)
			radius = GRAY_PhoneAlerts.Radius(GRAY_EPhoneStyle.SOFT);
		vector ear = view[3];
		IEntity listener = SCR_PlayerController.GetLocalControlledEntity();
		if (listener)
			ear = GRAY_SpeakerReceiver.Ear(listener);
		float left, right;
		GRAY_SpeakerReceiver.Project(pos - ear, view[0], view[2], radius, left, right);
		if (soft)
		{
			// Match the built-in soft banks at -12 dB.
			left *= 0.25119;
			right *= 0.25119;
		}
		if (left + right <= 0)
			return AudioHandle.Invalid;

		int length = data.Length();
		int bytes = length * 4;
		array<int> header = {0x46464952, bytes + 36, 0x45564157, 0x20746D66, 16, 0x00020001, 8000, 32000, 0x00100004, 0x61746164, bytes};
		int sample[64];
		for (int j; j < 64; j++)
		{
			int amp = LEVEL[j & 31];
			if (j >= 32)
				amp = -amp;
			int l = amp * Math.Min(left, 1.0);
			int r = amp * Math.Min(right, 1.0);
			sample[j] = (r << 16) | (l & 65535);
		}
		array<int> pcm = {};
		pcm.Resize(length);
		for (int i; i < length; i++)
		{
			int index = GRAY_PhonePicture.CHARS.IndexOf(data.Substring(i, 1));
			if (index < 0)
				return AudioHandle.Invalid;
			pcm[i] = sample[index];
		}
		string path = string.Format("$profile:V60Ring_%1_%2.wav", System.GetTickCount(), ++s_iNext);
		if (FileIO.FileExists(path))
			return AudioHandle.Invalid;
		FileHandle file = FileIO.OpenFile(path, FileMode.WRITE);
		if (!file)
			return AudioHandle.Invalid;
		int written = file.WriteArray(header, 4);
		written += file.WriteArray(pcm, 4);
		file.Close();
		AudioHandle handle = AudioHandle.Invalid;
		if (written == bytes + 44)
			handle = AudioSystem.PlaySound(path);
		GetGame().GetCallqueue().CallLater(Drop, 4000, false, path);
		return handle;
	}
}

//! Clip state is per player. Cache at most eight short sounds and stop a
//! pending first ring as soon as the originating call is answered.
class GRAY_PhoneRingJob
{
	GRAY_PhoneLine Line;
	GRAY_PhoneCall Call;
	GRAY_PhoneTone Tone;
	int Token;
	int Offset;
}
