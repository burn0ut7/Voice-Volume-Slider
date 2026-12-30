// A sleeping lead has no per-frame simulation. The seat's real plug plane
// and the existing lead skin are reused even when the turret turns.
modded class GRAY_LeadView
{
	bool RestHeadset(IEntity plate, vector jack[4], ResourceName model, bool other = false)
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
		if (other)
			rest[0] = -rest[0];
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
	int Jack;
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

	void RestRack(IEntity mount, GRAY_MountedSet housing, IEntity device, int port)
	{
		if (device == m_Item && (!device || m_View))
			return;
		Clear();
		if (!device)
			return;
		IEntity owner = housing.JackOwner(port);
		vector socket[4], rest[4];
		if (!owner || !GRAY_AudioStorage.JackPose(owner, port, socket))
			return;
		m_Item = device;
		m_View = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, mount.GetWorld()));
		if (!m_View)
			return;
		if (GRAY_AudioStorage.Phone(device))
		{
			GRAY_LeadOutlet outlet = GRAY_LeadOutlet.Find(mount, GRAY_ELead.RACK, null);
			if (!outlet || !outlet.Cradle || !housing.HandsetSocket(socket, false, port))
			{
				Clear();
				return;
			}
			outlet.Cradle.GetModelTransform(rest);
			// Stow spares along the shelf lip, clear of the radio face.
			int position = port;
			if (port < GRAY_AudioStorage.Find(mount).PhonePort())
				position++;
			rest[3] = rest[3] - rest[0] * (0.066 * position);
			if (!m_View.ParkAt(mount, socket, rest))
				Clear();
		}
		else
			FitCups(owner, socket, device, port != 0);
	}

	void Refresh(IEntity mount, IEntity device)
	{
		if (!device)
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
		if (Jack)
			Math3D.MatrixCopy(other, jack);
		m_Item = device;
		m_View = GRAY_LeadView.Cast(GetGame().SpawnEntity(GRAY_LeadView, mount.GetWorld()));
		if (!m_View)
			return;
		if (GRAY_AudioStorage.Phone(device))
		{
			vector rest[4];
			Math3D.MatrixIdentity4(rest);
			rest[3] = "-0.097 0 0.035";
			if (Jack)
				rest[3] = "0.097 0 0.035";
			GRAY_VehicleComms cabin = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
			if (cabin && cabin.PhoneAt(Seat))
			{
				ActionsManagerComponent actions = ActionsManagerComponent.Cast(mount.FindComponent(ActionsManagerComponent));
				string name = "gray_handset_right";
				if (Jack)
					name = "gray_handset_left";
				if (actions && actions.GetContext(name))
					rest[3] = m_Face.Plate.CoordToLocal(actions.GetContext(name).GetOrigin());
			}
			if (!m_View.ParkAt(m_Face.Plate, jack, rest, GRAY_ELead.HEADSET))
				Clear();
			return;
		}
		FitCups(m_Face.Plate, jack, device, Jack != 0);
	}

	protected void FitCups(IEntity plate, vector jack[4], IEntity device, bool other)
	{
		ResourceName model = "{32AD35CFD9131EAF}Assets/Items/Equipment/Radios/CommsWear/Headset_CT3.xob";
		if (GRAY_AudioStorage.Style(device) == GRAY_EHeadset.CREW)
			model = "{55CFF30184A82269}Assets/Items/Equipment/Radios/CommsWear/Headset_H161.xob";
		if (!m_View.RestHeadset(plate, jack, model, other))
			Clear();
	}
}
