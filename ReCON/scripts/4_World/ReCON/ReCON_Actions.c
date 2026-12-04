// ReCON_Actions runs one command from ReCON on the server.
class ReCON_Actions
{
	// The vehicle the last SpawnVehicleAt made (null when it made none).
	protected static EntityAI s_LastVehicle;

	static ReCON_Result Run(ReCON_Command c)
	{
		ReCON_Result r = new ReCON_Result();
		r.id = c.id;
		if (c.action == "spawnAt")
		{
			r.error = SpawnAt(c.text, c.value, c.x, c.z);
			r.ok = r.error == "";
			ReCON_Log.Info(c.action + " " + c.text + " at " + c.x + ", " + c.z + ": " + ResultText(r));
			return r;
		}
		if (c.action == "removeEntity")
		{
			r.error = ReCON_Vehicles.RemoveByID(c.text, c.stat);
			r.ok = r.error == "";
			ReCON_Log.Info(c.action + " " + c.text + " (" + c.stat + "): " + ResultText(r));
			return r;
		}
		if (c.action == "deleteVehicle")
		{
			r.error = ReCON_Vehicles.Delete(c.text);
			r.ok = r.error == "";
			ReCON_Log.Info(c.action + " " + c.text + ": " + ResultText(r));
			return r;
		}
		if (c.action == "deleteAnimal")
		{
			r.error = ReCON_Predators.Delete(c.text);
			r.ok = r.error == "";
			ReCON_Log.Info(c.action + " " + c.text + ": " + ResultText(r));
			return r;
		}
		if (c.action == "gasZone" || c.action == "gasZoneRemove")
		{
			if (c.action == "gasZone")
				r.error = ReCON_GasZones.Place(c.text, c.x, c.y, c.z, c.value);
			else
				r.error = ReCON_GasZones.Remove(c.text);
			r.ok = r.error == "";
			r.entity = c.text;
			ReCON_Log.Info(c.action + " " + c.text + " at " + c.x + ", " + c.y + ", " + c.z + " (" + c.value + " m): " + ResultText(r));
			return r;
		}
		if (c.action == "broadcast")
		{
			r.count = Broadcast(c.title, c.text, c.seconds);
			r.ok = r.count >= 0;
			if (!r.ok)
				r.error = "no message";
			ReCON_Log.Info(c.action + " to " + r.count + ": " + ResultText(r));
			return r;
		}
		if (c.action == "cleanup")
		{
			int found;
			r.error = ReCON_Cleanup.Run(c, found, r.found);
			r.count = found;
			r.ok = r.error == "";
			ReCON_Log.Info(c.action + " (" + c.value + "): " + found + ", " + ResultText(r));
			return r;
		}
		if (ReCON_WorldControl.IsWorldAction(c.action))
		{
			r.error = ReCON_WorldControl.Run(c);
			r.ok = r.error == "";
			ReCON_Log.Info(c.action + ": " + ResultText(r));
			return r;
		}
		// Reading a player's files: online or not.
		if (c.action == "itemHistory")
		{
			r.error = ReCON_ItemHistory.Read(c.steamId, r.history);
			r.count = r.history.Count();
			r.ok = r.error == "";
			return r;
		}
		if (c.action == "deathSave")
		{
			ReCON_DeathSave s = ReCON_DeathSaves.Load(c.text);
			if (!s || s.steamId != c.steamId)
				r.error = "that save is gone (saves are kept " + ReCON_DeathSaves.s_KeepDays + " days)";
			else
			{
				r.save = s;
				r.count = ReCON_DeathSaves.Count(s.items);
			}
			r.ok = r.error == "";
			return r;
		}
		if (c.action == "lastInventory")
		{
			int seenAt;
			r.error = ReCON_LastInventory.Read(c.steamId, r.inventory, seenAt);
			r.at = seenAt;
			r.count = ReCON_DeathSaves.Count(r.inventory);
			r.ok = r.error == "";
			return r;
		}
		PlayerBase p = ReCON_Players.BySteamId(c.steamId);
		if (!p)
		{
			r.error = "the player isn't online";
			return r;
		}
		if (!p.IsAlive())
		{
			r.error = "the player is dead";
			return r;
		}
		string err;
		PlayerBase to;
		vector at;
		int restored;
		switch (c.action)
		{
			case "heal":
				Heal(p);
				break;
			case "dry":
				Dry(p);
				break;
			case "kill":
				p.m_ReCON_AdminKill = true;
				p.SetAllowDamage(true); // god mode would keep them alive
				p.SetHealth(0);
				break;
			case "teleport":
				err = Teleport(p, c.x, c.y, c.z);
				if (err == "" && c.text == "face")
					Face(p, c.value);
				break;
			case "teleportTo":
				to = ReCON_Players.BySteamId(c.target);
				if (!to)
					err = "the player to go to isn't online";
				else
				{
					at = to.GetPosition();
					err = Teleport(p, at[0] + 1, at[1], at[2] + 1);
				}
				break;
			case "set":
				err = SetStat(p, c.stat, c.value);
				break;
			case "message":
				err = Message(p, c.title, c.text, c.seconds);
				break;
			case "spawn":
				s_LastVehicle = null;
				err = Spawn(p, c.text, c.value, c.stat);
				// A vehicle: say which (by persistent ID), and replace the
				// one named, now that the new one exists.
				if (err == "" && s_LastVehicle)
				{
					r.entity = ReCON_Vehicles.PersistentID(s_LastVehicle);
					if (c.replace != "")
						ReCON_Vehicles.Replace(c.replace, c.replaceType, s_LastVehicle);
				}
				break;
			case "restore":
				err = ReCON_Restore.Run(p, c.items, c.condition, c.clear);
				break;
			case "equip":
				err = ReCON_Equip.Run(p, c.text, c.stat, c.target.ToInt(), c.ammo);
				break;
			case "restoreDeath":
				err = ReCON_DeathSaves.Restore(p, c.text, c.ids, restored);
				r.count = restored;
				break;
			case "condition":
				err = SetCondition(p, c.text.ToInt(), (int)c.value);
				break;
			case "god":
				p.SetAllowDamage(c.value == 0);
				break;
			case "aiIgnore":
				p.m_ReCON_AIIgnore = c.value != 0;
				break;
			case "freeze":
				err = Freeze(p, c.value != 0);
				break;
			case "cure":
				err = Cure(p, c.text, (int)c.value);
				break;
			case "curse":
				err = Curse(p, c.text);
				break;
			default:
				err = "unknown action " + c.action;
				break;
		}
		r.ok = err == "";
		r.error = err;
		if (r.ok && c.notice != "" && p && p.GetIdentity())
			NotificationSystem.SendNotificationToPlayerIdentityExtended(p.GetIdentity(), 5, "Admin", c.notice);
		ReCON_Log.Info(c.action + " " + c.steamId + ": " + ResultText(r));
		return r;
	}

