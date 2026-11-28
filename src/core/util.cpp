#include "util.h"

using namespace std;

bool isSpaceChar(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

bool isDigitChar(char ch) {
    return ch >= '0' && ch <= '9';
}

char toUpperChar(char ch) {
    if (ch >= 'a' && ch <= 'z') return (char)(ch - 'a' + 'A');
    return ch;
}

int strLength(const char* str) {
    int len = 0;
    while (str[len] != '\0') ++len;
    return len;
}

bool strEquals(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        ++i;
    }
    return a[i] == '\0' && b[i] == '\0';
}

bool strStartsWith(const char* str, const char* prefix) {
    for (int i = 0; prefix[i] != '\0'; ++i) {
        if (str[i] != prefix[i]) return false;
    }
    return true;
}

bool containsChar(const char* str, char ch) {
    for (int i = 0; str[i] != '\0'; ++i) {
        if (str[i] == ch) return true;
    }
    return false;
}

int findCharIndex(const char* str, char ch) {
    for (int i = 0; str[i] != '\0'; ++i) {
        if (str[i] == ch) return i;
    }
    return -1;
}

int findSubstrIndex(const char* haystack, int startIdx, const char* needle) {
    int hLen = strLength(haystack);
    int nLen = strLength(needle);
    if (startIdx < 0) startIdx = 0;
    if (nLen == 0 && startIdx <= hLen) return startIdx;
    for (int i = startIdx; i + nLen <= hLen; ++i) {
        int j = 0;
        while (j < nLen && haystack[i + j] == needle[j]) ++j;
        if (j == nLen) return i;
    }
    return -1;
}

void safeCopyStr(char* dest, int destSize, const char* src) {
    if (dest == nullptr || destSize <= 0) return;
    if (src == nullptr) {
        dest[0] = '\0';
        return;
    }
    int i = 0;
    while (i < destSize - 1 && src[i] != '\0') {
        dest[i] = src[i];
        ++i;
    }
    dest[i] = '\0';
}

void appendStr(char* dest, int destSize, const char* src) {
    if (dest == nullptr || src == nullptr || destSize <= 0) return;
    int d = strLength(dest);
    int s = 0;
    while (d < destSize - 1 && src[s] != '\0') {
        dest[d] = src[s];
        ++d;
        ++s;
    }
    dest[d] = '\0';
}

void appendInt(char* dest, int destSize, int value) {
    if (dest == nullptr || destSize <= 0) return;
    if (value == 0) {
        appendStr(dest, destSize, "0");
        return;
    }
    if (value < 0) {
        appendStr(dest, destSize, "-");
        value = -value;
    }
    int temp = value;
    int digits = 0;
    while (temp > 0) {
        digits += 1;
        temp /= 10;
    }
    char buf[16];
    buf[digits] = '\0';
    for (int i = digits - 1; i >= 0; --i) {
        buf[i] = (char)('0' + (value % 10));
        value /= 10;
    }
    appendStr(dest, destSize, buf);
}

void buildRoomTag(char* dest, int destSize, int floor, int room) {
    safeCopyStr(dest, destSize, "F");
    appendInt(dest, destSize, floor);
    appendStr(dest, destSize, "-R");
    appendInt(dest, destSize, room);
}

void trimSpaces(char* str) {
    int len = strLength(str);
    int start = 0;
    while (start < len && isSpaceChar(str[start])) ++start;
    int end = len - 1;
    while (end >= start && isSpaceChar(str[end])) --end;
    int newLen = 0;
    if (end >= start) newLen = end - start + 1;
    for (int i = 0; i < newLen; ++i) str[i] = str[start + i];
    str[newLen] = '\0';
}

void toUpperStr(char* str) {
    for (int i = 0; str[i] != '\0'; ++i) str[i] = toUpperChar(str[i]);
}

bool strEqualsIgnoreCase(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (toUpperChar(a[i]) != toUpperChar(b[i])) return false;
        ++i;
    }
    return a[i] == '\0' && b[i] == '\0';
}

