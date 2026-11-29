#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "physics.h"
#include "switches.h"
#include "util.h"
#include "viewer_iface.h"
#include <iostream>

using namespace std;

const char* SAVE_PATH    = "./out/savegame.txt";
const char* SUMMARY_PATH = "./out/game_summary.txt";

// command IDs for the main switch
const int CMD_BAD     = -1;
const int CMD_START   = 0;
const int CMD_MOVE    = 1;
const int CMD_INSPECT = 2;
const int CMD_COLLECT = 3;
const int CMD_USE     = 4;
const int CMD_UNLOCK  = 5;
const int CMD_MAP     = 6;
const int CMD_STATUS  = 7;
const int CMD_SAVE    = 8;
const int CMD_LOAD    = 9;
const int CMD_HELP    = 10;
const int CMD_QUIT    = 11;

bool validPos(int f, int r) {
    return (f >= 1 && f <= NUM_FLOORS && r >= 1 && r <= ROOMS_PER_FLOOR);
}

bool isDelimiter(char ch) {
    switch (ch) {
        case ' ':
        case '\t':
        case '\r':
        case '\n':
        case '\0':
            return true;
        default:
            return false;
    }
}

void markGoalOnce(bool objectives[NUM_OBJECTIVES], int idx, int& score, int pts) {
    if (!objectives[idx]) {
        objectives[idx] = true;
        if (pts > 0) {
            applyScoreDelta(score, pts);
        }
    }
}

int findInRoom(const char roomSlots[MAX_ENTITIES_PER_ROOM], int count, char sym) {
    int i = 0;
    while (i < count) {
        if (roomSlots[i] == sym) return i;
        i++;
    }
    return -1;
}

void removeFromRoom(char roomSlots[MAX_ENTITIES_PER_ROOM], int& count, int slot) {
    if (slot < 0 || slot >= count) return;

    int i = slot;
    while (i + 1 < count) {
        roomSlots[i] = roomSlots[i + 1];
        i++;
    }
    count--;
    roomSlots[count] = ENT_NONE;
}

void chargeMoveCost(char link, int& energy, int& time) {
    int eCost = COST_MOVE_ORDINARY_ENERGY;
    int tCost = COST_MOVE_ORDINARY_TIME;
    switch (link) {
        case CONN_WINDOW:
            eCost = COST_MOVE_WINDOW_ENERGY;
            tCost = COST_MOVE_WINDOW_TIME;
            break;
        case '1':
        case '2':
            eCost = COST_MOVE_LIFT_ENERGY;
            tCost = COST_MOVE_LIFT_TIME;
            break;
        default:
            break;
    }
    applyResourceDelta(energy, time, eCost, tCost);
}

bool doRescue(
    int reqF,
    int reqR,
    int curF,
    int curR,
    char tool,
    int flagIdx,
    int reward,
    const char* wrongMsg,
    const char* okMsg,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& score
) {
    bool saved = false;
    if (curF != reqF || curR != reqR) {
        cout << "[DENIED] " << wrongMsg << "\n";
    } else if (objectives[flagIdx]) {
        cout << "[DENIED] That rescue objective is already completed.\n";
    } else if (removeItem(inventory, inventoryCount, tool)) {
        markGoalOnce(objectives, flagIdx, score, reward);
        cout << "[RESCUED] " << okMsg << "\n";
        saved = true;
    }
    return saved;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON]) return true;
    if (energy <= 0 || time <= 0) return true;
    return false;
}