	protected static string ResultText(ReCON_Result r)
	{
		if (r.ok)
			return "done";
		return r.error;
	}

	// Heal restores health, blood, shock, food, water and stamina; stops
	// bleeding; cures illnesses and their symptoms; mends broken legs; and
	// wakes them if knocked out. A player another tool made invulnerable is
	// made vulnerable for the moment, or the health changes don't stick.
	// Modelled on Community Online Tools' heal (COT, by Jacob_Mango and
	// contributors, CC BY-SA 4.0; no COT code copied; see NOTICE).
	static void Heal(PlayerBase p)
	{
		bool allowDamage = p.GetAllowDamage();
		if (!allowDamage)
			p.SetAllowDamage(true);
		DamageSystem.ResetAllZones(p);
		if (p.GetStatWater())
			p.GetStatWater().Set(p.GetStatWater().GetMax());
		if (p.GetStatEnergy())
			p.GetStatEnergy().Set(p.GetStatEnergy().GetMax());
		if (p.GetStaminaHandler())
			p.GetStaminaHandler().SetStamina(GameConstants.STAMINA_MAX);
		if (p.GetBleedingManagerServer())
			p.GetBleedingManagerServer().RemoveAllSources();
		p.RemoveAllAgents();
		if (p.GetModifiersManager())
			p.GetModifiersManager().DeactivateAllModifiers(); // symptoms; they come back only if their cause does
		if (p.GetBrokenLegs() != eBrokenLegs.NO_BROKEN_LEGS)
			p.SetBrokenLegs(eBrokenLegs.NO_BROKEN_LEGS);
		if (p.IsUnconscious())
			DayZPlayerSyncJunctures.SendPlayerUnconsciousness(p, false);
		if (!allowDamage)
			p.SetAllowDamage(false);
	}

