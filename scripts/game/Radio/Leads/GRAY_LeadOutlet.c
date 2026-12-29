enum GRAY_EHandsetPose
{
	HIDDEN,
	HOOK,
	HELD,
	HEADSET,
	STATION
}

enum GRAY_ELead
{
	HEADSET,
	RACK,
	SECOND,
	FEED
}

//! Optional per-seat override. A PointInfo can follow a moving panel or a turret bone.
[BaseContainerProps()]
class GRAY_LeadOutlet
{
	static const ResourceName U229 = "{6CE32104C4844AD6}Assets/Items/Equipment/Radios/RT1523/Plug_U229.xob";

	//------------------------------------------------------------------------------------------------
	static const ResourceName U329 = "{D01B9818001B494C}Assets/Items/Equipment/Radios/Intercom/Plug_U329.xob";

	static bool Locking(ResourceName plug)
	{
		return plug == U229 || plug == U329;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the visual object is shared. A display part has no inventory, actions, physics or replication.
	static IEntity Visual(IEntity parent, VObject mesh, TNodeId bone = -1)
	{
		if (!parent || !mesh)
			return null;
		IEntity part = GetGame().SpawnEntity(GenericEntity, parent.GetWorld());
		if (!part)
			return null;
		part.SetObject(mesh, "");
		part.ClearFlags(EntityFlags.TRACEABLE);
		part.SetFlags(EntityFlags.VISIBLE);
		parent.AddChild(part, bone, EAddChildFlags.AUTO_TRANSFORM);
		if (part.GetParent() == parent)
			return part;
		delete part;
		return null;
	}

	//------------------------------------------------------------------------------------------------
	static IEntity Part(IEntity parent, ResourceName model, TNodeId bone = -1)
	{
		if (model.IsEmpty())
			return null;
		Resource resource = Resource.Load(model);
		if (!resource || !resource.IsValid())
			return null;
		return Visual(parent, resource.GetResource().ToMeshObject(), bone);
	}

	[Attribute("0", UIWidgets.ComboBox, "Cable service", "", ParamEnumArray.FromEnum(GRAY_ELead))]
	int Service;

	[Attribute("", UIWidgets.EditBox, "Exact compartment name. Leave empty to serve any seat.")]
	string Seat;

	[Attribute("", UIWidgets.Object, "Socket face (+Z out), or the mounting point of the optional receiver")]
	ref PointInfo Socket;

	[Attribute("", UIWidgets.ResourceNamePicker, "Optional local receiver with an i_audio jack. Existing vehicle hardware takes priority.", "xob")]
	ResourceName Receiver;

	[Attribute("", UIWidgets.Auto, "Optional brackets and shelves in the receiver model's axes.")]
	ref array<ResourceName> Supports;

	[Attribute("", UIWidgets.Object, "Optional resting handset pose")]
	ref PointInfo Cradle;

	[Attribute("0", UIWidgets.EditBox, "Loose length between the two strain reliefs, metres. Zero selects the cable default.")]
	float Slack;

	//------------------------------------------------------------------------------------------------
	void Init(IEntity mount)
	{
		Socket.Init(mount);
		if (Cradle)
			Cradle.Init(mount);
	}

	//------------------------------------------------------------------------------------------------
	static GRAY_LeadOutlet Find(IEntity mount, int service, BaseCompartmentSlot seat)
	{
		GRAY_VehicleComms kit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (!kit || !kit.Outlets)
			return null;
		GRAY_LeadOutlet common;
		foreach (GRAY_LeadOutlet port : kit.Outlets)
		{
			if (!port || !port.Socket || port.Service != service)
				continue;
			if (port.Seat.IsEmpty())
				common = port;
			else if (seat && seat.GetCompartmentName() == port.Seat)
				return port;
		}
		return common;
	}

	//------------------------------------------------------------------------------------------------
	static bool Bone(IEntity item, string name, out vector pose[4])
	{
		if (!item || !item.GetAnimation())
			return false;
		Animation anim = item.GetAnimation();
		TNodeId index = anim.GetBoneIndex(name);
		return index != -1 && anim.GetBoneMatrix(index, pose);
	}

	//------------------------------------------------------------------------------------------------
	static bool SocketOn(IEntity owner, string name, IEntity mount, out vector mat[4])
	{
		vector local[4];
		if (!Bone(owner, name, local))
			return false;
		vector base[4], world[4], parent[4];
		owner.GetWorldTransform(base);
		Math3D.MatrixMultiply4(base, local, world);
		mount.GetWorldTransform(parent);
		Math3D.MatrixInvMultiply4(parent, world, mat);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static void Face(vector point, vector direction, out vector mat[4])
	{
		vector up = vector.Up;
		direction.Normalize();
		if (Math.AbsFloat(direction[1]) > 0.98)
			up = "0 0 1";
		Math3D.DirectionAndUpMatrix(direction, up, mat);
		mat[3] = point;
	}

	//------------------------------------------------------------------------------------------------
	//! Share the same feed between the range check and the visual. Older
	//! prefabs can have only an interaction point inside the pole.
	static bool Mast(IEntity mast, out vector local[4], out float barrel)
	{
		GRAY_GroundAntenna kit = GRAY_GroundAntenna.Of(mast);
		if (!kit)
			return false;
		barrel = Math.Clamp(kit.WrapRadius, 0, 0.9);
		if (Bone(mast, "i_cable", local))
			return true;
		if (kit.Feed)
		{
			kit.Feed.Init(mast);
			kit.Feed.GetModelTransform(local);
			return true;
		}
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(mast.FindComponent(ActionsManagerComponent));
		if (!actions || !actions.GetContext("radio"))
			return false;
		vector at = mast.CoordToLocal(actions.GetContext("radio").GetOrigin());
		TraceSphere trace = new TraceSphere();
		trace.Flags = TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerDefs.Default;
		trace.Include = mast;
		trace.Radius = 0.012;
		trace.Start = mast.CoordToParent(at + "0 0 -0.68");
		trace.End = mast.CoordToParent(at);
		if (mast.GetWorld().TraceMove(trace, null) < 1 && trace.TraceEnt == mast)
		{
			at = mast.CoordToLocal(trace.ContactPoint) + "0 0 -0.012";
			if (!barrel)
				barrel = Math.AbsFloat(at[2]);
		}
		Face(at, "0 0 -1", local);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! On a stock seat with hidden radio equipment, use the inboard side of
	//! the seat back. Never use the RF mast position for an audio connection.
	static void SeatJack(IEntity mount, BaseCompartmentSlot seat, int service, out vector mat[4])
	{
		vector base = mount.CoordToLocal(seat.GetPosition());
		float side = 1;
		if (base[0] > 0)
			side = -1;
		if (service == GRAY_ELead.HEADSET)
		{
			// Seat cushions are often absent from the chassis collision layer.
			// Probe the detailed model once, at bind time, from the inboard side.
			vector point = base + Vector(0.184 * side, 0.39, -0.316);
			vector outward = Vector(side, 0, 0);
			TraceSphere seatEdge = new TraceSphere();
			seatEdge.Flags = TraceFlags.ENTS;
			seatEdge.LayerMask = EPhysicsLayerPresets.Projectile;
			seatEdge.Include = mount;
			seatEdge.Radius = 0.005;
			seatEdge.Start = mount.CoordToParent(point + outward * 0.145);
			seatEdge.End = mount.CoordToParent(point - outward * 0.11);
			if (mount.GetWorld().TraceMove(seatEdge, null) < 1 && seatEdge.TraceEnt == mount)
			{
				vector frame[4];
				mount.GetWorldTransform(frame);
				vector normal = seatEdge.TraceNorm.InvMultiply3(frame);
				if (vector.Dot(normal, outward) > 0.84)
				{
					point = mount.CoordToLocal(seatEdge.ContactPoint) - normal * 0.004;
					outward = normal;
				}
			}
			Face(point, outward, mat);
			return;
		}
		float y = 0.255;
		if (service == GRAY_ELead.SECOND)
			y += 0.12;
		Face(base + Vector(0.19 * side, y, -0.18), Vector(side, 0, 0.34), mat);
	}
}
