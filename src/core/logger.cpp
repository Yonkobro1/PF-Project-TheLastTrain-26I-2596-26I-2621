#include "logger.h"
#include "level.h"
#include "util.h"
#include <fstream>

using namespace std;

static const char* outcomeToString(int outcome) {
    switch (outcome) {
        case OUTCOME_VICTORY_FULL:    return "FULL MISSION VICTORY";
        case OUTCOME_VICTORY_PARTIAL: return "MISSION COMPLETE (PARTIAL EXTRACTION)";
        case OUTCOME_DEFEAT_ENERGY:   return "DEFEAT - ENERGY DEPLETED";
        case OUTCOME_DEFEAT_TIME:     return "DEFEAT - TIME EXPIRED";
        case OUTCOME_QUIT:            return "SESSION ENDED BY USER";
        default:                      return "IN PROGRESS";
    }
}

static void resetGameVariables() {
    g_startFloor = DEFAULT_START_FLOOR;
    g_startRoom = DEFAULT_START_ROOM;
    g_floor = DEFAULT_START_FLOOR;
    g_room = DEFAULT_START_ROOM;
    g_energy = DEFAULT_ENERGY;
    g_time = DEFAULT_TIME;
    g_score = DEFAULT_SCORE;
    g_steps = 0;
    g_emergencyTrips = 0;
    g_outcome = OUTCOME_IN_PROGRESS;
    g_running = 1;
    g_inventoryCount = 0;

    g_hasMasterKey = false;
    g_doorUnlocked = false;
    g_energyPack1 = false;
    g_energyPack2 = false;
    g_toolkitTaken = false;
    g_clue4 = false;
    g_clue2 = false;
    g_clue7 = false;
    g_hasFuse = false;
    g_fuseInstalled = false;
    g_liftPass = false;
    g_emergencyCard = false;
    g_medkit = false;
    g_passengerRescued = false;
    g_catCarrier = false;
    g_catSecured = false;
    g_cabinetUnlocked = false;
    g_trainKey = false;
    g_obsToken = false;
    g_trainBoarded = false;
    g_fullVictory = false;
    g_godMode = false;

    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) g_inspected[f][r] = false;
    }
    for (int i = 0; i < MAX_INVENTORY; ++i) g_inventory[i][0] = '\0';
}

void initDefaultGameState() {
    resetGameVariables();
    g_auditCount = 0;
}

static void backupCurrentState(int bInts[12], bool bBools[22],
                               char bInv[MAX_INVENTORY][MAX_NAME_LEN],
                               bool bInsp[MAX_FLOORS][MAX_ROOMS]) {
    bInts[0] = g_startFloor;   bInts[1] = g_startRoom;
    bInts[2] = g_floor;        bInts[3] = g_room;
    bInts[4] = g_energy;       bInts[5] = g_time;
    bInts[6] = g_score;        bInts[7] = g_steps;
    bInts[8] = g_emergencyTrips;
    bInts[9] = g_outcome;      bInts[10] = g_running;
    bInts[11] = g_inventoryCount;

    bBools[0] = g_hasMasterKey;      bBools[1] = g_doorUnlocked;
    bBools[2] = g_energyPack1;       bBools[3] = g_energyPack2;
    bBools[4] = g_toolkitTaken;      bBools[5] = g_clue4;
    bBools[6] = g_clue2;             bBools[7] = g_clue7;
    bBools[8] = g_hasFuse;           bBools[9] = g_fuseInstalled;
    bBools[10] = g_liftPass;         bBools[11] = g_emergencyCard;
    bBools[12] = g_medkit;           bBools[13] = g_passengerRescued;
    bBools[14] = g_catCarrier;       bBools[15] = g_catSecured;
    bBools[16] = g_cabinetUnlocked;  bBools[17] = g_trainKey;
    bBools[18] = g_obsToken;         bBools[19] = g_trainBoarded;
    bBools[20] = g_fullVictory;      bBools[21] = g_godMode;

    for (int i = 0; i < MAX_INVENTORY; ++i) safeCopyStr(bInv[i], MAX_NAME_LEN, g_inventory[i]);
    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) bInsp[f][r] = g_inspected[f][r];
    }
}

