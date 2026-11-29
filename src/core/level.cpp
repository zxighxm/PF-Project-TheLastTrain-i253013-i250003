#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>

using namespace std;

const int MAX_MAP_LINES = 32;

int getStrLen(const char* s) {
    int n = 0;
    while (s[n] != '\0') {
        n++;
    }
    return n;
}

bool isValidObject(char ch) {
    switch (ch) {
        case ENT_MASTER_KEY:
        case ENT_ENERGY_PACK:
        case ENT_EMERGENCY_TOOLKIT:
        case ENT_CLUE_4:
        case ENT_FUSE:
        case ENT_CAT:
        case ENT_CONTROL_PANEL:
        case ENT_LIFT_PASS:
        case ENT_PASSENGER:
        case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD:
        case ENT_CLUE_2:
        case ENT_CLUE_7:
        case ENT_CABINET_TRAIN_KEY:
        case ENT_CAT_CARRIER:
        case ENT_OBSERVATION_TOKEN:
            return true;
        default:
            return false;
    }
}

// convert text digits like "100" into int without stoi/atoi
bool readPositiveNum(const char* str, int& outNum) {
    if (!str || str[0] == '\0') return false;

    int val = 0;
    int i = 0;
    while (str[i] != '\0') {
        if (str[i] < '0' || str[i] > '9') {
            return false;
        }
        val = val * 10 + (str[i] - '0');
        i++;
    }
    outNum = val;
    return true;
}

// find the 5 '+' positions on the top border line of building.txt
bool findBorderCols(const char* line, int cols[ROOMS_PER_FLOOR + 1]) {
    int found = 0;
    int i = 0;
    while (line[i] != '\0' && found <= ROOMS_PER_FLOOR) {
        if (line[i] == '+') {
            cols[found] = i;
            found++;
        }
        i++;
    }
    return (found == ROOMS_PER_FLOOR + 1);
}

// map horizontal connector char ('1' from L1 lobby becomes a normal door crossing)
char cleanDivider(char c) {
    switch (c) {
        case CONN_DOOR:        return CONN_DOOR;
        case CONN_WINDOW:      return CONN_WINDOW;
        case CONN_LOCKED_DOOR: return CONN_LOCKED_DOOR;
        case CONN_SOLID_WALL:  return CONN_SOLID_WALL;
        case '1':              return CONN_DOOR;
        default:               return CONN_NONE;
    }
}

int getRoomFromCol(int col, const int cols[ROOMS_PER_FLOOR + 1]) {
    int r = 0;
    while (r < ROOMS_PER_FLOOR) {
        if (col > cols[r] && col < cols[r + 1]) {
            return r;
        }
        r++;
    }
    return -1;
}

int readFloorNumber(const char* line, int len, int leftWall) {
    int digitPos = leftWall + 3;
    if (digitPos >= len || line[leftWall] != '|' || line[leftWall + 2] != 'F') {
        return -1;
    }
    switch (line[digitPos]) {
        case '1': return 0;
        case '2': return 1;
        case '3': return 2;
        case '4': return 3;
        case '5': return 4;
        default:  return -1;
    }
}

void parseObjectsRow(
    const char* line,
    int len,
    const int cols[ROOMS_PER_FLOOR + 1],
    char floorRooms[ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int floorCounts[ROOMS_PER_FLOOR]
) {
    int limit = cols[ROOMS_PER_FLOOR];
    if (len < limit) limit = len;

    int col = cols[0] + 1;
    while (col < limit) {
        char sym = line[col];
        int rm = getRoomFromCol(col, cols);
        if (rm >= 0 && isValidObject(sym) && floorCounts[rm] < MAX_ENTITIES_PER_ROOM) {
            floorRooms[rm][floorCounts[rm]] = sym;
            floorCounts[rm]++;
        }
        col++;
    }
}

bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    // reset map arrays using one flat loop over all 20 rooms
    int cell = 0;
    while (cell < TOTAL_ROOMS) {
        int fl = cell / ROOMS_PER_FLOOR;
        int rm = cell % ROOMS_PER_FLOOR;
        entityCounts[fl][rm] = 0;
        if (rm < ROOMS_PER_FLOOR - 1) {
            horizontalConn[fl][rm] = CONN_NONE;
        }
        int s = 0;
        while (s < MAX_ENTITIES_PER_ROOM) {
            roomEntities[fl][rm][s] = ENT_NONE;
            s++;
        }
        cell++;
    }

    if (!filename) return false;

    ifstream fin;
    fin.open(filename);
    if (!fin) return false;

    // phase 1: buffer the lines of building.txt into memory
    char lines[MAX_MAP_LINES][MAX_LINE_LEN];
    int totalLines = 0;
    while (totalLines < MAX_MAP_LINES && fin.getline(lines[totalLines], MAX_LINE_LEN)) {
        totalLines++;
    }
    fin.close();

    // phase 2: find border '+' columns then parse each floor and its objects row
    int cols[ROOMS_PER_FLOOR + 1];
    int borderRow = -1;
    int row = 0;
    while (row < totalLines) {
        if (findBorderCols(lines[row], cols)) {
            borderRow = row;
            break;
        }
        row++;
    }

    if (borderRow == -1) return false;

    int parsedFloors = 0;
    int rIdx = borderRow + 1;
    while (rIdx < totalLines && parsedFloors < NUM_FLOORS) {
        int len = getStrLen(lines[rIdx]);
        int fIdx = readFloorNumber(lines[rIdx], len, cols[0]);
        if (fIdx >= 0) {
            // read the 3 horizontal partitions between rooms
            int d = 0;
            while (d < ROOMS_PER_FLOOR - 1) {
                int colPos = cols[d + 1];
                if (colPos < len) {
                    horizontalConn[fIdx][d] = cleanDivider(lines[rIdx][colPos]);
                }
                d++;
            }

            // objects are on the very next line under the floor header
            if (rIdx + 1 < totalLines) {
                int objLen = getStrLen(lines[rIdx + 1]);
                parseObjectsRow(lines[rIdx + 1], objLen, cols, roomEntities[fIdx], entityCounts[fIdx]);
            }
            parsedFloors++;
            rIdx += 2;
        } else {
            rIdx++;
        }
    }

    // pdf says F1-R4 has 2 energy packs, but building.txt only draws one ')'
    int packs = 0;
    int p = 0;
    while (p < entityCounts[0][3]) {
        if (roomEntities[0][3][p] == ENT_ENERGY_PACK) packs++;
        p++;
    }
    if (packs == 1 && entityCounts[0][3] < MAX_ENTITIES_PER_ROOM) {
        roomEntities[0][3][entityCounts[0][3]] = ENT_ENERGY_PACK;
        entityCounts[0][3]++;
    }

    return (parsedFloors == NUM_FLOORS);
}

