// ReCON_PlacedObjects keeps the objects players placed, for the Live Map's Placed
// objects layer: base building and pitched tents always (also ones from
// before this mod version), and anything else once a player places it.
// Who placed it, and when, is recorded at placing and survives a restart:
// always in ReCON_PlacerStore's file, and also with the object through CF
// mod storage when CF is loaded (CF's value wins on load). An object picked up again (in someone's
// inventory) isn't sent.
class ReCON_PlacedObjects
{
	protected static ref array<EntityAI> s_All;
	// The player placing something right now, for what a kit creates (a flag
	// pole, a wall): the game tells only the kit who placed it.
	static Man s_Placing;

	// All is every object kept; made on first use (a static initializer
	// may not have run yet, e.g. on a fresh world).
	static array<EntityAI> All()
	{
		if (!s_All)
			s_All = new array<EntityAI>();
		return s_All;
	}

	// Now is the unix time (UTC, seconds).
	static int Now()
	{
		int y, m, d, hh, mm, ss;
		GetYearMonthDayUTC(y, m, d);
		GetHourMinuteSecondUTC(hh, mm, ss);
		// Days since 1970-01-01 (Howard Hinnant's days_from_civil, y >= 0).
		if (m <= 2)
			y--;
		int era = y / 400;
		int yoe = y - era * 400;
		int mp = m - 3;
		if (m <= 2)
			mp = m + 9;
		int doy = (153 * mp + 2) / 5 + d - 1;
		int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
		int days = era * 146097 + doe - 719468;
		return days * 86400 + hh * 3600 + mm * 60 + ss;
	}

	// Tick keeps ReCON_PlacerStore's file up to date.
	static void Tick(float dt)
	{
		s_Placing = null; // left set if a mod's placing script failed
		ReCON_PlacerStore.Tick(dt);
	}

	static void Add(EntityAI e)
	{
		if (g_Game.IsDedicatedServer() && e && All().Find(e) < 0)
			All().Insert(e);
	}

	static void Remove(EntityAI e)
	{
		int i = All().Find(e);
		if (i >= 0)
			All().Remove(i);
	}

	// Kind is base, tent, storage, trap or other.
	static string Kind(EntityAI e)
	{
		if (BaseBuildingBase.Cast(e))
			return "base";
		if (TentBase.Cast(e))
			return "tent";
		if (TrapBase.Cast(e))
			return "trap";
		if (e.GetInventory() && e.GetInventory().GetCargo())
			return "storage";
		return "other";
	}

	// Shown is whether it is out in the world now (not picked up; a tent
	// pitched).
	static bool Shown(EntityAI e)
	{
		if (!e || e.GetHierarchyParent())
			return false;
		TentBase tent = TentBase.Cast(e);
		if (tent && tent.GetState() != TentBase.PITCHED)
			return false;
		return true;
	}

	static void Read(array<ref ReCON_Placed> list)
	{
		array<EntityAI> all = All();
		foreach (EntityAI e : all)
		{
			if (!Shown(e))
				continue;
			ReCON_Placed p = new ReCON_Placed();
			p.id = e.GetID();
			p.pid = ReCON_Vehicles.PersistentID(e);
			p.type = e.GetType();
			p.kind = Kind(e);
			p.name = e.GetDisplayName();
			vector pos = e.GetPosition();
			p.x = pos[0];
			p.z = pos[2];
			p.health = e.GetHealth01("", "");
			ItemBase ib = ItemBase.Cast(e);
			if (ib)
			{
				p.placer = ib.m_ReCON_Placer;
				p.placerId = ib.m_ReCON_PlacerId;
				p.placedAt = ib.m_ReCON_PlacedAt;
			}
			list.Insert(p);
		}
	}

	// Detail is what is in and on the object with that id, and its damage
	// zones; null when it is gone.
	static ReCON_PlacedDetail Detail(int id)
	{
		array<EntityAI> all = All();
		foreach (EntityAI e : all)
		{
			if (!e || e.GetID() != id)
				continue;
			ReCON_PlacedDetail d = new ReCON_PlacedDetail();
			d.id = id;
			TStringArray zones = new TStringArray();
			e.GetDamageZones(zones);
			foreach (string z : zones)
			{
				if (z == "")
					continue;
				ReCON_Zone zone = new ReCON_Zone();
				zone.name = z;
				zone.health = e.GetHealth01(z, "Health");
				d.zones.Insert(zone);
			}
			ReCON_Inventory.ReadEntity(e, d.items);
			return d;
		}
		return null;
	}