static void restoreStateBackup(const int bInts[12], const bool bBools[22],
                               const char bInv[MAX_INVENTORY][MAX_NAME_LEN],
                               const bool bInsp[MAX_FLOORS][MAX_ROOMS]) {
    g_startFloor = bInts[0];   g_startRoom = bInts[1];
    g_floor = bInts[2];        g_room = bInts[3];
    g_energy = bInts[4];       g_time = bInts[5];
    g_score = bInts[6];        g_steps = bInts[7];
    g_emergencyTrips = bInts[8];
    g_outcome = bInts[9];      g_running = bInts[10];
    g_inventoryCount = bInts[11];

    g_hasMasterKey = bBools[0];      g_doorUnlocked = bBools[1];
    g_energyPack1 = bBools[2];       g_energyPack2 = bBools[3];
    g_toolkitTaken = bBools[4];      g_clue4 = bBools[5];
    g_clue2 = bBools[6];             g_clue7 = bBools[7];
    g_hasFuse = bBools[8];           g_fuseInstalled = bBools[9];
    g_liftPass = bBools[10];         g_emergencyCard = bBools[11];
    g_medkit = bBools[12];           g_passengerRescued = bBools[13];
    g_catCarrier = bBools[14];       g_catSecured = bBools[15];
    g_cabinetUnlocked = bBools[16];  g_trainKey = bBools[17];
    g_obsToken = bBools[18];         g_trainBoarded = bBools[19];
    g_fullVictory = bBools[20];      g_godMode = bBools[21];

    for (int i = 0; i < MAX_INVENTORY; ++i) safeCopyStr(g_inventory[i], MAX_NAME_LEN, bInv[i]);
    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) g_inspected[f][r] = bInsp[f][r];
    }
}

static bool parseBoolFlag(const char* val, bool& target) {
    int num = 0;
    if (!parseStrictInt(val, &num) || (num != 0 && num != 1)) return false;
    target = (num == 1);
    return true;
}

static bool parseKeyValueIntoGlobals(const char key[], const char val[]) {
    if (strEquals(key, "StartFloor")) return parseStrictInt(val, &g_startFloor);
    if (strEquals(key, "StartRoom")) return parseStrictInt(val, &g_startRoom);
    if (strEquals(key, "CurrentFloor")) return parseStrictInt(val, &g_floor);
    if (strEquals(key, "CurrentRoom")) return parseStrictInt(val, &g_room);
    if (strEquals(key, "Energy")) return parseStrictInt(val, &g_energy);
    if (strEquals(key, "Time")) return parseStrictInt(val, &g_time);
    if (strEquals(key, "Score")) return parseStrictInt(val, &g_score);
    if (strEquals(key, "StepCount")) return parseStrictInt(val, &g_steps);
    if (strEquals(key, "EmergencyTripsLeft")) return parseStrictInt(val, &g_emergencyTrips);
    if (strEquals(key, "Outcome")) return parseStrictInt(val, &g_outcome);
    if (strEquals(key, "InventoryCount")) return parseStrictInt(val, &g_inventoryCount);

    if (strEquals(key, "HasMasterKey")) return parseBoolFlag(val, g_hasMasterKey);
    if (strEquals(key, "LockedDoorUnlocked")) return parseBoolFlag(val, g_doorUnlocked);
    if (strEquals(key, "EnergyPack1Taken")) return parseBoolFlag(val, g_energyPack1);
    if (strEquals(key, "EnergyPack2Taken")) return parseBoolFlag(val, g_energyPack2);
    if (strEquals(key, "ToolkitTaken")) return parseBoolFlag(val, g_toolkitTaken);
    if (strEquals(key, "Clue4Found")) return parseBoolFlag(val, g_clue4);
    if (strEquals(key, "Clue2Found")) return parseBoolFlag(val, g_clue2);
    if (strEquals(key, "Clue7Found")) return parseBoolFlag(val, g_clue7);
    if (strEquals(key, "HasFuse")) return parseBoolFlag(val, g_hasFuse);
    if (strEquals(key, "FuseInstalled")) return parseBoolFlag(val, g_fuseInstalled);
    if (strEquals(key, "HasLiftPass")) return parseBoolFlag(val, g_liftPass);
    if (strEquals(key, "HasEmergencyCard")) return parseBoolFlag(val, g_emergencyCard);
    if (strEquals(key, "HasMedicalKit")) return parseBoolFlag(val, g_medkit);
    if (strEquals(key, "PassengerRescued")) return parseBoolFlag(val, g_passengerRescued);
    if (strEquals(key, "HasCatCarrier")) return parseBoolFlag(val, g_catCarrier);
    if (strEquals(key, "CatSecured")) return parseBoolFlag(val, g_catSecured);
    if (strEquals(key, "CabinetUnlocked")) return parseBoolFlag(val, g_cabinetUnlocked);
    if (strEquals(key, "HasTrainKey")) return parseBoolFlag(val, g_trainKey);
    if (strEquals(key, "ObsTokenTaken")) return parseBoolFlag(val, g_obsToken);
    if (strEquals(key, "TrainBoarded")) return parseBoolFlag(val, g_trainBoarded);
    if (strEquals(key, "FullVictoryBonus")) return parseBoolFlag(val, g_fullVictory);
    if (strEquals(key, "GodMode")) return parseBoolFlag(val, g_godMode);

    if (strStartsWith(key, "Item")) {
        char numBuf[16];
        int kLen = 0;
        for (int i = 4; key[i] != '\0' && kLen < 15; ++i) numBuf[kLen++] = key[i];
        numBuf[kLen] = '\0';
        int idx = 0;
        if (!parseStrictInt(numBuf, &idx) || idx < 0 || idx >= MAX_INVENTORY) return false;
        safeCopyStr(g_inventory[idx], MAX_NAME_LEN, val);
        return true;
    }
    if (strEquals(key, "InspectedMask")) {
        if (strLength(val) != TOTAL_ROOMS) return false;
        for (int i = 0; i < TOTAL_ROOMS; ++i) {
            if (val[i] != '0' && val[i] != '1') return false;
            int f = 0;
            int r = 0;
            indexToRoom(i, &f, &r);
            g_inspected[f - 1][r - 1] = (val[i] == '1');
        }
        return true;
    }
    return false;
}

