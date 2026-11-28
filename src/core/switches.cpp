#include "switches.h"
#include "level.h"
#include "physics.h"
#include "util.h"

using namespace std;

static bool failMsg(const char* msg, char outMsg[], int msgSize) {
    safeCopyStr(outMsg, msgSize, msg);
    return false;
}

static bool matchesItem(const char arg[], const char* expected) {
    return arg[0] == '\0' || strEqualsIgnoreCase(arg, expected);
}

static bool completeAction(const char* addItemName, int pts,
                           const char* msgText, char outMsg[], int msgSize) {
    if (addItemName != nullptr && !addInventoryItem(addItemName)) {
        return failMsg("Inventory full!", outMsg, msgSize);
    }
    g_score += pts;
    applyResourceDelta(&g_energy, &g_time, -COST_ACTION_ENERGY, -COST_ACTION_TIME);
    safeCopyStr(outMsg, msgSize, msgText);
    checkTerminationResources();
    return true;
}

static bool restoreItem(int dE, int dT, const char* msgText, char outMsg[], int msgSize) {
    applyResourceDelta(&g_energy, &g_time, dE, dT);
    safeCopyStr(outMsg, msgSize, msgText);
    return true;
}

static bool inspectClueDigit(bool alreadyFound, const char* digitStr, char outMsg[], int msgSize) {
    if (!alreadyFound) {
        g_score += PTS_CLUE_DIGIT;
        appendStr(outMsg, msgSize, "Discovered Clue Digit ");
        appendStr(outMsg, msgSize, digitStr);
        appendStr(outMsg, msgSize, " (+10 pts)! ");
        return true;
    }
    appendStr(outMsg, msgSize, "Clue Digit ");
    appendStr(outMsg, msgSize, digitStr);
    appendStr(outMsg, msgSize, " already recorded. ");
    return false;
}

static bool spotItem(bool alreadyDone, int f, int r, char sym, const char* msg, char outMsg[], int msgSize) {
    if (!alreadyDone && roomContainsEntity(f, r, sym)) {
        appendStr(outMsg, msgSize, msg);
        return true;
    }
    return false;
}

static bool reportState(bool active, int f, int r, char sym, const char* yesMsg,
                        const char* noMsg, char outMsg[], int msgSize) {
    if (!roomContainsEntity(f, r, sym)) return false;
    if (active) appendStr(outMsg, msgSize, yesMsg);
    else appendStr(outMsg, msgSize, noMsg);
    return true;
}

bool areAllCoreObjectivesComplete() {
    return g_hasMasterKey && g_clue4 && g_clue2 && g_clue7 &&
           g_cabinetUnlocked && g_trainKey && g_fuseInstalled &&
           g_liftPass && g_passengerRescued && g_catSecured;
}

