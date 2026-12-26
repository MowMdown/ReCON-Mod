// ReCON_Catalog is every item the server can spawn, read from the loaded
// config (DayZ's and every mod's): the public (scope 2) classes that are
// inventory items, weapons, magazines, vehicles (cars, motorbikes, boats:
// spawned whole, see ReCON_Actions.Spawn), animals or infected (on the
// ground, with their AI). Buildings aren't in it.
class ReCON_Catalog
{
	// PAGE is how many entries go in one sync.
	static const int PAGE = 250; // entries carry their fit rules

	static void Read(array<ref ReCON_CatalogItem> list)
	{
		Section("CfgVehicles", list);
		Section("CfgWeapons", list);
		Section("CfgMagazines", list);
	}

	protected static void Section(string section, array<ref ReCON_CatalogItem> list)
	{
		int n = g_Game.ConfigGetChildrenCount(section);
		for (int i = 0; i < n; i++)
		{
			string type;
			if (!g_Game.ConfigGetChildName(section, i, type))
				continue;
			string path = section + " " + type;
			if (g_Game.ConfigGetInt(path + " scope") != 2)
				continue;
			string kind = KindOf(section, type);
			if (kind == "")
				continue;
			ReCON_CatalogItem it = new ReCON_CatalogItem();
			it.type = type;
			g_Game.ConfigGetText(path + " displayName", it.name);
			it.kind = kind;
			Rules(path, section, kind, it);
			list.Insert(it);
		}
	}

	// Rules reads what fits where for an item (kind from KindOf): its slots,
	// attachment slots, inside grid and size; a weapon's magazines, what it
	// chambers and how many; a magazine's or ammo's rounds and count.
	protected static void Rules(string path, string section, string kind, ReCON_CatalogItem it)
	{
		if (kind == "vehicle" || kind == "animal" || kind == "infected")
			return;
		it.slots = Texts(path + " inventorySlot");
		it.att = Texts(path + " attachments");
		it.size = Ints(path + " itemSize", 2);
		TIntArray cargo = Ints(path + " itemsCargoSize", 2);
		if (cargo && cargo[0] > 0 && cargo[1] > 0)
			it.cargo = cargo;
		if (section == "CfgWeapons")
		{
			it.mags = Texts(path + " magazines");
			it.chamber = Texts(path + " chamberableFrom");
			it.cap = g_Game.ConfigGetInt(path + " chamberSize");
		}
		else if (section == "CfgMagazines")
		{
			it.cap = g_Game.ConfigGetInt(path + " count");
			if (kind == "magazine")
				it.ammo = Texts(path + " ammoItems");
		}
	}

	// Texts is a config entry's strings (one string counts as a list of
	// one), leaving out empty ones; null when there are none.
	protected static TStringArray Texts(string path)
	{
		if (!g_Game.ConfigIsExisting(path))
			return null;
		TStringArray raw = new TStringArray();
		if (g_Game.ConfigGetType(path) == CT_ARRAY)
		{
			g_Game.ConfigGetTextArray(path, raw);
		}
		else
		{
			string one;
			g_Game.ConfigGetText(path, one);
			raw.Insert(one);
		}
		TStringArray found = new TStringArray();
		foreach (string t : raw)
		{
			if (t != "")
				found.Insert(t);
		}
		if (found.Count() == 0)
			return null;
		return found;
	}

	// Ints is a config entry's first n numbers; null when it has fewer.
	protected static TIntArray Ints(string path, int n)
	{
		if (!g_Game.ConfigIsExisting(path))
			return null;
		TIntArray raw = new TIntArray();
		g_Game.ConfigGetIntArray(path, raw);
		if (raw.Count() < n)
			return null;
		TIntArray nums = new TIntArray();
		for (int i = 0; i < n; i++)
			nums.Insert(raw[i]);
		return nums;
	}

