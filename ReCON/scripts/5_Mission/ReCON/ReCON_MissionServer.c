// MissionServer drives ReCON_Module and the placed-object store. Every
// override calls super first, so it chains with other mods' (CF's too).
modded class MissionServer
{
	override void OnInit()
	{
		super.OnInit();
		ReCON_Module.Create();
	}

	override void OnMissionStart()
	{
		super.OnMissionStart();
		ReCON_Module m = ReCON_Module.Get();
		if (m)
			m.OnMissionStart();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		ReCON_Module m = ReCON_Module.Get();
		if (m)
			m.OnUpdate(timeslice);
		ReCON_PlacedObjects.Tick(timeslice);
		ReCON_ItemHistory.Tick(timeslice);
		ReCON_LastInventory.Tick(timeslice);
	}

	override void PlayerDisconnected(PlayerBase player, PlayerIdentity identity, string uid)
	{
		string steamId;
		if (identity)
			steamId = identity.GetPlainId();
		if (player && player.IsAlive())
			ReCON_LastInventory.Save(player, steamId); // before super, which can delete the body
		super.PlayerDisconnected(player, identity, uid);
		ReCON_ItemHistory.OnDisconnect(steamId);
		ReCON_Module m = ReCON_Module.Get();
		if (m)
			m.OnClientDisconnect(steamId);
	}
};
