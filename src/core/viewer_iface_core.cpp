#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>

using namespace std;

const char* getGoalText(int idx) {
    switch (idx) {
        case 0:  return "Collect Master Key (<) in F1-R2 (+10)";
        case 1:  return "Discover Clue Digit 4 in F3-R2 (+10)";
        case 2:  return "Discover Clue Digit 2 in F4-R3 (+10)";
        case 3:  return "Discover Clue Digit 7 in F5-R1 (+10)";
        case 4:  return "Unlock Security Cabinet in F5-R1 using 427 (+30)";
        case 5:  return "Acquire Train Key (^) in F5-R1 (+10)";
        case 6:  return "Pick up Fuse (*) in F3-R2";
        case 7:  return "Install Fuse in Control Panel (;) at F3-R4 (+20)";
        case 8:  return "Collect Lift Pass (() in F3-R4 (+20)";
        case 9:  return "Restore Lift 2 to Normal Operation";
        case 10: return "Rescue Injured Passenger (!) in F4-R1 (+100)";
        case 11: return "Collect Cat Carrier (@) in F5-R3";
        case 12: return "Rescue Stranded Cat (~) in F3-R3 (+100)";
        case 13: return "Prepare and Board Train at F5-R2 (+100)";
        case 14: return "Complete Mission Victory Bonus (+100)";
        default: return "Unknown Goal";
    }
}

const char* getRoomName(int floor, int room) {
    switch (floor) {
        case 1:
            switch (room) {
                case 1: return "Entrance Lobby";
                case 2: return "Security Desk";
                case 3: return "Ground Lift 1 Hall";
                case 4: return "Supply Storage";
                default: return "Unknown";
            }
        case 2:
            switch (room) {
                case 1: return "Floor 2 Stairwell";
                case 2: return "West Corridor";
                case 3: return "Upper Lift 1 Hall";
                case 4: return "Floor 2 Lift 2 Bay";
                default: return "Unknown";
            }
        case 3:
            switch (room) {
                case 1: return "Floor 3 Stairwell";
                case 2: return "Security Vestibule";
                case 3: return "East Gallery";
                case 4: return "Control Room";
                default: return "Unknown";
            }
        case 4:
            switch (room) {
                case 1: return "Floor 4 Stairwell";
                case 2: return "Medical Bay";
                case 3: return "Maintenance Corridor";
                case 4: return "Floor 4 Lift 2 Bay";
                default: return "Unknown";
            }
        case 5:
            switch (room) {
                case 1: return "Security Room";
                case 2: return "Train Boarding Platform";
                case 3: return "Platform Waiting Hall";
                case 4: return "Observation Deck";
                default: return "Unknown";
            }
        default:
            return "Unknown";
    }
}

char getWallChar(int floorNum, int gap) {
    switch (floorNum) {
        case 1:
            if (gap == 0) return 'W';
            if (gap == 1) return '1';
            return 'D';
        case 2:
            if (gap == 1) return '1';
            return 'D';
        case 3:
            if (gap == 0) return 'L';
            if (gap == 1) return 'W';
            return 'D';
        case 4:
            if (gap == 0) return 'W';
            if (gap == 1) return '#';
            return 'D';
        case 5:
            if (gap == 2) return 'W';
            return 'D';
        default:
            return ' ';
    }
}

void drawBar(char ch, int n) {
    int i = 0;
    while (i < n) {
        cout << ch;
        i++;
    }
    cout << "\n";
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    int done = 0;
    int i = 0;
    while (i < 15) {
        if (objectives[i]) done++;
        i++;
    }

    printHeader("MISSION OBJECTIVES");
    cout << "  Progress: " << done << " / 15 Completed\n";
    drawBar('-', 48);

    int k = 0;
    while (k < 15) {
        const char* mark = "[ ]";
        if (objectives[k]) mark = "[X]";

        int num = k + 1;
        if (num < 10) cout << "   ";
        else cout << "  ";
        cout << num << ". " << mark << " " << getGoalText(k) << "\n";
        k++;
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom) {
    cout << "\n        +-----------+-----------+-----------+-----------+          L2\n";
    int f = NUM_FLOORS;
    while (f >= 1) {
        cout << "     |  |";

        int r = 1;
        while (r <= ROOMS_PER_FLOOR) {
            const char* tag = "     ";
            if (f == playerFloor && r == playerRoom) {
                tag = " [@] ";
            }
            cout << " F" << f << "-R" << r << tag;
            if (r < ROOMS_PER_FLOOR) {
                cout << getWallChar(f, r - 1);
            }
            r++;
        }

        // right-side lift 2 shaft
        switch (f) {
            case 5: cout << "|          |\n"; break;
            case 4: cout << "|          L2\n"; break;
            case 3: cout << "|          .\n"; break;
            case 2: cout << "|==========L2\n"; break;
            default: cout << "|\n"; break;
        }

        // floor divider + left-side stairs
        switch (f) {
            case 5: cout << "S3---|  +-----------+-----------+-----------+-----------+          |\n"; break;
            case 4: cout << "        +-----------+-----------+-----------+-----------+          .\n"; break;
            case 3: cout << "S2---|  +-----------+-----------+-----------+-----------+          .\n"; break;
            case 2: cout << "S1---|  +-----------+-----------+-----------+-----------+\n"; break;
            case 1: cout << "     |  +-----------+-----------+-----------+-----------+\n"; break;
            default: break;
        }
        f--;
    }
    cout << "  Key: [@]=Player  D=Door  W=Window  L=Locked  #=Wall  1=Lift1  L2=Lift2  S1-S3=Stairs\n";
}

void renderRoomDetails(
    int floor,
    int room,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount
) {
    bool validRoom = (floor >= 1 && floor <= NUM_FLOORS && room >= 1 && room <= ROOMS_PER_FLOOR);
    if (validRoom) {
        const char* title = getRoomName(floor, room);
        cout << "\n  Room Survey -> " << title << " (F" << floor << "-R" << room << ")\n";

        int count = clampInt(entityCount, 0, MAX_ENTITIES_PER_ROOM);
        if (count > 0) {
            const char* items = roomEntities[floor - 1][room - 1];
            int i = 0;
            while (i < count) {
                const char* name = getEntityName(items[i]);
                cout << "    * " << name << " (" << items[i] << ")\n";
                i++;
            }
        } else {
            cout << "    (Nothing notable in this room)\n";
        }
    }
}

void renderDashboard(
    int playerFloor,
    int playerRoom,
    int energy,
    int time,
    int score,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    int emergencyTripsLeft
) {
    const char* roomLabel = getRoomName(playerFloor, playerRoom);
    cout << "\n";
    drawBar('=', 56);
    cout << "  Location : F" << playerFloor << "-R" << playerRoom << " (" << roomLabel << ")\n";
    cout << "  Energy   : " << energy << " / " << MAX_ENERGY << "\n";
    cout << "  Time     : " << time << " / " << MAX_TIME << "\n";
    cout << "  Score    : " << score << " / 520\n";
    cout << "  Emergency Lift-2 Trips : " << emergencyTripsLeft << "\n";

    int bagTotal = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);
    cout << "  Bag (" << bagTotal << " of " << MAX_INVENTORY_CAPACITY << ") :";
    if (bagTotal > 0) {
        cout << "\n";
        int i = 0;
        while (i < bagTotal) {
            const char* itemName = getEntityName(inventory[i]);
            cout << "    " << (i + 1) << ") " << itemName << " [" << inventory[i] << "]\n";
            i++;
        }
    } else {
        cout << " Empty\n";
    }
    drawBar('=', 56);
}
