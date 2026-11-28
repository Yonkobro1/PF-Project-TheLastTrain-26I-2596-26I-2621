#include "level.h"
#include "util.h"
#include <fstream>

using namespace std;

static void setBidirectionalConnection(int f1, int r1, int f2, int r2, int type) {
    int idx1 = roomToIndex(f1, r1);
    int idx2 = roomToIndex(f2, r2);
    if (idx1 >= 0 && idx2 >= 0) {
        g_connections[idx1][idx2] = type;
        g_connections[idx2][idx1] = type;
    }
}

static int charToHorizontalConn(char ch) {
    switch (ch) {
        case 'D': return CONN_DOOR;
        case 'L': return CONN_LOCKED_DOOR;
        case 'W': return CONN_WINDOW;
        case '#': return CONN_WALL;
        case '1': return CONN_LIFT1;
        default:  return CONN_NONE;
    }
}

void initBuildingMap() {
    g_gridRows = 0;
    g_gridCols = 0;
    g_asciiGrid = nullptr;
    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) {
            safeCopyStr(g_roomNames[f][r], MAX_NAME_LEN, "Floor ");
            appendInt(g_roomNames[f][r], MAX_NAME_LEN, f + 1);
            appendStr(g_roomNames[f][r], MAX_NAME_LEN, " Room ");
            appendInt(g_roomNames[f][r], MAX_NAME_LEN, r + 1);
            g_roomEntities[f][r][0] = '\0';
            g_roomExists[f][r] = false;
        }
    }
    for (int i = 0; i < TOTAL_ROOMS; ++i) {
        for (int j = 0; j < TOTAL_ROOMS; ++j) g_connections[i][j] = CONN_NONE;
    }
}

void freeBuildingMap() {
    if (g_asciiGrid != nullptr) {
        for (int r = 0; r < g_gridRows; ++r) delete[] g_asciiGrid[r];
        delete[] g_asciiGrid;
        g_asciiGrid = nullptr;
    }
    g_gridRows = 0;
    g_gridCols = 0;
}

static void parseRoomNameLine(const char* trimmed) {
    int eqIdx = findCharIndex(trimmed, '=');
    if (eqIdx < 0) return;

    char idPart[32];
    int idLen = 0;
    for (int i = 0; i < eqIdx && idLen < 31; ++i) idPart[idLen++] = trimmed[i];
    idPart[idLen] = '\0';

    char namePart[MAX_NAME_LEN];
    int nameLen = 0;
    for (int i = eqIdx + 1; trimmed[i] != '\0' && nameLen < MAX_NAME_LEN - 1; ++i) {
        namePart[nameLen++] = trimmed[i];
    }
    namePart[nameLen] = '\0';

    trimSpaces(idPart);
    trimSpaces(namePart);
    int f = 0;
    int r = 0;
    if (parseRoomId(idPart, &f, &r)) {
        safeCopyStr(g_roomNames[f - 1][r - 1], MAX_NAME_LEN, namePart);
    }
}

static bool readMapFile(const char* filePath, char rawLines[MAX_MAP_ROWS][MAX_MAP_COLS],
                        int& outRows, int& outCols) {
    ifstream inFile(filePath);
    if (!inFile.is_open()) return false;

    int lineCount = 0;
    int maxCol = 0;
    bool inMap = false;
    bool inNames = false;
    char line[256];

    while (inFile.getline(line, sizeof(line))) {
        int len = strLength(line);
        if (len > 0 && line[len - 1] == '\r') line[--len] = '\0';
        char trimmed[256];
        safeCopyStr(trimmed, sizeof(trimmed), line);
        trimSpaces(trimmed);

        if (strEquals(trimmed, "[MAP]")) { inMap = true; inNames = false; continue; }
        if (strEquals(trimmed, "[END_MAP]")) { inMap = false; continue; }
        if (strEquals(trimmed, "[ROOM_NAMES]")) { inNames = true; inMap = false; continue; }
        if (strEquals(trimmed, "[END_ROOM_NAMES]")) { inNames = false; continue; }

        if (inMap) {
            if (lineCount >= MAX_MAP_ROWS) { inFile.close(); return false; }
            safeCopyStr(rawLines[lineCount], MAX_MAP_COLS, line);
            int curLen = strLength(rawLines[lineCount]);
            if (curLen > maxCol) maxCol = curLen;
            lineCount += 1;
        } else if (inNames && trimmed[0] != '\0') {
            parseRoomNameLine(trimmed);
        }
    }
    inFile.close();
    outRows = lineCount;
    outCols = maxCol;
    return lineCount > 0 && maxCol > 0;
}