bool parseRoomId(const char* token, int* outFloor, int* outRoom) {
    if (token == nullptr || outFloor == nullptr || outRoom == nullptr) return false;
    char buf[32];
    safeCopyStr(buf, sizeof(buf), token);
    trimSpaces(buf);
    toUpperStr(buf);
    if (strLength(buf) != 5 || buf[0] != 'F' || buf[2] != '-' || buf[3] != 'R') return false;
    int f = buf[1] - '0';
    int r = buf[4] - '0';
    if (!isValidRoomCoords(f, r)) return false;
    *outFloor = f;
    *outRoom = r;
    return true;
}

bool parseStrictInt(const char* token, int* outValue) {
    if (token == nullptr || outValue == nullptr) return false;
    char buf[32];
    safeCopyStr(buf, sizeof(buf), token);
    trimSpaces(buf);
    if (buf[0] == '\0') return false;

    int i = 0;
    bool neg = false;
    if (buf[0] == '-' || buf[0] == '+') {
        if (buf[0] == '-') neg = true;
        i = 1;
    }
    if (buf[i] == '\0') return false;

    int val = 0;
    int digits = 0;
    for (; buf[i] != '\0'; ++i) {
        if (!isDigitChar(buf[i])) return false;
        digits += 1;
        if (digits > 9) return false;
        val = val * 10 + (buf[i] - '0');
    }
    if (neg) val = -val;
    *outValue = val;
    return true;
}

bool isValidRoomCoords(int floor, int room) {
    return floor >= 1 && floor <= MAX_FLOORS && room >= 1 && room <= MAX_ROOMS;
}

int roomToIndex(int floor, int room) {
    if (!isValidRoomCoords(floor, room)) return -1;
    return (floor - 1) * MAX_ROOMS + (room - 1);
}

void indexToRoom(int index, int* outFloor, int* outRoom) {
    if (outFloor == nullptr || outRoom == nullptr || index < 0 || index >= TOTAL_ROOMS) return;
    *outFloor = (index / MAX_ROOMS) + 1;
    *outRoom = (index % MAX_ROOMS) + 1;
}

int clampInt(int value, int minVal, int maxVal) {
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}

const char* connectionTypeName(int type) {
    switch (type) {
        case CONN_DOOR:        return "Ordinary Door (D)";
        case CONN_LOCKED_DOOR: return "Locked Door (L)";
        case CONN_WINDOW:      return "Window (W)";
        case CONN_WALL:        return "Solid Wall (#)";
        case CONN_STAIR:       return "Staircase (S)";
        case CONN_LIFT1:       return "Lift 1 (L1)";
        case CONN_LIFT2:       return "Lift 2 (L2)";
        default:               return "No Direct Connection";
    }
}

bool addInventoryItem(const char* itemName) {
    if (itemName == nullptr || itemName[0] == '\0') return false;
    int count = g_inventoryCount;
    for (int i = 0; i < count && i < MAX_INVENTORY; ++i) {
        if (strEqualsIgnoreCase(g_inventory[i], itemName)) return true;
    }
    if (count >= MAX_INVENTORY) return false;
    safeCopyStr(g_inventory[count], MAX_NAME_LEN, itemName);
    g_inventoryCount = count + 1;
    return true;
}

bool removeInventoryItem(const char* itemName) {
    if (itemName == nullptr) return false;
    int count = g_inventoryCount;
    for (int i = 0; i < count && i < MAX_INVENTORY; ++i) {
        if (strEqualsIgnoreCase(g_inventory[i], itemName)) {
            for (int j = i; j < count - 1; ++j) {
                safeCopyStr(g_inventory[j], MAX_NAME_LEN, g_inventory[j + 1]);
            }
            g_inventoryCount = count - 1;
            g_inventory[count - 1][0] = '\0';
            return true;
        }
    }
    return false;
}

void appendAuditEntry(const char* command, const char* result) {
    if (g_auditCount >= MAX_AUDIT) return;
    int idx = g_auditCount;
    g_auditSteps[idx] = idx + 1;
    safeCopyStr(g_auditCommands[idx], sizeof(g_auditCommands[idx]), command);
    g_auditEnergy[idx] = g_energy;
    g_auditTime[idx] = g_time;
    g_auditScore[idx] = g_score;
    safeCopyStr(g_auditResults[idx], sizeof(g_auditResults[idx]), result);
    g_auditCount += 1;
}
