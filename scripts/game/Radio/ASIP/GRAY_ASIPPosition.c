//! Only allow models whose dash and transmission tunnel have been checked.
//! TB 11-5820-890-20-27 figures 5-1 and 5-4 locate the support. These are
//! model-local metres for the game seats, not survey data for a real HMMWV.
class GRAY_ASIPPosition
{
	static bool Humr(IEntity vehicle)
	{
		if (!vehicle || !vehicle.GetPrefabData())
			return false;
		string path = vehicle.GetPrefabData().GetPrefabName().GetPath();
		path.ToLower();
		switch (path)
		{
			case "prefabs/vehicles/wheeled/m998/m1025.et":
			case "prefabs/vehicles/wheeled/m998/m1025_armed_m2hb.et":
			case "prefabs/vehicles/wheeled/m998/m998_covered.et":
			case "prefabs/vehicles/wheeled/m998/m998_covered_long.et":
			case "prefabs/vehicles/wheeled/m998/m998_uncovered.et":
				return true;
		}
		return false;
	}

	static void Local(out vector adapter[4])
	{
		Math3D.AnglesToMatrix("180 0 0", adapter);
		adapter[3] = "0.060 1.267 0.289";
	}

	static void Frame(IEntity vehicle, out vector transform[4])
	{
		vector base[4], adapter[4];
		vehicle.GetWorldTransform(base);
		Local(adapter);
		Math3D.MatrixMultiply4(base, adapter, transform);
	}

	// Parent node streaming orders the vehicle before this child. Enfusion
	// does not itself reproduce a scripted AddChild on the receiving peer.
	static bool Secure(IEntity vehicle, IEntity mount)
	{
		if (!vehicle || !mount || vehicle.IsDeleted() || mount.IsDeleted())
			return false;
		if (!mount.GetParent())
			vehicle.AddChild(mount, -1, EAddChildFlags.AUTO_TRANSFORM);
		if (mount.GetParent() != vehicle)
			return false;

		// Do not derive a permanent local offset from the world matrix of
		// a suspension that is still interpolating on a joining client.
		vector transform[4];
		Local(transform);
		mount.SetLocalTransform(transform);
		mount.Update();
		return true;
	}

	static IEntity Attach(IEntity vehicle)
	{
		if (!Replication.IsServer() || !Humr(vehicle))
			return null;
		Resource res = Resource.Load("{FF75DAA9B5BB8627}prefabs/ASIP_Humr.et");
		if (!res || !res.IsValid())
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Frame(vehicle, params.Transform);
		IEntity mount = GetGame().SpawnEntityPrefab(res, vehicle.GetWorld(), params);
		if (!mount)
			return null;

		// The hierarchy follows suspension and hull motion without an update
		// loop. There is no second radio, rigid body or inventory item here.
		GRAY_ASIPHousing panel = GRAY_ASIPHousing.Cast(mount.FindComponent(GRAY_ASIPHousing));
		if (panel && Secure(vehicle, mount))
		{
			panel.Fasten(vehicle);
			return mount;
		}
		SCR_EntityHelper.DeleteEntityAndChildren(mount);
		return null;
	}
}