	// Freeze holds them where they stand (HoldFrozen puts them back), or
	// lets them go. A server mod can't stop their keys, only move them back.
	static string Freeze(PlayerBase p, bool on)
	{
		if (on && p.IsInVehicle())
			return "they are in a vehicle";
		p.m_ReCON_Frozen = on;
		p.m_ReCON_FrozenAt = p.GetPosition();
		if (on && Frozen().Find(p) < 0)
			Frozen().Insert(p);
		return "";
	}

	// Frozen is the players held; made on first use (like ReCON_PlacedObjects.All).
	protected static ref array<PlayerBase> s_Frozen;
	protected static array<PlayerBase> Frozen()
	{
		if (!s_Frozen)
			s_Frozen = new array<PlayerBase>();
		return s_Frozen;
	}

	// HoldFrozen puts frozen players who moved back where they were frozen
	// (ReCON_Module calls it a few times a second).
	static void HoldFrozen()
	{
		array<PlayerBase> frozen = Frozen();
		for (int i = frozen.Count() - 1; i >= 0; i--)
		{
			PlayerBase p = frozen[i];
			if (!p || !p.m_ReCON_Frozen || !p.IsAlive() || !p.GetIdentity())
			{
				if (p)
					p.m_ReCON_Frozen = false;
				frozen.Remove(i);
				continue;
			}
			if (vector.DistanceSq(p.GetPosition(), p.m_ReCON_FrozenAt) > 0.04)
				p.SetPosition(p.m_ReCON_FrozenAt);
		}
	}

	// Cure takes away one ailment: bleeding (every wound), broken legs,
	// knocked out, restrained (the restraints are deleted), or one illness
	// (its eAgents bit).
	static string Cure(PlayerBase p, string what, int agent)
	{
		bool allowDamage = p.GetAllowDamage();
		if (!allowDamage)
			p.SetAllowDamage(true);
		string err;
		switch (what)
		{
			case "bleeding":
				if (p.GetBleedingManagerServer())
					p.GetBleedingManagerServer().RemoveAllSources();
				break;
			case "legs":
				array<string> legZones = {"LeftLeg", "RightLeg", "LeftFoot", "RightFoot"};
				foreach (string zone : legZones)
					p.SetHealth(zone, "Health", p.GetMaxHealth(zone, "Health"));
				p.SetBrokenLegs(eBrokenLegs.NO_BROKEN_LEGS);
				break;
			case "unconscious":
				p.SetHealth("", "Shock", p.GetMaxHealth("", "Shock"));
				if (p.IsUnconscious())
					DayZPlayerSyncJunctures.SendPlayerUnconsciousness(p, false);
				break;
			case "restrained":
				if (!p.IsRestrained())
					break;
				EntityAI cuffs = p.GetItemInHands();
				if (cuffs)
					cuffs.Delete();
				p.SetRestrained(false);
				break;
			case "illness":
				if (agent <= 0)
					err = "pick an illness";
				else
					p.RemoveAgent(agent);
				break;
			default:
				err = "unknown ailment " + what;
				break;
		}
		if (!allowDamage)
			p.SetAllowDamage(false);
		return err;
	}

