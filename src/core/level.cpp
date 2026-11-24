// #include "level.h"
// #include "util.h"

// Modular implementation using primitive arrays for map parsing and verification

#include "level.h"
#include "util.h"
#include "physics.h"
#include <iostream>
#include <fstream>
using namespace std;
 const int MAX_MAP_LINES = 47;

static bool is_char_digit(char c)
{
    return c >= '0' && c <= '9';
}
// Parses,F2-R3,2 3

 static bool parse_room_spec(const char* s, int& floorOut, int& roomOut)
{
    int values[2] = { 0, 0 };
    int found = 0;
    int i = 0;
    while (s[i] != '\0' && found < 2)
    {
        if (is_char_digit(s[i]))
        {
            values[found] = s[i] - '0';
            found++;
        }

        i++;
    }
    if (found < 2)
        return false;
    else
    {
        floorOut = values[0];
        roomOut = values[1];
    }
    return true;
}
 // verifies that two numbers are extracted
static bool parse_int(const char *s, int &out)
{
    int i = 0;
    bool negative = false;
    if (s[0] == '-')
    {
        negative = true;
        i = 1;
    }
    if (!is_char_digit(s[i]))
        return false;
    int v = 0;
    while (is_char_digit(s[i]))
    {
        v = v * 10 + (s[i] - '0');
        i++;
    }
    if (s[i] != '\0')
        return false;
    out = negative ? -v : v;
    return true;
}
bool parseYesNo(const char *s, bool &result)
{ // comparison with YES or NO
    if (stringEquals(s, "YES"))
    {
        result = true;
        return true;
    }
   else if (stringEquals(s, "NO"))
    {
        result = false;
        return true;
    }
    else
    return false;
}
const char *getEntityName(char entitySymbol)
{// give a string for symbol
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
        return "unknown";
    }
}
// Finds "F<d>-R<d>" labels in a line. Returns the total number of labels found;
// the first four are recorded (floor, room, start column).
int findRoomLabels(const char *line, int floors[4], int rooms[4], int cols[4])
{
    int count = 0;
    for (int i = 0; line[i] != '\0'; i++)
    {
        if (line[i] == 'F' && is_char_digit(line[i + 1]) && line[i + 2] == '-' &&
            line[i + 3] == 'R' && is_char_digit(line[i + 4]))
        {
            if (count < 4)
            {
                floors[count] = line[i + 1] - '0';
                rooms[count] = line[i + 4] - '0';
                cols[count] = i;
            }
            count++;
            i += 4; // the for loop adds 1 more, so the total jump is 5
        }
    }
    return count;
}
int lineLength(const char *k)
{
    int p = 0;
    while (k[p] != '\0')
        p++;
    return p;
}

// ASCII map parser.
// A "floor row" is any line holding exactly four room labels F<f>-R1..R4. The connector
// symbol between two labels is the horizontal link (D, W, L, #, or "L1" = Lift 1 marker).
// The line directly beneath a floor row lists entity symbols; each room owns the 11
// columns between its two vertical walls, located relative to its label column.
bool loadBuildingMap(const char *filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // making it zero as to remove garbage values and avoid undefined behavior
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

    //  read every line of the file into memory
    ifstream in(filename);
    if (!in)
        return false;
    char lines[MAX_MAP_LINES][MAX_LINE_LEN];
    int lineCount = 0;
    for (lineCount = 0; lineCount < MAX_MAP_LINES; lineCount++)
    {
        if (!in.getline(lines[lineCount], MAX_LINE_LEN))
            break;
    }
    in.close();