static bool validateLoadedState() {
    if (!isValidRoomCoords(g_startFloor, g_startRoom) ||
        !isValidRoomCoords(g_floor, g_room)) return false;
    if (g_energy <= MIN_RESOURCE || g_energy > MAX_RESOURCE ||
        g_time <= MIN_RESOURCE || g_time > MAX_TIME) return false;
    if (g_score < 0 || g_score > MAX_TOTAL_SCORE || g_steps < 0 ||
        g_emergencyTrips < 0 || g_emergencyTrips > EMERGENCY_CARD_TRIPS ||
        g_outcome != OUTCOME_IN_PROGRESS ||
        g_inventoryCount < 0 || g_inventoryCount > MAX_INVENTORY) return false;
    for (int i = 0; i < g_inventoryCount; ++i) {
        if (g_inventory[i][0] == '\0') return false;
    }
    return true;
}

static bool readStateFile(const char* filePath, bool isInitialConfig) {
    if (filePath == nullptr) return false;
    ifstream inFile(filePath);
    if (!inFile.is_open()) return false;

    int bakInts[12];
    bool bakBools[22];
    char bakInv[MAX_INVENTORY][MAX_NAME_LEN];
    bool bakInsp[MAX_FLOORS][MAX_ROOMS];
    backupCurrentState(bakInts, bakBools, bakInv, bakInsp);
    resetGameVariables();

    char line[256];
    while (inFile.getline(line, sizeof(line))) {
        int len = strLength(line);
        if (len > 0 && line[len - 1] == '\r') line[--len] = '\0';
        trimSpaces(line);
        if (line[0] == '\0' || line[0] == '#') continue;

        int eqIdx = findCharIndex(line, '=');
        if (eqIdx < 0) {
            inFile.close();
            restoreStateBackup(bakInts, bakBools, bakInv, bakInsp);
            return false;
        }

        char key[128];
        int kLen = 0;
        for (int i = 0; i < eqIdx && kLen < 127; ++i) key[kLen++] = line[i];
        key[kLen] = '\0';

        char val[128];
        int vLen = 0;
        for (int i = eqIdx + 1; line[i] != '\0' && vLen < 127; ++i) val[vLen++] = line[i];
        val[vLen] = '\0';

        trimSpaces(key);
        trimSpaces(val);
        if (!parseKeyValueIntoGlobals(key, val)) {
            inFile.close();
            restoreStateBackup(bakInts, bakBools, bakInv, bakInsp);
            return false;
        }
    }
    inFile.close();

    if (isInitialConfig) {
        g_floor = g_startFloor;
        g_room = g_startRoom;
    }
    if (!validateLoadedState() || (!isInitialConfig && !validateStartingRoom(g_floor, g_room))) {
        restoreStateBackup(bakInts, bakBools, bakInv, bakInsp);
        return false;
    }

    if (isInitialConfig) g_auditCount = 0;
    g_running = 1;
    return true;
}