bool handleUnlockCabinetCommand(
    const char* code,
    int currentFloor,
    int currentRoom,
    bool objectives[NUM_OBJECTIVES],
    int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount
) {
    bool opened = false;
    if (currentFloor != 5 || currentRoom != 1) {
        cout << "[DENIED] Security Cabinet is located in F5-R1.\n";
    } else if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "[DENIED] Security Cabinet is already unlocked.\n";
    } else if (!verifyCabinetCode(code, objectives)) {
        bool gotClues = objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7];
        if (!gotClues) {
            cout << "[DENIED] Inspect all 3 clue digits (F3-R2, F4-R3, F5-R1) before unlocking.\n";
        } else {
            cout << "[DENIED] Wrong cabinet PIN.\n";
        }
    } else {
        markGoalOnce(objectives, OBJ_CABINET_UNLOCKED, score, SCORE_CABINET_UNLOCK);
        markGoalOnce(objectives, OBJ_TRAIN_KEY, score, SCORE_TRAIN_KEY);

        int safeCount = clampInt(entityCount, 0, MAX_ENTITIES_PER_ROOM);
        int keySlot = findInRoom(roomEntities[4][0], safeCount, ENT_CABINET_TRAIN_KEY);
        if (keySlot >= 0) {
            removeFromRoom(roomEntities[4][0], entityCount, keySlot);
        }

        cout << "[UNLOCKED] Cabinet opened with 427 (+30 pts) and Train Key (^) acquired (+10 pts)!\n";
        opened = true;
    }
    return opened;
}

bool handleUseCommand(
    char itemSymbol,
    int currentFloor,
    int currentRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES]
) {
    bool used = false;
    if (validPos(currentFloor, currentRoom)) {
        if (!hasItem(inventory, inventoryCount, itemSymbol)) {
            cout << "[DENIED] You are not carrying that item.\n";
        } else {
            if (itemSymbol == ENT_FUSE) {
                if (currentFloor != 3 || currentRoom != 4) {
                    cout << "[DENIED] Install the Fuse (*) at the Control Panel in F3-R4.\n";
                } else if (installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
                    cout << "[REPAIRED] Fuse installed in F3-R4 Control Panel! Lift 2 restored (+20 pts).\n";
                    used = true;
                } else {
                    cout << "[DENIED] Fuse is already installed.\n";
                }
            } else if (itemSymbol == ENT_MEDICAL_KIT) {
                used = doRescue(
                    4, 1, currentFloor, currentRoom, ENT_MEDICAL_KIT,
                    OBJ_PASSENGER_RESCUED, SCORE_RESCUE_PASSENGER,
                    "Use the Medical Kit (%) at F4-R1 to rescue the passenger.",
                    "Injured Passenger (!) treated and saved (+100 pts).",
                    inventory, inventoryCount, objectives, score
                );
            } else if (itemSymbol == ENT_CAT_CARRIER) {
                used = doRescue(
                    3, 3, currentFloor, currentRoom, ENT_CAT_CARRIER,
                    OBJ_CAT_SECURED, SCORE_SECURE_CAT,
                    "Use the Cat Carrier (@) in F3-R3 where the cat is stranded.",
                    "Stranded Cat (~) safely secured (+100 pts).",
                    inventory, inventoryCount, objectives, score
                );
            } else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
                bool atPlatform = (currentFloor == 5 && currentRoom == 2);
                bool rescuesDone = objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED];
                if (!atPlatform) {
                    cout << "[DENIED] Use the Train Key (^) at the Boarding Platform (F5-R2).\n";
                } else if (!rescuesDone) {
                    cout << "[DENIED] Rescue BOTH the passenger (!) and the cat (~) before boarding.\n";
                } else if (objectives[OBJ_MISSION_WON]) {
                    cout << "[DENIED] The train has already been prepared and boarded.\n";
                } else if (removeItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY)) {
                    markGoalOnce(objectives, OBJ_TRAIN_PREPARED, score, SCORE_PREPARE_TRAIN);
                    markGoalOnce(objectives, OBJ_MISSION_WON, score, SCORE_MISSION_VICTORY);
                    cout << "[VICTORY] Train prepared and boarded at F5-R2 (+200 pts)!\n";
                    used = true;
                }
            } else {
                cout << "[HINT] That item works automatically while carried (no manual 'use' needed).\n";
            }

            if (used) {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        }
    }
    return used;
}

