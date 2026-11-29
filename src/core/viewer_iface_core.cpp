#include "viewer_iface.h"
#include "util.h"
// Terminal UI and dashboard rendering using primitive parameters
#include "level.h"
#include <iostream>
#include <iomanip>
using namespace std;
//  UI and dashboard rendering using primitive parameters

static const char *ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR] = {
    {"Entrance Lobby","Reception","Waiting Area","Utility Room"},
    {"Lounge","Archive","Lab","Meeting Room"},
    {"Stairwell Annex","Security Vestibule","Animal Room","Control Room"},
    {"First Aid Station","Medical Room","Maintenance Corridor","Office"},
    {"Security Room","Train Boarding Platform","Storage Room","Observation Deck"}};

static const char *OBJECTIVE_LABELS[NUM_OBJECTIVES] = {
    "Master Key collected (+10)","Clue digit 4 found (+10)",
    "Clue digit 2 found (+10)","Clue digit 7 found (+10)","Cabinet unlocked with 427 (+30)",
    "Train Key acquired (+10)","Fuse collected",
    "Fuse installed at Control Panel (+20)","Lift Pass collected (+20)","Lift 2 operational",
    "Passenger rescued (+100)","Cat Carrier collected","Cat secured (+100)",
    "Train prepared & boarded (+100)","Mission won (+100 bonus)",
    "Mission failed"};
static void print_bar(int value, int maxValue)
{
    cout << value << "/" << maxValue;
}
static bool clue_symbol(char c)
{
    if (c == ENT_CLUE_4 || c == ENT_CLUE_2 || c == ENT_CLUE_7)
        return true;
    else
        return false;
}
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    cout << setw(20) << "DASHBOARD" << endl;
    cout << "Location : F" << playerFloor << "-R" << playerRoom;
    if (playerFloor >= 1 && playerFloor <= NUM_FLOORS && playerRoom >= 1 && playerRoom <= ROOMS_PER_FLOOR)
    {
        cout << " [" << ROOM_NAMES[playerFloor - 1][playerRoom - 1] << "]" << endl;
    }
    cout << "Energy: ";
    print_bar(energy, MAX_ENERGY);
    cout << endl;
    cout << "Time: ";
    print_bar(time, MAX_TIME);
    cout << endl;
    cout << "Score:" << score << "/520" << endl;
    cout << "Lift 2 emergency trips left:" << emergencyTripsLeft << endl;
    cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount == 0)
    {
        cout << "empty";
    }
    else
    {
        for (int i = 0; i < inventoryCount; i++)
        {
            if (i > 0)
                cout << ",";
            cout << getEntityName(inventory[i]) << " [" << inventory[i] << "]" << endl;
        }
    }
    cout << endl;
}
void renderRoomDetails(int floor, int room, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    cout << "You are in F" << floor << "-R" << room << " - " << ROOM_NAMES[floor - 1][room - 1] << endl;
    int shown = 0;int hidden = 0;
    for (int i = 0; i < entityCount; i++)
    {
        char sym = roomEntities[floor - 1][room - 1][i];
        if (clue_symbol(sym))
        {
            hidden++;
            continue;
        }
        if (shown == 0)
            cout << "You can see:" << endl;
        cout << "(" << sym << ") " << getEntityName(sym) << endl;
        shown++;
    }
    if (shown == 0)
        cout << "nothing here." << endl;
    if (hidden > 0)
        cout << "(something here might reveal more if you inspect.)" << endl;
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    const char connector[NUM_FLOORS][3] = {
        {'W', '=', 'D'},{'D', '=', 'D'},
        {'L', 'W', 'D'}, {'W', '#', 'D'},{'D', 'D', 'W'}};
    cout << "BUILDING MAP (ME =())" << endl; // mine position
    for (int f = NUM_FLOORS; f >= 1; f--)
    {
        cout << " Floor" << f << " ";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            bool location = (f == playerFloor && r == playerRoom);

            if (location == true)
            {
                cout << "(Floor" << f << "Room" << r << ")";
            }
            else
            {
                cout << "Floor" << f << "Room" << r << " ";
            }
            if (r < ROOMS_PER_FLOOR)
                cout << connector[f - 1][r - 1]<<" "; // for connectors between rooms
        }
        cout << endl;
    }
    cout << "D door  W window  L locked door  # wall  = Lift 1 (F1-F2 R2,R3)" << endl;
    cout << "S1 F1R1-F2R1 ,S2 F2R1-F3R1 ,S3 F4R1-F5R1,Lift 2: F2R4, F4R4, F5R4" << endl;
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    cout << "    OBJECTIVES    " << endl;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {   
        cout << OBJECTIVE_LABELS[i];
        if (objectives[i] == true)
        {   
            cout << " [done] " << endl;
        }
        else
        {
            cout << " [    ] "<<endl;
        } 
    }
}

