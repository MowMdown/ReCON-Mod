class CfgPatches
{
	class ReCON_Mod
	{
		units[] = {};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] = {"DZ_Data", "DZ_Scripts"};
	};
};

class CfgMods
{
	class ReCON_Mod
	{
		dir = "ReCON";
		name = "ReCON";
		author = "MowMdown";
		// Monetized servers need Bohemia Interactive's approval: see NOTICE.
		version = "1.0.7";
		// CF is optional. When it is loaded, who placed an object is saved with
		// it through CF mod storage (ReCON_Placed.c), which uses this version.
		storageVersion = 1;
		type = "mod";
		dependencies[] = {"Game", "World", "Mission"};

		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"ReCON/scripts/3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] = {"ReCON/scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"ReCON/scripts/5_Mission"};
			};
		};
	};
};