bool performRoomInspection(char* outMsg, int msgSize) {
    if (outMsg == nullptr || msgSize <= 0) return false;
    if (g_running == 0) return failMsg("Simulation is not active.", outMsg, msgSize);
    int f = g_floor;
    int r = g_room;
    if (!isValidRoomCoords(f, r)) return failMsg("Invalid player coordinates.", outMsg, msgSize);

    applyResourceDelta(&g_energy, &g_time, -COST_ACTION_ENERGY, -COST_ACTION_TIME);
    g_inspected[f - 1][r - 1] = true;

    char tag[12];
    buildRoomTag(tag, sizeof(tag), f, r);
    safeCopyStr(outMsg, msgSize, "Inspected ");
    appendStr(outMsg, msgSize, tag);
    appendStr(outMsg, msgSize, " (");
    appendStr(outMsg, msgSize, g_roomNames[f - 1][r - 1]);
    appendStr(outMsg, msgSize, ") (-1 E, -1 T). ");

    bool found = false;
    switch (f * 10 + r) {
        case 12:
            found = spotItem(g_hasMasterKey, f, r, '<', "Spotted Master Key (<). ", outMsg, msgSize);
            break;
        case 14:
            if (roomContainsEntity(f, r, ')')) {
                int left = 0;
                if (!g_energyPack1) left += 1;
                if (!g_energyPack2) left += 1;
                if (left > 0) {
                    appendStr(outMsg, msgSize, "Found ");
                    appendInt(outMsg, msgSize, left);
                    appendStr(outMsg, msgSize, " Energy Pack(s) ()). ");
                    found = true;
                }
            }
            break;
        case 23:
            found = spotItem(g_toolkitTaken, f, r, '\\', "Spotted Emergency Toolkit (\\). ", outMsg, msgSize);
            break;
        case 32:
            if (roomContainsEntity(f, r, '4')) {
                if (inspectClueDigit(g_clue4, "4", outMsg, msgSize)) g_clue4 = true;
                found = true;
            }
            if (spotItem(g_hasFuse || g_fuseInstalled, f, r, '*', "Spotted Fuse (*). ", outMsg, msgSize)) {
                found = true;
            }
            break;
        case 33:
            found = reportState(g_catSecured, f, r, '~', "Cat (~) already secured. ",
                                "Stranded Cat (~) waiting; requires Cat Carrier (@). ", outMsg, msgSize);
            break;
        case 34:
            found = reportState(g_fuseInstalled, f, r, ';', "Control Panel (;) active (Fuse installed). ",
                                "Control Panel (;) ready for Fuse (*). ", outMsg, msgSize);
            if (spotItem(g_liftPass, f, r, '(', "Spotted Lift Pass ((). ", outMsg, msgSize)) found = true;
            break;
        case 41:
            found = reportState(g_passengerRescued, f, r, '!', "Injured Passenger (!) already rescued. ",
                                "Injured Passenger (!) needs Medical Kit (%). ", outMsg, msgSize);
            break;
        case 42:
            found = spotItem(g_medkit || g_passengerRescued, f, r, '%', "Spotted Medical Kit (%). ", outMsg, msgSize);
            if (spotItem(g_emergencyCard, f, r, '$', "Spotted Emergency Access Card ($). ", outMsg, msgSize)) {
                found = true;
            }
            break;
        case 43:
            if (roomContainsEntity(f, r, '2')) {
                if (inspectClueDigit(g_clue2, "2", outMsg, msgSize)) g_clue2 = true;
                found = true;
            }
            break;
        case 51:
            if (roomContainsEntity(f, r, '7')) {
                if (inspectClueDigit(g_clue7, "7", outMsg, msgSize)) g_clue7 = true;
                found = true;
            }
            if (reportState(g_cabinetUnlocked, f, r, '^', "Security Cabinet (^) unlocked. ",
                            "Security Cabinet (^) locked (requires 3-digit code). ", outMsg, msgSize)) {
                found = true;
            }
            break;
        case 52:
            if (g_trainKey) appendStr(outMsg, msgSize, "Last Train ready on platform! Use 'USE TRAIN_KEY' to board. ");
            else appendStr(outMsg, msgSize, "Last Train waiting on platform; requires Train Key from F5-R1 cabinet. ");
            found = true;
            break;
        case 53:
            found = spotItem(g_catCarrier, f, r, '@', "Spotted Cat Carrier (@). ", outMsg, msgSize);
            break;
        case 54:
            found = spotItem(g_obsToken, f, r, '&', "Spotted Observation Token (&). ", outMsg, msgSize);
            break;
        default:
            break;
    }

    if (!found) appendStr(outMsg, msgSize, "No uncollected items remain here.");
    checkTerminationResources();
    return true;
}

static bool canCollect(int targetCode, int curCode, bool taken, char sym, const char arg[], const char* expected) {
    return curCode == targetCode && !taken &&
           roomContainsEntity(g_floor, g_room, sym) && matchesItem(arg, expected);
}

