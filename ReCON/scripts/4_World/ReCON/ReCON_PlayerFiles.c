// Player data kept on the game server, in files of the mod's own, and sent
// to ReCON only when it asks (ReCON_Actions): the inventory each player died
// with (ReCON_DeathSaves) and what each one had when last seen
// (ReCON_LastInventory). Item histories are in ReCON_ItemHistory.

// ReCON_DeathSaves keeps the inventory a player died with, before the body
// can be looted, in $profile:ReCON/deaths/<SteamID64>_<unix time>.json,
// for an admin to give chosen items back. Files older than the settings'
// keepDays are deleted (at start, then hourly).
class ReCON_DeathSaves
{
	static int s_KeepDays = 7;

	static string Dir()
	{
		return ReCON_Config.DIR + "/deaths";
	}

	// ValidId: a save's id is <SteamID64>_<unix time> (it is a file name).
	static bool ValidId(string id)
	{
		int i = id.IndexOf("_");
		if (i <= 0 || i == id.Length() - 1)
			return false;
		return ReCON_ItemHistory.ValidId(id.Substring(0, i)) && ReCON_ItemHistory.ValidId(id.Substring(i + 1, id.Length() - i - 1));
	}

	// Save writes what victim has now; it gives the save's id and how many
	// items (all levels), or "" when there was nothing to keep.
	static string Save(PlayerBase victim, string steamId, out int count)
	{
		count = 0;
		if (!ReCON_ItemHistory.ValidId(steamId))
		{
			ReCON_Log.Info("death save: not a SteamID (\"" + steamId + "\"), nothing saved");
			return "";
		}
		ReCON_DeathSave s = new ReCON_DeathSave();
		ReCON_Inventory.Read(victim, s.items);
		count = Count(s.items);
		if (count == 0)
		{
			ReCON_Log.Info("death save: " + steamId + " had nothing on them, nothing saved");
			return "";
		}
		s.steamId = steamId;
		s.at = ReCON_PlacedObjects.Now();
		s.id = steamId + "_" + s.at.ToString();
		if (!Write(s))
		{
			count = 0;
			return "";
		}
		ReCON_Log.Info("death save: " + count + " items in " + Dir() + "/" + s.id + ".json");
		return s.id;
	}

	// Load reads save id (null: no such save, or it can't be read).
	static ReCON_DeathSave Load(string id)
	{
		if (!ValidId(id))
			return null;
		string file = Dir() + "/" + id + ".json";
		if (!FileExist(file))
			return null;
		ReCON_DeathSave s = new ReCON_DeathSave();
		string err;
		if (!JsonFileLoader<ReCON_DeathSave>.LoadFile(file, s, err))
		{
			ReCON_Log.Info("couldn't read " + file + ": " + err);
			return null;
		}
		return s;
	}

	protected static bool Write(ReCON_DeathSave s)
	{
		if (!FileExist(ReCON_Config.DIR))
			MakeDirectory(ReCON_Config.DIR);
		if (!FileExist(Dir()))
			MakeDirectory(Dir());
		string file = Dir() + "/" + s.id + ".json";
		string err;
		if (!JsonFileLoader<ReCON_DeathSave>.SaveFile(file, s, err))
		{
			ReCON_Log.Info("couldn't write " + file + ": " + err);
			return false;
		}
		return true;
	}

