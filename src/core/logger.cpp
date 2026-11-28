#include "logger.h"
#include "util.h"
#include <fstream>
using namespace std;
// File  for savegame.txt and game_summary.txt
static const int MAX_SCORE_POSSIBLE = 520;
static const char *OBJECTIVE_LABELS[NUM_OBJECTIVES] = {"Master Key collected", "Clue digit 4 found", "Clue digit 2 found",
                                                       "Clue digit 7 found", "Cabinet unlocked (code 427)", "Train Key acquired", "Fuse collected", "Fuse installed at Control Panel",
                                                       "Lift Pass collected", "Lift 2 operational", "Passenger rescued", "Cat Carrier collected", "Cat secured", "Train prepared & boarded",
                                                       "Mission won", "Mission failed"};
static bool digit_char(char c)
{
    return c >= '0' && c <= '9';
}
// converts text such as "100" to the number 100
static int parse_int(const char *s)
{
    int v = 0;
    for (int i = 0; digit_char(s[i]); i++)
        v = v * 10 + (s[i] - '0');
    return v;
}
bool saveGameStateToFile(const char *filename,
                         int playerFloor, int playerRoom, int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{ // saving game state to a file
    ofstream write(filename);
    if (!write) // file is missing
        return false;
    write << "THE LAST TRAIN - saved game state" << endl;
    write << "PLAYER_FLOOR:" << playerFloor << endl;
    write << "PLAYER_ROOM:" << playerRoom << endl;
    write << "ENERGY:" << energy << endl;
    write << "TIME:" << time << endl;
    write << "SCORE:" << score << endl;
    write << "EMERGENCY_TRIPS_LEFT:" << emergencyTripsLeft << endl;
    write << "INVENTORY: ";
    if (inventoryCount == 0)
    {
        write << "NONE";
    }
    else
    {
        for (int i = 0; i < inventoryCount; i++)
            write << inventory[i];
    }
    write << endl;
    write << "OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        if (objectives[i])
            write << '1' << " ";
        else
            write << '0' << " ";
    }
    write << endl;
    // one line for every room that still holds something
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            if (entityCounts[f][r] == 0)
                continue;
            write << "ROOM:" << (f + 1) << " " << (r + 1) << " ";
            for (int e = 0; e < entityCounts[f][r]; e++)
                write << roomEntities[f][r][e] << " ";
            write << endl;
        }
    }
    write.close();
    return true;
}
bool loadGameStateFromFile(const char *filename,
                           int &playerFloor, int &playerRoom,
                           int &energy, int &time, int &score,
                           char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int &emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{ // initializing again after storing
    ifstream read(filename);
    if (!read) // there is no saved game yet
        return false;
    // initializing to 0 due to garbage values
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            entityCounts[f][r] = 0;
    }
    char line[MAX_LINE_LEN];
    while (read.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);
        if (line[0] == '\0') // blank line
            continue;
        int colon = 0;
        while (line[colon] != '\0' && line[colon] != ':')
        {
            colon = colon + 1; // dividing it into key and value
        }
        line[colon] = '\0'; // splits line into key and value parts
        char *key = line;
        char *value = line + colon + 1;
        trimWhitespace(key);
        trimWhitespace(value);
        if (stringEquals(key, "PLAYER_FLOOR"))
            playerFloor = parse_int(value);
        else if (stringEquals(key, "PLAYER_ROOM"))
            playerRoom = parse_int(value);
        else if (stringEquals(key, "ENERGY"))
            energy = parse_int(value);
        else if (stringEquals(key, "TIME"))
            time = parse_int(value);
        else if (stringEquals(key, "SCORE"))
            score = parse_int(value);
        else if (stringEquals(key, "EMERGENCY_TRIPS_LEFT"))
            emergencyTripsLeft = parse_int(value);
        else if (stringEquals(key, "INVENTORY"))
        {
            inventoryCount = 0;
            if (!stringEquals(value, "NONE"))
            {
                for (int i = 0; value[i] != '\0'; i++)
                    inventory[inventoryCount++] = value[i];
            }
        }
        else if (stringEquals(key, "OBJECTIVES"))
        {
            for (int i = 0; i < NUM_OBJECTIVES; i++)
                objectives[i] = (value[i] == '1');
        }
        else if (stringEquals(key, "ROOM"))
        {
            // the value looks is 3 2 4* floor, room, then the symbols in that room
            int position = 0;
            int nums[2] = {0, 0};
            for (int n = 0; n < 2; n++)
            {
                while (value[position] == ' ')
                    position++;
                while (digit_char(value[position]))
                {
                    nums[n] = nums[n] * 10 + (value[position] - '0');
                    position++;
                }
            }
            while (value[position] == ' ')
                position++;
            int f = nums[0] - 1;
            int r = nums[1] - 1;
            while (value[position] != '\0')
            {
                roomEntities[f][r][entityCounts[f][r]] = value[position];
                entityCounts[f][r]++;
                position++;
            }
        }
    }
    read.close();
    return true;
}
void writeGameSummaryReport(const char *filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream write(filename);
    int completed = 0;
    for (int i = 0; i <= OBJ_TRAIN_PREPARED; i++)
    {
        if (objectives[i])
            completed++;
    }
    write << "===========================================\n";
    write << "THE LAST TRAIN - FINAL SESSION REPORT" << endl;
    write << "===========================================\n";
    write << "Outcome :";
    if (victory == true)
    {
        write << "VICTORY" << endl;
    }
    else
    {
        write << "DEFEAT / MISSION INCOMPLETE" << endl;
    }
    write << "Final Score:" << score << "/" << MAX_SCORE_POSSIBLE << endl;
    write << "Remaining Energy:" << remainingEnergy << "/" << MAX_ENERGY << endl;
    write << "Remaining Time:" << remainingTime << "/" << MAX_TIME << endl;
    if (victory == false)
    {
        if (remainingEnergy <= 0)
            write << "Reason:Energy depleted" << endl;
        else if (remainingTime <= 0)
            write << "Reason:Time depleted" << endl;
        else
            write << "Reason:Session ended before the train was prepared and objectives are achieved" << endl;
    }
    write << endl;
    write << "Objective Checklist" << endl;
    for (int i = 0; i <= OBJ_TRAIN_PREPARED; i++)
    {
        if (objectives[i] == true)
        {
            write << "[done] ";
        }
        else
        {
            write << "[ ] ";
        }

        write << OBJECTIVE_LABELS[i] << endl;
    }
    write << endl;
    write << "Review" << endl;
    write << "Objectives completed:" << completed << "/" << (OBJ_TRAIN_PREPARED + 1) << endl;
    write << "Mission won flag:";
    if (objectives[OBJ_MISSION_WON] == true)
    {
        write << "YES" << endl;
    }
    else
    {
        write << "NO" << endl;
    }
    write << "Mission failed flag:";
    if (objectives[OBJ_MISSION_FAILED] == true)
    {
        write << "YES" << endl;
    }
    else
    {
        write << "NO" << endl;
    }
    write << "Report finished" << endl;
    write.close();
}