bool loadInitialStateFromFile(const char* filePath) {
    initDefaultGameState();
    return readStateFile(filePath, true);
}

static void writeFlagLine(ofstream& outFile, const char* key, bool val) {
    outFile << key << "=";
    if (val) outFile << 1;
    else outFile << 0;
    outFile << "\n";
}

bool saveGameStateToFile(const char* filePath) {
    if (filePath == nullptr) return false;
    ofstream outFile(filePath);
    if (!outFile.is_open()) return false;

    outFile << "StartFloor=" << g_startFloor << "\n"
            << "StartRoom=" << g_startRoom << "\n"
            << "CurrentFloor=" << g_floor << "\n"
            << "CurrentRoom=" << g_room << "\n"
            << "Energy=" << g_energy << "\n"
            << "Time=" << g_time << "\n"
            << "Score=" << g_score << "\n"
            << "StepCount=" << g_steps << "\n"
            << "EmergencyTripsLeft=" << g_emergencyTrips << "\n"
            << "Outcome=" << g_outcome << "\n";

    writeFlagLine(outFile, "HasMasterKey", g_hasMasterKey);
    writeFlagLine(outFile, "LockedDoorUnlocked", g_doorUnlocked);
    writeFlagLine(outFile, "EnergyPack1Taken", g_energyPack1);
    writeFlagLine(outFile, "EnergyPack2Taken", g_energyPack2);
    writeFlagLine(outFile, "ToolkitTaken", g_toolkitTaken);
    writeFlagLine(outFile, "Clue4Found", g_clue4);
    writeFlagLine(outFile, "Clue2Found", g_clue2);
    writeFlagLine(outFile, "Clue7Found", g_clue7);
    writeFlagLine(outFile, "HasFuse", g_hasFuse);
    writeFlagLine(outFile, "FuseInstalled", g_fuseInstalled);
    writeFlagLine(outFile, "HasLiftPass", g_liftPass);
    writeFlagLine(outFile, "HasEmergencyCard", g_emergencyCard);
    writeFlagLine(outFile, "HasMedicalKit", g_medkit);
    writeFlagLine(outFile, "PassengerRescued", g_passengerRescued);
    writeFlagLine(outFile, "HasCatCarrier", g_catCarrier);
    writeFlagLine(outFile, "CatSecured", g_catSecured);
    writeFlagLine(outFile, "CabinetUnlocked", g_cabinetUnlocked);
    writeFlagLine(outFile, "HasTrainKey", g_trainKey);
    writeFlagLine(outFile, "ObsTokenTaken", g_obsToken);
    writeFlagLine(outFile, "TrainBoarded", g_trainBoarded);
    writeFlagLine(outFile, "FullVictoryBonus", g_fullVictory);
    if (g_godMode) writeFlagLine(outFile, "GodMode", g_godMode);

    char mask[TOTAL_ROOMS + 1];
    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) {
            int idx = roomToIndex(f + 1, r + 1);
            if (g_inspected[f][r]) mask[idx] = '1';
            else mask[idx] = '0';
        }
    }
    mask[TOTAL_ROOMS] = '\0';
    outFile << "InspectedMask=" << mask << "\n"
            << "InventoryCount=" << g_inventoryCount << "\n";
    for (int i = 0; i < g_inventoryCount; ++i) {
        outFile << "Item" << i << "=" << g_inventory[i] << "\n";
    }

    bool ok = outFile.good();
    outFile.close();
    return ok;
}

