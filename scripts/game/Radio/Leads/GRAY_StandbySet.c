// A sleeping lead has no per-frame simulation. The seat's real plug plane
// and the existing lead skin are reused even when the turret turns.
modded class GRAY_LeadView
{
	bool RestHeadset(IEntity plate, vector jack[4], ResourceName model)
	{
		m_Host = plate;
		m_Mount = plate;
		m_iService = GRAY_ELead.HEADSET;
		plate.AddChild(this, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (GetParent() != plate || !Hardware(false))
			return false;
		vector pose[4];
		m_vRoot = jack[3] + m_vPlugTail.Multiply3(jack);
		Math3D.MatrixIdentity4(pose);
		pose[3] = m_vRoot;
		SetLocalTransform(pose);
		Math3D.MatrixCopy(jack, pose);
		pose[3] = jack[3] - m_vRoot;
		m_Plug.SetLocalTransform(pose);
		IEntity cups = Part(model);
		if (!cups)
			return false;
		vector low, high;
		cups.GetBounds(low, high);
		Math3D.MatrixIdentity4(pose);
		vector rest = "-0.126 -0.192 0.076";
		if (vector.Dot(plate.VectorToParent(vector.Forward), vector.Up) > 0.85)
			rest = Vector(-0.062, -0.166, (high[2] - low[2]) * 0.5 - 0.041);
		pose[3] = rest - m_vRoot - (low + high) * 0.5;
		cups.SetLocalTransform(pose);
		vector lead[4];
		if (!GRAY_LeadOutlet.Bone(cups, "i_cable", lead))
			return false;
		m_Path.End = pose[3] + lead[3].Multiply3(pose);
		m_Path.PlugAxis = m_vPlugAxis.Multiply3(jack);
		m_Path.EndAxis = lead[2].Multiply3(pose).Normalized();
		for (int i; i <= GRAY_LeadPath.LINKS; i++)
		{
			float t = i * 1.0 / GRAY_LeadPath.LINKS;
			m_Path.Nodes[i] = m_Path.End * t - Vector(0, 0.15 * Math.Sin(t * Math.PI), 0);
		}
		m_Skin.Draw(m_Path);
		return true;
	}
}

class GRAY_StandbySet
{
	BaseCompartmentSlot Seat;
	protected IEntity m_Item;
	protected ref GRAY_LavPanel m_Face;
	protected GRAY_LeadView m_View;

	void Clear()
	{
		if (m_View)
		{
			m_View.Release();
			delete m_View;
		}
		m_Face = null;
		m_Item = null;
	}

	void Refresh(IEntity mount, IEntity device)
	{
		if (Seat.GetOccupant() || !device)
		{
			if (m_View)
				Clear();
			return;
		}
		if (m_View && device == m_Item)
			return;
		Clear();
		vector site[4], jack[4], other[4];
		TNodeId node = -1;
		if (!GRAY_CrewMount.Turret(mount, Seat, site, node) && !GRAY_CrewMount.Location(mount, Seat, site))
			return;
		m_Face = GRAY_LavPanel.Fit(Seat, node, site);
		if (!m_Face || !m_Face.Plate)
			return;
		GRAY_LavPanel.Jacks(jack, other);
		GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (cabin && cabin.PhoneAt(Seat) && cabin.FreeJack())
			Math3D.MatrixCopy(other, jack);
		m_Item = device;
		m_View = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, mount.GetWorld()));
		if (!m_View)
			return;
		ResourceName model = "{32AD35CFD9131EAF}Assets/Items/Equipment/Radios/CommsWear/Headset_CT3.xob";
		if (GRAY_AudioStorage.Style(device) == GRAY_EHeadset.CREW)
			model = "{55CFF30184A82269}Assets/Items/Equipment/Radios/CommsWear/Headset_H161.xob";
		if (!m_View.RestHeadset(m_Face.Plate, jack, model))
			Clear();
	}
}
