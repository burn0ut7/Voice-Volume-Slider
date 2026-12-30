//! Physical fit is independent of radio ownership, vehicle power and RF kit.
modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.CheckBox, "Switch on the LS-671 when a receiver is installed", category: "ASIP installation")]
	bool GRAY_ASIPSpeakerOn;

	[Attribute("", UIWidgets.ResourceNamePicker, "Installed ASIP panel prefab. Empty uses the checked HMMWV fit or local inspection only. Does not issue a radio.", "et", category: "ASIP installation")]
	ResourceName GRAY_ASIPAssembly;

	[Attribute("0 0 0", UIWidgets.Coords, "Custom receiver origin in vehicle-local metres", category: "ASIP installation")]
	vector GRAY_ASIPOrigin;

	[Attribute("180 0 0", UIWidgets.Coords, "Custom receiver yaw, pitch and roll in degrees", category: "ASIP installation")]
	vector GRAY_ASIPAngles;
}

//! Default fit only for models whose dash and transmission tunnel have been checked.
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

	protected static GRAY_VehicleComms Custom(IEntity vehicle)
	{
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(vehicle.FindComponent(GRAY_VehicleComms));
		if (fit && !fit.GRAY_ASIPAssembly.IsEmpty())
			return fit;
		return null;
	}

	static void Local(IEntity vehicle, out vector adapter[4])
	{
		GRAY_VehicleComms fit = Custom(vehicle);
		if (fit)
		{
			Math3D.AnglesToMatrix(fit.GRAY_ASIPAngles, adapter);
			adapter[3] = fit.GRAY_ASIPOrigin;
			return;
		}
		Math3D.AnglesToMatrix("180 0 0", adapter);
		adapter[3] = "0.060 1.267 0.289";
	}

	static void Frame(IEntity vehicle, out vector transform[4])
	{
		vector base[4], adapter[4];
		vehicle.GetWorldTransform(base);
		Local(vehicle, adapter);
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
		Local(vehicle, transform);
		mount.SetLocalTransform(transform);
		mount.Update();
		return true;
	}

	static IEntity Attach(IEntity vehicle)
	{
		if (!Replication.IsServer() || !vehicle || vehicle.IsDeleted())
			return null;
		ResourceName path = "{FF75DAA9B5BB8627}prefabs/ASIP_Humr.et";
		GRAY_VehicleComms fit = Custom(vehicle);
		if (fit)
			path = fit.GRAY_ASIPAssembly;
		else if (!Humr(vehicle))
			return null;

		Resource res = Resource.Load(path);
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
