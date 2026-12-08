// ReCON_Equip puts one item on a player: into a slot of theirs or of an
// item they have (a scope on their rifle, a pistol in the holster), or
// inside one of their items wherever it fits best. A taken slot's item is
// dropped on the ground at their feet; if the game won't drop it, it is
// deleted and the new item made half a second later, once the slot is free.
// Magazines come full, filled with ammo (a round item class) when given.
class ReCON_EquipLater
{
	PlayerBase player;
	EntityAI parent;
	string type;
	int slot;
	bool hands; // into the player's hands, not slot
	string ammo;
};

class ReCON_Equip
{
	protected static ref array<ref ReCON_EquipLater> s_Later = new array<ref ReCON_EquipLater>();

	// Run puts type on p: in slot (a slot name; "" = inside) of the item
	// with id parentId (0 = p themselves; slot "Hands": into their hands).
	static string Run(PlayerBase p, string type, string slot, int parentId, string ammo)
	{
		if (!ReCON_Catalog.Spawnable(type))
			return type + " isn't an item this server can spawn";
		EntityAI parent = p;
		if (parentId != 0)
		{
			parent = Find(p, parentId);
			if (!parent)
				return "no item " + parentId + " on them";
		}
		if (slot == "")
		{
			EntityAI inside = parent.GetInventory().CreateEntityInCargo(type);
			if (!inside)
				inside = ReCON_Actions.OnGround(p, type, 0, 1); // no room inside
			if (!inside)
				return "the game couldn't create " + type;
			Fill(inside, ammo);
			return "";
		}
		if (slot == "Hands" && parentId == 0)
			return ToHands(p, type, ammo);
		int id = InventorySlots.GetSlotIdFromString(slot);
		if (id == InventorySlots.INVALID)
			return "no slot " + slot;
		EntityAI old = parent.GetInventory().FindAttachment(id);
		if (old)
		{
			p.ServerDropEntity(old);
			if (parent.GetInventory().FindAttachment(id) == old)
			{
				// It wouldn't drop: delete it, and make the new one once the slot is free.
				old.Delete();
				ReCON_EquipLater later = new ReCON_EquipLater();
				later.player = p;
				later.parent = parent;
				later.type = type;
				later.slot = id;
				later.ammo = ammo;
				s_Later.Insert(later);
				g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(ReCON_Equip.RunLater, 500, false);
				return "";
			}
		}
		return Attach(parent, type, id, slot, ammo);
	}

	// ToHands puts type in p's hands; what they held is dropped at their feet
	// (deleted if the game won't drop it, the new one made once they're free).
	protected static string ToHands(PlayerBase p, string type, string ammo)
	{
		EntityAI old = p.GetItemInHands();
		if (old)
		{
			p.ServerDropEntity(old);
			if (p.GetItemInHands() == old)
			{
				old.Delete();
				ReCON_EquipLater later = new ReCON_EquipLater();
				later.player = p;
				later.parent = p;
				later.type = type;
				later.hands = true;
				later.ammo = ammo;
				s_Later.Insert(later);
				g_Game.GetCallQueue(CALL_CATEGORY_GAMEPLAY).CallLater(ReCON_Equip.RunLater, 500, false);
				return "";
			}
		}
		EntityAI e = p.GetHumanInventory().CreateInHands(type);
		if (!e)
			return "the game couldn't put " + type + " in their hands";
		Fill(e, ammo);
		return "";
	}

	protected static string Attach(EntityAI parent, string type, int id, string slot, string ammo)
	{
		EntityAI e;
		Weapon_Base gun = Weapon_Base.Cast(parent);
		if (gun && id == InventorySlots.GetSlotIdFromString("magazine"))
			e = gun.SpawnAttachedMagazine(type, WeaponWithAmmoFlags.CHAMBER); // as the game loads a gun: a round chambered too
		else
			e = parent.GetInventory().CreateAttachmentEx(type, id);
		if (!e)
			return "the game wouldn't put " + type + " in " + slot;
		Fill(e, ammo);
		return "";
	}

	// RunLater makes the items whose slot had to be emptied first. A player
	// who died or left meanwhile gets nothing.
	static void RunLater()
	{
		array<ref ReCON_EquipLater> due = new array<ref ReCON_EquipLater>();
		foreach (ReCON_EquipLater l : s_Later)
			due.Insert(l);
		s_Later.Clear();
		foreach (ReCON_EquipLater d : due)
		{
			if (!d.player || !d.player.IsAlive() || !d.parent)
				continue;
			string err;
			if (d.hands)
				err = ToHands(d.player, d.type, d.ammo);
			else
				err = Attach(d.parent, d.type, d.slot, InventorySlots.GetSlotName(d.slot), d.ammo);
			if (err != "")
				ReCON_Log.Info("equip: " + err);
		}
	}

	protected static void Fill(EntityAI e, string ammo)
	{
		ReCON_Actions.FillUp(e);
		ReCON_Restore.LoadRounds(e, ammo);
	}

	// Find is the item with that id among everything p has.
	protected static EntityAI Find(PlayerBase p, int id)
	{
		array<EntityAI> all = new array<EntityAI>();
		p.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, all);
		foreach (EntityAI e : all)
		{
			if (e && e.GetID() == id)
				return e;
		}
		return null;
	}
};
