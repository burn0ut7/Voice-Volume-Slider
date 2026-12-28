#ifdef ENABLE_DIAG
// One row per measured path, on explicit save only. Keep the established
// gameplay and voice trace schemas unchanged.
class GRAY_RayLog
{
	static const string FILE = "$profile:RadioReflectionsV2.csv";

	//------------------------------------------------------------------------------------------------
	protected static FileHandle Open()
	{
		bool header = !FileIO.FileExists(FILE);
		FileHandle output = FileIO.OpenFile(FILE, FileMode.APPEND);
		if (output && header)
		{
			string columns = "world_ms,live,sender,selected,khz,remote,tx_flat,rx_flat,fit_age_ms,reads,signal_dbm,open_margin_db,lead_db,status,applied_db";
			columns += ",projected,confirmed_db,candidate_db,material,rough_m,first_m,last_m,wave_m,direct_m,leg_a_m,leg_b_m,extra_m,hit_x,hit_y,hit_z";
			columns += ",fresnel_re,fresnel_im,phase_deg,incident,re,im,return_power,cross_power,weight,opposition_n,nearest_rx_delta_m,nearest_db";
			columns += ",requests,verified,deferred,expired,crossings,measurements,reused,receiver_ms";
			output.WriteLine(columns);
		}
		return output;
	}

	//------------------------------------------------------------------------------------------------
	static string Row(GRAY_FieldLink link, float now, GRAY_RadioField field = null)
	{
		GRAY_GroundRay ray = link.Real.Ground;
		string status = "No clear ground bounce";
		if (!GRAY_RadioRealism.GroundReflection())
			status = "Off";
		else if (ray)
			status = ray.Status();
		bool selected = field && field.Heard() == link;
		float margin = link.ReceivedDbm + link.Real.Total - link.Squelch();
		string line = string.Format("%1,%2,%3,%4,%5,%6,%7,%8", now, field != null, link.Sender, selected, link.KHz, link.Remote, link.TxFit < 0, link.RxFit < 0);
		string age;
		if (ray && ray.Fitted)
			age = "" + Math.Max(0, now - link.Real.FittedAt);
		line += string.Format(",%1,%2,%3,%4,%5,%6,%7", age, link.Reads, link.Reception.Signal, margin, link.Reception.Lead, status, link.Real.Lobe);
		if (ray && ray.Fitted)
		{
			line += string.Format(",%1,%2,%3,%4,%5,%6,%7,%8", ray.Projected, ray.Confirmed, ray.Value, ray.Surface(), ray.Roughness, ray.First, ray.Last, link.Path.Wavelength);
			if (!ray.LeftPatch())
				line += string.Format(",%1,%2,%3,%4,%5,%6,%7", ray.Direct, ray.LegA, ray.LegB, ray.Excess, ray.Hit[0], ray.Hit[1], ray.Hit[2]);
			else
				line += ",,,,,,,";
		}
		else
			line += ",,,,,,,,,,,,,,,";
		if (ray && ray.Reason == GRAY_GroundRay.CLEAR)
		{
			line += string.Format(",%1,%2,%3,%4,%5,%6", ray.CoefficientX, ray.CoefficientY, ray.Phase(), ray.Incident, ray.ReturnedX, ray.ReturnedY);
			float power = ray.ReturnedX * ray.ReturnedX + ray.ReturnedY * ray.ReturnedY;
			GRAY_RayScan scan = new GRAY_RayScan();
			scan.Sweep(link);
			line += string.Format(",%1,%2,%3,%4", power, 2 * ray.Incident * ray.ReturnedX, ray.Weight, scan.Dips.Count());
			if (scan.Nearest >= 0)
			{
				vector point = scan.Dips[scan.Nearest];
				line += string.Format(",%1,%2", point[0], point[1]);
			}
			else
				line += ",,";
		}
		else
			line += ",,,,,,,,,,,,";
		if (field)
		{
			line += string.Format(",%1,%2,%3,%4", field.RayRequests, field.RayChecks, field.RayDeferred, field.RayExpired);
			line += string.Format(",%1,%2,%3,%4", field.RayCrossings, field.RaySamples, field.RayReused, field.Meter.WorkMs);
		}
		else
			line += ",,,,,,,,";
		return line;
	}

	//------------------------------------------------------------------------------------------------
	static bool Save(float now, GRAY_FieldLink probe = null, GRAY_RadioField field = null)
	{
		if (!probe && !field)
			return false;
		FileHandle output = Open();
		if (!output)
			return false;
		if (probe && probe.Ready)
			output.WriteLine(Row(probe, now, field));
		else if (field)
		{
			foreach (GRAY_FieldLink link : field.Links)
			{
				if (link.Ready && link.Reception.Ready && now - link.Last < GRAY_RadioField.ROUTE_MS)
					output.WriteLine(Row(link, now, field));
			}
		}
		output.Close();
		return true;
	}
}
#endif
