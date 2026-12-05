// ReCON_Restore gives a player back items ReCON saved when they died (the
// ones the admin picked): each with its attachments and contents, its
// condition, quantity (rounds for a magazine) and wetness. Clothing and
// gear go into their slot if it's free (what was held, into empty hands), else anywhere free in their
// inventory, else on the ground at their feet; attachments onto their parent
// and contents into their container. A class the server doesn't have is
// skipped and named in the result.
// ReCON_RestoreLater is a restore waiting for the player's inventory to be
// emptied (clear): the deleted items still hold their slots until the
// game has removed them.
class ReCON_RestoreLater
{
	PlayerBase player;
	ref array<ref ReCON_Item> items;
	float health;
};

class ReCON_Restore
{
	protected static ref array<ref ReCON_RestoreLater> s_Later = new array<ref ReCON_RestoreLater>();
	protected static ref TStringArray s_Skipped;
	// The health every item gets, as a fraction of its most (-1: as saved).
	protected static float s_Health = -1;

	// Run gives back items (a loadout, or picked from a death save).
	// condition: "worn" (65%) or "pristine" (100%) sets every item's
	// condition; "" keeps the one saved. clear empties their inventory first
	// (what they wear, carry and hold).
	static string Run(PlayerBase p, array<ref ReCON_Item> items, string condition, bool clear)
	{
		if (!items || items.Count() == 0)
			return "no items to give back";
		s_Skipped = new TStringArray();
		s_Health = -1;
		if (condition == "worn")
			s_Health = 0.65;
		else if (condition == "pristine")
			s_Health = 1;
		if (clear)
		{
			ReCON_RestoreLater later = new ReCON_RestoreLater();
			later.player = p;
			later.items = items;
			later.health = s_Health;
			s_Later.Insert(later);
			p.ClearInventory();
			g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(ReCON_Restore.RunLater, 1000, false);
			return "";
		}
		MakeAll(p, items);
		if (s_Skipped.Count() > 0)
			return "not made (not on this server): " + JoinSkipped();
		return "";
	}

	// MakeAll makes the items, then what was on and in each one made. A work
	// list, no recursion (see ReCON_DeathSaves.Pick).
	protected static void MakeAll(PlayerBase p, array<ref ReCON_Item> items)
	{
		array<ref ReCON_Item> todo = new array<ref ReCON_Item>();
		array<EntityAI> on = new array<EntityAI>(); // what it goes on or in
		array<bool> attach = new array<bool>();
		int n = items.Count();
		int i;
		int j;
		for (i = 0; i < n; i++)
		{
			todo.Insert(items[i]);
			on.Insert(null);
			attach.Insert(true);
		}
		for (i = 0; i < todo.Count(); i++)
		{
			ReCON_Item it = todo[i];
			if (!it)
				continue;
			EntityAI e = null;
			if (i < n)
				e = Make(p, null, it, true, i, n);
			else if (on[i])
				e = Make(p, on[i], it, attach[i], 0, 1);
			if (!e)
				continue; // not made: nor is what was on and in it
			if (it.attachments)
			{
				for (j = 0; j < it.attachments.Count(); j++)
				{
					todo.Insert(it.attachments[j]);
					on.Insert(e);
					attach.Insert(true);
				}
			}
			if (it.cargo)
			{
				for (j = 0; j < it.cargo.Count(); j++)
				{
					todo.Insert(it.cargo[j]);
					on.Insert(e);
					attach.Insert(false);
				}
			}
		}
	}

	// RunLater makes the items of the restores that emptied an inventory
	// first (a second ago). A player who died or left meanwhile gets nothing.
	static void RunLater()
	{
		array<ref ReCON_RestoreLater> due = new array<ref ReCON_RestoreLater>();
		foreach (ReCON_RestoreLater l : s_Later)
			due.Insert(l);
		s_Later.Clear();
		foreach (ReCON_RestoreLater d : due)
		{
			if (!d.player || !d.player.IsAlive())
				continue;
			s_Skipped = new TStringArray();
			s_Health = d.health;
			MakeAll(d.player, d.items);
			if (s_Skipped.Count() > 0)
				ReCON_Log.Info("restore: not made (not on this server): " + JoinSkipped());
		}
	}

