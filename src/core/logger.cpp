#include "logger.h"
#include "util.h"
#include <fstream>

using namespace std;

const char* SAVE_TAG = "LAST_TRAIN_SAVE";

const char* getReportText(int idx) {
    switch (idx) {
        case 0:  return "Master Key (<) collected in F1-R2 (+10)";
        case 1:  return "Clue Digit 4 logged in F3-R2 (+10)";
        case 2:  return "Clue Digit 2 logged in F4-R3 (+10)";
        case 3:  return "Clue Digit 7 logged in F5-R1 (+10)";
        case 4:  return "Security Cabinet unlocked with 427 (+30)";
        case 5:  return "Train Key (^) obtained from cabinet (+10)";
        case 6:  return "Fuse (*) picked up in F3-R2";
        case 7:  return "Fuse installed in Control Panel at F3-R4 (+20)";
        case 8:  return "Lift Pass (() collected in F3-R4 (+20)";
        case 9:  return "Lift 2 restored to full operation";
        case 10: return "Injured Passenger (!) rescued in F4-R1 (+100)";
        case 11: return "Cat Carrier (@) picked up in F5-R3";
        case 12: return "Stranded Cat (~) secured in F3-R3 (+100)";
        case 13: return "Train prepared and boarded at F5-R2 (+100)";
        case 14: return "Mission Victory Bonus awarded (+100)";
        default: return "Unknown Milestone";
    }
}

bool saveGameStateToFile(
    const char* filename,
    int playerFloor,
    int playerRoom,
    int energy,
    int time,
    int score,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    const bool objectives[NUM_OBJECTIVES],
    int emergencyTripsLeft,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    if (!filename) return false;

    ofstream out;
    out.open(filename);
    if (!out) return false;

    out << SAVE_TAG << "\n";
    out << "POS " << playerFloor << " " << playerRoom << "\n";
    out << "STATS " << energy << " " << time << " " << score << " " << emergencyTripsLeft << "\n";

    // save characters as ascii numbers so special symbols never break reading
    int bagSize = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);
    out << "BAG " << bagSize;
    int i = 0;
    while (i < bagSize) {
        int code = inventory[i];
        out << " " << code;
        i++;
    }
    out << "\n";

    // save all 16 objective flags as a 16-char 0/1 string
    char bits[NUM_OBJECTIVES + 1];
    int j = 0;
    while (j < NUM_OBJECTIVES) {
        bits[j] = '0';
        if (objectives[j]) {
            bits[j] = '1';
        }
        j++;
    }
    bits[NUM_OBJECTIVES] = '\0';
    out << "FLAGS " << bits << "\n";

    // flat loop over all 20 rooms
    int cell = 0;
    while (cell < TOTAL_ROOMS) {
        int fl = cell / ROOMS_PER_FLOOR;
        int rm = cell % ROOMS_PER_FLOOR;
        int cnt = clampInt(entityCounts[fl][rm], 0, MAX_ENTITIES_PER_ROOM);
        out << "ROOM " << fl << " " << rm << " " << cnt;
        int e = 0;
        while (e < cnt) {
            int symCode = roomEntities[fl][rm][e];
            out << " " << symCode;
            e++;
        }
        out << "\n";
        cell++;
    }

    out.close();
    return out.good();
}

bool readBagLine(ifstream& in, char tempBag[MAX_INVENTORY_CAPACITY], int& outCount) {
    char tag[MAX_NAME_LEN];
    int count = 0;
    if (!(in >> tag >> count)) return false;
    if (!stringEquals(tag, "BAG")) return false;
    if (count < 0 || count > MAX_INVENTORY_CAPACITY) return false;

    int i = 0;
    while (i < MAX_INVENTORY_CAPACITY) {
        tempBag[i] = '\0';
        i++;
    }

    int k = 0;
    while (k < count) {
        int code = 0;
        if (!(in >> code) || code < 32 || code > 126) {
            return false;
        }
        tempBag[k] = code;
        k++;
    }
    outCount = count;
    return true;
}

bool readFlagsLine(ifstream& in, bool tempFlags[NUM_OBJECTIVES]) {
    char tag[MAX_NAME_LEN];
    char bits[MAX_NAME_LEN];
    if (!(in >> tag >> bits)) return false;
    if (!stringEquals(tag, "FLAGS")) return false;

    int i = 0;
    while (i < NUM_OBJECTIVES) {
        if (bits[i] == '0') {
            tempFlags[i] = false;
        } else if (bits[i] == '1') {
            tempFlags[i] = true;
        } else {
            return false;
        }
        i++;
    }
    return (bits[NUM_OBJECTIVES] == '\0');
}