	// Curse hurts them on purpose: bleed (one more cut each time), legs
	// (broken), knockout (shock to 0, so they wake the usual way). Not in
	// god mode.
	static string Curse(PlayerBase p, string what)
	{
		if (!p.GetAllowDamage())
			return "they are in god mode";
		string err;
		switch (what)
		{
			case "bleed":
				BleedingSourcesManagerServer bm = p.GetBleedingManagerServer();
				if (!bm)
				{
					err = "they can't bleed";
					break;
				}
				// Bleeding zones (BleedingSourcesManagerBase.Init); one that
				// already bleeds is skipped.
				array<string> spots = {"LeftForeArm", "RightForeArm", "LeftArm", "RightArm", "LeftLeg", "RightLeg",
					"LeftUpLeg", "RightUpLeg", "LeftShoulder", "RightShoulder", "Spine1", "Spine2", "Pelvis", "LeftFoot", "RightFoot"};
				int start = Math.RandomInt(0, spots.Count());
				bool cut;
				for (int i = 0; i < spots.Count() && !cut; i++)
					cut = bm.AttemptAddBleedingSourceBySelection(spots[(start + i) % spots.Count()]);
				if (!cut)
					err = "they can't take another cut";
				break;
			case "legs":
				// The game's broken legs: its modifier knocks them prone and
				// shows the fracture (SetBrokenLegs alone doesn't). Every press
				// breaks them again (off and on, as COT). The game has one
				// broken state for both legs; Cure's legs mends them.
				ModifiersManager mm = p.GetModifiersManager();
				if (!mm)
				{
					err = "their legs can't break";
					break;
				}
				if (mm.IsModifierActive(eModifiers.MDF_BROKEN_LEGS))
					mm.DeactivateModifier(eModifiers.MDF_BROKEN_LEGS);
				mm.ActivateModifier(eModifiers.MDF_BROKEN_LEGS);
				break;
			case "knockout":
				p.SetHealth("", "Shock", 0);
				break;
			default:
				err = "unknown curse " + what;
				break;
		}
		return err;
	}

	// Broadcast shows a message on everyone's screen; how many got it (-1:
	// no message).
	static int Broadcast(string title, string text, float seconds)
	{
		if (text == "")
			return -1;
		if (title == "")
			title = "Server";
		if (seconds <= 0)
			seconds = 8;
		array<Man> men = new array<Man>();
		g_Game.GetPlayers(men);
		int n;
		foreach (Man man : men)
		{
			if (!man.GetIdentity())
				continue;
			NotificationSystem.SendNotificationToPlayerIdentityExtended(man.GetIdentity(), seconds, title, text);
			n++;
		}
		return n;
	}