	// Restore gives player p back the items ids from their save id (with
	// what is attached to and in them that was picked too), every item worn,
	// and notes them as given back. It gives how many of the save's items
	// have been given back in all. "" or why not.
	static string Restore(PlayerBase p, string id, array<int> ids, out int restored)
	{
		restored = 0;
		ReCON_DeathSave s = Load(id);
		if (!s)
			return "that save is gone (saves are kept " + s_KeepDays + " days)";
		if (!p.GetIdentity() || p.GetIdentity().GetPlainId() != s.steamId)
			return "that save is someone else's";
		if (!ids || ids.Count() == 0)
			return "pick the items to give back";
		array<ref ReCON_Item> picked = new array<ref ReCON_Item>();
		int saved = Count(s.items);
		Pick(s.items, ids, picked);
		ReCON_Log.Info("restore " + id + ": " + ids.Count() + " ids asked, " + saved + " items saved, " + Count(picked) + " found");
		if (picked.Count() == 0)
			return "none of those items are in that save";
		string err = ReCON_Restore.Run(p, picked, "worn", false);
		if (err != "" && err.IndexOf("not made") != 0)
			return err;
		// Given back (a class the server lacks is named in err, but the rest
		// came). Noted in a fresh copy: Pick cut down the one loaded.
		array<int> given = new array<int>();
		Ids(picked, given);
		ReCON_DeathSave fresh = Load(id);
		if (!fresh)
			return err;
		if (!fresh.restored)
			fresh.restored = new array<int>();
		foreach (int g : given)
		{
			if (fresh.restored.Find(g) < 0)
				fresh.restored.Insert(g);
		}
		Write(fresh);
		restored = fresh.restored.Count();
		return err;
	}

	// Pick puts the picked items in kept, each with the picked ones on and
	// in it; a picked item whose parent wasn't picked goes in kept on its
	// own. It changes the items (a fresh Load). A work list, no recursion:
	// recursive walks lost every item after the first (1.0.7-dev).
	protected static void Pick(array<ref ReCON_Item> items, array<int> ids, array<ref ReCON_Item> kept)
	{
		if (!items)
			return;
		array<ref ReCON_Item> todo = new array<ref ReCON_Item>();
		array<ref ReCON_Item> under = new array<ref ReCON_Item>(); // the picked item it goes on or in (null: none)
		array<bool> attached = new array<bool>();
		int i;
		int j;
		for (i = 0; i < items.Count(); i++)
		{
			todo.Insert(items[i]);
			under.Insert(null);
			attached.Insert(false);
		}
		for (i = 0; i < todo.Count(); i++)
		{
			ReCON_Item it = todo[i];
			if (!it)
				continue;
			ReCON_Item parent = under[i];
			ReCON_Item next = null;
			bool picked = ids.Find(it.id) >= 0;
			if (picked)
				next = it;
			if (it.attachments)
			{
				for (j = 0; j < it.attachments.Count(); j++)
				{
					todo.Insert(it.attachments[j]);
					under.Insert(next);
					attached.Insert(true);
				}
			}
			if (it.cargo)
			{
				for (j = 0; j < it.cargo.Count(); j++)
				{
					todo.Insert(it.cargo[j]);
					under.Insert(next);
					attached.Insert(false);
				}
			}
			if (!picked)
				continue;
			it.attachments = new array<ref ReCON_Item>();
			it.cargo = new array<ref ReCON_Item>();
			if (!parent)
				kept.Insert(it);
			else if (attached[i])
				parent.attachments.Insert(it);
			else
				parent.cargo.Insert(it);
		}
	}

	// Flatten puts every item, all levels, in into (a work list, as Pick).
	protected static void Flatten(array<ref ReCON_Item> items, array<ref ReCON_Item> into)
	{
		if (!items)
			return;
		int i;
		int j;
		for (i = 0; i < items.Count(); i++)
		{
			if (items[i])
				into.Insert(items[i]);
		}
		for (i = 0; i < into.Count(); i++)
		{
			ReCON_Item it = into[i];
			if (it.attachments)
			{
				for (j = 0; j < it.attachments.Count(); j++)
				{
					if (it.attachments[j])
						into.Insert(it.attachments[j]);
				}
			}
			if (it.cargo)
			{
				for (j = 0; j < it.cargo.Count(); j++)
				{
					if (it.cargo[j])
						into.Insert(it.cargo[j]);
				}
			}
		}
	}

	// Count is how many items, all levels.
	static int Count(array<ref ReCON_Item> items)
	{
		array<ref ReCON_Item> all = new array<ref ReCON_Item>();
		Flatten(items, all);
		return all.Count();
	}

	protected static void Ids(array<ref ReCON_Item> items, array<int> into)
	{
		array<ref ReCON_Item> all = new array<ref ReCON_Item>();
		Flatten(items, all);
		foreach (ReCON_Item it : all)
			into.Insert(it.id);
	}

