#include "physics.h"
#include "switches.h"
#include "util.h"

bool checkBounds(int f, int r) {
    return (f >= 1 && f <= NUM_FLOORS && r >= 1 && r <= ROOMS_PER_FLOOR);
}

// staircases S1 (F1-F2), S2 (F2-F3), S3 (F4-F5) -- no stairs between F3 and F4
bool hasStairs(int f1, int f2) {
    int low = f1;
    int high = f2;
    if (low > high) {
        int temp = low;
        low = high;
        high = temp;
    }

    switch (low) {
        case 1: return (high == 2);
        case 2: return (high == 3);
        case 4: return (high == 5);
        default: return false;
    }
}

bool isLift2Stop(int f) {
    switch (f) {
        case 2:
        case 4:
        case 5:
            return true;
        default:
            return false;
    }
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    int limit = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);
    int found = -1;
    int i = 0;
    while (i < limit) {
        if (inventory[i] == itemSymbol) {
            found = i;
            break;
        }
        i++;
    }

    if (found < 0) return false;

    // shift items left so there is no gap in the bag
    int k = found;
    while (k + 1 < limit) {
        inventory[k] = inventory[k + 1];
        k++;
    }
    inventory[limit - 1] = '\0';
    inventoryCount = limit - 1;
    return true;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    bool added = false;
    if (inventoryCount >= 0 && inventoryCount < MAX_INVENTORY_CAPACITY) {
        inventory[inventoryCount] = itemSymbol;
        inventoryCount++;
        added = true;
    }
    return added;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    int limit = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);
    bool found = false;
    int i = 0;
    while (i < limit) {
        if (inventory[i] == itemSymbol) {
            found = true;
            break;
        }
        i++;
    }
    return found;
}

void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;
    if (score < 0) {
        score = 0;
    }
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    time += deltaTime;
    if (time < 0) time = 0;
    else if (time > MAX_TIME) time = MAX_TIME;

    energy += deltaEnergy;
    if (energy < 0) energy = 0;
    else if (energy > MAX_ENERGY) energy = MAX_ENERGY;
}

bool canTraverse(
    int targetFloor,
    int targetRoom,
    char connType,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    int emergencyTripsLeft,
    bool lift2Operational
) {
    bool ok = false;
    if (checkBounds(targetFloor, targetRoom)) {
        if (connType == CONN_LOCKED_DOOR) {
            ok = unlockFloor3Door(inventory, inventoryCount);
        } else if (connType == '2') {
            ok = (lift2Operational || emergencyTripsLeft > 0);
        } else if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == '1') {
            ok = true;
        }
    }
    return ok;
}

bool isDirectlyConnected(
    int fromF,
    int fromR,
    int toF,
    int toR,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outConnType
) {
    outConnType = CONN_NONE;
    bool linked = false;

    if (checkBounds(fromF, fromR) && checkBounds(toF, toR)) {
        if (fromF != toF) {
            // vertical travel depends on which column the room is in
            switch (fromR) {
                case 1:
                    if (toR == 1 && hasStairs(fromF, toF)) {
                        outConnType = CONN_DOOR;
                        linked = true;
                    }
                    break;
                case 2:
                case 3:
                    if ((toR == 2 || toR == 3) && canUseLift1(fromF, toF)) {
                        outConnType = '1';
                        linked = true;
                    }
                    break;
                case 4:
                    if (toR == 4 && isLift2Stop(fromF) && isLift2Stop(toF)) {
                        outConnType = '2';
                        linked = true;
                    }
                    break;
                default:
                    break;
            }
        } else {
            // same floor horizontal travel
            int step = toR - fromR;
            if (step == 1 || step == -1) {
                int col = fromR - 1;
                if (step < 0) col = toR - 1;
                char wall = horizontalConn[fromF - 1][col];
                if (wall != CONN_NONE && wall != CONN_SOLID_WALL) {
                    outConnType = wall;
                    linked = true;
                }
            }
        }
    }
    return linked;
}
