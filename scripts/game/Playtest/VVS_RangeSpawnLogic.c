// Integration world only. Follow SCR_AutoSpawnLogic with a fixed site per player.
[BaseContainerProps(category: "Respawn")]
class VVS_RangeSpawnLogic : SCR_AutoSpawnLogic
{
	override protected void DoSpawn_S(int playerId)
	{
		array<Faction> factions = {};
		GetGame().GetFactionManager().GetFactionsList(factions);

		Faction targetFaction;
		if (!GetForcedFaction(targetFaction))
			targetFaction = factions.GetRandomElement();

		GetPlayerFactionComponent_S(playerId).RequestFaction(targetFaction);

		SCR_BasePlayerLoadout targetLoadout;
		if (!GetForcedLoadout(targetLoadout))
			targetLoadout = GetGame().GetLoadoutManager().GetRandomFactionLoadout(targetFaction);

		GetPlayerLoadoutComponent_S(playerId).RequestLoadout(targetLoadout);

		Faction faction = GetPlayerFactionComponent_S(playerId).GetAffiliatedFaction();
		if (!faction)
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		SCR_BasePlayerLoadout loadout = GetPlayerLoadoutComponent_S(playerId).GetLoadout();
		if (!loadout)
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		string site = "SouthRadio";
		if (playerId % 2 == 0)
			site = "NorthRadio";
		SCR_SpawnPoint point = SCR_SpawnPoint.Cast(GetGame().GetWorld().FindEntityByName(site));
		if (!point)
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		SCR_SpawnPointSpawnData data = new SCR_SpawnPointSpawnData(loadout.GetLoadoutResource(), point.GetRplId());
		if (!GetPlayerRespawnComponent_S(playerId).CanSpawn(data))
		{
			OnPlayerSpawnFailed_S(playerId);
			return;
		}

		GetPlayerRespawnComponent_S(playerId).RequestSpawn(data);
	}
}