	// Prune deletes the saves older than keepDays (by the time in the name).
	static void PruneOld()
	{
		int before = ReCON_PlacedObjects.Now() - s_KeepDays * 86400;
		string name;
		FileAttr attr;
		array<string> old = new array<string>();
		FindFileHandle h = FindFile(Dir() + "/*.json", name, attr, FindFileFlags.DIRECTORIES);
		if (!h)
			return;
		while (true)
		{
			int i = name.IndexOf("_");
			if (name != "" && i > 0 && name.Length() > i + 6)
			{
				int at = name.Substring(i + 1, name.Length() - i - 6).ToInt();
				if (at > 0 && at < before)
					old.Insert(name);
			}
			if (!FindNextFile(h, name, attr))
				break;
		}
		CloseFindFile(h);
		foreach (string o : old)
			DeleteFile(Dir() + "/" + o);
		if (old.Count() > 0)
			ReCON_Log.Info("deleted " + old.Count() + " inventories saved at death over " + s_KeepDays + " days ago");
	}
};

// ReCON_LastInventory keeps what each player had when last seen, in
// $profile:ReCON/last_inventory/<SteamID64>.json: written when they leave,
// and every SAVE_EVERY seconds for everyone online (a crash or a restart
// doesn't say goodbye). ReCON shows it for a player who is offline.
class ReCON_LastInventory
{
	static const float SAVE_EVERY = 300;
	static const float PRUNE_EVERY = 3600;

	protected static float s_Since;
	protected static float s_SavedAt;
	protected static float s_PrunedAt = -3540; // the first prune a minute after start (PRUNE_EVERY - 60 early)

	static string Dir()
	{
		return ReCON_Config.DIR + "/last_inventory";
	}

	// Save writes what p has now as steamId's (given apart: while they
	// disconnect, the identity may be gone from the body).
	static void Save(PlayerBase p, string steamId)
	{
		if (!p || !ReCON_ItemHistory.ValidId(steamId))
			return;
		ReCON_LastInvFile f = new ReCON_LastInvFile();
		f.at = ReCON_PlacedObjects.Now();
		ReCON_Inventory.Read(p, f.items);
		if (!FileExist(ReCON_Config.DIR))
			MakeDirectory(ReCON_Config.DIR);
		if (!FileExist(Dir()))
			MakeDirectory(Dir());
		string file = Dir() + "/" + steamId + ".json";
		string err;
		if (!JsonFileLoader<ReCON_LastInvFile>.SaveFile(file, f, err))
			ReCON_Log.Info("couldn't write " + file + ": " + err);
	}

	// Read puts a player's last known inventory in into, and when it was
	// read in at (0: none kept). "" or why not.
	static string Read(string steamId, array<ref ReCON_Item> into, out int at)
	{
		at = 0;
		if (!ReCON_ItemHistory.ValidId(steamId))
			return "no SteamID";
		string file = Dir() + "/" + steamId + ".json";
		if (!FileExist(file))
			return "";
		ReCON_LastInvFile f = new ReCON_LastInvFile();
		string err;
		if (!JsonFileLoader<ReCON_LastInvFile>.LoadFile(file, f, err))
			return "couldn't read their last inventory: " + err;
		at = f.at;
		if (f.items)
		{
			foreach (ReCON_Item it : f.items)
				into.Insert(it);
		}
		return "";
	}

	// Tick saves everyone online every SAVE_EVERY seconds, and deletes old
	// death saves every PRUNE_EVERY.
	static void Tick(float dt)
	{
		s_Since += dt;
		if (s_Since - s_PrunedAt >= PRUNE_EVERY)
		{
			s_PrunedAt = s_Since;
			ReCON_DeathSaves.PruneOld();
		}
		if (s_Since - s_SavedAt < SAVE_EVERY)
			return;
		s_SavedAt = s_Since;
		array<Man> men = new array<Man>();
		g_Game.GetPlayers(men);
		foreach (Man man : men)
		{
			PlayerBase p = PlayerBase.Cast(man);
			if (p && p.IsAlive() && p.GetIdentity())
				Save(p, p.GetIdentity().GetPlainId());
		}
	}
};
