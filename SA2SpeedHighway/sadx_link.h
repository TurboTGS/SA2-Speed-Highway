#pragma once

// Knuckles' Speed Highway (SADX's act 2, the dawn rooftops, with his SET
// SET0402K and his emerald hunt) and the link to SADX Object Ports (SADX
// Levels' DLL), which has his hunt, Tikal's hints and the SADX enemies that
// carry his pieces. sadx_link.cpp.

// True while Knuckles' stage is the one applied (its own 2P stage API entry).
extern bool g_shKnuckles;

// Before the level loads / once back in the menus: the object list with
// SADX Object Ports' objects in it. False when the mod (API v15) is missing:
// the stage is then played with the SA2 stand-ins and no hunt.
bool SHKnuckles_Apply();
void SHKnuckles_Revert();

// The object list the act's SET loads with.
ObjectListHead *SH_ObjectList();
// The act's SET file in gd_PC.
const char *SH_SetFile(int act);

// The level's Init / Free: the ported objects' textures.
void SH_LoadPortTextures();
void SH_FreePortTextures();

// As an act starts (LoadSHAct): SADX's act tasks (Knuckles' hunt: the pieces
// picked, the radar; the hint stage), made again after SA2's restart.
void SH_StartActTasks(int act);
void SH_OnFrame();

// SADX's O TANKA's piece calls (sonic.exe 0x476660 / 0x477D90).
void KnuxEmeraldStuff(int id, NJS_VECTOR *pos);
void KnuxTakePiece(int id, NJS_VECTOR *pos);

// Knuckles' start (SADX KnucklesStartArray 0x90AEA0: stage 4 act 2), and the
// 2P Treasure Hunt's intro poses there.
const StartPosition *SpeedHighway_KnucklesStartPos();
const LevelEndPosition *SpeedHighway_Knuckles2PIntro();
bool SH_KnucklesStart(NJS_VECTOR *pos, int *rotY);