bool performItemCollection(const char* itemArg, char* outMsg, int msgSize) {
    if (outMsg == nullptr || msgSize <= 0) return false;
    if (g_running == 0) return failMsg("Simulation is not active.", outMsg, msgSize);

    char arg[64];
    if (itemArg != nullptr) safeCopyStr(arg, sizeof(arg), itemArg);
    else arg[0] = '\0';
    trimSpaces(arg);

    if (strEqualsIgnoreCase(arg, "CLUE") || strEqualsIgnoreCase(arg, "CLUE4") ||
        strEqualsIgnoreCase(arg, "CLUE2") || strEqualsIgnoreCase(arg, "CLUE7") ||
        strEquals(arg, "4") || strEquals(arg, "2") || strEquals(arg, "7")) {
        return failMsg("Clue digits are discovered using 'INSPECT'.", outMsg, msgSize);
    }
    if (strEqualsIgnoreCase(arg, "PASSENGER") || strEqualsIgnoreCase(arg, "CAT")) {
        return failMsg("Cannot collect Passenger or Cat directly; use 'USE MEDKIT' or 'USE CAT_CARRIER'.", outMsg, msgSize);
    }

    int code = g_floor * 10 + g_room;
    if (canCollect(12, code, g_hasMasterKey, '<', arg, "MASTER_KEY")) {
        if (!completeAction("Master Key", PTS_MASTER_KEY,
                            "Collected Master Key (<) (+10 pts, -1 E, -1 T).", outMsg, msgSize)) return false;
        g_hasMasterKey = true;
        return true;
    }
    if (canCollect(14, code, g_energyPack1, ')', arg, "ENERGY_PACK")) {
        g_energyPack1 = true;
        return restoreItem(RESTORE_ENERGY_PACK, 0, "Collected Energy Pack #1 (+25 Energy, capped at 100).", outMsg, msgSize);
    }
    if (canCollect(14, code, g_energyPack2, ')', arg, "ENERGY_PACK")) {
        g_energyPack2 = true;
        return restoreItem(RESTORE_ENERGY_PACK, 0, "Collected Energy Pack #2 (+25 Energy, capped at 100).", outMsg, msgSize);
    }
    if (canCollect(23, code, g_toolkitTaken, '\\', arg, "TOOLKIT")) {
        g_toolkitTaken = true;
        return restoreItem(RESTORE_TOOLKIT_ENERGY, 0, "Collected Emergency Toolkit (\\) (+15 Energy, capped at 100).", outMsg, msgSize);
    }
    if (canCollect(32, code, g_hasFuse || g_fuseInstalled, '*', arg, "FUSE")) {
        if (!completeAction("Fuse", 0, "Collected Fuse (*) (-1 E, -1 T).", outMsg, msgSize)) return false;
        g_hasFuse = true;
        return true;
    }
    if (canCollect(34, code, g_liftPass, '(', arg, "LIFT_PASS")) {
        if (!completeAction("Lift Pass", PTS_LIFT_PASS,
                            "Collected Lift Pass (() (+20 pts, -1 E, -1 T).", outMsg, msgSize)) return false;
        g_liftPass = true;
        return true;
    }
    if (canCollect(42, code, g_medkit || g_passengerRescued, '%', arg, "MEDKIT")) {
        if (!completeAction("Medical Kit", 0, "Collected Medical Kit (%) (-1 E, -1 T).", outMsg, msgSize)) return false;
        g_medkit = true;
        return true;
    }
    if (canCollect(42, code, g_emergencyCard, '$', arg, "EMERGENCY_CARD")) {
        if (g_inventoryCount >= MAX_INVENTORY) return failMsg("Inventory full!", outMsg, msgSize);
        g_emergencyCard = true;
        g_emergencyTrips = EMERGENCY_CARD_TRIPS;
        return completeAction("Emergency Access Card", 0,
                              "Collected Emergency Access Card ($) (3 Lift 2 emergency trips, -1 E, -1 T).",
                              outMsg, msgSize);
    }
    if (canCollect(53, code, g_catCarrier, '@', arg, "CAT_CARRIER")) {
        if (!completeAction("Cat Carrier", 0, "Collected Cat Carrier (@) (-1 E, -1 T).", outMsg, msgSize)) return false;
        g_catCarrier = true;
        return true;
    }
    if (canCollect(54, code, g_obsToken, '&', arg, "OBS_TOKEN")) {
        g_obsToken = true;
        return restoreItem(0, RESTORE_OBS_TOKEN_TIME, "Collected Observation Token (&) (+15 Time, capped at 100).", outMsg, msgSize);
    }

    char tag[12];
    buildRoomTag(tag, sizeof(tag), g_floor, g_room);
    if (arg[0] == '\0') {
        safeCopyStr(outMsg, msgSize, "No collectible items available in ");
    } else {
        safeCopyStr(outMsg, msgSize, "Item '");
        appendStr(outMsg, msgSize, arg);
        appendStr(outMsg, msgSize, "' is not available to collect in ");
    }
    appendStr(outMsg, msgSize, tag);
    appendStr(outMsg, msgSize, ".");
    return false;
}

