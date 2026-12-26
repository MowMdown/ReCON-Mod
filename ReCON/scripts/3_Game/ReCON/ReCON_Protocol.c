// What the mod and ReCON say to each other: one POST to <url>api/mod/sync
// every intervalMs. The mod sends every online player's state, what
// happened since the last sync (kills) and how the commands from the last
// reply went; ReCON answers with the commands to run next. The field names
// are the JSON keys, so they must match ReCON's (internal/modlink).

const int RECON_PROTOCOL = 1;

class ReCON_Sync
{
	int v = RECON_PROTOCOL;
	string mod = "1.1.3";
	string key;      // the RCON password
	string world;    // "chernarusplus"
	int year;        // the in-game date and time
	int month;
	int day;
	int hour;
	int minute;
	ref ReCON_World weather = new ReCON_World();
	ref array<ref ReCON_PlayerState> players = new array<ref ReCON_PlayerState>();
	ref array<ref ReCON_Event> events = new array<ref ReCON_Event>();
	ref array<ref ReCON_Result> results = new array<ref ReCON_Result>();
	// The items the server can spawn, sent a page at a time while ReCON asks
	// (the reply's catalogNext): catalog holds entries catalogAt onwards of
	// catalogTotal.
	int catalogTotal;
	int catalogAt;
	ref array<ref ReCON_CatalogItem> catalog = new array<ref ReCON_CatalogItem>();
	// Every inventory slot's name, sent with the catalog's first page.
	ref array<ref ReCON_SlotName> slots;
	// Every vehicle on the server, sent every few seconds (vehiclesSent
	// says this sync has them).
	bool vehiclesSent;
	ref array<ref ReCON_Vehicle> vehicles = new array<ref ReCON_Vehicle>();
	// The map's dynamic events (helicopter crashes, toxic zones), with the
	// vehicles.
	ref array<ref ReCON_WorldEvent> worldEvents = new array<ref ReCON_WorldEvent>();
	// The bears, wolves and guard dogs alive on the server, every sync
	// (predatorsSent says this mod sends them).
	bool predatorsSent;
	ref array<ref ReCON_Predator> predators = new array<ref ReCON_Predator>();
	// The loot tier grid from areaflags.map, when the reply asked (wantTiers).
	bool tiersSent;
	ref ReCON_TierGrid tiers;
	// The map's place names, when the reply asked for them (wantPlaces).
	bool placesSent;
	ref array<ref ReCON_Place> places = new array<ref ReCON_Place>();
	// The vehicles ReCON asked to see inside (the reply's watchVehicles).
	ref array<ref ReCON_VehicleDetail> vehicleDetails = new array<ref ReCON_VehicleDetail>();
	// The objects players placed, every 30 s (placedSent), and what is in
	// the ones the reply's watchPlaced asked about.
	bool placedSent;
	ref array<ref ReCON_Placed> placed = new array<ref ReCON_Placed>();
	ref array<ref ReCON_PlacedDetail> placedDetails = new array<ref ReCON_PlacedDetail>();
	// The vehicles with someone in them, every sync, plus each one once
	// more on the sync after its last player got out (crewSent: this mod
	// sends them; 1.0.3 on).
	bool crewSent;
	ref array<ref ReCON_Vehicle> crewVehicles = new array<ref ReCON_Vehicle>();
	// Mission files ReCON asked for (the reply's wantMission), as text.
	ref array<ref ReCON_MissionFile> missionFiles = new array<ref ReCON_MissionFile>();
	// How many event spots the mod holds to check (the reply's spotChecks),
	// and the ones checked this sync: whether the event is there.
	int spotsHeld = -1;
	ref array<ref ReCON_SpotState> spots = new array<ref ReCON_SpotState>();
};

class ReCON_MissionFile
{
	string name;     // as asked: "cfgeventspawns.xml", "db/events.xml"
	bool found;
	string text;
};

// ReCON_SpotCheck is one place an event can spawn: it is up when an object
// of one of the types is within radius of x, z.
class ReCON_SpotCheck
{
	int id;
	float x;
	float z;
	float radius;
	ref array<string> types = new array<string>();
};

