#include "simulator.h"
#include "logger.h"
#include "physics.h"
#include "switches.h"
#include "util.h"
#include "viewer_iface.h"
#include <iostream>

using namespace std;

static void readNextToken(const char rawLine[], int& pos, char outTok[], int maxSize) {
    while (rawLine[pos] != '\0' && isSpaceChar(rawLine[pos])) ++pos;
    int len = 0;
    while (rawLine[pos] != '\0' && !isSpaceChar(rawLine[pos])) {
        if (len < maxSize - 1) outTok[len++] = rawLine[pos];
        ++pos;
    }
    outTok[len] = '\0';
}

static void tokenizeLine(const char* rawLine, char tok0[], int sz0,
                         char tok1[], int sz1, char tok2[], int sz2) {
    tok0[0] = '\0';
    tok1[0] = '\0';
    tok2[0] = '\0';
    if (rawLine == nullptr) return;

    int pos = 0;
    readNextToken(rawLine, pos, tok0, sz0);
    readNextToken(rawLine, pos, tok1, sz1);
    readNextToken(rawLine, pos, tok2, sz2);
}

static bool finishCommand(const char* cmd, const char* msg, bool ok) {
    displayActionFeedback(msg, ok);
    appendAuditEntry(cmd, msg);
    return ok;
}

bool handleMoveCommand(const char* arg) {
    char msg[MAX_MSG_LEN];
    if (arg == nullptr || arg[0] == '\0') {
        return finishCommand("MOVE", "Usage: MOVE <F#-R#> (or LEFT/RIGHT/UP/DOWN).", false);
    }

    int targetFloor = g_floor;
    int targetRoom = g_room;
    bool parsed = parseRoomId(arg, &targetFloor, &targetRoom);
    if (!parsed) {
        if (strEqualsIgnoreCase(arg, "LEFT")) { targetRoom -= 1; parsed = true; }
        else if (strEqualsIgnoreCase(arg, "RIGHT")) { targetRoom += 1; parsed = true; }
        else if (strEqualsIgnoreCase(arg, "UP")) { targetFloor += 1; parsed = true; }
        else if (strEqualsIgnoreCase(arg, "DOWN")) { targetFloor -= 1; parsed = true; }
    }

    char cmdBuf[64];
    safeCopyStr(cmdBuf, sizeof(cmdBuf), "MOVE ");
    appendStr(cmdBuf, sizeof(cmdBuf), arg);
    if (!parsed) {
        safeCopyStr(msg, sizeof(msg), "Invalid move destination '");
        appendStr(msg, sizeof(msg), arg);
        appendStr(msg, sizeof(msg), "'. Use room ID like F1-R2 or LEFT/RIGHT/UP/DOWN.");
        return finishCommand(cmdBuf, msg, false);
    }
    bool ok = executeMoveTransition(targetFloor, targetRoom, msg, sizeof(msg));
    return finishCommand(cmdBuf, msg, ok);
}

bool handleInspectCommand() {
    char msg[MAX_MSG_LEN];
    bool ok = performRoomInspection(msg, sizeof(msg));
    return finishCommand("INSPECT", msg, ok);
}

bool handleCollectCommand(const char* arg) {
    char msg[MAX_MSG_LEN];
    char cmdBuf[64];
    bool ok = performItemCollection(arg, msg, sizeof(msg));
    safeCopyStr(cmdBuf, sizeof(cmdBuf), "COLLECT");
    if (arg != nullptr && arg[0] != '\0') {
        appendStr(cmdBuf, sizeof(cmdBuf), " ");
        appendStr(cmdBuf, sizeof(cmdBuf), arg);
    }
    return finishCommand(cmdBuf, msg, ok);
}

bool handleUseCommand(const char* arg1, const char* arg2) {
    char msg[MAX_MSG_LEN];
    char cmdBuf[64];
    bool ok = performItemOrPuzzleUse(arg1, arg2, msg, sizeof(msg));
    safeCopyStr(cmdBuf, sizeof(cmdBuf), "USE ");
    if (arg1 != nullptr) appendStr(cmdBuf, sizeof(cmdBuf), arg1);
    if (arg2 != nullptr && arg2[0] != '\0') {
        appendStr(cmdBuf, sizeof(cmdBuf), " ");
        appendStr(cmdBuf, sizeof(cmdBuf), arg2);
    }
    return finishCommand(cmdBuf, msg, ok);
}

