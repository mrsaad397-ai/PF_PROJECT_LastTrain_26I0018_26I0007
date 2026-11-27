// Modular implementation using primitive arrays for map parsing and verification
#include "level.h"
#include "util.h"
#include "physics.h"
#include <iostream>
#include <fstream>
using namespace std;
const int MAX_MAP_LINES = 47;
static bool Digit_char(char c)
{
    return c >= '0' && c <= '9';
}
// converts text such as "100" to the number 100
static int parse_int(const char *s)
{
    int v = 0;
    for (int i = 0; Digit_char(s[i]); i++)
        v = v * 10 + (s[i] - '0');
    return v;
}
// finds Fd-d labels in a line. Returns the total number of labels found;
// for each one the floor, the room and the start column are recorded.
int find_room_labels(const char *line, int floors[4], int rooms[4], int cols[4])
{ // here column is the index of the first character of the label in the line
    int count = 0;
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == 'F' && Digit_char(line[i + 1]) && line[i + 2] == '-' &&
            line[i + 3] == 'R' && Digit_char(line[i + 4]))
        {
            floors[count] = line[i + 1] - '0';
            rooms[count] = line[i + 4] - '0';
            cols[count] = i;
            count++;
            i += 4; // the for loop adds 1 more, so the total jump is 5
        }
    }
    return count;
}
const char *getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
    case ENT_MASTER_KEY:
        return "Master Key";
    case ENT_ENERGY_PACK:
        return "Energy Pack";
    case ENT_EMERGENCY_TOOLKIT:
        return "Emergency Toolkit";
    case ENT_CLUE_4:
        return "Clue Digit 4";
    case ENT_FUSE:
        return "Fuse";
    case ENT_CAT:
        return "Stranded Cat";
    case ENT_CONTROL_PANEL:
        return "Control Panel";
    case ENT_LIFT_PASS:
        return "Lift Pass";
    case ENT_PASSENGER:
        return "Injured Passenger";
    case ENT_MEDICAL_KIT:
        return "Medical Kit";
    case ENT_EMERGENCY_CARD:
        return "Emergency Access Card";
    case ENT_CLUE_2:
        return "Clue Digit 2";
    case ENT_CLUE_7:
        return "Clue Digit 7";
    case ENT_CABINET_TRAIN_KEY:
        return "Security Cabinet (Train Key)";
    case ENT_CAT_CARRIER:
        return "Cat Carrier";
    case ENT_OBSERVATION_TOKEN:
        return "Observation Token";
    default:
        return "Unknown";
    }
}
bool loadBuildingMap(const char *filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    //  start from a clean state no connectors, no items
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++)
            horizontalConn[f][c] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomEntities[f][r][e] = ENT_NONE;
        }
    }
    // read every line of the file into memory
    ifstream read(filename);
    if (!read)
        return false;
    char lines[MAX_MAP_LINES][MAX_LINE_LEN];
    int line_count = 0;
    for (line_count = 0; line_count < MAX_MAP_LINES; line_count++)
    {
        if (!read.getline(lines[line_count], MAX_LINE_LEN))
            break;
    }
    read.close();
    // Examine each line
    for (int i = 0; i < line_count; i++)
    {
        int floor[4] = {0}, room[4] = {0}, column[4] = {0};
        int labels = find_room_labels(lines[i], floor, room, column);
        if (labels != 4)        // only a floor row has exactly four room labels
            continue;           // legend, border or entity rows
        int floorNo = floor[0]; // all four labels belong to this floor
        // Horizontal connector in each gap between two labels
        for (int k = 0; k < 3; k++)
        {
            int c = column[k] + 5;
            while (lines[i][c] == ' ')
                c++; // skip blanks up to the connector symbol
            char conn = CONN_NONE;
            if (c < column[k + 1] && !(lines[i][c] == 'L' && lines[i][c + 1] == '1'))
                conn = lines[i][c]; // D, W, L or #  (an empty gap or the L1 lift marker means none)
            horizontalConn[floorNo - 1][k] = conn;
        }
        // Entity row directly below
        const char *entityline = lines[i + 1];
        for (int k = 0; k < 4; k++) // rooms
        {
            for (int c = column[k] - 1; c <= column[k] + 9; c++)
            {
                char ch = entityline[c]; // gives characters
                if (ch == ' ' || ch == '|')
                    continue;
                roomEntities[floorNo - 1][k][entityCounts[floorNo - 1][k]] = ch;
                entityCounts[floorNo - 1][k]++; // stores room entities and counts
            }
        }
    }
    return true;
}
bool loadInitialState(const char *filename,
                      int &playerFloor, int &playerRoom,
                      int &energy, int &time, int &score,
                      char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft)
{ // parses key/value lines of the form Key:value.
    ifstream read(filename);
    if (!read)
        return false;
    // defaults player picks the start room unless START_ROOM names one
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }
    char line[MAX_LINE_LEN];
    while (read.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);
        if (line[0] == '\0') // completely empty
            continue;
        int colon = 0;
        while (line[colon] != '\0' && line[colon] != ':')
        {
            colon++;
        }                   // will go until the colon is found
        line[colon] = '\0'; // splits line into key and value parts
        char *key = line;
        char *val = line + colon + 1;
        trimWhitespace(key);
        trimWhitespace(val);
        if (stringEquals(key, "START_ROOM"))
        {
            if (stringEquals(val, "PLAYER_SELECTS"))
            {
                playerFloor = 0;
                playerRoom = 0;
            }
        }
        else if (stringEquals(key, "INITIAL_ENERGY"))
            energy = clampInt(parse_int(val), 0, MAX_ENERGY);
        else if (stringEquals(key, "INITIAL_TIME"))
            time = clampInt(parse_int(val), 0, MAX_TIME);
        else if (stringEquals(key, "INITIAL_SCORE"))
            score = parse_int(val);
        else if (stringEquals(key, "INITIAL_INVENTORY"))
        {
            if (!stringEquals(val, "NONE"))
                for (int i = 0; val[i] != '\0'; i++)
                {
                    if (val[i] != ' ' && val[i] != ',')
                        addItem(inventory, inventoryCount, val[i]);
                }
        }
        else if (stringEquals(key, "CLUES_COLLECTED"))
        {
            for (int i = 0; val[i] != '\0'; i++)
            {
                if (val[i] == ENT_CLUE_4)
                    objectives[OBJ_CLUE_4] = true;
                else if (val[i] == ENT_CLUE_2)
                    objectives[OBJ_CLUE_2] = true;
                else if (val[i] == ENT_CLUE_7)
                    objectives[OBJ_CLUE_7] = true;
            }
        }
        else if (stringEquals(key,"PASSENGER_RESCUED"))
            objectives[OBJ_PASSENGER_RESCUED] = stringEquals(val,"YES");
        else if (stringEquals(key,"CAT_RESCUED"))
            objectives[OBJ_CAT_SECURED] = stringEquals(val,"YES");
        else if (stringEquals(key,"CABINET_UNLOCKED"))
            objectives[OBJ_CABINET_UNLOCKED] = stringEquals(val,"YES");
        else if (stringEquals(key,"TRAIN_KEY_COLLECTED"))
            objectives[OBJ_TRAIN_KEY] = stringEquals(val,"YES");
        else if (stringEquals(key,"FUSE_INSTALLED"))
            objectives[OBJ_FUSE_INSTALLED] = stringEquals(val,"YES");
        else if (stringEquals(key,"LIFT_PASS_COLLECTED"))
            objectives[OBJ_LIFT_PASS] = stringEquals(val,"YES");
        else if (stringEquals(key,"TRAIN_PREPARED"))
            objectives[OBJ_TRAIN_PREPARED] = stringEquals(val,"YES");
    }
    if (objectives[OBJ_FUSE_INSTALLED])
        objectives[OBJ_FUSE_COLLECTED] = true;
    if (objectives[OBJ_CABINET_UNLOCKED])
        objectives[OBJ_TRAIN_KEY] = true;
    if (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS])
        objectives[OBJ_LIFT2_ACTIVE] = true;
    return true;
}
bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    if (startFloor < 1 || startFloor > NUM_FLOORS || startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
        return false;
    bool reached[NUM_FLOORS][ROOMS_PER_FLOOR] = {{false}};
    reached[startFloor - 1][startRoom - 1] = true;
    int count = 1;
    bool found_new = true;
    while (found_new) // repeat until a whole pass finds nothing new
    {
        found_new = false;
        for (int f = 1; f <= NUM_FLOORS; f++)
            for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
            {
                if (!reached[f - 1][r - 1])
                    continue; // only look from rooms we have already reached
                for (int n_floor = 1; n_floor <= NUM_FLOORS; n_floor++)
                    for (int n_row = 1; n_row <= ROOMS_PER_FLOOR; n_row++)
                    {
                        if (reached[n_floor - 1][n_row - 1])
                            continue;
                        char conn;
                        if (isDirectlyConnected(f, r, n_floor, n_row, horizontalConn, conn))
                        {
                            reached[n_floor - 1][n_row - 1] = true;
                            count++;
                            found_new = true;
                        }
                    }
            }
    }
    return count == TOTAL_ROOMS;
}
