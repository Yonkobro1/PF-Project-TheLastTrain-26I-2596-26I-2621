#ifndef PHYSICS_H
#define PHYSICS_H

#include "state.h"

void applyResourceDelta(int* energy, int* timeLeft, int deltaEnergy, int deltaTime);
void checkTerminationResources();
bool canTraverseConnection(int targetFloor, int targetRoom,
                           int* outConnType, bool* outUsesEmergencyTrip,
                           char* outReason, int reasonSize);
bool executeMoveTransition(int targetFloor, int targetRoom,
                           char* outMsg, int msgSize);

#endif