	// Slots reads every inventory slot's name and name in the game
	// (CfgSlots: class Slot_X { name = "X"; displayName = "#STR_..."; }).
	// A label still starting with # or $ wasn't translated: ReCON makes one.
	static void Slots(array<ref ReCON_SlotName> list)
	{
		int n = g_Game.ConfigGetChildrenCount("CfgSlots");
		for (int i = 0; i < n; i++)
		{
			string cls;
			if (!g_Game.ConfigGetChildName("CfgSlots", i, cls))
				continue;
			ReCON_SlotName sn = new ReCON_SlotName();
			g_Game.ConfigGetText("CfgSlots " + cls + " name", sn.name);
			if (sn.name == "")
				continue;
			g_Game.ConfigGetText("CfgSlots " + cls + " displayName", sn.label);
			if (sn.label.IndexOf("#") == 0)
				sn.label = Widget.TranslateString(sn.label); // a string table id (#STR_...)
			list.Insert(sn);
		}
	}

	// KindOf is what the list files a class under; "" for one that can't be
	// spawned as an item.
	static string KindOf(string section, string type)
	{
		switch (section)
		{
			case "CfgWeapons":
				if (Unfinished(type))
					return "";
				return "weapon";
			case "CfgMagazines":
				if (g_Game.IsKindOf(type, "Ammunition_Base"))
					return "ammo";
				return "magazine";
			case "CfgVehicles":
				if (g_Game.IsKindOf(type, "Transport"))
					return "vehicle";
				if (g_Game.IsKindOf(type, "AnimalBase"))
					return "animal";
				if (g_Game.IsKindOf(type, "ZombieBase"))
					return "infected";
				if (!g_Game.IsKindOf(type, "Inventory_Base"))
					return "";
				if (g_Game.IsKindOf(type, "Clothing"))
					return "clothing";
				return ItemKind(type);
		}
		return "";
	}

	// ItemKind files a CfgVehicles item by its script class: boxed rounds
	// (AmmoBox_*, not the empty AmmoBox case) count as ammo.
	protected static string ItemKind(string type)
	{
		typename t = ScriptType("CfgVehicles", type);
		if (!t)
			return "item";
		if (t.IsInherited(Box_Base) && type.IndexOf("AmmoBox_") == 0)
			return "ammo";
		if (t.IsInherited(Edible_Base))
			return "food";
		if (t.IsInherited(ToolBase))
			return "tool";
		if (t.IsInherited(ExplosivesBase))
			return "explosive";
		if (t.IsInherited(BaseBuildingBase) || t.IsInherited(TentBase))
			return "building";
		if (t.IsInherited(Container_Base))
			return "container";
		return "item";
	}

	// Unfinished says whether the weapon type has no script class of its
	// own (or a scripted parent's) and so would be made as a bare
	// Weapon_Base: no state machine and no damage data, so it can't be
	// fired, saved or read (vanilla's RPG7 is one: config only).
	static bool Unfinished(string type)
	{
		typename t = ScriptType("CfgWeapons", type);
		if (!t)
			return false;
		return t == Weapon_Base || t == Weapon;
	}

	// ScriptType is the script class a config class is made as: its own,
	// or its nearest scripted parent's; unset (false) when there is none.
	// Enforce won't return null as a typename, so it returns an unset one.
	protected static typename ScriptType(string section, string type)
	{
		typename none;
		string name = type;
		string path = section + " " + type;
		for (int depth = 0; depth < 32; depth++)
		{
			typename t = name.ToType();
			if (t)
				return t;
			if (!g_Game.ConfigGetBaseName(path, name) || name == "")
				return none;
			path = section + " " + name;
		}
		return none;
	}

	// Spawnable says whether type is a public item class (ReCON checks it is
	// in the list too; this guards against anything else).
	static bool Spawnable(string type)
	{
		TStringArray sections = {"CfgVehicles", "CfgWeapons", "CfgMagazines"};
		foreach (string section : sections)
		{
			string path = section + " " + type;
			if (g_Game.ConfigIsExisting(path))
				return g_Game.ConfigGetInt(path + " scope") == 2 && KindOf(section, type) != "";
		}
		return false;
	}
};
