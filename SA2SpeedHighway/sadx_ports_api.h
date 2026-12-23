#pragma once
/*
 * SADX Object Ports API: lets other mods (level mods) place the ported SADX
 * objects in their own stages.
 *
 * Copy this header into your mod. At run time (after every mod's Init, e.g.
 * when your level is set up), look the API up:
 *
 *   HMODULE dll = GetModuleHandleA("sadx_ports.dll");
 *   SADXPorts_GetAPIFunc get = dll ? (SADXPorts_GetAPIFunc)GetProcAddress(dll, "SADXPorts_GetAPI") : NULL;
 *   const SADXPorts_API *api = get ? get() : NULL;
 *
 * If it's missing (SADX Object Ports not installed or disabled), fall back to
 * your own objects.
 *
 * Using it:
 *  - FindObject gives an object list entry for a ported object, by its SADX
 *    object list name ("O GOMBAN", "E SARU", ...). Put the entries in your
 *    level's object list; the SET entries use SADX's own parameters (rotation,
 *    position, scale as in SADX's SET file).
 *  - Call LoadTexturesForObjects (version 2; LoadLevelTextures with version 1)
 *    while your level loads (before its objects) and FreeLevelTextures when
 *    it is freed. The ported objects draw with these
 *    textures; free also stops the objects' sounds.
 *  - StepSea (version 7): Emerald Coast act 0's sea ripples (the orcas).
 *    From version 8 it also makes act 0's floating bridge (planks riding the
 *    sea), so the stage hides its fixed one.
 *  - MSetPosition (version 3): SADX's ball sweep against the level (sonic.exe
 *    0x43A030), on SA2's collision, for code ported from SADX that calls it
 *    (e.g. the path cameras' wall stop).
 *  - GetCameraPlace / TakeCameraRequest (version 9): SADX's camera_place and
 *    the event camera calls the ported objects make (Twinkle Park's cart),
 *    for a port of SADX's camera.
 *
 * Needs SA2ModLoader.h included first (ObjectListEntry).
 */

#define SADXPORTS_API_VERSION 15

/* Version 4: a SADX path (LoopHead): ends 0 stop / 1 loop, the points
   (SADX Loop: Sint16 ang x, ang z, float length to the next, position). */
typedef struct SADXPorts_PathPoint
{
	Sint16 angX, angZ;
	float length;
	NJS_VECTOR pos;
} SADXPorts_PathPoint;

typedef struct SADXPorts_Path
{
	int ends;
	int count;
	float length;
	const SADXPorts_PathPoint *points;
} SADXPorts_Path;

/* Version 9: SADX's camera_place (0x3B2CA38: pos, target, angles), which
   ported objects fill for SADX's camera modes (the cart: Cart_PlaceRider
   0x79A250 puts the ridden cart's place and angles, and target.x = its
   airborne flag, 16 or 0, for the CART mode, 0x31). */
typedef struct SADXPorts_CameraPlace
{
	NJS_VECTOR pos;
	NJS_VECTOR target;
	int angX, angY, angZ;
} SADXPorts_CameraPlace;

