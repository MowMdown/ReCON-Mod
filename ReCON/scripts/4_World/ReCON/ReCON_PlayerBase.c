// Tells ReCON_Module about deaths and hits, with who or what did it, and
// keeps ReCON's toggles on the player (AI ignore, frozen; god mode is
// DayZ's own SetAllowDamage).
modded class PlayerBase
{
	// What last hurt them and when (g_Game.GetTime(), ms), for telling what
	// a death no one caused was: a fall, a fire.
	string m_ReCON_LastAmmo;
	int m_ReCON_LastHitAt;
	// Set by ReCON's Kill action just before it kills them.
	bool m_ReCON_AdminKill;
	// Zombies and animals don't go for them.
	bool m_ReCON_AIIgnore;
	// Held at m_ReCON_FrozenAt (ReCON_Actions.HoldFrozen).
	bool m_ReCON_Frozen;
	vector m_ReCON_FrozenAt;

	override void EEHitBy(TotalDamageResult damageResult, int damageType, EntityAI source, int component, string dmgZone, string ammo, vector modelPos, float speedCoef)
	{
		super.EEHitBy(damageResult, damageType, source, component, dmgZone, ammo, modelPos, speedCoef);
		m_ReCON_LastAmmo = ammo;
		m_ReCON_LastHitAt = g_Game.GetTime();
		if (!g_Game.IsDedicatedServer())
			return;
		ReCON_Module recon = ReCON_Module.Get();
		if (recon)
			recon.OnHit(this, damageResult, source, dmgZone, ammo);
	}

	// In god mode legs don't break (mending them still works).
	override void SetBrokenLegs(int stateId)
	{
		if (Math.AbsInt(stateId) == eBrokenLegs.BROKEN_LEGS && !GetAllowDamage()) // the game breaks them with -BROKEN_LEGS
			return;
		super.SetBrokenLegs(stateId);
	}

	override bool CanBeTargetedByAI(EntityAI ai)
	{
		if (m_ReCON_AIIgnore)
			return false;
		return super.CanBeTargetedByAI(ai);
	}

	// Notes what goes in their slots (the hands too) for ReCON_ItemHistory.
	override void EEItemAttached(EntityAI item, string slot_name)
	{
		super.EEItemAttached(item, slot_name);
		if (g_Game.IsDedicatedServer())
			ReCON_ItemHistory.OnAttached(this, item, slot_name);
	}

	// The right hand is the Hands slot (a magazine in the left hand has its own
	// slot). The same class as the newest isn't noted twice.
	override void EEItemIntoHands(EntityAI item)
	{
		super.EEItemIntoHands(item);
		if (g_Game.IsDedicatedServer())
			ReCON_ItemHistory.OnAttached(this, item, "Hands");
	}

	override void EEKilled(Object killer)
	{
		super.EEKilled(killer);
		if (!g_Game.IsDedicatedServer())
			return;
		ReCON_Module recon = ReCON_Module.Get();
		if (recon)
			recon.OnKilled(this, killer);
	}
};

// A player in god mode (ReCON's, or anything else's SetAllowDamage(false))
// gets no cuts (every way the game adds one asks CanAddBleedingSource
// first), no new illnesses, and the ones they have don't grow; curing them
// still works.
modded class BleedingSourcesManagerServer
{
	override protected bool CanAddBleedingSource(int bit)
	{
		if (m_Player && !m_Player.GetAllowDamage())
			return false;
		return super.CanAddBleedingSource(bit);
	}
};

modded class PlayerAgentPool
{
	override void AddAgent(int agent_id, float count)
	{
		if (count > 0 && m_Player && !m_Player.GetAllowDamage())
			return;
		super.AddAgent(agent_id, count);
	}

	override void GrowAgents(float deltaT)
	{
		if (m_Player && !m_Player.GetAllowDamage())
			return;
		super.GrowAgents(deltaT);
	}
};