bool handleCollectCommand(
    char itemSymbol,
    int currentFloor,
    int currentRoom,
    int& energy,
    int& time,
    int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES]
) {
    bool picked = false;
    if (validPos(currentFloor, currentRoom)) {
        char* slots = roomEntities[currentFloor - 1][currentRoom - 1];
        int safeCount = clampInt(entityCount, 0, MAX_ENTITIES_PER_ROOM);
        int pos = findInRoom(slots, safeCount, itemSymbol);

        if (pos < 0) {
            cout << "[DENIED] Nothing matching that symbol is in this room.\n";
        } else if (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN) {
            // instant resource boost
            removeFromRoom(slots, entityCount, pos);
            applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
            if (itemSymbol == ENT_ENERGY_PACK) {
                applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
                cout << "[BOOST] Energy Pack restored +25 Energy.\n";
            } else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
                applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
                cout << "[BOOST] Emergency Toolkit restored +15 Energy.\n";
            } else {
                applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
                cout << "[BOOST] Observation Token added +15 Time.\n";
            }
            picked = true;
        } else if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
            cout << "[HINT] Use 'inspect' to record clue digits in this room.\n";
        } else if (itemSymbol == ENT_CONTROL_PANEL) {
            cout << "[HINT] Control Panel is fixed; use 'use *' here with the Fuse.\n";
        } else if (itemSymbol == ENT_PASSENGER) {
            cout << "[HINT] Treat the injured passenger using 'use %' with a Medical Kit.\n";
        } else if (itemSymbol == ENT_CAT) {
            cout << "[HINT] Secure the stranded cat using 'use @' with the Cat Carrier.\n";
        } else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
            cout << "[HINT] Cabinet is locked; open it via 'unlock <code>' once all 3 clues are found.\n";
        } else {
            // normal bag item
            bool added = addItem(inventory, inventoryCount, itemSymbol);
            if (!added) {
                cout << "[DENIED] Bag is full (max 10 items).\n";
            } else {
                removeFromRoom(slots, entityCount, pos);
                applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

                if (itemSymbol == ENT_MASTER_KEY) {
                    markGoalOnce(objectives, OBJ_MASTER_KEY, score, SCORE_KEY_COLLECT);
                    cout << "[PICKUP] Master Key (<) collected (+10 pts).\n";
                } else if (itemSymbol == ENT_LIFT_PASS) {
                    markGoalOnce(objectives, OBJ_LIFT_PASS, score, SCORE_LIFT_PASS);
                    cout << "[PICKUP] Lift Pass (() collected (+20 pts).\n";
                } else if (itemSymbol == ENT_FUSE) {
                    markGoalOnce(objectives, OBJ_FUSE_COLLECTED, score, 0);
                    cout << "[PICKUP] Fuse (*) added to bag.\n";
                } else if (itemSymbol == ENT_CAT_CARRIER) {
                    markGoalOnce(objectives, OBJ_CAT_CARRIER, score, 0);
                    cout << "[PICKUP] Cat Carrier (@) added to bag.\n";
                } else if (itemSymbol == ENT_EMERGENCY_CARD) {
                    cout << "[PICKUP] Emergency Access Card ($) collected (3 Lift-2 trips).\n";
                } else {
                    const char* label = getEntityName(itemSymbol);
                    cout << "[PICKUP] Added " << label << " to bag.\n";
                }
                picked = true;
            }
        }
    }
    return picked;
}

bool handleInspectCommand(
    int currentFloor,
    int currentRoom,
    int& energy,
    int& time,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount,
    bool objectives[NUM_OBJECTIVES],
    int& score
) {
    bool done = false;
    if (validPos(currentFloor, currentRoom)) {
        renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

        // check if any of the 3 clue digits are in this room
        int safeCount = clampInt(entityCount, 0, MAX_ENTITIES_PER_ROOM);
        const char* slots = roomEntities[currentFloor - 1][currentRoom - 1];
        const char clueSyms[3] = { ENT_CLUE_4, ENT_CLUE_2, ENT_CLUE_7 };
        const int  clueFlags[3] = { OBJ_CLUE_4, OBJ_CLUE_2, OBJ_CLUE_7 };

        int c = 0;
        while (c < 3) {
            if (!objectives[clueFlags[c]] && findInRoom(slots, safeCount, clueSyms[c]) >= 0) {
                markGoalOnce(objectives, clueFlags[c], score, SCORE_CLUE_FOUND);
                cout << "[CLUE] Recorded digit '" << clueSyms[c] << "' (+10 pts).\n";
            }
            c++;
        }

        applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
        done = true;
    }
    return done;
}

