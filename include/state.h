#ifndef STATE_H
#define STATE_H

#include "config.h"

// Player coordinates & resource state
extern int g_startFloor;
extern int g_startRoom;
extern int g_floor;
extern int g_room;
extern int g_energy;
extern int g_time;
extern int g_score;
extern int g_steps;
extern int g_emergencyTrips;
extern int g_outcome;
extern int g_running;
extern int g_inventoryCount;
extern int g_auditCount;

// Mission & item flags
extern bool g_hasMasterKey;
extern bool g_doorUnlocked;
extern bool g_energyPack1;
extern bool g_energyPack2;
extern bool g_toolkitTaken;
extern bool g_clue4;
extern bool g_clue2;
extern bool g_clue7;
extern bool g_hasFuse;
extern bool g_fuseInstalled;
extern bool g_liftPass;
extern bool g_emergencyCard;
extern bool g_medkit;
extern bool g_passengerRescued;
extern bool g_catCarrier;
extern bool g_catSecured;
extern bool g_cabinetUnlocked;
extern bool g_trainKey;
extern bool g_obsToken;
extern bool g_trainBoarded;
extern bool g_fullVictory;
extern bool g_godMode;

// Inventory & room inspection arrays
extern char g_inventory[MAX_INVENTORY][MAX_NAME_LEN];
extern bool g_inspected[MAX_FLOORS][MAX_ROOMS];

// Facility map topology & room metadata (parallel arrays)
extern char g_roomNames[MAX_FLOORS][MAX_ROOMS][MAX_NAME_LEN];
extern char g_roomEntities[MAX_FLOORS][MAX_ROOMS][16];
extern bool g_roomExists[MAX_FLOORS][MAX_ROOMS];
extern int g_connections[TOTAL_ROOMS][TOTAL_ROOMS];
extern char** g_asciiGrid;
extern int g_gridRows;
extern int g_gridCols;

// Session audit log (parallel arrays)
extern int g_auditSteps[MAX_AUDIT];
extern char g_auditCommands[MAX_AUDIT][64];
extern int g_auditEnergy[MAX_AUDIT];
extern int g_auditTime[MAX_AUDIT];
extern int g_auditScore[MAX_AUDIT];
extern char g_auditResults[MAX_AUDIT][MAX_MSG_LEN];

#endif
