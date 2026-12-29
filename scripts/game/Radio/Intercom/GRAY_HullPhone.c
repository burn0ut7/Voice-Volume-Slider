//! An infantry telephone bolts to the hull. Its own physical context
//! supplies both the fixed plug plane and the resting receiver position.
class GRAY_HullPhone
{
	// Leave per-seat and third-party presentations alone.
	static bool Managed(IEntity mount, bool rack)
	{
		if (!mount)
			return false;
		if (rack)
		{
			GRAY_LeadOutlet port = GRAY_LeadOutlet.Find(mount, GRAY_ELead.RACK, null);
			return port && port.Cradle;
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
