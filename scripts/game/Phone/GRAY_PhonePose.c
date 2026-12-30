//! Handset origin and open receiver are measured in metres in Phone_V60.xob.
//! Solve against the head bone in character space, independent of FOV and camera mode.
class GRAY_PhonePose : GRAY_RadioPose
{
	static const vector RECEIVER = "0 0.139 0.038";
	static const vector EAR = "-0.088 -0.016 -0.078";
	protected bool m_bListen;
	protected float m_fEar;

	//------------------------------------------------------------------------------------------------
	void GRAY_PhonePose(IEntity body)
	{
	}

	//------------------------------------------------------------------------------------------------
	void Listen(bool active)
	{
		m_bListen = active;
	}

	//------------------------------------------------------------------------------------------------
	float EarWeight()
	{
		return m_fEar * m_fEar * (3 - 2 * m_fEar);
	}

	//------------------------------------------------------------------------------------------------
	override void Update(float dt, bool raised, vector turn, InventoryStorageSlot slot)
	{
		// R always wins. Keep follow-through when exiting a call directly to the resting arm.
		bool listen = m_bListen && !raised;
		if (listen)
			m_fEar = Math.Min(1, m_fEar + dt / 0.39);
		else if (raised || !m_fBlend)
		{
			if (m_fEar >= 1)
				m_fSettle = 0;
			m_fEar = Math.Max(0, m_fEar - dt / 0.32);
		}
		super.Update(dt, raised || listen, turn, slot);
	}

	//------------------------------------------------------------------------------------------------
	override protected void AdjustMount(vector head[4], vector mount[4])
	{
		if (m_fEar <= 0 || head[1].LengthSq() < 0.25)
			return;

		// The open screen faces the left cheek. Aim the microphone toward the mouth.
		// Convert the point on the earpiece to the prop bone using the existing grip.
		vector eye[4], basis[4], phone[4], grip[4], inverse[4], end[4];
		Math3D.AnglesToMatrix("180 0 0", eye);
		eye[3] = "0 0.03 -0.07";
		Math3D.MatrixMultiply4(head, eye, basis);
		phone[1] = Vector(0.23, 0.733, -0.64).Normalized();
		phone[0] = (phone[1] * Vector(0.97, -0.18, 0.16)).Normalized();
		phone[2] = phone[0] * phone[1];
		phone[3] = EAR - phone[0] * RECEIVER[0] - phone[1] * RECEIVER[1] - phone[2] * RECEIVER[2];
		Math3D.AnglesToMatrix(m_GripAngles, grip);
		grip[3] = m_GripOffset;
		Math3D.MatrixGetInverse4(grip, inverse);
		vector p[4];
		Math3D.MatrixMultiply4(basis, phone, p);
		Math3D.MatrixMultiply4(p, inverse, end);

		float w = EarWeight();
		float a[4], b[4], q[4];
		Math3D.MatrixToQuat(mount, a);
		Math3D.MatrixToQuat(end, b);
		if (Math3D.QuatDot(a, b) < 0)
			Math3D.QuatScale(b, -1);
		Math3D.QuatLerp(q, a, b, w);
		Math3D.QuatNormalize(q);
		vector origin = vector.Lerp(mount[3], end[3], w);
		Math3D.QuatToMatrix(q, mount);
		// Clear the cheek and brim on the way up.
		mount[3] = origin + (basis[2] * 0.038 - basis[0] * 0.063) * (4 * w * (1 - w));
	}
}
