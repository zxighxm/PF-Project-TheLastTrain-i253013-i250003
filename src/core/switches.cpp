#include "switches.h"
#include "physics.h"

// lift 2 only stops on floors 2, 4 and 5 (skips floor 3)
bool isLift2Floor(int floorNum) {
    switch (floorNum) {
        case 2:
        case 4:
        case 5:
            return true;
        default:
            return false;
    }
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    bool valid = false;
    if (enteredCode) {
        // player must find all 3 clues first
        int needed[3] = { OBJ_CLUE_4, OBJ_CLUE_2, OBJ_CLUE_7 };
        bool gotAllClues = true;
        int idx = 0;
        while (idx < 3) {
            if (!objectives[needed[idx]]) {
                gotAllClues = false;
                break;
            }
            idx++;
        }

        if (gotAllClues) {
            const char pin[4] = { '4', '2', '7', '\0' };
            int i = 0;
            while (pin[i] != '\0' && enteredCode[i] == pin[i]) {
                i++;
            }
            if (pin[i] == '\0' && enteredCode[i] == '\0') {
                valid = true;
            }
        }
    }
    return valid;
}

bool installFuseControlPanel(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& score
) {
    bool done = false;
    if (!objectives[OBJ_FUSE_INSTALLED]) {
        // removeItem returns false if the fuse is not in the bag
        if (removeItem(inventory, inventoryCount, ENT_FUSE)) {
            objectives[OBJ_LIFT2_ACTIVE] = true;
            applyScoreDelta(score, SCORE_INSTALL_FUSE);
            objectives[OBJ_FUSE_INSTALLED] = true;
            done = true;
        }
    }
    return done;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    bool hasKey = false;
    if (inventoryCount > 0) {
        hasKey = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }
    return hasKey;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    bool canRide = false;
    bool powered = lift2Operational || (emergencyTripsLeft > 0);
    if (powered && fromFloor != toFloor) {
        if (isLift2Floor(fromFloor) && isLift2Floor(toFloor)) {
            canRide = true;
        }
    }
    return canRide;
}

bool canUseLift1(int fromFloor, int toFloor) {
    switch (fromFloor) {
        case 1: return (toFloor == 2);
        case 2: return (toFloor == 1);
        default: return false;
    }
}
