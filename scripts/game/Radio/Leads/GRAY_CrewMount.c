//! A rear-face installation in vehicle space. Authored sockets have priority.
//! Unspecified seats sample only their own vehicle, once on fitting.
class GRAY_CrewMount
{
	static const ResourceName MASTER = "{289B7180483B2CDF}Assets/Items/Equipment/Radios/Intercom/Intercom_AM1780.xob";
	static const ResourceName DROP = "{B08D90ED879A9D7D}Assets/Items/Equipment/Radios/Intercom/Bracket_Drop.xob";
	static const ResourceName TRAY = "{F547632726834B2A}Assets/Items/Equipment/Radios/Intercom/Bracket_Slope.xob";
	static const ResourceName LEGACY = "{B913DC70CC574789}Assets/Items/Equipment/Radios/Intercom/Intercom_C2298.xob";
	static const ResourceName MODERN = "{E477FDA83F7148C4}Assets/Items/Equipment/Radios/Intercom/Intercom_C12357.xob";
	static const ResourceName OUTLET = "{50500B92F05D41F4}Assets/Items/Equipment/Radios/Intercom/Outlet_Audio.xob";

	//------------------------------------------------------------------------------------------------
	//! New terminal types can ship independently of their art. Never
	//! attach an unrelated US dial set or look for a missing jack bone.
	static int Supported(int model)
	{
		if (model == GRAY_ECrewModel.C2298 || model == GRAY_ECrewModel.FFCS)
			return model;
		return GRAY_ECrewModel.GENERIC;
	}

	//------------------------------------------------------------------------------------------------
	static ResourceName Mesh(int model)
	{
		if (model == 1)
			return LEGACY;
		if (model == 2)
			return MODERN;
		return OUTLET;
	}

