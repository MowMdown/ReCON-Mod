// ReCON_Raid tells a base's players when someone else destroys or
// dismantles a part of it. A base is a raised flag pole and every placed
// object within RADIUS of it; its owner is whoever placed the flag pole.
// With raid alerts on (ReCON's reply) the owner, if online, gets a popup, at most
// once per s_CooldownMs per flag. A "raid" event goes to ReCON either way.
class ReCON_Raid
{
	static bool s_On;
	static const float RADIUS = 100;
	// Ms between one flag's alerts: the mod's raidCooldown setting, or ReCON's reply (300 s until either is read).
	static int s_CooldownMs = 300000;
	// When each flag (by persistent ID) last alerted, g_Game.GetTime() ms.
	protected static ref map<string, int> s_Last;

	static void OnPart(BaseBuildingBase base, Man by, string part, string how)
	{
		if (!g_Game.IsDedicatedServer() || !base)
			return;
		ReCON_Module recon = ReCON_Module.Get();
		if (!recon)
			return;
		vector at = base.GetPosition();
		TerritoryFlag flag = RaisedFlagNear(at);

		// The base's owner: whoever placed its flag pole, or with no flag
		// whoever placed this. Not other placers nearby, so a griefer's
		// wall can't make the base "theirs".
		set<string> owners = new set<string>();
		if (flag)
		{
			if (flag.m_ReCON_PlacerId != "")
				owners.Insert(flag.m_ReCON_PlacerId);
		}
		else if (base.m_ReCON_PlacerId != "")
			owners.Insert(base.m_ReCON_PlacerId);

		string byId;
		string byName;
		if (by && by.GetIdentity())
		{
			byId = by.GetIdentity().GetPlainId();
			byName = by.GetIdentity().GetName();
		}
		if (byId != "" && owners.Find(byId) >= 0)
			return; // their own base

		ReCON_Event ev = new ReCON_Event();
		ev.type = "raid";
		ev.x = at[0];
		ev.y = at[1];
		ev.z = at[2];
		ev.killer = byId;
		ev.killerName = byName;
		ev.object = base.GetType();
		ev.objectName = base.GetDisplayName();
		ev.part = part;
		ev.how = how;
		if (by)
		{
			EntityAI hands = by.GetHumanInventory().GetEntityInHands();
			if (hands)
				ev.weapon = hands.GetType();
		}

		if (s_On && flag && owners.Count() > 0 && Due(flag))
		{
			array<Man> men = new array<Man>();
			g_Game.GetPlayers(men);
			foreach (Man man : men)
			{
				if (!man.GetIdentity())
					continue;
				string id = man.GetIdentity().GetPlainId();
				if (owners.Find(id) < 0)
					continue;
				NotificationSystem.SendNotificationToPlayerIdentityExtended(man.GetIdentity(), 12, "Raid alert", "Your base is being raided: " + base.GetDisplayName() + " was " + how + ".");
				ev.told.Insert(id);
			}
		}
		recon.QueueEvent(ev);
	}

	// Due says whether the flag may alert now, and if so starts its cooldown.
	protected static bool Due(TerritoryFlag flag)
	{
		if (!s_Last)
			s_Last = new map<string, int>();
		string key = ReCON_Vehicles.PersistentID(flag);
		if (key == "")
			key = flag.GetID().ToString();
		int now = g_Game.GetTime();
		int last;
		if (s_Last.Find(key, last) && now - last < s_CooldownMs)
			return false;
		s_Last.Set(key, now);
		return true;
	}

	// RaisedFlagNear is the nearest flag pole within RADIUS whose flag is up.
	protected static TerritoryFlag RaisedFlagNear(vector at)
	{
		TerritoryFlag best;
		float bestD = RADIUS;
		foreach (EntityAI e : ReCON_PlacedObjects.All())
		{
			TerritoryFlag f = TerritoryFlag.Cast(e);
			if (!f || !f.FindAttachmentBySlotName("Material_FPole_Flag") || f.GetAnimationPhase("flag_mast") >= 1)
				continue;
			float d = vector.Distance(f.GetPosition(), at);
			if (d <= bestD)
			{
				best = f;
				bestD = d;
			}
		}
		return best;
	}
};

modded class BaseBuildingBase
{
	override void OnPartDestroyedServer(Man player, string part_name, int action_id, bool destroyed_by_connected_part = false)
	{
		super.OnPartDestroyedServer(player, part_name, action_id, destroyed_by_connected_part);
		if (!destroyed_by_connected_part)
			ReCON_Raid.OnPart(this, player, part_name, "destroyed");
	}

	override void OnPartDismantledServer(notnull Man player, string part_name, int action_id)
	{
		super.OnPartDismantledServer(player, part_name, action_id);
		ReCON_Raid.OnPart(this, player, part_name, "dismantled");
	}
};