bool loadGameStateFromFile(const char* filePath) {
    return readStateFile(filePath, false);
}

bool writeGameSummaryReport(const char* filePath) {
    if (filePath == nullptr) return false;
    ofstream outFile(filePath);
    if (!outFile.is_open()) return false;

    int f = g_floor;
    int r = g_room;
    const char* roomName = "Unknown";
    if (isValidRoomCoords(f, r)) roomName = g_roomNames[f - 1][r - 1];

    outFile << "====================================================================\n"
            << "                THE LAST TRAIN - FINAL SESSION REPORT               \n"
            << "====================================================================\n"
            << "Outcome           : " << outcomeToString(g_outcome) << "\n"
            << "Final Location    : F" << f << "-R" << r << " (" << roomName << ")\n"
            << "Final Score       : " << g_score << " / " << MAX_TOTAL_SCORE << "\n"
            << "Remaining Energy  : " << g_energy << " / " << MAX_RESOURCE << "\n"
            << "Remaining Time    : " << g_time << " / " << MAX_TIME << "\n"
            << "Commands Executed : " << g_steps << "\n"
            << "Emergency Trips   : " << g_emergencyTrips << "\n"
            << "\n--- OBJECTIVE CHECKLIST & SCORING BREAKDOWN ---\n";

    const bool doneFlags[12] = {
        g_hasMasterKey, g_clue4, g_clue2, g_clue7,
        g_fuseInstalled, g_liftPass, g_cabinetUnlocked, g_trainKey,
        g_passengerRescued, g_catSecured, g_trainBoarded, g_fullVictory
    };
    const int chkPts[12] = {
        PTS_MASTER_KEY, PTS_CLUE_DIGIT, PTS_CLUE_DIGIT, PTS_CLUE_DIGIT,
        PTS_FUSE_INSTALLED, PTS_LIFT_PASS, PTS_CABINET_UNLOCK, PTS_TRAIN_KEY,
        PTS_PASSENGER_RESCUE, PTS_CAT_SECURED, PTS_TRAIN_BOARDED, PTS_FULL_VICTORY_BONUS
    };
    const char* chkLabels[12] = {
        "Master Key Collected (F1-R2)      ", "Clue Digit 4 Found (F3-R2)        ",
        "Clue Digit 2 Found (F4-R3)        ", "Clue Digit 7 Found (F5-R1)        ",
        "Fuse Installed at Panel (F3-R4)   ", "Lift Pass Collected (F3-R4)       ",
        "Cabinet Unlocked Code 427 (F5-R1) ", "Train Key Acquired (F5-R1)        ",
        "Passenger Rescued (F4-R1)         ", "Cat Secured (F3-R3)               ",
        "Train Prepared & Boarded (F5-R2)  ", "Full Mission Victory Bonus        "
    };
    for (int i = 0; i < 12; ++i) {
        outFile << "[";
        if (doneFlags[i]) outFile << "X] " << chkLabels[i] << ": " << chkPts[i];
        else outFile << " ] " << chkLabels[i] << ": 0";
        outFile << " / " << chkPts[i] << "\n";
    }

    outFile << "\n--- INVENTORY AT TERMINATION (" << g_inventoryCount << ") ---\n";
    if (g_inventoryCount == 0) {
        outFile << "(Empty)\n";
    } else {
        for (int i = 0; i < g_inventoryCount; ++i) {
            outFile << "  - " << g_inventory[i] << "\n";
        }
    }

    outFile << "\n--- SESSION AUDIT LOG (" << g_auditCount << " entries) ---\n";
    for (int i = 0; i < g_auditCount; ++i) {
        outFile << "#" << g_auditSteps[i]
                << " | CMD: " << g_auditCommands[i]
                << " | E=" << g_auditEnergy[i]
                << " T=" << g_auditTime[i]
                << " S=" << g_auditScore[i]
                << " | " << g_auditResults[i] << "\n";
    }
    outFile << "====================================================================\n";

    bool ok = outFile.good();
    outFile.close();
    return ok;
}
