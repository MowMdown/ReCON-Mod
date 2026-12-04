// ReCON_GasZones places and removes the gas zones ReCON asks for: a
// ContaminatedArea_Static set up the way vanilla's EffectAreaLoader sets up a
// cfgeffectarea.json zone (same particles and tint), any radius. Each is known
// by ReCON's tag for it. They aren't saved: after a restart ReCON places them
// again (it sees its tags missing from the world events).
class ReCON_GasZones
{
	protected static ref map<string, EffectArea> s_Zones = new map<string, EffectArea>();
	protected static bool s_StockRemoved; // DayZ's static zones were removed (SetStockOff)

	// SetStockOff, at every sync: on, removes DayZ's own static gas zones
	// (cfgeffectarea.json's ContaminatedArea_Static, not ReCON's); off
	// again, makes them again from that file. Dynamic ones (events.xml) are
	// left alone: the mission files turn those off.
	static void SetStockOff(bool on)
	{
		if (!on)
		{
			if (s_StockRemoved)
			{
				s_StockRemoved = false;
				EffectAreaLoader.CreateZones();
				ReCON_Log.Info("gas: DayZ's static gas zones made again");
			}
			return;
		}
		array<EffectArea> areas = new array<EffectArea>();
		ReCON_WorldEvents.Areas(areas);
		int n;
		foreach (EffectArea a : areas)
		{
			if (a.GetType() == "ContaminatedArea_Static" && TagOf(a) == "")
			{
				g_Game.ObjectDelete(a);
				n++;
			}
		}
		s_StockRemoved = true;
		if (n > 0)
			ReCON_Log.Info("gas: removed " + n + " of DayZ's static gas zones");
	}

	// Place makes zone tag at x, z with radius metres; "" when done, else
	// why not. y raises (positive) or lowers (negative, below the ground) its
	// centre that many metres from the ground there, where the terrain needs
	// it; 0 is on the ground, -30 (lower, no gas would reach the ground) to
	// 100. The gas reaches 30 m above its centre and 10 m
	// below. A tag already placed is replaced.
	static string Place(string tag, float x, float y, float z, float radius)
	{
		if (tag == "")
			return "no zone tag";
		if (radius < 10 || radius > 2000)
			return "radius must be 10 to 2000 m";
		if (y < -30 || y > 100)
			return "height must be -30 to 100 m from the ground";
		Remove(tag);

		EffectAreaParams p = new EffectAreaParams();
		p.m_ParamName = "ReCON " + tag;
		p.m_ParamTriggerType = "ContaminatedTrigger";
		p.m_ParamRadius = radius;
		p.m_ParamPosHeight = 30;
		p.m_ParamNegHeight = 10;
		p.m_ParamInnerRings = 0;
		p.m_ParamInnerSpace = 100;
		p.m_ParamOuterToggle = false;
		p.m_ParamOuterSpace = 0;
		p.m_ParamOuterOffset = 20;
		p.m_ParamVertLayers = 0;
		p.m_ParamVerticalOffset = 0;
		p.m_ParamPartId = ParticleList.GetParticleID("graphics/particles/contaminated_area_gas_bigass");
		p.m_ParamAroundPartId = ParticleList.GetParticleID("graphics/particles/contaminated_area_gas_around");
		p.m_ParamTinyPartId = ParticleList.GetParticleID("graphics/particles/contaminated_area_gas_around_tiny");
		p.m_ParamPpeRequesterType = "PPERequester_ContaminatedAreaTint";

		int flags = ECE_PLACE_ON_SURFACE;
		if (y != 0)
			flags = ECE_NONE; // ECE_PLACE_ON_SURFACE would put it back on the ground
		vector pos = Vector(x, g_Game.SurfaceRoadY(x, z) + y, z);
		EffectArea zone = EffectArea.Cast(g_Game.CreateObjectEx("ContaminatedArea_Static", pos, flags));
		if (!zone)
			return "the gas zone could not be made";
		zone.SetupZoneData(p);
		s_Zones.Set(tag, zone);
		return "";
	}

	// Remove deletes zone tag; "" when done (or it wasn't there).
	static string Remove(string tag)
	{
		EffectArea zone;
		if (!s_Zones.Find(tag, zone))
			return "";
		s_Zones.Remove(tag);
		if (zone)
			g_Game.ObjectDelete(zone);
		return "";
	}

	// TagOf is the tag of a zone ReCON placed ("" for any other).
	static string TagOf(EntityAI e)
	{
		foreach (string tag, EffectArea zone : s_Zones)
		{
			if (zone == e)
				return tag;
		}
		return "";
	}
};
