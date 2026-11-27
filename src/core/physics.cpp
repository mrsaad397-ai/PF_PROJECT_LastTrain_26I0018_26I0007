#include "physics.h"
#include "util.h"
#include "config.h"
#include "state.h"
bool isDirectlyConnected(int fromFloor, int fromRoom, int toFloor, int toRoom,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                         char& outConnType){
    outConnType=CONN_NONE;
    if(fromFloor<1 || fromFloor>NUM_FLOORS ||toFloor<1 || toFloor>NUM_FLOORS)
        return false;

        if(fromRoom<1 || fromRoom>ROOMS_PER_FLOOR ||toRoom<1 || toRoom>ROOMS_PER_FLOOR)
        return false;
    // this condition checks connections on the same floor
    if(fromFloor==toFloor){
        if(toRoom==fromRoom+1){                                       //this checks means to room is  one room ahead of the starting room(moving one room forward)
            outConnType=horizontalConn[fromFloor-1][fromRoom-1];      
        }
        else if(toRoom==fromRoom-1){                                 //this condition means to room is one room behind  starting room(moving 0ne room back)
            outConnType=horizontalConn[fromFloor-1][toRoom-1];
        }
        else
            return false;                                       //this means toRoom=fromRoom or not adjacent rooms
        
        if(outConnType==CONN_DOOR ||outConnType==CONN_WINDOW ||outConnType==CONN_LOCKED_DOOR ||outConnType=='1')                    //if rooms are connected then this condition checks which kind of connection is there.
            return true;
        return false;
    }
    //this condition check staircase connections
    if(fromRoom==1 && toRoom==1){
        if((fromFloor==1 && toFloor==2) ||(fromFloor==2 && toFloor==1) ||(fromFloor==2 && toFloor==3) ||(fromFloor==3 && toFloor==2) ||(fromFloor==4 && toFloor==5) ||(fromFloor==5 && toFloor==4)){                        //this condition check for the connection of staircase between rooms
            outConnType='S';
            return true;
        }}
    // Checking Lift 1 connections
    if((fromFloor==1 && toFloor==2) ||(fromFloor==2 && toFloor==1)){
        if(fromRoom==toRoom && (fromRoom==2 || fromRoom==3)){
            outConnType='1';
            return true;
        }}
    // Checking Lift 2 connections
    if(fromRoom==4 && toRoom==4){
        if((fromFloor==2 || fromFloor==4 || fromFloor==5) &&(toFloor==2 || toFloor==4 || toFloor==5)){
            outConnType='2';
            return true;}}
    return false;}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
 {

    if(targetFloor<1 || targetFloor>NUM_FLOORS)
        return false;
    if(targetRoom<1 || targetRoom>ROOMS_PER_FLOOR)
        return false;
    if(inventoryCount<0 || inventoryCount>MAX_INVENTORY_CAPACITY)
        return false; 
    if (connType == CONN_DOOR ||connType == CONN_WINDOW ||connType == 'S' ||connType == '1') 
        return true;
    else if (connType == CONN_LOCKED_DOOR)
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    else if (connType == '2') //lift 2
        return lift2Operational || emergencyTripsLeft > 0;
    else
        return false;
}
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time   = clampInt(time + deltaTime, 0, MAX_TIME);
}
void applyScoreDelta(int& score, int deltaScore) {
    score = score + deltaScore;
    if (score < 0)
     score = 0;
    else 
    score = score;
}
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSym){
    int i=0;
    while(i<inventoryCount){
    if(inventory[i] == itemSym)       //this condition is used to check if the item is in inventory
    {
        return true;         
        i++;
    }}
    return false;
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSym) {
    if (inventoryCount < MAX_INVENTORY_CAPACITY)
        {
        inventory[inventoryCount] = itemSym;
        inventoryCount++;
        return true;
    }
    return false;
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    int i=0;
    while(i<inventoryCount){
    if(inventory[i] == itemSymbol) {
        int j=i;
        while(j<inventoryCount-1){                         //if n is inventory count then indexes of inventory are n-1 that why we compared j with inventoryCount-1 and not inventoryCount
        inventory[j] = inventory[j + 1];                    // after this arr[j] is overwrite  with arr[j+1] but arr[j+!] remain there  
        j++;
        }
        inventoryCount--;
        inventory[inventoryCount]='\0';                 //therefore we null vector here
        return true;
    }
    i++;
    }
    return false;
}