class ReCON_SpotState
{
	int id;
	bool on;
};

class ReCON_Placed
{
	int id;          // this run's
	string pid;      // persistent ID: b1:b2:b3:b4
	string type;
	string kind;     // base | tent | storage | trap | other
	string name;
	float x;
	float z;
	float health;    // 0-1
	string placer;   // who placed it ("" unknown: before recon-mod 1.0.1)
	string placerId; // their SteamID64
	int placedAt;    // unix time; 0 unknown
};

class ReCON_PlacedDetail
{
	int id;
	ref array<ref ReCON_Zone> zones = new array<ref ReCON_Zone>();
	ref array<ref ReCON_Item> items = new array<ref ReCON_Item>();
};

class ReCON_Predator
{
	int id;
	string type;     // class name
	string kind;     // bear | wolf | dog
	float x;
	float z;
	float heading;   // degrees, 0 = north, clockwise
	float health = -1; // 1.0.3 on: 0-1
};

class ReCON_WorldEvent
{
	int id;
	string type;     // class name
	string kind;     // crash | gas | area
	float x;
	float y;         // metres above (+) or below (-) the ground (a gas zone's centre: the gas reaches 30 m above, 10 m below)
	float z;
	float radius;    // an area's, in metres (0 for a crash)
	string tag;      // a gas zone ReCON placed: ReCON's tag for it ("" otherwise)
};

// ReCON_TierGrid is the loot tiers read from areaflags.map (ReCON_Tiers):
// n × n cells from the south-west corner, run-length coded (value, count...),
// a value being the cell's tier bits; or why it couldn't be read.
class ReCON_TierGrid
{
	float sizeX;
	float sizeZ;
	int n;
	ref array<int> runs = new array<int>();
	string error;
};

class ReCON_Place
{
	string name;
	string type;     // Capital, City, Village, Local, Marine, Hill, ViewPoint, Camp, Ruin, RailroadStation, LocalOffice...
	float x;
	float z;
};

class ReCON_VehicleDetail
{
	int id;
	ref array<ref ReCON_Zone> zones = new array<ref ReCON_Zone>(); // its damage zones: engine, fuel tank, body...
	ref array<ref ReCON_Item> items = new array<ref ReCON_Item>(); // its parts (attachments) and cargo
};

class ReCON_Zone
{
	string name;
	float health;    // 0-1
};

class ReCON_Vehicle
{
	int id;          // its object id (deleteVehicle's text)
	string type;     // class name
	string name;     // display name
	float x;
	float z;
	float heading;   // degrees, 0 = north
	float health;    // 0-1
	float fuel;      // 0-1, -1 when it isn't a car
	int crew;        // how many are in it
	bool engine;     // the engine is running
};

class ReCON_CatalogItem
{
	string type;  // class name
	string name;  // display name
	string kind;  // weapon | magazine | ammo | clothing | food | tool | explosive | building | container | vehicle | animal | infected | item
	// What fits where (null when it has none), read from the item's config
	// (ReCON_Catalog.Rules); not for vehicles, animals or infected.
	ref TStringArray slots;   // inventorySlot[]: the slots it can go in
	ref TStringArray att;     // attachments[]: the slots it has
	ref TIntArray cargo;      // itemsCargoSize[]: its inside grid, columns, rows
	ref TIntArray size;       // itemSize[]: width, height (upright)
	ref TStringArray mags;    // a weapon's magazines[]
	ref TStringArray chamber; // a weapon's chamberableFrom[]: rounds (and clips) it loads directly
	int cap;                  // a weapon's chamberSize; a magazine's or ammo's count
	ref TStringArray ammo;    // a magazine's ammoItems[]: the rounds it holds
};

// ReCON_SlotName is an inventory slot and its name in the game (CfgSlots).
class ReCON_SlotName
{
	string name;
	string label;
};

