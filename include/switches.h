#ifndef SWITCHES_H
#define SWITCHES_H

#include "state.h"

bool areAllCoreObjectivesComplete();
bool performRoomInspection(char* outMsg, int msgSize);
bool performItemCollection(const char* itemArg, char* outMsg, int msgSize);
bool performItemOrPuzzleUse(const char* arg1, const char* arg2, char* outMsg, int msgSize);

#endif