static bool checkUseReady(bool inRoom, const char* roomMsg, bool alreadyDone, const char* doneMsg,
                          bool hasPrereq, const char* prereqMsg, char outMsg[], int msgSize) {
    if (!g_godMode && !inRoom) return failMsg(roomMsg, outMsg, msgSize);
    if (alreadyDone) return failMsg(doneMsg, outMsg, msgSize);
    if (!g_godMode && !hasPrereq) return failMsg(prereqMsg, outMsg, msgSize);
    return true;
}

bool performItemOrPuzzleUse(const char* rawArg1, const char* rawArg2, char* outMsg, int msgSize) {
    if (outMsg == nullptr || msgSize <= 0) return false;
    if (g_running == 0) return failMsg("Simulation is not active.", outMsg, msgSize);

    char arg1[64];
    char arg2[64];
    if (rawArg1 != nullptr) safeCopyStr(arg1, sizeof(arg1), rawArg1); else arg1[0] = '\0';
    if (rawArg2 != nullptr) safeCopyStr(arg2, sizeof(arg2), rawArg2); else arg2[0] = '\0';
    trimSpaces(arg1);
    trimSpaces(arg2);
    if (arg1[0] == '\0') {
        return failMsg("Specify what to use (MASTER_KEY, FUSE, CABINET 427, MEDKIT, CAT_CARRIER, TRAIN_KEY).", outMsg, msgSize);
    }

    int f = g_floor;
    int r = g_room;
    if (strEqualsIgnoreCase(arg1, "MASTER_KEY")) {
        if (!g_godMode && !((f == 3 && r == 1) || (f == 3 && r == 2))) {
            return failMsg("Master Key can only unlock the Locked Door at F3-R1 or F3-R2.", outMsg, msgSize);
        }
        if (!g_godMode && !g_hasMasterKey) return failMsg("You do not have the Master Key.", outMsg, msgSize);
        if (g_doorUnlocked) return failMsg("Locked Door F3-R1 <-> F3-R2 is already unlocked.", outMsg, msgSize);
        g_doorUnlocked = true;
        return completeAction(nullptr, 0, "Unlocked Locked Door (F3-R1 <-> F3-R2) using Master Key! (-1 E, -1 T)", outMsg, msgSize);
    }
    if (strEqualsIgnoreCase(arg1, "FUSE")) {
        if (!checkUseReady(f == 3 && r == 4 && roomContainsEntity(f, r, ';'), "Control Panel (;) is located in F3-R4.",
                           g_fuseInstalled, "Fuse is already installed in the Control Panel.",
                           g_hasFuse, "You need the Fuse (*) from F3-R2 first.", outMsg, msgSize)) return false;
        g_hasFuse = false;
        removeInventoryItem("Fuse");
        g_fuseInstalled = true;
        return completeAction(nullptr, PTS_FUSE_INSTALLED,
                              "Installed Fuse into F3-R4 Control Panel! Lift 2 power restored (+20 pts, -1 E, -1 T).", outMsg, msgSize);
    }
    if (strEqualsIgnoreCase(arg1, "CABINET")) {
        if (!checkUseReady(f == 5 && r == 1 && roomContainsEntity(f, r, '^'), "Security Cabinet (^) is located in F5-R1.",
                           g_cabinetUnlocked, "Security Cabinet is already unlocked.",
                           g_clue4 && g_clue2 && g_clue7,
                           "Cabinet locked: discover all 3 clue digits (F3-R2, F4-R3, F5-R1) via INSPECT first.", outMsg, msgSize)) return false;
        if (!g_godMode) {
            int code = 0;
            if (!parseStrictInt(arg2, &code)) return failMsg("Enter the 3-digit code: e.g., 'USE CABINET 427'.", outMsg, msgSize);
            if (code != CABINET_CODE) return failMsg("Incorrect cabinet code! No resources consumed.", outMsg, msgSize);
        }
        if (!completeAction("Train Key", PTS_CABINET_UNLOCK + PTS_TRAIN_KEY,
                            "Cabinet unlocked with code 427! Acquired Train Key (+40 pts, -1 E, -1 T).", outMsg, msgSize)) return false;
        g_cabinetUnlocked = true;
        g_trainKey = true;
        return true;
    }
    if (strEqualsIgnoreCase(arg1, "MEDKIT")) {
        if (!checkUseReady(f == 4 && r == 1 && roomContainsEntity(f, r, '!'), "Injured Passenger (!) is in F4-R1.",
                           g_passengerRescued, "Injured Passenger has already been rescued.",
                           g_medkit, "Medical Kit (%) from F4-R2 is required to rescue the Passenger.", outMsg, msgSize)) return false;
        g_medkit = false;
        removeInventoryItem("Medical Kit");
        g_passengerRescued = true;
        return completeAction(nullptr, PTS_PASSENGER_RESCUE,
                              "Treated and rescued Injured Passenger in F4-R1! (+100 pts, -1 E, -1 T)", outMsg, msgSize);
    }
    if (strEqualsIgnoreCase(arg1, "CAT_CARRIER")) {
        if (!checkUseReady(f == 3 && r == 3 && roomContainsEntity(f, r, '~'), "Stranded Cat (~) is in F3-R3.",
                           g_catSecured, "Cat is already safely secured in the Cat Carrier.",
                           g_catCarrier, "Cat Carrier (@) from F5-R3 is required to secure the Cat.", outMsg, msgSize)) return false;
        g_catSecured = true;
        return completeAction(nullptr, PTS_CAT_SECURED,
                              "Secured Cat in F3-R3 using Cat Carrier! (+100 pts, -1 E, -1 T)", outMsg, msgSize);
    }
    if (strEqualsIgnoreCase(arg1, "TRAIN_KEY")) {
        if (!checkUseReady(f == 5 && r == 2, "Train Boarding Platform is at F5-R2.",
                           g_trainBoarded, "Train has already been prepared and boarded.",
                           g_trainKey, "Train Key from F5-R1 Security Cabinet is required to prepare the train.", outMsg, msgSize)) return false;

        applyResourceDelta(&g_energy, &g_time, -COST_ACTION_ENERGY, -COST_ACTION_TIME);
        checkTerminationResources();
        if (g_running == 0) {
            if (g_outcome == OUTCOME_DEFEAT_ENERGY) {
                safeCopyStr(outMsg, msgSize, "Energy depleted to 0 before boarding could complete! (-1 E, -1 T)");
            } else {
                safeCopyStr(outMsg, msgSize, "Time expired to 0 before boarding could complete! (-1 E, -1 T)");
            }
            return true;
        }

        bool fullWin = areAllCoreObjectivesComplete();
        int bonus = 0;
        if (fullWin) {
            bonus = PTS_FULL_VICTORY_BONUS;
            g_fullVictory = true;
            g_outcome = OUTCOME_VICTORY_FULL;
        } else {
            g_outcome = OUTCOME_VICTORY_PARTIAL;
        }
        g_trainBoarded = true;
        g_score += PTS_TRAIN_BOARDED + bonus;
        g_running = 0;

        if (fullWin) {
            safeCopyStr(outMsg, msgSize, "FULL MISSION VICTORY! Prepared & boarded The Last Train with ALL objectives complete! (+200 pts, Final Score: ");
        } else {
            safeCopyStr(outMsg, msgSize, "MISSION COMPLETE (Extraction): Prepared & boarded The Last Train (+100 pts, Final Score: ");
        }
        appendInt(outMsg, msgSize, g_score);
        appendStr(outMsg, msgSize, "/");
        appendInt(outMsg, msgSize, MAX_TOTAL_SCORE);
        if (fullWin) appendStr(outMsg, msgSize, ")"); else appendStr(outMsg, msgSize, ").");
        return true;
    }

    char tag[12];
    buildRoomTag(tag, sizeof(tag), f, r);
    safeCopyStr(outMsg, msgSize, "Unknown or inapplicable item/interaction '");
    appendStr(outMsg, msgSize, arg1);
    appendStr(outMsg, msgSize, "' in ");
    appendStr(outMsg, msgSize, tag);
    appendStr(outMsg, msgSize, ".");
    return false;
}