static void buildGrid(const char rawLines[MAX_MAP_ROWS][MAX_MAP_COLS], int rows, int cols) {
    g_gridRows = rows;
    g_gridCols = cols;
    g_asciiGrid = new char*[g_gridRows];
    for (int r = 0; r < g_gridRows; ++r) {
        g_asciiGrid[r] = new char[g_gridCols + 1];
        int rowLen = strLength(rawLines[r]);
        for (int c = 0; c < g_gridCols; ++c) {
            if (c < rowLen) g_asciiGrid[r][c] = rawLines[r][c];
            else g_asciiGrid[r][c] = ' ';
        }
        g_asciiGrid[r][g_gridCols] = '\0';
    }
}

static void extractRoomEntities(int f, int r, int row, int col) {
    if (row + 1 >= g_gridRows) return;
    int endCol = col + 14;
    if (endCol >= g_gridCols) endCol = g_gridCols - 1;

    const char* entLine = g_asciiGrid[row + 1];
    int startCol = col;
    int relPos = findSubstrIndex(entLine, col, "Ent:");
    if (relPos >= 0 && relPos <= endCol) startCol = relPos + 4;

    int entLen = 0;
    for (int c = startCol; c <= endCol; ++c) {
        if (containsChar("|DWL#", entLine[c])) break;
        if (containsChar("<)\\4*~;(!%$27^@&", entLine[c]) && entLen < 15) {
            g_roomEntities[f - 1][r - 1][entLen++] = entLine[c];
        }
    }
    g_roomEntities[f - 1][r - 1][entLen] = '\0';
}

static void findRoomsAndEntities(int floorRow[MAX_FLOORS], bool lift2Floors[MAX_FLOORS]) {
    for (int f = 0; f < MAX_FLOORS; ++f) {
        floorRow[f] = -1;
        lift2Floors[f] = false;
    }
    for (int row = 0; row < g_gridRows; ++row) {
        for (int col = 0; col + 4 < g_gridCols; ++col) {
            if (g_asciiGrid[row][col] == 'F' && g_asciiGrid[row][col + 2] == '-' && g_asciiGrid[row][col + 3] == 'R') {
                char tok[6] = {
                    g_asciiGrid[row][col], g_asciiGrid[row][col + 1], '-',
                    g_asciiGrid[row][col + 3], g_asciiGrid[row][col + 4], '\0'
                };
                int f = 0;
                int r = 0;
                if (!parseRoomId(tok, &f, &r)) continue;
                g_roomExists[f - 1][r - 1] = true;
                floorRow[f - 1] = row;
                extractRoomEntities(f, r, row, col);
                if (r == MAX_ROOMS && findSubstrIndex(g_asciiGrid[row], col + 5, "[L2]") >= 0) {
                    lift2Floors[f - 1] = true;
                }
            }
        }
    }
}

static void connectDoorsAndWindows(bool lift1Stations[MAX_FLOORS][MAX_ROOMS]) {
    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) lift1Stations[f][r] = false;
    }
    for (int row = 0; row < g_gridRows; ++row) {
        for (int col = 0; col + 4 < g_gridCols; ++col) {
            if (g_asciiGrid[row][col] == 'F' && g_asciiGrid[row][col + 2] == '-' && g_asciiGrid[row][col + 3] == 'R') {
                char tok[6] = {
                    g_asciiGrid[row][col], g_asciiGrid[row][col + 1], '-',
                    g_asciiGrid[row][col + 3], g_asciiGrid[row][col + 4], '\0'
                };
                int f = 0;
                int r = 0;
                if (!parseRoomId(tok, &f, &r) || r >= MAX_ROOMS) continue;
                for (int c = col + 5; c < g_gridCols; ++c) {
                    char ch = g_asciiGrid[row][c];
                    if (containsChar("DLW#1|", ch)) {
                        if (ch == '1') {
                            lift1Stations[f - 1][r - 1] = true;
                            lift1Stations[f - 1][r] = true;
                        } else {
                            int conn = charToHorizontalConn(ch);
                            if (conn != CONN_NONE) setBidirectionalConnection(f, r, f, r + 1, conn);
                        }
                        break;
                    }
                }
            }
        }
    }
}

