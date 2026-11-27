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
{
    ofstream write(filename);
    if (!write) // file is missing
        return false;