	protected static string JoinSkipped()
	{
		string names = "";
		foreach (string t : s_Skipped)
		{
			if (names != "")
				names += ", ";
			names += t;
		}
		return names;
	}

	// Make creates it (on parent when there is one: attached, or in its
	// cargo); MakeAll makes what was on and in it.
	protected static EntityAI Make(PlayerBase p, EntityAI parent, ReCON_Item it, bool attach, int i, int n)
	{
		if (!ReCON_Catalog.Spawnable(it.type))
		{
			s_Skipped.Insert(it.type);
			return null;
		}
		EntityAI e;
		if (parent)
		{
			if (attach)
				e = parent.GetInventory().CreateAttachment(it.type);
			else if (it.row >= 0 && it.col >= 0)
				e = parent.GetInventory().CreateEntityInCargoEx(it.type, 0, it.row, it.col, it.flip); // where it was placed
			if (!e)
				e = parent.GetInventory().CreateEntityInCargo(it.type);
		}
		else if (it.slot == "Hands")
		{
			if (!p.GetItemInHands())
				e = p.GetHumanInventory().CreateInHands(it.type);
		}
		else if (it.slot != "")
		{
			e = p.GetInventory().CreateAttachment(it.type);
		}
		if (!e)
			e = ReCON_Actions.InInventory(p, it.type);
		if (!e)
			e = ReCON_Actions.OnGround(p, it.type, i, n);
		if (!e)
		{
			s_Skipped.Insert(it.type);
			return null;
		}
		Apply(e, it);
		return e;
	}

	protected static void Apply(EntityAI e, ReCON_Item it)
	{
		bool damage = e.HasDamageSystem(); // none on an unfinished class
		if (damage && s_Health >= 0)
			e.SetHealth("", "", e.GetMaxHealth("", "") * s_Health);
		else if (damage && it.healthMax > 0)
			e.SetHealth("", "", it.health);
		ItemBase ib = ItemBase.Cast(e);
		if (!ib)
			return;
		Magazine mag = Magazine.Cast(e);
		if (it.liquid > 0 && ib.IsLiquidContainer())
			ib.SetLiquidType(it.liquid); // before the quantity (saves from before 1.0.7 have none)
		if (it.quantityMax > 0)
		{
			if (mag)
				mag.ServerSetAmmoCount((int)it.quantity);
			else if (ib.HasQuantity())
				ib.SetQuantity(it.quantity);
		}
		if (it.wet > 0)
			ib.SetWet(it.wet);
		LoadRounds(e, it.ammo);
	}

	// LoadRounds fills a magazine (to its most) or a gun's internal magazine
	// with ammo, a round item class (Ammo_556x45Tracer); "" leaves it as is.
	static void LoadRounds(EntityAI e, string ammo)
	{
		if (ammo == "")
			return;
		Magazine mag = Magazine.Cast(e);
		if (mag)
		{
			string bullet; // the cartridge type the round item holds (Bullet_556x45)
			g_Game.ConfigGetText("CfgMagazines " + ammo + " ammo", bullet);
			if (bullet == "")
				return;
			mag.ServerSetAmmoCount(0);
			int most = mag.GetAmmoMax();
			for (int i = 0; i < most; i++)
				mag.ServerStoreCartridge(0, bullet);
			mag.SetSynchDirty();
			return;
		}
		Weapon_Base gun = Weapon_Base.Cast(e);
		if (gun && gun.HasInternalMagazine(-1))
			gun.SpawnAmmo(ammo, WeaponWithAmmoFlags.CHAMBER);
	}
};