bool readRoomLines(
    ifstream& in,
    char tempRooms[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int tempCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    int cell = 0;
    while (cell < TOTAL_ROOMS) {
        int fl = cell / ROOMS_PER_FLOOR;
        int rm = cell % ROOMS_PER_FLOOR;
        char tag[MAX_NAME_LEN];
        int fIn = -1, rIn = -1, cnt = -1;

        if (!(in >> tag >> fIn >> rIn >> cnt)) return false;
        if (!stringEquals(tag, "ROOM") || fIn != fl || rIn != rm) return false;
        if (cnt < 0 || cnt > MAX_ENTITIES_PER_ROOM) return false;

        tempCounts[fl][rm] = cnt;
        int s = 0;
        while (s < MAX_ENTITIES_PER_ROOM) {
            tempRooms[fl][rm][s] = ENT_NONE;
            s++;
        }

        int e = 0;
        while (e < cnt) {
            int code = 0;
            if (!(in >> code) || code < 32 || code > 126) {
                return false;
            }
            tempRooms[fl][rm][e] = code;
            e++;
        }
        cell++;
    }
    return true;
}

bool loadGameStateFromFile(
    const char* filename,
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    if (!filename) return false;

    ifstream in;
    in.open(filename);
    if (!in) return false;

    // load into temp variables first so a broken save file doesnt corrupt the game
    char header[MAX_LINE_LEN];
    char posTag[MAX_NAME_LEN];
    char statsTag[MAX_NAME_LEN];
    int fVal = 0, rVal = 0, eVal = 0, tVal = 0, sVal = 0, tripVal = 0;

    if (!(in >> header >> posTag >> fVal >> rVal >> statsTag >> eVal >> tVal >> sVal >> tripVal)) {
        in.close();
        return false;
    }

    if (!stringEquals(header, SAVE_TAG) || !stringEquals(posTag, "POS") || !stringEquals(statsTag, "STATS")) {
        in.close();
        return false;
    }
    if (fVal < 1 || fVal > NUM_FLOORS || rVal < 1 || rVal > ROOMS_PER_FLOOR || sVal < 0 || tripVal < 0 || tripVal > 3) {
        in.close();
        return false;
    }

    char tempBag[MAX_INVENTORY_CAPACITY];
    int tempBagCount = 0;
    bool tempFlags[NUM_OBJECTIVES];
    char tempRooms[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tempCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    bool ok = readBagLine(in, tempBag, tempBagCount)
        && readFlagsLine(in, tempFlags)
        && readRoomLines(in, tempRooms, tempCounts);
    in.close();

    if (!ok) {
        return false;
    }

    // commit loaded state
    time = clampInt(tVal, 0, MAX_TIME);
    energy = clampInt(eVal, 0, MAX_ENERGY);
    score = sVal;
    emergencyTripsLeft = tripVal;
    playerRoom = rVal;
    playerFloor = fVal;
    inventoryCount = tempBagCount;

    int i = 0;
    while (i < MAX_INVENTORY_CAPACITY) {
        inventory[i] = tempBag[i];
        i++;
    }
    int j = 0;
    while (j < NUM_OBJECTIVES) {
        objectives[j] = tempFlags[j];
        j++;
    }
    int cell = 0;
    while (cell < TOTAL_ROOMS) {
        int fl = cell / ROOMS_PER_FLOOR;
        int rm = cell % ROOMS_PER_FLOOR;
        entityCounts[fl][rm] = tempCounts[fl][rm];
        int s = 0;
        while (s < MAX_ENTITIES_PER_ROOM) {
            roomEntities[fl][rm][s] = tempRooms[fl][rm][s];
            s++;
        }
        cell++;
    }

    return true;
}

void writeGameSummaryReport(
    const char* filename,
    int score,
    int remainingEnergy,
    int remainingTime,
    const bool objectives[NUM_OBJECTIVES],
    bool victory
) {
    if (!filename) return;

    ofstream report;
    report.open(filename);
    if (!report) return;

    int doneCount = 0;
    int idx = 0;
    while (idx < 15) {
        if (objectives[idx]) doneCount++;
        idx++;
    }

    report << "================================================\n";
    report << "         THE LAST TRAIN - RUN SUMMARY           \n";
    report << "================================================\n";
    if (victory) {
        report << "OUTCOME        : VICTORY (TRAIN BOARDED)\n";
    } else {
        report << "OUTCOME        : INCOMPLETE / DEFEAT\n";
    }
    report << "FINAL SCORE    : " << score << " / 520\n";
    report << "ENERGY LEFT    : " << remainingEnergy << " / " << MAX_ENERGY << "\n";
    report << "TIME LEFT      : " << remainingTime << " / " << MAX_TIME << "\n";
    report << "MILESTONES DONE: " << doneCount << " / 15\n";
    report << "------------------------------------------------\n";

    int item = 0;
    while (item < 15) {
        const char* box = "[ ] ";
        if (objectives[item]) {
            box = "[X] ";
        }
        report << (item + 1) << ". " << box << getReportText(item) << "\n";
        item++;
    }

    report << "================================================\n";
    report.close();
}