	//------------------------------------------------------------------------------------------------
	//! The Humvee installation clears the shelf, steering wheel and gear lever.
	//! The underside needs the plug, its withdrawal stroke and first bend
	//! to clear the sloping transmission tunnel below the vents.
	protected static bool Humvee(vector base, out vector pose[4])
	{
		// The front seat pans rake back 13 degrees. Tip the 35 degree tray
		// toward the rear passenger and leave the boot above the knee.
		if (base[2] < -0.57 && base[2] > -0.90)
		{
			vector rear = "-0.610 1.162 -0.285";
			if (base[0] > 0)
				rear = "0.636 1.162 -0.285";
			GRAY_LeadOutlet.Face(rear, "0 0.375 -0.927", pose);
			return true;
		}
		if (base[2] > -0.35)
		{
			vector p = "-0.16 1.269 0.561";
			if (base[0] > 0)
				p = "0.304 1.269 0.561";
			GRAY_LeadOutlet.Face(p, "0 0 -1", pose);
			return true;
		}
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Locate both fixed faces already painted on the LAV turret. Bind
	//! against the occupied joint so both sights and cables follow traverse.
	static bool Turret(IEntity mount, BaseCompartmentSlot seat, out vector pose[4], out TNodeId node)
	{
		node = -1;
		IEntity holder = seat.GetOwner();
		if (!holder || holder == mount || !holder.GetAnimation() || !holder.GetPrefabData())
			return false;
		string make = holder.GetPrefabData().GetPrefabName();
		bool humvee = make.Contains("/M998/") && make.Contains("M1025_gun_mount");
		if (!humvee && !make.Contains("/LAV25/"))
			return false;
		PointInfo slot = seat.GetPassengerPointInfo();
		if (!slot)
			return false;
		string bone = slot.GetBoneName();
		if (bone != "gunner_idle" && bone != "commander_idle")
			return false;
		if (humvee)
			bone = "v_turret_01";
		node = holder.GetAnimation().GetBoneIndex(bone);
		if (node == -1)
			return false;
		if (humvee)
			GRAY_LeadOutlet.Face("0.240 0.06187 0.224", "-0.012 1 -0.008", pose);
		else if (bone == "gunner_idle")
			GRAY_LeadOutlet.Face("-0.3154 0.97256 0.28294", "0.916 -0.401 0", pose);
		else
		{
			// The eyepiece covers the original face. Cant the station down
			// from the ring to keep the selector and both sockets in sight.
			GRAY_LeadOutlet.Face("0.279 0.617 0.257", "-0.652 0.608 -0.45", pose);
		}
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool Sloped(IEntity mount, BaseCompartmentSlot seat, TNodeId node)
	{
		if (!mount.GetPrefabData())
			return false;
		string path = mount.GetPrefabData().GetPrefabName();
		vector base = mount.CoordToLocal(seat.GetPosition());
		if (path.Contains("/M998/"))
			return node == -1 && base[2] < -0.57 && base[2] > -0.90;
		if (!path.Contains("/LAV25/"))
			return false;
		if (node != -1)
			return seat.GetPassengerPointInfo().GetBoneName() == "commander_idle";
		return base[2] < -1.35;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Lav(vector base, out vector pose[4])
	{
		if (base[2] > 1)
		{
			GRAY_LeadOutlet.Face("-0.083 1.565 1.868", "-1 0 0", pose);
			return true;
		}
		if (base[2] > -1.35)
			return false;
		// Keep the 208 mm trays off the extinguisher, stowage lids and
		// vision blocks. All six use the same 35 degree hull section.
		float y = 1.541;
		float z = -1.453;
		float side = 1;
		if (base[0] < 0)
		{
			side = -1;
			if (base[2] < -2.2)
				z = -2.462;
			else if (base[2] < -1.8)
			{
				// Between the periscopes and above the stowage tube.
				y = 1.656;
				z = -1.734;
			}
		}
		else if (base[2] < -2.2)
		{
			// Both jacks must clear the forward corner of the tool box
			// even with the longer plug fully drawn out.
			y = 1.703;
			z = -2.212;
		}
		else if (base[2] < -1.8)
		{
			y = 1.656;
			z = -1.765;
		}
		float x = 1.039 - 0.698 * (y - 1.47);
		GRAY_LeadOutlet.Face(Vector(x * side, y, z), Vector(-side, 0, 0), pose);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Shoot from the occupant towards a nearby wall. Reject glass above eye
	//! level and grazing hits. Never use the ground or a passing vehicle.
	static bool Surface(IEntity mount, BaseCompartmentSlot seat, out vector pose[4])
	{
		vector world[4];
		mount.GetWorldTransform(world);
		vector base = mount.CoordToLocal(seat.GetPosition());
		vector front = "0 0 1";
		PointInfo frame = seat.GetPassengerPointInfo();
		if (frame)
			front = frame.GetWorldTransformAxis(2).InvMultiply3(world);
		front[1] = 0;
		if (front.LengthSq() < 0.01)
			front = "0 0 1";
		else
			front.Normalize();
		vector side = vector.Up * front;
		if (vector.Dot(base, side) < 0)
			side = -side;
		TraceParam ray = new TraceParam();
		ray.Include = mount;
		ray.Flags = TraceFlags.ENTS;
		ray.LayerMask = EPhysicsLayerPresets.Projectile;
		vector eye = base + "0 0.483 0";
		ray.Start = mount.CoordToParent(eye);
		for (int i = 0; i < 4; i++)
		{
			vector dir = front + side * 0.32;
			if (i == 1)
				dir = side + front * 0.56;
			else if (i == 2)
				dir = front - side * 0.53;
			else if (i == 3)
				dir = front * 0.41 - side;
			dir.Normalize();
			ray.End = mount.CoordToParent(eye + dir * 0.93);
			float fraction = mount.GetWorld().TraceMove(ray, null);
			if (fraction >= 1 || fraction < 0.24 || ray.TraceEnt != mount)
				continue;
			vector normal = ray.TraceNorm.InvMultiply3(world);
			if (vector.Dot(normal, dir) > -0.53 || Math.AbsFloat(normal[1]) > 0.62)
				continue;
			GRAY_LeadOutlet.Face(mount.CoordToLocal(ray.ContactPoint) - normal * 0.001, normal, pose);
			return true;
		}
		GRAY_LeadOutlet.SeatJack(mount, seat, GRAY_ELead.HEADSET, pose);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	static bool Location(IEntity mount, BaseCompartmentSlot seat, out vector pose[4])
	{
		if (!mount || !seat)
			return false;
		GRAY_LeadOutlet port = GRAY_LeadOutlet.Find(mount, GRAY_ELead.HEADSET, seat);
		if (port)
		{
			port.Socket.Init(mount);
			port.Socket.GetModelTransform(pose);
			return true;
		}
		vector base = mount.CoordToLocal(seat.GetPosition());
		if (mount.GetPrefabData())
		{
			string path = mount.GetPrefabData().GetPrefabName();
			if (path.Contains("/M998/") && Humvee(base, pose))
				return true;
			if (path.Contains("/LAV25/") && Lav(base, pose))
				return true;
		}
		Surface(mount, seat, pose);
		return true;
	}
}