class ReCON_PlayerState
{
	string steamId;  // SteamID64; ReCON works out the BattlEye GUID from it
	string name;
	float x;         // position: x east, y height, z north (metres)
	float y;
	float z;
	float heading;   // degrees, 0 = north
	bool alive;
	float health;    // 0-100
	float blood;     // 0-5000
	float shock;     // 0-100 (low knocks out)
	float water;     // 0-5000
	float energy;    // 0-5000 (food)
	float heat;      // heat comfort, -1 (freezing) .. 1 (overheating)
	float heatBuffer;    // the heat buff ("comfort"), 0 (none) .. heatBufferMax
	float heatBufferMax;
	float heatBufferCap; // how much of it their clothes allow, 0.35 .. 1
	int heatBufferStage; // the HUD's buff icon: 0 none, 1-3
	int wet;         // 0 dry, 1 wet
	float stamina;
	float staminaMax;    // DayZ's stamina maximum (100 by default)
	float staminaCap;    // the most they can have now: carried weight lowers it
	int bleeding;    // open wounds
	int agents;      // illnesses, eAgents bits
	int brokenLegs;  // 0 no, 1 broken, 2 splinted
	bool unconscious;
	bool restrained;
	string hands;    // class name of the item in hand
	string vehicle;  // class name of the vehicle they are in
	string handsName;   // their names as the game shows them ("Wood Axe")
	string vehicleName;
	int vehicleId;   // the vehicle's id (ReCON_Vehicle.id), 1.0.3 on
	int seat = -1;   // their crew position in it; -1 not in one
	bool driver;     // they are driving it
	int kills;       // this session, as the mod saw them
	int deaths;
	// ReCON's toggles on them (1.0.6 on): no damage, zombies and animals
	// ignore them, held in place.
	bool god;
	bool aiIgnore;
	bool frozen;
	// Everything they carry, only while ReCON is watching them (the reply's
	// watch list); inv says whether inventory was read (it may be empty).
	bool inv;
	ref array<ref ReCON_Item> inventory = new array<ref ReCON_Item>();
};

// The weather now, and where each part is heading (the forecast).
// ReCON_Item is one item a player carries, with what is attached to it and
// what is in its cargo.
class ReCON_Item
{
	int id;              // the entity's ID this session (stays put between syncs)
	string type;         // class name
	string name;         // display name
	string slot;         // the slot it is attached in ("Back", "magazine"; "Hands"), "" in cargo
	int row;             // in cargo: where (-1 when attached; giving it: -1 is anywhere free)
	int col;
	bool flip;           // in cargo: turned (width and height swapped)
	string ammo;         // giving a magazine or a gun with an internal magazine: the rounds to fill it with (Ammo_556x45Tracer); "" its default
	float quantity;      // stack, rounds, ml...; quantityMax 0 when it has none
	float quantityMax;
	string unit;         // "rounds", "ml" or ""
	int liquid;          // a liquid container's liquid type (LIQUID_*), 0 when none
	float health;
	float healthMax;
	int healthLevel;     // 0 pristine, 1 worn, 2 damaged, 3 badly damaged, 4 ruined
	float wet;           // 0-1
	float temperature;   // degrees C
	ref array<ref ReCON_Item> attachments = new array<ref ReCON_Item>();
	ref array<ref ReCON_Item> cargo = new array<ref ReCON_Item>();
};

class ReCON_World
{
	float overcast;      // 0-1
	float rain;          // 0-1
	float fog;           // 0-1
	float snow;          // 0-1
	float windSpeed;     // m/s
	float windDir;       // degrees
	float overcastTarget;
	float rainTarget;
	float fogTarget;
	float snowTarget;
	float windSpeedTarget;
	float windDirTarget;
	string mode;         // world: the map's weather; forecast: only what was set; static: frozen
	bool timeFrozen;
	float sunrise;       // today's sunrise and sunset on this map, in hours (5.5 = 05:30)
	float sunset;
};

