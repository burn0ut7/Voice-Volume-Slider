modded class GRAY_VehicleComms
{
	[Attribute("0", UIWidgets.CheckBox, "A physical H-250 handset is installed on this rack")]
	bool RackHandset;
}

//! An infantry telephone uses its own fixed plug and resting receiver.
//! A field-line binding post alone is not a mounted handset.
class GRAY_HullPhone
{
	static bool RackFitted(IEntity mount)
	{
		if (!mount)
			return false;
		if (!Vehicle.Cast(mount))
			return true;
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		return fit && fit.RackHandset;
	}

	//------------------------------------------------------------------------------------------------
	// Leave per-seat and third-party presentations alone.
	static bool Managed(IEntity mount, bool rack)
	{
		if (!mount)
			return false;
		if (rack)
		{
			GRAY_LeadOutlet port = GRAY_LeadOutlet.Find(mount, GRAY_ELead.RACK, null);
			return port && port.Cradle && RackFitted(mount);
		}
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		return fit && !fit.ExteriorPhone.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	static bool Pose(IEntity mount, string context, out vector socket[4], out vector cradle[4])
	{
		if (!mount || context.IsEmpty())
			return false;
		GRAY_VehicleComms fit = GRAY_VehicleComms.Cast(mount.FindComponent(GRAY_VehicleComms));
		if (!fit || context != fit.ExteriorPhone)
			return false;
		ActionsManagerComponent actions = ActionsManagerComponent.Cast(mount.FindComponent(ActionsManagerComponent));
		if (!actions)
			return false;
		UserActionContext point = actions.GetContext(context);
		if (!point || !point.GetTransformationModel(socket))
			return false;
		Math3D.MatrixCopy(socket, cradle);
		cradle[3] = socket[3] + fit.ExteriorCradle.Multiply3(socket);
		return true;
	}
}