	// Dry makes them and everything they carry (clothes first of all: wet
	// clothes are what chill them) bone dry.
	static void Dry(PlayerBase p)
	{
		if (p.GetStatWet())
			p.GetStatWet().Set(0);
		array<EntityAI> items = new array<EntityAI>();
		p.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
		EntityAI hands = p.GetItemInHands();
		if (hands)
		{
			array<EntityAI> held = new array<EntityAI>();
			hands.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, held);
			items.InsertAll(held);
		}
		foreach (EntityAI e : items)
		{
			ItemBase ib = ItemBase.Cast(e);
			if (ib)
				ib.SetWet(ib.GetWetMin());
		}
	}

	// Spawn makes count of type (full stacks and magazines) where says:
	// "hands" (one, into empty hands), "inventory" (anywhere free in their
	// clothing and containers; what doesn't fit goes on the ground) or, by
	// default, on the ground a metre or so in front of them, a little apart.
	// A vehicle is one, whole, 8 m in front of them and facing their way;
	// animals and infected go on the ground 4 m in front of them, 1.5 m apart.
	static string Spawn(PlayerBase p, string type, float count, string where)
	{
		if (!ReCON_Catalog.Spawnable(type))
			return type + " isn't an item this server can spawn";
		if (g_Game.IsKindOf(type, "Transport"))
			return SpawnVehicle(p, type);
		int n = (int)count;
		if (n < 1)
			n = 1;
		if (n > 20)
			n = 20;
		EntityAI e;
		if (IsCreature(type))
		{
			vector dir = p.GetDirection();
			dir[1] = 0;
			dir.Normalize();
			vector side = Vector(dir[2], 0, -dir[0]);
			for (int a = 0; a < n; a++)
			{
				vector at = p.GetPosition() + dir * 4 + side * ((a - (n - 1) / 2.0) * 1.5);
				at[1] = g_Game.SurfaceY(at[0], at[2]);
				if (!SpawnAnimal(type, at))
					return "the game couldn't create " + type;
			}
			return "";
		}
		if (where == "hands")
		{
			if (p.GetItemInHands())
				return "their hands aren't empty";
			e = p.GetHumanInventory().CreateInHands(type);
			if (!e)
				return "the game couldn't put " + type + " in their hands";
			FillUp(e);
			return "";
		}
		for (int i = 0; i < n; i++)
		{
			e = null;
			if (where == "inventory")
				e = InInventory(p, type);
			if (!e)
				e = OnGround(p, type, i, n);
			if (!e)
				return "the game couldn't create " + type;
			FillUp(e);
		}
		return "";
	}

	// OnGround puts one of type on the ground in front of them, the i-th of
	// a row of n across, 0.4 m apart.
	static EntityAI OnGround(PlayerBase p, string type, int i, int n)
	{
		vector dir = p.GetDirection();
		dir[1] = 0;
		dir.Normalize();
		vector side = Vector(dir[2], 0, -dir[0]);
		float off = (i - (n - 1) / 2.0) * 0.4;
		vector at = p.GetPosition() + dir * 1.2 + side * off;
		at[1] = g_Game.SurfaceY(at[0], at[2]);
		return EntityAI.Cast(g_Game.CreateObjectEx(type, at, ECE_PLACE_ON_SURFACE));
	}

	// InInventory puts one of type somewhere free in their clothing and
	// containers, the way GameInventory.CreateInInventory does, but never
	// into a gun's magazine well (a magazine made there skips the gun's
	// loading); null when there is no room.
	static EntityAI InInventory(PlayerBase p, string type)
	{
		GameInventory inv = p.GetInventory();
		InventoryLocation loc = new InventoryLocation();
		bool found = inv.FindFirstFreeLocationForNewEntity(type, FindInventoryLocationType.CARGO | FindInventoryLocationType.ATTACHMENT, loc);
		if (found && Weapon_Base.Cast(loc.GetParent()))
			found = inv.FindFirstFreeLocationForNewEntity(type, FindInventoryLocationType.CARGO, loc);
		if (!found)
			return null;
		if (loc.GetType() == InventoryLocationType.ATTACHMENT)
			return loc.GetParent().GetInventory().CreateAttachmentEx(type, loc.GetSlot());
		if (loc.GetType() == InventoryLocationType.CARGO)
			return loc.GetParent().GetInventory().CreateEntityInCargoEx(type, loc.GetIdx(), loc.GetRow(), loc.GetCol(), loc.GetFlip());
		return null;
	}

	// FillUp gives a magazine all its rounds and a stack its full quantity.
	static void FillUp(EntityAI e)
	{
		Magazine mag = Magazine.Cast(e);
		ItemBase ib = ItemBase.Cast(e);
		if (mag)
			mag.ServerSetAmmoMax();
		else if (ib && ib.HasQuantity())
			ib.SetQuantityMax();
	}

	// SetCondition sets the condition of the item with that id (ReCON_Item.id)
	// that they carry: in their hands, worn, or inside either. level is
	// 0 pristine, 1 worn, 2 damaged, 3 badly damaged, 4 ruined, set to the
	// health DayZ itself gives an item it steps down to that level.
	static string SetCondition(PlayerBase p, int id, int level)
	{
		// Everything on them, then everything in their hands (in a list of
		// its own: EnumerateInventory fills the list it is given afresh).
		array<EntityAI> items = new array<EntityAI>();
		p.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
		EntityAI hands = p.GetItemInHands();
		if (hands)
		{
			array<EntityAI> held = new array<EntityAI>();
			hands.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, held);
			items.InsertAll(held);
		}
		EntityAI item;
		foreach (EntityAI e : items)
		{
			if (e && e != p && e.GetID() == id)
			{
				item = e;
				break;
			}
		}
		if (!item)
			return "they aren't carrying that item any more";
		float frac;
		switch (level)
		{
			case 0:
				frac = GameConstants.DAMAGE_PRISTINE_VALUE;
				break;
			case 1:
				frac = GameConstants.DAMAGE_WORN_VALUE;
				break;
			case 2:
				frac = GameConstants.DAMAGE_DAMAGED_VALUE;
				break;
			case 3:
				frac = GameConstants.DAMAGE_BADLY_DAMAGED_VALUE;
				break;
			case 4:
				frac = GameConstants.DAMAGE_RUINED_VALUE;
				break;
			default:
				return "no such condition";
		}
		if (!item.HasDamageSystem())
			return "that item has no condition";
		item.SetHealth("", "", item.GetMaxHealth("", "") * frac);
		return "";
	}

	// SpawnVehicle puts one of type 8 m in front of them, facing the way
	// they face, whole the way DayZ's own developer spawn and COT make one:
	// its OnDebugSpawn fits its wheels, doors and engine parts, then a car's
	// fuel, oil, brake fluid and coolant are filled. A boat keeps their
	// height (on the water where they stand at its edge); anything else
	// goes on the ground.
	static string SpawnVehicle(PlayerBase p, string type)
	{
		vector dir = p.GetDirection();
		dir[1] = 0;
		dir.Normalize();
		vector at = p.GetPosition() + dir * 8;
		int flags = ECE_PLACE_ON_SURFACE;
		if (g_Game.IsKindOf(type, "Boat"))
			flags = ECE_KEEPHEIGHT;
		else
			at[1] = g_Game.SurfaceY(at[0], at[2]);
		return SpawnVehicleAt(type, at, dir, flags);
	}

	// SpawnAt makes count of type (one, if a vehicle) at x, z on the map:
	// items in a little cluster on the ground, a vehicle whole facing north
	// (a boat on the water there, at sea level, if it is sea), animals 1.5 m
	// apart.
	static string SpawnAt(string type, float count, float x, float z)
	{
		if (!ReCON_Catalog.Spawnable(type))
			return type + " isn't an item this server can spawn";
		if (x <= 0 || z <= 0)
			return "no position";
		vector at = Vector(x, g_Game.SurfaceY(x, z), z);
		if (g_Game.IsKindOf(type, "Transport"))
		{
			int flags = ECE_PLACE_ON_SURFACE;
			if (g_Game.IsKindOf(type, "Boat") && g_Game.SurfaceIsSea(x, z))
			{
				at[1] = g_Game.SurfaceGetSeaLevel();
				flags = ECE_KEEPHEIGHT;
			}
			return SpawnVehicleAt(type, at, Vector(0, 0, 1), flags);
		}
		int n = (int)count;
		if (n < 1)
			n = 1;
		if (n > 20)
			n = 20;
		bool animal = IsCreature(type);
		float gap = 0.4;
		if (animal)
			gap = 1.5;
		for (int i = 0; i < n; i++)
		{
			// A row west to east, gap apart.
			vector it = at + Vector((i - (n - 1) / 2.0) * gap, 0, 0);
			it[1] = g_Game.SurfaceY(it[0], it[2]);
			if (animal)
			{
				if (!SpawnAnimal(type, it))
					return "the game couldn't create " + type;
				continue;
			}
			EntityAI e = EntityAI.Cast(g_Game.CreateObjectEx(type, it, ECE_PLACE_ON_SURFACE));
			if (!e)
				return "the game couldn't create " + type;
			FillUp(e);
		}
		return "";
	}

	// IsCreature says whether type is an animal or an infected: spawned on
	// the ground with its AI (SpawnAnimal).
	static bool IsCreature(string type)
	{
		return g_Game.IsKindOf(type, "AnimalBase") || g_Game.IsKindOf(type, "ZombieBase");
	}

	// SpawnAnimal makes one animal (or infected) of type at at, its AI running (without
	// ECE_INITAI it would stand there frozen).
	static EntityAI SpawnAnimal(string type, vector at)
	{
		return EntityAI.Cast(g_Game.CreateObjectEx(type, at, ECE_PLACE_ON_SURFACE | ECE_INITAI));
	}

	// SpawnVehicleAt makes one of type at at, facing dir, whole (see
	// SpawnVehicle).
	static string SpawnVehicleAt(string type, vector at, vector dir, int flags)
	{
		EntityAI v = EntityAI.Cast(g_Game.CreateObjectEx(type, at, flags));
		if (!v)
			return "the game couldn't create " + type;
		v.SetDirection(dir);
		v.OnDebugSpawn();
		s_LastVehicle = v;
		// Every fluid to the brim, as COT does: a modded car's OnDebugSpawn
		// may fill none, and vanilla's leaves out brake fluid.
		Car car = Car.Cast(v);
		if (car)
		{
			TopUp(car, CarFluid.FUEL);
			TopUp(car, CarFluid.OIL);
			TopUp(car, CarFluid.BRAKE);
			TopUp(car, CarFluid.COOLANT);
		}
		return "";
	}

	// TopUp fills a car's fluid to its capacity.
	static void TopUp(Car car, CarFluid fluid)
	{
		float cap = car.GetFluidCapacity(fluid);
		float frac = car.GetFluidFraction(fluid);
		if (cap > 0 && frac < 1)
			car.Fill(fluid, cap * (1 - frac));
	}

	// Teleport moves them (and their vehicle) to x, z; y 0 or below means
	// ground level there.
	static string Teleport(PlayerBase p, float x, float y, float z)
	{
		if (x <= 0 || z <= 0)
			return "no position";
		if (y <= 0)
			y = g_Game.SurfaceY(x, z);
		DeveloperTeleport.SetPlayerPosition(p, Vector(x, y, z));
		return "";
	}

	// Face turns them to a compass heading (degrees: 0 north, 90 east).
	static void Face(PlayerBase p, float heading)
	{
		float a = heading * Math.DEG2RAD;
		DeveloperTeleport.SetPlayerDirection(p, Vector(Math.Sin(a), 0, Math.Cos(a)));
	}

	static string SetStat(PlayerBase p, string stat, float value)
	{
		if (value < 0)
			value = 0;
		switch (stat)
		{
			case "health":
				p.SetHealth("", "Health", Math.Min(value, p.GetMaxHealth("", "Health")));
				return "";
			case "blood":
				p.SetHealth("", "Blood", Math.Min(value, p.GetMaxHealth("", "Blood")));
				return "";
			case "water":
				if (!p.GetStatWater())
					return "no water stat";
				p.GetStatWater().Set(Math.Min(value, p.GetStatWater().GetMax()));
				return "";
			case "energy":
				if (!p.GetStatEnergy())
					return "no food stat";
				p.GetStatEnergy().Set(Math.Min(value, p.GetStatEnergy().GetMax()));
				return "";
			case "heatBuffer":
				if (!p.GetStatHeatBuffer())
					return "no heat buff stat";
				p.GetStatHeatBuffer().Set(Math.Min(value, p.GetStatHeatBuffer().GetMax()));
				return "";
		}
		return "unknown stat " + stat;
	}

	static string Message(PlayerBase p, string title, string text, float seconds)
	{
		if (text == "")
			return "no message";
		if (title == "")
			title = "Server";
		if (seconds <= 0)
			seconds = 8;
		NotificationSystem.SendNotificationToPlayerIdentityExtended(p.GetIdentity(), seconds, title, text);
		return "";
	}
};
