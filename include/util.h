#ifndef UTIL_H
#define UTIL_H

#include "state.h"

bool isSpaceChar(char ch);
bool isDigitChar(char ch);
char toUpperChar(char ch);

int strLength(const char* str);
bool strEquals(const char* a, const char* b);
bool strStartsWith(const char* str, const char* prefix);
bool containsChar(const char* str, char ch);
int findCharIndex(const char* str, char ch);
int findSubstrIndex(const char* haystack, int startIdx, const char* needle);

void safeCopyStr(char* dest, int destSize, const char* src);
void appendStr(char* dest, int destSize, const char* src);
void appendInt(char* dest, int destSize, int value);
void buildRoomTag(char* dest, int destSize, int floor, int room);
void trimSpaces(char* str);
void toUpperStr(char* str);
bool strEqualsIgnoreCase(const char* a, const char* b);

bool parseRoomId(const char* token, int* outFloor, int* outRoom);
bool parseStrictInt(const char* token, int* outValue);
bool isValidRoomCoords(int floor, int room);
int roomToIndex(int floor, int room);
void indexToRoom(int index, int* outFloor, int* outRoom);
int clampInt(int value, int minVal, int maxVal);
const char* connectionTypeName(int type);

bool addInventoryItem(const char* itemName);
bool removeInventoryItem(const char* itemName);
void appendAuditEntry(const char* command, const char* result);

#endif