class ReCON_Event
{
	// "kill"; 1.0.6 on also "hit" (a player was hurt: victim is them,
	// killer who or what did it) and "raid" (a base part was destroyed or
	// dismantled: killer is who did it, if a player).
	string type;
	string victim;     // SteamID64 ("" for an AI or animal)
	string victimName;
	string killer;     // SteamID64 ("" for the environment, an AI or animal)
	string killerName;
	string weapon;     // class name
	// What killed them: player, suicide, admin, vehicle, infected, animal,
	// explosion, trap, fall, fire, drowned, bleeding, dehydration,
	// starvation, cold, illness, or "" when it can't tell.
	string cause;
	int agents;        // the illnesses they had (eAgents bits)
	float distance;
	float x;           // where the victim died
	float y;
	float z;
	int at;            // seconds since the mod started (ReCON stamps the real time)
	// hit: the body part (damage zone), the ammo, and the health, blood
	// and shock it took; health is what they have left.
	string zone;
	string ammo;
	float damage;
	float bloodLoss;
	float shock;
	float health;
	// raid: the object (class and display name), the part, destroyed or
	// dismantled, and the players told (SteamID64s).
	string object;
	string objectName;
	string part;
	string how;
	ref array<string> told = new array<string>();
	// A player victim's inventory as they died, saved in a file of its own
	// (ReCON_DeathSaves; ReCON asks for it with deathSave): its id ("" none)
	// and how many items, all levels.
	string saveId;
	int saveItems;
};

class ReCON_Command
{
	int id;
	// On the server: deleteVehicle, deleteAnimal (text: its id), spawnAt (text: the class,
	// value: how many, x, z: where; a vehicle is one, whole).
	// On a player: heal | dry | kill | teleport | teleportTo | set | message | spawn |
	// condition (text: the item's id, value: 0 pristine to 4 ruined) |
	// god | aiIgnore | freeze (value 1 on, 0 off) |
	// cure (text: bleeding | legs | unconscious | restrained | illness, value: the illness's eAgents bit) |
	// curse (text: bleed | legs | knockout) |
	// equip (text: the class; stat: the slot, "" = inside; target: the item it goes on or in, by id, "" or "0" = the player; ammo).
	// On the world: weather | weatherMode | storm | rainThresholds | date | freezeTime |
	// broadcast (title, text, seconds: to everyone) | cleanup |
	// gasZone (text: ReCON's tag, x, z: where, y: metres above (+) or below (-) the ground, 0 = on it, -30 to 100,
	// value: radius in metres) | gasZoneRemove (text: the tag).
	// Reading a player's files (steamId: whose, online or not): itemHistory
	// (the result's history) | deathSave (text: the save's id; the result's
	// save) | lastInventory (the result's inventory and at).
	// restoreDeath (on a player: text, the save's id; ids, the items to give back).
	string action;
	string steamId;  // the player it acts on
	string target;   // teleportTo: the player to go to
	float x;         // teleport: where (y 0 = ground level; text "face": turn to value, a compass heading)
	float y;
	float z;
	string stat;     // set: health | blood | shock | water | energy; spawn: where (ground | inventory | hands)
	float value;
	string text;     // message
	string ammo;     // equip: the rounds to fill a magazine (or internal magazine) with (Ammo_556x45Tracer); "" its default
	string replace;     // spawn: a vehicle (persistent ID) to delete once the new one exists, crew put out first
	string replaceType; // ...and its class: deleted only if both match
	ref array<ref ReCON_Item> items; // restore: the items to give back (in the inventory's shape)
	string condition;   // restore: worn | pristine | "" (as saved)
	bool clear;         // restore: empty their inventory first
	string title;
	float seconds;
	// weather: stat is overcast | rain | fog | snow | windSpeed | windDir (degrees),
	// value where it goes, over transition seconds, staying at least hold seconds.
	float transition;
	float hold;
	// weatherMode: text is world | forecast | static. freezeTime: value 1 or 0.
	// storm: value is the density (0-1), min the overcast lightning starts
	// at, hold the seconds between strikes.
	// rainThresholds: rain falls when overcast is between min and max;
	// transition is how long it takes to stop.
	float min;
	float max;
	// A player action: shown to them, titled "Admin", once it succeeds
	// ("" none; ReCON sets it for an admin's actions).
	string notice;
	// cleanup: x, z and x2, z2 are opposite corners of the area (everything
	// in it but live players, what they carry, occupied vehicles and the
	// map's buildings: ReCON_Cleanup.Kind); value 0 searches (the result's
	// found), 1 removes the ones in ids that are still there.
	float x2;
	float z2;
	ref array<int> ids;
	// spawn: text is the class name, value how many (on the ground in
	// front of the player).
	// date: the in-game date and time.
	int year;
	int month;
	int day;
	int hour;
	int minute;
};

