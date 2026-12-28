// ReCON_ItemHistory keeps, for each player, the last KEEP items put in each
// of their slots (the hands too), newest first, in a file of its own:
// $profile:ReCON/item_history/<SteamID64>.json. An online player's history
// is held in memory and written within SAVE_EVERY seconds of a change, and
// when they leave. ReCON reads it with the itemHistory command.
class ReCON_ItemHistory
{
	static const int KEEP = 5;
	static const float SAVE_EVERY = 10;

	protected static ref map<string, ref ReCON_HistoryFile> s_Open;
	protected static ref map<string, bool> s_Dirty;
	protected static float s_Since;
	protected static float s_SavedAt;

	static string Dir()
	{
		return ReCON_Config.DIR + "/item_history";
	}

	static string HistoryPath(string steamId)
	{
		return Dir() + "/" + steamId + ".json";
	}

	// ValidId: a SteamID64 is only digits (it becomes a file name).
	static bool ValidId(string steamId)
	{
		if (steamId == "" || steamId.Length() > 20)
			return false;
		string digits = "0123456789";
		for (int i = 0; i < steamId.Length(); i++)
		{
			if (digits.IndexOf(steamId.Get(i)) < 0)
				return false;
		}
		return true;
	}

	// Load reads a player's file (null: none, or it can't be read).
	protected static ReCON_HistoryFile Load(string steamId)
	{
		string file = HistoryPath(steamId);
		if (!FileExist(file))
			return null;
		ReCON_HistoryFile f = new ReCON_HistoryFile();
		string err;
		if (!JsonFileLoader<ReCON_HistoryFile>.LoadFile(file, f, err))
		{
			ReCON_Log.Info("couldn't read " + file + ": " + err);
			return null;
		}
		return f;
	}

	// Open is an online player's history, loaded once and kept in memory.
	protected static ReCON_HistoryFile Open(string steamId)
	{
		if (!s_Open)
		{
			s_Open = new map<string, ref ReCON_HistoryFile>();
			s_Dirty = new map<string, bool>();
		}
		ReCON_HistoryFile f = s_Open.Get(steamId);
		if (f)
			return f;
		f = Load(steamId);
		if (!f)
		{
			f = new ReCON_HistoryFile();
			f.steamId = steamId;
		}
		s_Open.Set(steamId, f);
		return f;
	}

	// OnAttached notes an item put in one of player p's slots. Nothing when
	// it is the same class as that slot's newest (a login loading what they
	// wore puts each one back; an item's persistent ID can't tell, it changes
	// once the game first saves it), nor without an identity yet.
	static void OnAttached(PlayerBase p, EntityAI item, string slot)
	{
		if (!p || !item || slot == "")
			return;
		PlayerIdentity who = p.GetIdentity();
		if (!who)
			return;
		string steamId = who.GetPlainId();
		if (!ValidId(steamId))
			return;
		ReCON_HistoryFile f = Open(steamId);
		if (!f.slots)
			f.slots = new array<ref ReCON_HistorySlot>();
		ReCON_HistorySlot s = null;
		foreach (ReCON_HistorySlot one : f.slots)
		{
			if (one.slot == slot)
			{
				s = one;
				break;
			}
		}
		if (!s)
		{
			s = new ReCON_HistorySlot();
			s.slot = slot;
			f.slots.Insert(s);
		}
		if (!s.items)
			s.items = new array<ref ReCON_HistoryItem>();
		string type = item.GetType();
		if (s.items.Count() > 0 && s.items[0].type == type)
			return;
		ReCON_HistoryItem h = new ReCON_HistoryItem();
		h.type = type;
		h.name = item.GetDisplayName();
		h.at = ReCON_PlacedObjects.Now();
		s.items.InsertAt(h, 0);
		while (s.items.Count() > KEEP)
			s.items.RemoveOrdered(s.items.Count() - 1);
		s_Dirty.Set(steamId, true);
	}

	// Tick writes the changed histories every SAVE_EVERY seconds.
	static void Tick(float dt)
	{
		s_Since += dt;
		if (!s_Dirty || s_Dirty.Count() == 0 || s_Since - s_SavedAt < SAVE_EVERY)
			return;
		s_SavedAt = s_Since;
		array<string> ids = s_Dirty.GetKeyArray();
		foreach (string id : ids)
			Save(id);
		s_Dirty.Clear();
	}

	// OnDisconnect writes a leaving player's history and lets it go.
	static void OnDisconnect(string steamId)
	{
		if (!s_Open || !s_Open.Contains(steamId))
			return;
		if (s_Dirty.Contains(steamId))
		{
			Save(steamId);
			s_Dirty.Remove(steamId);
		}
		s_Open.Remove(steamId);
	}

	protected static void Save(string steamId)
	{
		ReCON_HistoryFile f = s_Open.Get(steamId);
		if (!f)
			return;
		if (!FileExist(ReCON_Config.DIR))
			MakeDirectory(ReCON_Config.DIR);
		if (!FileExist(Dir()))
			MakeDirectory(Dir());
		string err;
		if (!JsonFileLoader<ReCON_HistoryFile>.SaveFile(HistoryPath(steamId), f, err))
			ReCON_Log.Info("couldn't write " + HistoryPath(steamId) + ": " + err);
	}

	// Read puts a player's history in into (online: what is in memory, so
	// the newest even before it is written; else their file). "" or why not.
	static string Read(string steamId, array<ref ReCON_HistorySlot> into)
	{
		if (!ValidId(steamId))
			return "no SteamID";
		ReCON_HistoryFile f = null;
		if (s_Open)
			f = s_Open.Get(steamId);
		if (!f)
			f = Load(steamId);
		if (!f || !f.slots)
			return "";
		foreach (ReCON_HistorySlot s : f.slots)
			into.Insert(s);
		return "";
	}
};
