#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "state.h"

bool handleMoveCommand(const char* arg);
bool handleInspectCommand();
bool handleCollectCommand(const char* arg);
bool handleUseCommand(const char* arg1, const char* arg2);

bool processCommandLine(const char* rawLine, const char* savePath);
void runSimulationLoop(const char* savePath, const char* summaryPath);

#endif
