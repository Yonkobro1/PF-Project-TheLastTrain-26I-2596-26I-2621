#ifndef LOGGER_H
#define LOGGER_H

#include "state.h"

void initDefaultGameState();
bool loadInitialStateFromFile(const char* filePath);
bool saveGameStateToFile(const char* filePath);
bool loadGameStateFromFile(const char* filePath);
bool writeGameSummaryReport(const char* filePath);

#endif