	static EntityAI ByPersistentID(string pid)
	{
		if (pid == "")
			return null;
		array<EntityAI> all = All();
		foreach (EntityAI e : all)
		{
			if (e && ReCON_Vehicles.PersistentID(e) == pid)
				return e;
		}
		return null;
	}
};

modded class ItemBase
{
	// Who placed it (name, SteamID64) and when (unix), from recon-mod 1.0.1.
	string m_ReCON_Placer;
	string m_ReCON_PlacerId;
	int m_ReCON_PlacedAt;

	override void EEInit()
	{
		super.EEInit();
		if (BaseBuildingBase.Cast(this) || TentBase.Cast(this))
			ReCON_PlacedObjects.Add(this);
		if (ReCON_PlacedObjects.s_Placing)
			ReCON_SetPlacer(ReCON_PlacedObjects.s_Placing);
	}

	void ReCON_SetPlacer(Man player)
	{
		if (!g_Game.IsDedicatedServer())
			return;
		if (player && player.GetIdentity())
		{
			m_ReCON_Placer = player.GetIdentity().GetName();
			m_ReCON_PlacerId = player.GetIdentity().GetPlainId();
		}
		m_ReCON_PlacedAt = ReCON_PlacedObjects.Now();
		ReCON_PlacedObjects.Add(this);
		ReCON_PlacerStore.Changed();
	}

	override void EEDelete(EntityAI parent)
	{
		ReCON_PlacedObjects.Remove(this);
		// Deleted (destroyed, or removed from ReCON): drop it from the file
		// soon. Deletes at shutdown come after the last save, so they don't.
		if (m_ReCON_PlacerId != "")
			ReCON_PlacerStore.Changed();
		super.EEDelete(parent);
	}

	override void OnPlacementComplete(Man player, vector position = "0 0 0", vector orientation = "0 0 0")
	{
		super.OnPlacementComplete(player, position, orientation);
		ReCON_SetPlacer(player);
	}

#ifdef CF_MODSTORAGE
	override void CF_OnStoreSave(CF_ModStorageMap storage)
	{
		super.CF_OnStoreSave(storage);
		CF_ModStorage ctx = storage["ReCON_Mod"];
		if (!ctx)
			return;
		ctx.Write(m_ReCON_Placer);
		ctx.Write(m_ReCON_PlacerId);
		ctx.Write(m_ReCON_PlacedAt);
	}

	override bool CF_OnStoreLoad(CF_ModStorageMap storage)
	{
		if (!super.CF_OnStoreLoad(storage))
			return false;
		CF_ModStorage ctx = storage["ReCON_Mod"];
		if (!ctx)
			return true;
		if (!ctx.Read(m_ReCON_Placer))
			return false;
		if (!ctx.Read(m_ReCON_PlacerId))
			return false;
		if (!ctx.Read(m_ReCON_PlacedAt))
			return false;
		if (m_ReCON_PlacerId != "")
			ReCON_PlacedObjects.Add(this);
		return true;
	}
#endif

	// After loading (and CF's load, when CF is loaded): the file fills in a
	// placer CF didn't have.
	override void EEOnAfterLoad()
	{
		super.EEOnAfterLoad();
		if (g_Game.IsDedicatedServer() && ReCON_PlacerStore.Apply(this))
			ReCON_PlacedObjects.Add(this);
	}
};

modded class ActionDeployBase
{
	override void OnFinishProgressServer(ActionData action_data)
	{
		ReCON_PlacedObjects.s_Placing = action_data.m_Player;
		super.OnFinishProgressServer(action_data);
		ReCON_PlacedObjects.s_Placing = null;
	}
};