class ReCON_Result
{
	int id;
	bool ok;
	string error;
	string entity;   // a vehicle spawn's new vehicle, by persistent ID (b1:b2:b3:b4); "" otherwise
	int count;       // cleanup: how many it found (or removed); broadcast: how many got it
	// cleanup search: what it found (the first MAX_FOUND).
	ref array<ref ReCON_Found> found = new array<ref ReCON_Found>();
	// itemHistory: the player's last items in each slot (ReCON_ItemHistory).
	ref array<ref ReCON_HistorySlot> history = new array<ref ReCON_HistorySlot>();
	// deathSave: the inventory saved at a death (ReCON_DeathSaves).
	ref ReCON_DeathSave save = new ReCON_DeathSave();
	// lastInventory: what they had when last seen, and when (unix; 0 none).
	ref array<ref ReCON_Item> inventory = new array<ref ReCON_Item>();
	int at;
};

// An inventory saved at a death (ReCON_DeathSaves); also the file's shape.
class ReCON_DeathSave
{
	string id;       // <SteamID64>_<unix time>, its file's name
	string steamId;
	int at;          // unix time of the death
	ref array<ref ReCON_Item> items = new array<ref ReCON_Item>();
	ref array<int> restored = new array<int>(); // the item ids given back so far
};

// A player's last known inventory (ReCON_LastInventory); the file's shape.
class ReCON_LastInvFile
{
	int at;
	ref array<ref ReCON_Item> items = new array<ref ReCON_Item>();
};

// An item history (ReCON_ItemHistory): what a player put in each slot,
// newest first. Also the file's shape.
class ReCON_HistoryItem
{
	string type;     // class name
	string name;     // display name
	int at;          // unix time it was put on
};

class ReCON_HistorySlot
{
	string slot;     // the player's slot: Headgear, Body, Back, Feet...
	ref array<ref ReCON_HistoryItem> items = new array<ref ReCON_HistoryItem>();
};

class ReCON_HistoryFile
{
	string steamId;
	ref array<ref ReCON_HistorySlot> slots = new array<ref ReCON_HistorySlot>();
};

// ReCON_Found is one thing a cleanup search found.
class ReCON_Found
{
	int id;          // its object id (what a removal names)
	string type;     // class name
	string name;     // display name
	string kind;     // item | body | zombie | animal | vehicle | base | tent | storage | trap
	float x;
	float z;
};

class ReCON_Reply
{
	bool ok;
	string error;
	int interval;    // ms; 0 keeps the configured one
	ref array<string> watch = new array<string>(); // SteamID64s to send the inventory of
	ref array<int> watchVehicles = new array<int>(); // vehicle ids to send the parts and cargo of
	ref array<int> watchPlaced = new array<int>();  // placed object ids to send the contents of
	bool wantPlaces; // send the map's place names
	bool wantTiers;  // send the loot tier grid from areaflags.map
	bool raidAlerts; // tell a base's players when it is raided (ReCON_Raid)
	int raidCooldown; // seconds between one flag's alerts; 0 (not set, or an older ReCON) uses the mod's raidCooldown
	bool gasStockOff; // remove DayZ's static gas zones (cfgeffectarea.json) while true (ReCON_GasZones)
	int catalogNext; // 1 + the first catalog entry ReCON wants next; 0 none
	ref array<string> wantMission = new array<string>(); // mission files to send, by name
	bool spotsSet;   // spotChecks is the new list of spots to check (an empty list clears it)
	ref array<ref ReCON_SpotCheck> spotChecks = new array<ref ReCON_SpotCheck>();
	ref array<ref ReCON_Command> commands = new array<ref ReCON_Command>();
};