bool handleMoveCommand(
    int targetFloor,
    int targetRoom,
    int& currentFloor,
    int& currentRoom,
    int& energy,
    int& time,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    int& emergencyTripsLeft,
    bool lift2Operational
) {
    bool moved = false;
    char link = CONN_NONE;
    bool connected = isDirectlyConnected(
        currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, link
    );

    if (!connected) {
        bool wallF4 = (currentFloor == 4 && targetFloor == 4
            && ((currentRoom == 2 && targetRoom == 3) || (currentRoom == 3 && targetRoom == 2)));
        if (wallF4) {
            cout << "[BLOCKED] A solid wall (#) separates F4-R2 and F4-R3.\n";
        } else {
            cout << "[BLOCKED] No direct path to F" << targetFloor << "-R" << targetRoom << ".\n";
        }
    } else if (!canTraverse(targetFloor, targetRoom, link, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
        if (link == CONN_LOCKED_DOOR) {
            cout << "[LOCKED] Floor 3 door requires the Master Key (<).\n";
        } else if (link == '2') {
            cout << "[LOCKED] Lift 2 requires Fuse (*) + Lift Pass (() or an Emergency Card ($) trip.\n";
        } else {
            cout << "[BLOCKED] Cannot pass through that route.\n";
        }
    } else {
        bool usedCard = (link == '2' && !lift2Operational);
        if (usedCard) {
            emergencyTripsLeft--;
        }

        currentFloor = targetFloor;
        currentRoom = targetRoom;
        chargeMoveCost(link, energy, time);

        switch (link) {
            case '2':
                if (usedCard) {
                    cout << "[LIFT 2 - CARD] Reached Floor " << targetFloor
                         << " (" << emergencyTripsLeft << " emergency trip(s) left).\n";
                } else {
                    cout << "[LIFT 2] Reached Floor " << targetFloor << " via operational lift.\n";
                }
                break;
            case '1':
                cout << "[LIFT 1] Arrived at F" << targetFloor << "-R" << targetRoom << ".\n";
                break;
            case CONN_WINDOW:
                cout << "[WINDOW] Crossed window into F" << targetFloor << "-R" << targetRoom << ".\n";
                break;
            default:
                cout << "[MOVED] Entered F" << targetFloor << "-R" << targetRoom << ".\n";
                break;
        }
        moved = true;
    }

    return moved;
}

// split typed command line into up to 4 separate words
int splitWords(const char* raw, char words[4][MAX_LINE_LEN]) {
    int count = 0;
    int pos = 0;
    while (raw[pos] != '\0' && count < 4) {
        while (raw[pos] != '\0' && isDelimiter(raw[pos])) {
            pos++;
        }
        if (raw[pos] == '\0') break;

        int len = 0;
        while (!isDelimiter(raw[pos])) {
            if (len + 1 < MAX_LINE_LEN) {
                words[count][len] = raw[pos];
                len++;
            }
            pos++;
        }
        words[count][len] = '\0';
        count++;
    }
    return count;
}

bool parsePositiveArg(const char* tok, int& outVal) {
    if (!tok || tok[0] == '\0') return false;

    int val = 0;
    int i = 0;
    while (tok[i] != '\0') {
        if (tok[i] < '0' || tok[i] > '9') return false;
        val = val * 10 + (tok[i] - '0');
        i++;
    }
    if (val <= 0) return false;
    outVal = val;
    return true;
}

int getCommandId(const char* word) {
    if (stringEquals(word, "start"))   return CMD_START;
    if (stringEquals(word, "move"))    return CMD_MOVE;
    if (stringEquals(word, "inspect")) return CMD_INSPECT;
    if (stringEquals(word, "collect")) return CMD_COLLECT;
    if (stringEquals(word, "use"))     return CMD_USE;
    if (stringEquals(word, "unlock"))  return CMD_UNLOCK;
    if (stringEquals(word, "map"))     return CMD_MAP;
    if (stringEquals(word, "status"))  return CMD_STATUS;
    if (stringEquals(word, "save"))    return CMD_SAVE;
    if (stringEquals(word, "load"))    return CMD_LOAD;
    if (stringEquals(word, "help"))    return CMD_HELP;
    if (stringEquals(word, "quit"))    return CMD_QUIT;
    return CMD_BAD;
}

void showHelp() {
    cout << "\nAvailable Commands:\n";
    cout << "  start <F> <R>  : Pick initial room before acting\n";
    cout << "  move <F> <R>   : Travel to an adjacent room or via stairs/lifts\n";
    cout << "  inspect        : Inspect current room and record clues (-1 E, -1 T)\n";
    cout << "  collect <sym>  : Pick up item or use boost in current room (-1 E, -1 T)\n";
    cout << "  use <sym>      : Use carried tool (*, %, @, ^) (-1 E, -1 T)\n";
    cout << "  unlock <code>  : Open F5-R1 cabinet using 3-digit PIN\n";
    cout << "  map | status   : Show building layout or stats & objectives\n";
    cout << "  save | load    : Save or restore ./out/savegame.txt\n";
    cout << "  help | quit    : Show this list or end session\n";
}

void runSimulation(
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    printHeader("THE LAST TRAIN - SIMULATION READY");
    showHelp();
    renderAsciiBuilding(playerFloor, playerRoom);
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);

    bool actionTaken = false;
    bool finished = false;

    do {
        if (checkEndConditions(energy, time, objectives)) {
            finished = true;
            break;
        }

        cout << "\n(F" << playerFloor << "-R" << playerRoom
             << " | E:" << energy << " | T:" << time << " | Pts:" << score << ") >> ";

        char inputBuf[MAX_LINE_LEN];
        if (!cin.getline(inputBuf, MAX_LINE_LEN)) {
            if (cin.eof()) {
                finished = true;
                break;
            }
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "[DENIED] Input line exceeded limit.\n";
            continue;
        }

        trimWhitespace(inputBuf);
        if (inputBuf[0] == '\0') continue;

        char words[4][MAX_LINE_LEN];
        int wordCount = splitWords(inputBuf, words);
        int cmdId = getCommandId(words[0]);

        switch (cmdId) {
            case CMD_START: {
                int sf = 0, sr = 0;
                if (actionTaken) {
                    cout << "[DENIED] Starting room can only be set before taking actions.\n";
                } else if (wordCount != 3 || !parsePositiveArg(words[1], sf) || !parsePositiveArg(words[2], sr)) {
                    cout << "[DENIED] Usage: start <floor 1-5> <room 1-4>\n";
                } else if (!validateStartingRoom(sf, sr, horizontalConn)) {
                    cout << "[DENIED] Invalid starting room coordinates.\n";
                } else {
                    playerFloor = sf;
                    playerRoom = sr;
                    cout << "[START] Starting position set to F" << playerFloor << "-R" << playerRoom << ".\n";
                }
                break;
            }

            case CMD_MOVE: {
                int tf = 0, tr = 0;
                if (wordCount != 3 || !parsePositiveArg(words[1], tf) || !parsePositiveArg(words[2], tr)) {
                    cout << "[DENIED] Usage: move <floor 1-5> <room 1-4>\n";
                } else {
                    bool lift2Ready = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
                    bool moved = handleMoveCommand(
                        tf, tr, playerFloor, playerRoom, energy, time,
                        horizontalConn, inventory, inventoryCount,
                        emergencyTripsLeft, lift2Ready
                    );
                    if (moved) actionTaken = true;
                }
                break;
            }

            case CMD_INSPECT: {
                if (wordCount != 1) {
                    cout << "[DENIED] Usage: inspect\n";
                } else {
                    bool ok = handleInspectCommand(
                        playerFloor, playerRoom, energy, time,
                        roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                        objectives, score
                    );
                    if (ok) actionTaken = true;
                }
                break;
            }

            case CMD_COLLECT: {
                if (wordCount != 2 || words[1][1] != '\0') {
                    cout << "[DENIED] Usage: collect <single-character-symbol>\n";
                } else {
                    bool ok = handleCollectCommand(
                        words[1][0], playerFloor, playerRoom, energy, time, score,
                        roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                        inventory, inventoryCount, objectives
                    );
                    if (ok) {
                        // emergency card grants 3 lift 2 trips
                        if (words[1][0] == ENT_EMERGENCY_CARD) {
                            emergencyTripsLeft = 3;
                        }
                        actionTaken = true;
                    }
                }
                break;
            }

            case CMD_USE: {
                if (wordCount != 2 || words[1][1] != '\0') {
                    cout << "[DENIED] Usage: use <single-character-symbol>\n";
                } else {
                    bool ok = handleUseCommand(
                        words[1][0], playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, objectives
                    );
                    if (ok) {
                        // remove passenger or cat from the room once rescued
                        char rescued = ENT_NONE;
                        if (words[1][0] == ENT_MEDICAL_KIT) rescued = ENT_PASSENGER;
                        else if (words[1][0] == ENT_CAT_CARRIER) rescued = ENT_CAT;

                        if (rescued != ENT_NONE) {
                            char* roomSlots = roomEntities[playerFloor - 1][playerRoom - 1];
                            int& roomCnt = entityCounts[playerFloor - 1][playerRoom - 1];
                            int slot = findInRoom(roomSlots, roomCnt, rescued);
                            if (slot >= 0) removeFromRoom(roomSlots, roomCnt, slot);
                        }
                        actionTaken = true;
                    }
                }
                break;
            }

            case CMD_UNLOCK: {
                if (wordCount != 2) {
                    cout << "[DENIED] Usage: unlock <3-digit-code>\n";
                } else if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
                    cout << "[DENIED] Bag is full; cannot hold the Train Key.\n";
                } else {
                    bool ok = handleUnlockCabinetCommand(
                        words[1], playerFloor, playerRoom, objectives, score,
                        roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]
                    );
                    if (ok) {
                        addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
                        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                        actionTaken = true;
                    }
                }
                break;
            }

            case CMD_MAP:
                if (wordCount != 1) {
                    cout << "[DENIED] Usage: map\n";
                } else {
                    renderAsciiBuilding(playerFloor, playerRoom);
                }
                break;

            case CMD_STATUS:
                if (wordCount != 1) {
                    cout << "[DENIED] Usage: status\n";
                } else {
                    renderDashboard(
                        playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft
                    );
                    renderObjectivesChecklist(objectives);
                }
                break;

            case CMD_SAVE:
                if (wordCount != 1) {
                    cout << "[DENIED] Usage: save\n";
                } else if (saveGameStateToFile(
                    SAVE_PATH, playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                    roomEntities, entityCounts
                )) {
                    cout << "[SAVED] Game snapshot saved to ./out/savegame.txt\n";
                } else {
                    cout << "[ERROR] Could not write ./out/savegame.txt\n";
                }
                break;

            case CMD_LOAD:
                if (wordCount != 1) {
                    cout << "[DENIED] Usage: load\n";
                } else if (loadGameStateFromFile(
                    SAVE_PATH, playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                    roomEntities, entityCounts
                )) {
                    actionTaken = true;
                    cout << "[LOADED] Restored snapshot from ./out/savegame.txt\n";
                    renderDashboard(
                        playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft
                    );
                } else {
                    cout << "[ERROR] Failed to read valid save from ./out/savegame.txt\n";
                }
                break;

            case CMD_HELP:
                showHelp();
                break;

            case CMD_QUIT:
                cout << "[EXIT] Ending simulation at player request.\n";
                finished = true;
                break;

            default:
                cout << "[UNKNOWN] Unrecognized command. Type 'help' to see valid options.\n";
                break;
        }
    } while (!finished);

    bool won = objectives[OBJ_MISSION_WON];
    if (won) {
        printHeader("MISSION VICTORY - THE LAST TRAIN DEPARTED");
    } else if (energy <= 0 || time <= 0) {
        objectives[OBJ_MISSION_FAILED] = true;
        printHeader("MISSION FAILED - OUT OF ENERGY OR TIME");
    }

    renderObjectivesChecklist(objectives);
    writeGameSummaryReport(SUMMARY_PATH, score, energy, time, objectives, won);
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
    cout << "[SUMMARY] Final report written to ./out/game_summary.txt\n";
}