int findFlagIndex(const char* key) {
    if (stringEquals(key, "PASSENGER_RESCUED:"))   return OBJ_PASSENGER_RESCUED;
    if (stringEquals(key, "CAT_RESCUED:"))         return OBJ_CAT_SECURED;
    if (stringEquals(key, "CABINET_UNLOCKED:"))    return OBJ_CABINET_UNLOCKED;
    if (stringEquals(key, "TRAIN_KEY_COLLECTED:")) return OBJ_TRAIN_KEY;
    if (stringEquals(key, "FUSE_INSTALLED:"))      return OBJ_FUSE_INSTALLED;
    if (stringEquals(key, "LIFT_PASS_COLLECTED:")) return OBJ_LIFT_PASS;
    if (stringEquals(key, "TRAIN_PREPARED:"))      return OBJ_TRAIN_PREPARED;
    return -1;
}

bool loadInitialState(
    const char* filename,
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft
) {
    if (!filename) return false;

    ifstream fin;
    fin.open(filename);
    if (!fin) return false;

    int i = 0;
    while (i < NUM_OBJECTIVES) {
        objectives[i] = false;
        i++;
    }
    int k = 0;
    while (k < MAX_INVENTORY_CAPACITY) {
        inventory[k] = '\0';
        k++;
    }

    inventoryCount = 0;
    emergencyTripsLeft = 0;
    playerRoom = 1;
    playerFloor = 1;
    score = INITIAL_SCORE;
    time = INITIAL_TIME;
    energy = INITIAL_ENERGY;

    char key[MAX_LINE_LEN];
    char val[MAX_LINE_LEN];
    while (fin >> key >> val) {
        int flagIdx = findFlagIndex(key);
        if (flagIdx >= 0) {
            bool isYes = stringEquals(val, "YES");
            objectives[flagIdx] = isYes;
            if (flagIdx == OBJ_FUSE_INSTALLED) {
                objectives[OBJ_LIFT2_ACTIVE] = isYes;
            }
            continue;
        }

        int num = 0;
        if (readPositiveNum(val, num)) {
            if (stringEquals(key, "INITIAL_ENERGY:")) {
                energy = clampInt(num, 0, MAX_ENERGY);
            } else if (stringEquals(key, "INITIAL_TIME:")) {
                time = clampInt(num, 0, MAX_TIME);
            } else if (stringEquals(key, "INITIAL_SCORE:")) {
                score = num;
            }
        }
    }

    fin.close();
    return true;
}

bool validateStartingRoom(
    int startFloor,
    int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]
) {
    if (startFloor < 1 || startFloor > NUM_FLOORS) return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR) return false;

    // make sure the room has at least one valid exit
    int exits = 0;
    int cell = 0;
    while (cell < TOTAL_ROOMS) {
        int f = (cell / ROOMS_PER_FLOOR) + 1;
        int r = (cell % ROOMS_PER_FLOOR) + 1;
        char link = CONN_NONE;
        if (isDirectlyConnected(startFloor, startRoom, f, r, horizontalConn, link)) {
            exits++;
        }
        cell++;
    }
    return (exits > 0);
}

const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:        return "Master Key";
        case ENT_ENERGY_PACK:       return "Energy Pack (+25 Energy)";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit (+15 Energy)";
        case ENT_CLUE_4:            return "Clue Digit 4";
        case ENT_FUSE:              return "Fuse";
        case ENT_CAT:               return "Stranded Cat";
        case ENT_CONTROL_PANEL:     return "Control Panel Terminal";
        case ENT_LIFT_PASS:         return "Lift Pass";
        case ENT_PASSENGER:         return "Injured Passenger";
        case ENT_MEDICAL_KIT:       return "Medical Kit";
        case ENT_EMERGENCY_CARD:    return "Emergency Access Card";
        case ENT_CLUE_2:            return "Clue Digit 2";
        case ENT_CLUE_7:            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: return "Security Cabinet / Train Key";
        case ENT_CAT_CARRIER:       return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token (+15 Time)";
        default:                    return "Unknown Object";
    }
}