class ReCON_PlacerEntry
{
	string pid; // persistent ID (ReCON_Vehicles.PersistentID)
	string type; // class name, e.g. Barrel_Blue (for reading the file; not used on load)
	string name; // display name, e.g. Barrel
	string placer;
	string placerId;
	int placedAt;
};

class ReCON_PlacerFile
{
	ref array<ref ReCON_PlacerEntry> objects = new array<ref ReCON_PlacerEntry>();
};

// ReCON_PlacerStore keeps who placed each object, by persistent ID, in a
// file of ReCON's own, with or without CF; item saves stay as they are. The
// file is rewritten from the objects in the world, so ones gone are dropped:
// first a minute after start (everything has loaded by then), then within
// SAVE_EVERY seconds of a placing or delete. Not at shutdown: DayZ deletes
// every object then, which would empty the file.
class ReCON_PlacerStore
{
	static const string FILE = "$profile:ReCON/placed_objs.json";
	static const float FIRST_SAVE = 60;
	static const float SAVE_EVERY = 10;

	protected static ref map<string, ref ReCON_PlacerEntry> s_Loaded;
	protected static bool s_Dirty;
	protected static bool s_Ready;
	protected static float s_Since;
	protected static float s_SavedAt;

	protected static void Load()
	{
		if (s_Loaded)
			return;
		s_Loaded = new map<string, ref ReCON_PlacerEntry>();
		if (!FileExist(FILE))
			return;
		ReCON_PlacerFile f = new ReCON_PlacerFile();
		string err;
		if (!JsonFileLoader<ReCON_PlacerFile>.LoadFile(FILE, f, err))
		{
			ReCON_Log.Info("couldn't read " + FILE + ": " + err);
			return;
		}
		foreach (ReCON_PlacerEntry e : f.objects)
		{
			if (e && e.pid != "")
				s_Loaded.Set(e.pid, e);
		}
	}

	// Apply gives a loaded object who placed it, unless it has one already
	// (from CF); false if no one is known.
	static bool Apply(ItemBase ib)
	{
		if (ib.m_ReCON_PlacerId != "")
			return true;
		Load();
		string pid = ReCON_Vehicles.PersistentID(ib);
		if (pid == "")
			return false;
		ReCON_PlacerEntry e = s_Loaded.Get(pid);
		if (!e || e.placerId == "")
			return false;
		ib.m_ReCON_Placer = e.placer;
		ib.m_ReCON_PlacerId = e.placerId;
		ib.m_ReCON_PlacedAt = e.placedAt;
		return true;
	}

	static void Changed()
	{
		s_Dirty = true;
	}

	static void Tick(float dt)
	{
		if (!g_Game.IsDedicatedServer())
			return;
		s_Since += dt;
		if (!s_Ready)
		{
			if (s_Since < FIRST_SAVE)
				return;
			s_Ready = true;
			s_Dirty = true;
		}
		if (s_Dirty && s_Since - s_SavedAt >= SAVE_EVERY)
			Save();
	}

	protected static void Save()
	{
		Load();
		s_Dirty = false;
		s_SavedAt = s_Since;
		ReCON_PlacerFile f = new ReCON_PlacerFile();
		array<EntityAI> all = ReCON_PlacedObjects.All();
		foreach (EntityAI ent : all)
		{
			ItemBase ib = ItemBase.Cast(ent);
			if (!ib || ib.m_ReCON_PlacerId == "")
				continue;
			string pid = ReCON_Vehicles.PersistentID(ib);
			if (pid == "")
				continue;
			ReCON_PlacerEntry e = new ReCON_PlacerEntry();
			e.pid = pid;
			e.type = ib.GetType();
			e.name = ib.GetDisplayName();
			e.placer = ib.m_ReCON_Placer;
			e.placerId = ib.m_ReCON_PlacerId;
			e.placedAt = ib.m_ReCON_PlacedAt;
			f.objects.Insert(e);
		}
		if (!FileExist(ReCON_Config.DIR))
			MakeDirectory(ReCON_Config.DIR);
		string err;
		if (!JsonFileLoader<ReCON_PlacerFile>.SaveFile(FILE, f, err))
			ReCON_Log.Info("couldn't write " + FILE + ": " + err);
	}
};
