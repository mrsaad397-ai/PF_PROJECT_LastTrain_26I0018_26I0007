// Door lock mechanics, lifts, and cabinet verification without structures
#include "switches.h"
#include "util.h"
#include "physics.h"
// Door lock mechanics, lifts, and cabinet verification without structures
// following two functions only check for the floor which are connected using lift 1 nd 2. For rooms connection,functions (caTraverse & isDirectlyConnected) from physics.cpp  
bool canUseLift1(int fromFloor, int toFloor) {   
    bool lift1_from_allow,lift1_to_allow;           
    if(fromFloor==1||fromFloor==2)
        lift1_from_allow=true;                                           //lift1_from_allow mean if player can use it if player is on floor 1 or 2
    else
        lift1_from_allow=false;                                         // lift 1 connect only flloor 1 and floor 2
    if (toFloor==1||toFloor==2)
        lift1_to_allow=true;                                            //lift1_to_allow mean if player can use it if player want to go on floor 1 or 2
    else 
        lift1_to_allow=false;
    if (lift1_from_allow == true && lift1_to_allow == true && fromFloor != toFloor)//here in this statement all the statments must be true          
        return true;

    return false;      }
    
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    bool lift2_from_allow,lift2_to_allow;
    if(fromFloor == toFloor)
        return false;
    if(fromFloor == 2 || fromFloor == 4 || fromFloor == 5)                           //lift2_from_allow mean if player can use it if player is on floor 2, 4 or 5
        lift2_from_allow=true;
    else
         lift2_from_allow=false;
    if(toFloor == 2 || toFloor == 4 || toFloor == 5)                                 // lift 2 connect only flloor 2 and floor 5 nd 4
        lift2_to_allow=true;
    else
        lift2_to_allow=false;
    if (!lift2_from_allow || !lift2_to_allow)                                           //if lift2_from_allow & lift2_to_allow is false it will become true because of ! and condition will run
    return false;

    if(lift2Operational || emergencyTripsLeft > 0)//if any of these two are true it will return true
        return true;
    else
        return false;                              
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    bool found = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);                      // here hasItem has used from physiscs.cpp and it check their for masterKey <
    if (found)                                                                            //  ENT_MASTER_KEY is entity master key < 
        return true;
    else
        return false;
}
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES], int& score) {
    if (objectives[OBJ_FUSE_INSTALLED])                                                 //objective is bool array if fuse is already installed tthen here condition will be true and it will return false to function
        return false;
    if (!removeItem(inventory, inventoryCount, ENT_FUSE))                              // removeItem is also boolean function if there is item in inventory and it remove it successfully it return true otherwise false 
        return false;                                                                 //if removeItem return true if will become false and move to next statement in function. OTHERWISE removeItem return false it means that fuse is not avaiable in inventory and the function return false 
    objectives[OBJ_FUSE_INSTALLED] = true;                                            //it will update the value of OBJ_FUSE_INSTALLED to true if it is in inventory and not used before 
    applyScoreDelta(score, SCORE_INSTALL_FUSE);                                       //there is 20 score for installing fuse and this function add that score.
    return true;
}
bool verifyCabinetCode(const char* enteredCode,const bool objectives[NUM_OBJECTIVES])
{
    if (enteredCode == nullptr)                                                               //if the enteredcode pointer is nullptr then the function will end
        return false;
    if (objectives[OBJ_CLUE_4] == false||objectives[OBJ_CLUE_2] == false||objectives[OBJ_CLUE_7] == false)  //if the player hasnt collected any of the ONJ_CLUE it will return 
        return false;
    if (stringEquals(enteredCode, "427"))                                                               //here stringEqual function is used from util.h and checks if it is same as 427 or not
        return true;
    else
        return false;
}