typedef struct SADXPorts_API
{
	int version; /* SADXPORTS_API_VERSION of the installed mod */

	/* The ported object with this SADX object list name (case and trailing
	   spaces ignored), or NULL if it isn't ported. Valid for the session.
	   An enemy type switched off in the mod's options gives an entry that
	   deletes itself. */
	const ObjectListEntry *(__cdecl *FindObject)(const char *sadxName);

	/* The ported objects' textures, loaded / freed with your level.
	   LoadLevelTextures loads every object's (~1450 textures): with a big
	   level of your own that can pass SA2's limit of 2048 and crash. Use
	   LoadTexturesForObjects (version 2) instead. */
	void (__cdecl *LoadLevelTextures)(void);
	void (__cdecl *FreeLevelTextures)(void);

	/* Version 2: only the textures the named objects need (the same SADX
	   names as FindObject), e.g. the names you put in your object list.
	   Free them with FreeLevelTextures. */
	void (__cdecl *LoadTexturesForObjects)(const char *const *sadxNames, int count);

	/* Version 3: SADX MSetPosition (0x43A030) with a null angle: a ball of
	   radius from pos along speed against the level's collision. Returns
	   nonzero on a contact (1 ground, 2 wall, or both), and then pos and
	   speed take the nearest contact's: the ball's place against the
	   surface and the speed along it. */
	int (__cdecl *MSetPosition)(NJS_VECTOR *pos, NJS_VECTOR *speed, float radius);

	/* Version 4: a task for a SADX path whose handler (the LoopHead's object
	   function, a sonic.exe address, e.g. 0x603640 Red Mountain's pulleys) is
	   ported; NULL if it isn't. The points are copied. The task is an SA2
	   object of list 2; delete it with DeleteObject_ (e.g. on an act change). */
	ObjectMaster *(__cdecl *LoadPathTask)(unsigned sadxHandler, const SADXPorts_Path *path);

	/* Version 5: the tasks a SADX stage's own task makes as an act starts
	   (e.g. Red Mountain act 0's bursting rocks, mountain_start_act), for the
	   ported ones: up to max into out; returns how many. The caller deletes
	   them with DeleteObject_ (e.g. on an act change). */
	int (__cdecl *LoadActTasks)(int sadxStage, int act, ObjectMaster **out, int max);

	/* Version 6: nonzero once when a ported object has asked for the stage's
	   next act (SADX's world / placement / camera / stage change act: Sky
	   Deck's big cannons, 60 steps after a rocket breaks one). Poll it each
	   frame while your level plays, and change act when it fires. */
	int (__cdecl *TakeActChange)(void);

	/* Version 7: Emerald Coast act 0's sea task (SADX Obj_EC1Water_Main
	   0x5017D0): call once a step while act 0 plays. It steps the ripples
	   the ported orcas made (EC_SpawnRipple) and returns how many live.
	   SADX PC draws act 0's ocean (OceanDataArray[0]) at
	   sin(FrameCounterUnpaused << 11) * 3 + 2.5 while any live, else
	   lowers it 0.1 a step to -1.5 (Obj_EC1Water_Display 0x501130). */
	int (__cdecl *StepSea)(void);

	/* Version 9: SADX's camera_place (see SADXPorts_CameraPlace). */
	const SADXPorts_CameraPlace *(__cdecl *GetCameraPlace)(void);

	/* Version 9: the next event camera call a ported object made, oldest
	   first: 1 CameraSetEventCamera (sonic.exe 0x437BF0) with *mode and
	   *adjust, 2 CameraReleaseEventCamera (0x436140); 0 when there are no
	   more. Take them all each camera step, before the camera's own
	   tests. */
	int (__cdecl *TakeCameraRequest)(int *mode, int *adjust);

	/* Version 10: the view offset the ported objects added this step
	   (sonic.exe camera_add_offset 0x435DA0: Ice Cap's big icicle shake),
	   added to *offset, then cleared. SADX's Camera_Display (0x43575F) adds
	   it to the view's place (not its angles) for the frame, then clears it
	   (0x4357C1). */
	void (__cdecl *TakeCameraOffset)(NJS_VECTOR *offset);

	/* Version 11: the camera's camera_work->submode each step (the board
	   camera, sonic.exe 0x468A20, sets 1 in its fixed view and 0 otherwise;
	   the snowboard's player_accel_board turns the stick the other way while
	   it is 1). */
	void (__cdecl *SetCameraSubmode)(int submode);

	/* Version 12: the camera's camera_work->ang each step (sonic.exe
	   Camera_Data1 0x3B2CBB0 ang, +0x14..+0x1C), as the view is applied.
	   SADX's WriteAnalogs (0x40F170) turns the stick by its ang.y; the
	   snowboard (player_accel_board) reads it too. SA2's own camera angles
	   are derived from the place and target instead. */
	void (__cdecl *SetCameraAngles)(int angX, int angY, int angZ);

	/* Version 13: the board tricks' cameras. TakeCameraRequest gives kind 3
	   (CameraSetEventCameraFunc(step, *adjust, look-at)) with *mode = which
	   step: 0 camera_step_board_trick (sonic.exe 0x468EC0), 1
	   camera_step_board_trick2 (0x469080). Each camera step call this with
	   the steps since the set (camera_view's steps): 1 with the camera's
	   place and target, or 0 once the path is over or player 0 is on land
	   (SADX then: CameraReleaseEventCamera, then the board camera again,
	   camera_step_board 0x468A20 with adjust 3, look-at). */
	int (__cdecl *StepTrickCamera)(int which, int steps, NJS_VECTOR *pos, NJS_VECTOR *target);

	/* Version 14: the fixed event camera. TakeCameraRequest gives kind 4:
	   CameraSetEventCameraFunc(camera_step_fixed (sonic.exe 0x464B00),
	   *adjust, look-at): each step the camera's place is SADX's camera view
	   pos (0x3B2C6D0) and its target the view's target (0x3B2C6DC), which
	   this gives (1; 0 when no object has set them). Ice Cap act 2's
	   opening sets and moves them. */
	int (__cdecl *GetCameraView)(NJS_VECTOR *pos, NJS_VECTOR *target);

	/* Version 15: Knuckles' hunt (the SADX stage's act tasks start it, see
	   LoadActTasks: SADX Knuckles' acts), for a level's own objects that
	   carry pieces (O TANKA, ...). The id is the SET's (0x10.. first piece,
	   0x20 buried, 0x30 second, 0x40 third); each returns nonzero when id
	   is one of the three picked and not yet taken.
	   FindPiece (sonic.exe 0x476660): the piece is here now (call it each
	   step while the object holds it: the radar follows it).
	   MarkPiece (0x4766D0): where Knuckles restarts after taking it.
	   TakePiece (0x477D90): Knuckles gets it (sound, icon, restart, voice;
	   the third ends the act). */
	int (__cdecl *FindPiece)(int id, const NJS_VECTOR *pos);
	int (__cdecl *MarkPiece)(int id, const NJS_VECTOR *pos);
	int (__cdecl *TakePiece)(int id, const NJS_VECTOR *pos);
} SADXPorts_API;

/* Exported by sadx_ports.dll as "SADXPorts_GetAPI". */
typedef const SADXPorts_API *(__cdecl *SADXPorts_GetAPIFunc)(void);
