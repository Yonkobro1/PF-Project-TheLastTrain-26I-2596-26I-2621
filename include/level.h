#ifndef LEVEL_H
#define LEVEL_H

#include "state.h"

void initBuildingMap();
void freeBuildingMap();
bool loadBuildingMap(const char* filePath);

bool validateStartingRoom(int floor, int room);
bool validateBuildingReachability(int startFloor, int startRoom);
int getConnection(int f1, int r1, int f2, int r2);
bool roomContainsEntity(int floor, int room, char symbol);

#endif
