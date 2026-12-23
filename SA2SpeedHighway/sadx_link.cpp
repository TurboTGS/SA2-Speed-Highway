#include "pch.h"
#include <vector>
#include "sadx_ports_api.h"
#include "sadx_link.h"

bool g_shKnuckles = false;

namespace
{
	const SADXPorts_API* api = nullptr;
	bool apiChecked = false;
	bool usePorts = false;        // Knuckles' stage applied with the ported objects
	bool texturesLoaded = false;

	// SADX Object Ports is inside SADX Levels' DLL (its v0.99.0); sadx_ports.dll before.
	const SADXPorts_API* Ports()
	{
		if (!apiChecked)
		{
			apiChecked = true;
			HMODULE dll = GetModuleHandleA("sadx_levels.dll");
			if (!dll || !GetProcAddress(dll, "SADXPorts_GetAPI"))
				dll = GetModuleHandleA("sadx_ports.dll");
			SADXPorts_GetAPIFunc get = dll ? (SADXPorts_GetAPIFunc)GetProcAddress(dll, "SADXPorts_GetAPI") : nullptr;
			const SADXPorts_API* a = get ? get() : nullptr;
			api = a && a->version >= 15 ? a : nullptr; // 15: the hunt's piece calls
			PrintDebug("[SH] SADX Object Ports %s\n", api ? "found (API 15+): Knuckles' hunt and SADX objects" : "missing or older than API 15: Knuckles plays with the SA2 stand-ins");
		}
		return api;
	}

	// SET0402K's SADX objects that SADX Object Ports has, by SADX object ID
	// (the fork's list keeps SADX's IDs): Knuckles' pieces and Tikal's hints,
	// and the enemies that carry pieces.
	struct Ported { int id; const char* name; };
	const Ported kPorted[] = {
		{ 7, "O EME P" },
		{ 21, "O KN HINT" },
		{ 92, "SPINA A" },
		{ 93, "SPINA B" },
		{ 94, "SPINA C" },
		{ 95, "E POLICE" },
		{ 96, "E UNI A" },
		{ 97, "E UNI B" },
		{ 102, "O TIKAL" },
		{ 103, "O HINT" },
	};

	std::vector<ObjectListEntry> knuxList;
	ObjectListHead knuxHead = {};

	// The act tasks' restart (SA2's restart after a death, GameState 9 / 12 /
	// 13 then 7 / 16, reloads the objects without the level's Init).
	int actStarts = 0;       // SH_StartActTasks calls
	int restartStarts = -1;  // actStarts when a restart began, or -1
	int tasksAct = -1;       // the act whose tasks run, or -1
}

bool SHKnuckles_Apply()
{
	usePorts = false;
	const SADXPorts_API* a = Ports();
	if (!a)
		return false;
	knuxList.assign(SpeedHighwayObjListH.List, SpeedHighwayObjListH.List + SpeedHighwayObjListH.Count);
	for (const Ported& p : kPorted)
	{
		const ObjectListEntry* e = a->FindObject(p.name);
		if (!e || p.id >= (int)knuxList.size())
		{
			PrintDebug("[SH] SADX Object Ports has no %s: SA2 stand-ins\n", p.name);
			return false;
		}
		knuxList[p.id] = *e;
	}
	knuxHead.Count = (int)knuxList.size();
	knuxHead.List = knuxList.data();
	usePorts = true;
	return true;
}

void SHKnuckles_Revert()
{
	usePorts = false;
	tasksAct = -1;
	restartStarts = -1;
}

ObjectListHead* SH_ObjectList()
{
	return usePorts ? &knuxHead : &SpeedHighwayObjListH;
}

const char* SH_SetFile(int act)
{
	switch (act)
	{
	case 0: return "speed-highway0-set-s.bin";
	case 1: return "speed-highway1-set-s.bin";
	default: return g_shKnuckles ? "speed-highway2-set-k.bin" : "speed-highway2-set-s.bin";
	}
}

void SH_LoadPortTextures()
{
	if (!usePorts || texturesLoaded)
		return;
	const char* names[sizeof(kPorted) / sizeof(kPorted[0])];
	int n = 0;
	for (const Ported& p : kPorted)
		names[n++] = p.name;
	api->LoadTexturesForObjects(names, n);
	texturesLoaded = true;
}

void SH_FreePortTextures()
{
	if (texturesLoaded)
	{
		api->FreeLevelTextures(); // also ends the hunt
		texturesLoaded = false;
	}
	tasksAct = -1;
}

void SH_StartActTasks(int act)
{
	++actStarts;
	tasksAct = -1;
	if (!Ports())
		return;
	// SADX stage 4 (Speed Highway): its act tasks. For Knuckles' act 2 that
	// is his hunt (knuckles_pick_pieces 0x475840, the radar) and the hint
	// stage for Tikal; for Sonic's act 0, the view widening with his speed
	// (sonic.exe 0x610100). SA2 deletes them with the level's objects.
	ObjectMaster* tasks[8];
	const int n = api->LoadActTasks(LevelIDs_SpeedHighway, act, tasks, 8);
	tasksAct = act;
	PrintDebug("[SH] act %d: %d SADX act tasks\n", act, n);
}

void SH_OnFrame()
{
	if (!Ports() || !g_speedHighwayActive || tasksAct < 0)
		return;
	if (GameState == 9 || GameState == 12 || GameState == 13)
	{
		if (restartStarts < 0)
			restartStarts = actStarts;
	}
	else if ((GameState == 7 || GameState == 16) && restartStarts >= 0)
	{
		if (actStarts == restartStarts) // no act load made them again
			SH_StartActTasks(tasksAct);
		restartStarts = -1;
	}
}

void KnuxEmeraldStuff(int id, NJS_VECTOR* pos)
{
	if (usePorts && pos)
		api->FindPiece(id, pos);
}

void KnuxTakePiece(int id, NJS_VECTOR* pos)
{
	if (usePorts && pos)
		api->TakePiece(id, pos);
}

// KnucklesStartArray (0x90AEA0): { 4, 2, { -230, 150, -1740 }, 0x4000 }.
// 2P (SADX has none): player 1 there, player 2 10 to the side (+x, as
// SetLevelPosAndRot puts him), facing the same way, as SA2's 2P starts stand
// side by side; the 2P intro poses them there too (SA2's Knuckles2PIntroArray
// entries are the 2P starts).
static const NJS_VECTOR kKnucklesStart = { -230.0f, 150.0f, -1740.0f };
static const int kKnucklesStartAng = 0x4000;
static const StartPosition sh_knuckles_startpos = { LevelIDs_RadicalHighway, kKnucklesStartAng, kKnucklesStartAng, kKnucklesStartAng,
	{ -230.0f, 150.0f, -1740.0f }, { -230.0f, 150.0f, -1740.0f }, { -220.0f, 150.0f, -1740.0f } };
static const LevelEndPosition sh_knuckles_2pintro = { LevelIDs_RadicalHighway, kKnucklesStartAng, kKnucklesStartAng, 0,
	{ -230.0f, 150.0f, -1740.0f }, { -220.0f, 150.0f, -1740.0f } };

const StartPosition* SpeedHighway_KnucklesStartPos() { return &sh_knuckles_startpos; }
const LevelEndPosition* SpeedHighway_Knuckles2PIntro() { return &sh_knuckles_2pintro; }

bool SH_KnucklesStart(NJS_VECTOR* pos, int* rotY)
{
	if (!g_shKnuckles || CurrentAct != 2)
		return false;
	*pos = kKnucklesStart;
	*rotY = kKnucklesStartAng;
	return true;
}