static void connectLifts(const bool lift1Stations[MAX_FLOORS][MAX_ROOMS], const bool lift2Floors[MAX_FLOORS]) {
    for (int r1 = 0; r1 < MAX_ROOMS; ++r1) {
        if (!lift1Stations[0][r1]) continue;
        for (int r2 = 0; r2 < MAX_ROOMS; ++r2) {
            if (lift1Stations[1][r2]) setBidirectionalConnection(1, r1 + 1, 2, r2 + 1, CONN_LIFT1);
        }
    }
    for (int f1 = 0; f1 < MAX_FLOORS; ++f1) {
        if (!lift2Floors[f1]) continue;
        for (int f2 = f1 + 1; f2 < MAX_FLOORS; ++f2) {
            if (lift2Floors[f2]) setBidirectionalConnection(f1 + 1, 4, f2 + 1, 4, CONN_LIFT2);
        }
    }
}

static void connectStairs(const int floorRow[MAX_FLOORS]) {
    for (int f = 0; f < MAX_FLOORS - 1; ++f) {
        if (floorRow[f] < 0 || floorRow[f + 1] < 0) continue;
        int top = floorRow[f];
        int bot = floorRow[f + 1];
        if (floorRow[f + 1] < floorRow[f]) {
            top = floorRow[f + 1];
            bot = floorRow[f];
        }
        for (int row = top + 1; row < bot; ++row) {
            if (findSubstrIndex(g_asciiGrid[row], 0, "[S1]") >= 0 ||
                findSubstrIndex(g_asciiGrid[row], 0, "[S2]") >= 0 ||
                findSubstrIndex(g_asciiGrid[row], 0, "[S3]") >= 0) {
                setBidirectionalConnection(f + 1, 1, f + 2, 1, CONN_STAIR);
                break;
            }
        }
    }
}

bool loadBuildingMap(const char* filePath) {
    if (filePath == nullptr) return false;
    freeBuildingMap();
    initBuildingMap();

    char rawLines[MAX_MAP_ROWS][MAX_MAP_COLS];
    int rows = 0;
    int cols = 0;
    if (!readMapFile(filePath, rawLines, rows, cols)) return false;

    buildGrid(rawLines, rows, cols);

    int floorRow[MAX_FLOORS];
    bool lift2Floors[MAX_FLOORS];
    bool lift1Stations[MAX_FLOORS][MAX_ROOMS];
    findRoomsAndEntities(floorRow, lift2Floors);
    connectDoorsAndWindows(lift1Stations);
    connectLifts(lift1Stations, lift2Floors);
    connectStairs(floorRow);

    for (int f = 0; f < MAX_FLOORS; ++f) {
        for (int r = 0; r < MAX_ROOMS; ++r) {
            if (!g_roomExists[f][r]) {
                freeBuildingMap();
                return false;
            }
        }
    }
    if (!validateStartingRoom(DEFAULT_START_FLOOR, DEFAULT_START_ROOM) ||
        !validateBuildingReachability(DEFAULT_START_FLOOR, DEFAULT_START_ROOM)) {
        freeBuildingMap();
        return false;
    }
    return true;
}

bool validateStartingRoom(int floor, int room) {
    if (!isValidRoomCoords(floor, room) || !g_roomExists[floor - 1][room - 1]) return false;
    int idx = roomToIndex(floor, room);
    for (int i = 0; i < TOTAL_ROOMS; ++i) {
        if (g_connections[idx][i] != CONN_NONE && g_connections[idx][i] != CONN_WALL) return true;
    }
    return false;
}

bool validateBuildingReachability(int startFloor, int startRoom) {
    if (!validateStartingRoom(startFloor, startRoom)) return false;
    bool visited[TOTAL_ROOMS];
    int queue[TOTAL_ROOMS];
    for (int i = 0; i < TOTAL_ROOMS; ++i) visited[i] = false;

    int head = 0;
    int tail = 0;
    int startIdx = roomToIndex(startFloor, startRoom);
    visited[startIdx] = true;
    queue[tail++] = startIdx;

    while (head < tail) {
        int curr = queue[head++];
        for (int next = 0; next < TOTAL_ROOMS; ++next) {
            int c = g_connections[curr][next];
            if (c != CONN_NONE && c != CONN_WALL && !visited[next]) {
                visited[next] = true;
                queue[tail++] = next;
            }
        }
    }
    for (int i = 0; i < TOTAL_ROOMS; ++i) {
        if (!visited[i]) return false;
    }
    return true;
}

int getConnection(int f1, int r1, int f2, int r2) {
    int idx1 = roomToIndex(f1, r1);
    int idx2 = roomToIndex(f2, r2);
    if (idx1 < 0 || idx2 < 0) return CONN_NONE;
    return g_connections[idx1][idx2];
}

bool roomContainsEntity(int floor, int room, char symbol) {
    if (!isValidRoomCoords(floor, room)) return false;
    return containsChar(g_roomEntities[floor - 1][room - 1], symbol);
}
