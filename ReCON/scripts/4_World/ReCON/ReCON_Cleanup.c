// ReCON_Cleanup finds or removes what lies in a box on the map: items,
// bodies, zombies, animals, empty vehicles, and what players placed (bases,
// tents, storage, traps). Never live players or what they carry (see Kind).
class ReCON_Cleanup
{
	static const float MAX_SIDE = 1000; // meters
	static const int MAX_FOUND = 1000;

	// Run does c (see ReCON_Command.cleanup): a search lists what matched in
	// list; a removal deletes c.ids. count is how many matched or went.
	static string Run(ReCON_Command c, out int count, array<ref ReCON_Found> list)
	{
		float x1 = Math.Min(c.x, c.x2);
		float x2 = Math.Max(c.x, c.x2);
		float z1 = Math.Min(c.z, c.z2);
		float z2 = Math.Max(c.z, c.z2);
		if (x2 - x1 < 1 || z2 - z1 < 1)
			return "draw a bigger box";
		if (x2 - x1 > MAX_SIDE || z2 - z1 > MAX_SIDE)
			return "the box can be " + MAX_SIDE + " m across at most";
		vector center = Vector((x1 + x2) / 2, 0, (z1 + z2) / 2);
		center[1] = g_Game.SurfaceY(center[0], center[2]);
		float radius = Math.Sqrt((x2 - x1) * (x2 - x1) + (z2 - z1) * (z2 - z1)) / 2;
		array<Object> objects = new array<Object>();
		g_Game.GetObjectsAtPosition3D(center, radius, objects, null);

		bool remove = c.value != 0;
		if (remove && (!c.ids || c.ids.Count() == 0))
			return "pick what to remove";
		foreach (Object o : objects)
		{
			vector p = o.GetPosition();
			if (p[0] < x1 || p[0] > x2 || p[2] < z1 || p[2] > z2)
				continue;
			string kind = Kind(o);
			if (kind == "")
				continue;
			if (remove)
			{
				if (c.ids.Find(o.GetID()) < 0)
					continue;
				g_Game.ObjectDelete(o);
				count++;
				continue;
			}
			count++;
			if (list.Count() >= MAX_FOUND)
				continue;
			ReCON_Found f = new ReCON_Found();
			f.id = o.GetID();
			f.type = o.GetType();
			f.name = o.GetDisplayName();
			f.kind = kind;
			f.x = p[0];
			f.z = p[2];
			list.Insert(f);
		}
		return "";
	}

	// Kind is what o counts as (item, body, zombie, animal, vehicle, base,
	// tent, storage, trap), or "" when it must never be removed: a live
	// player, anything carried or inside something, a vehicle with someone
	// in it, and the map's own buildings, trees and rocks.
	protected static string Kind(Object o)
	{
		EntityAI e = EntityAI.Cast(o);
		if (!e || e.GetHierarchyParent() || Building.Cast(e))
			return "";
		PlayerBase pb = PlayerBase.Cast(e);
		if (pb)
		{
			if (!pb.IsAlive())
				return "body";
			return "";
		}
		ZombieBase z = ZombieBase.Cast(e);
		if (z)
		{
			if (z.IsAlive())
				return "zombie";
			return "body";
		}
		AnimalBase a = AnimalBase.Cast(e);
		if (a)
		{
			if (a.IsAlive())
				return "animal";
			return "body";
		}
		if (Transport.Cast(e))
		{
			if (ReCON_Vehicles.Crew(e) > 0)
				return "";
			return "vehicle";
		}
		if (!ItemBase.Cast(e))
			return "";
		if (BaseBuildingBase.Cast(e))
			return "base";
		if (TentBase.Cast(e))
			return "tent";
		if (TrapBase.Cast(e))
			return "trap";
		if (ReCON_PlacedObjects.All().Find(e) >= 0 && e.GetInventory() && e.GetInventory().GetCargo())
			return "storage";
		return "item";
	}
};