bool processCommandLine(const char* rawLine, const char* savePath) {
    if (rawLine == nullptr) return false;
    char cleanLine[256];
    safeCopyStr(cleanLine, sizeof(cleanLine), rawLine);
    trimSpaces(cleanLine);
    if (cleanLine[0] == '\0' || cleanLine[0] == '#') return true;

    char cmd[32];
    char arg1[64];
    char arg2[64];
    tokenizeLine(cleanLine, cmd, sizeof(cmd), arg1, sizeof(arg1), arg2, sizeof(arg2));
    g_steps += 1;

    if (strEqualsIgnoreCase(cmd, "MOVE")) {
        const char* target = arg1;
        if ((strEqualsIgnoreCase(arg1, "LIFT1") || strEqualsIgnoreCase(arg1, "LIFT2")) && arg2[0] != '\0') {
            target = arg2;
        }
        return handleMoveCommand(target);
    }
    if (strEqualsIgnoreCase(cmd, "INSPECT")) {
        return handleInspectCommand();
    }
    if (strEqualsIgnoreCase(cmd, "COLLECT")) {
        return handleCollectCommand(arg1);
    }
    if (strEqualsIgnoreCase(cmd, "USE")) {
        return handleUseCommand(arg1, arg2);
    }
    if (strEqualsIgnoreCase(cmd, "MAP")) {
        displayFacilityMap();
        appendAuditEntry("MAP", "Displayed facility map.");
        return true;
    }
    if (strEqualsIgnoreCase(cmd, "STATUS")) {
        displayStatusDashboard();
        displayRoomExits();
        appendAuditEntry("STATUS", "Displayed status dashboard.");
        return true;
    }
    if (strEqualsIgnoreCase(cmd, "INV")) {
        displayInventory();
        appendAuditEntry("INV", "Displayed inventory.");
        return true;
    }
    if (strEqualsIgnoreCase(cmd, "HELP")) {
        displayHelpMenu();
        appendAuditEntry("HELP", "Displayed help menu.");
        return true;
    }
    if (strEqualsIgnoreCase(cmd, "SAVE") || strEqualsIgnoreCase(cmd, "LOAD")) {
        bool isSave = strEqualsIgnoreCase(cmd, "SAVE");
        const char* path = DEFAULT_SAVE_PATH;
        if (arg1[0] != '\0') path = arg1;
        else if (savePath != nullptr) path = savePath;

        bool ok = false;
        const char* actionCmd = "LOAD";
        char msg[MAX_MSG_LEN];
        if (isSave) {
            actionCmd = "SAVE";
            ok = saveGameStateToFile(path);
            if (ok) safeCopyStr(msg, sizeof(msg), "Game state saved to ");
            else safeCopyStr(msg, sizeof(msg), "Failed to save game state to ");
        } else {
            ok = loadGameStateFromFile(path);
            if (ok) safeCopyStr(msg, sizeof(msg), "Game state loaded from ");
            else safeCopyStr(msg, sizeof(msg), "Failed to load valid state from ");
        }
        appendStr(msg, sizeof(msg), path);
        appendStr(msg, sizeof(msg), ".");
        return finishCommand(actionCmd, msg, ok);
    }
    if (strEqualsIgnoreCase(cmd, "GODMODE") || strEqualsIgnoreCase(cmd, "GOD")) {
        g_godMode = !g_godMode;
        if (g_godMode) {
            g_energy = MAX_RESOURCE;
            g_time = MAX_TIME;
            cout << "[DEV] God Mode ENABLED: Infinite Energy/Time, Free Teleport (MOVE F#-R#), Instant Rescue/Use, and WINALL unlocked.\n";
            appendAuditEntry("GODMODE", "Developer God Mode enabled.");
        } else {
            cout << "[DEV] God Mode DISABLED.\n";
            appendAuditEntry("GODMODE", "Developer God Mode disabled.");
        }
        return true;
    }
    if (g_godMode && strEqualsIgnoreCase(cmd, "WINALL")) {
        g_hasMasterKey = true;
        g_doorUnlocked = true;
        g_clue4 = true;
        g_clue2 = true;
        g_clue7 = true;
        g_fuseInstalled = true;
        g_liftPass = true;
        g_medkit = true;
        g_catCarrier = true;
        g_cabinetUnlocked = true;
        g_trainKey = true;
        g_passengerRescued = true;
        g_catSecured = true;
        g_trainBoarded = true;
        g_fullVictory = true;
        addInventoryItem("Master Key");
        addInventoryItem("Lift Pass");
        addInventoryItem("Medical Kit");
        addInventoryItem("Cat Carrier");
        addInventoryItem("Train Key");
        g_floor = 5;
        g_room = 2;
        g_energy = MAX_RESOURCE;
        g_time = MAX_TIME;
        g_score = MAX_TOTAL_SCORE;
        g_outcome = OUTCOME_VICTORY_FULL;
        finishCommand("WINALL", "YOU HAVE WON THE GAME! Full Mission Victory unlocked! (Score: 520/520)", true);
        displayFinalOutcome();
        writeGameSummaryReport(DEFAULT_SUMMARY_PATH);
        return true;
    }
    if (strEqualsIgnoreCase(cmd, "QUIT")) {
        if (g_outcome == OUTCOME_IN_PROGRESS) g_outcome = OUTCOME_QUIT;
        g_running = 0;
        return finishCommand("QUIT", "Exiting simulation.", true);
    }

    char msg[MAX_MSG_LEN];
    safeCopyStr(msg, sizeof(msg), "Unknown command '");
    appendStr(msg, sizeof(msg), cmd);
    appendStr(msg, sizeof(msg), "'. Type HELP for valid commands.");
    return finishCommand(cleanLine, msg, false);
}

void runSimulationLoop(const char* savePath, const char* summaryPath) {
    displayWelcomeBanner();
    displayFacilityMap();
    displayHelpMenu();

    char inputLine[256];
    while (g_running != 0) {
        displayStatusDashboard();
        displayInventory();
        displayRoomExits();
        cout << "> " << flush;

        if (!cin.getline(inputLine, sizeof(inputLine))) {
            if (cin.eof()) {
                if (g_outcome == OUTCOME_IN_PROGRESS) g_outcome = OUTCOME_QUIT;
                g_running = 0;
                appendAuditEntry("EOF", "Input stream ended.");
                break;
            }
            cin.clear();
            cin.ignore(4096, '\n');
            continue;
        }
        int len = strLength(inputLine);
        if (len > 0 && inputLine[len - 1] == '\r') inputLine[len - 1] = '\0';
        processCommandLine(inputLine, savePath);
    }

    displayFinalOutcome();
    const char* outSummary = DEFAULT_SUMMARY_PATH;
    if (summaryPath != nullptr) outSummary = summaryPath;
    if (writeGameSummaryReport(outSummary)) cout << "Summary report written to: " << outSummary << "\n";
    else cout << "Warning: failed to write summary report to: " << outSummary << "\n";
}
