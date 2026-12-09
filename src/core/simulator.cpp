#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;
static const char* SAVE_FILE    = "out/savegame.txt";
static const char* SUMMARY_FILE = "out/game_summary.txt";
static const int   EMERGENCY_TRIPS_GRANTED=3;

bool handleMoveCommand(int targetFloor, int targetRoom,int& currentFloor, int& currentRoom,int& energy, int& time,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,int& emergencyTripsLeft, bool lift2Operational) {       //this function handle movement if player can move to other room or not
    if (targetFloor<1 || targetFloor>NUM_FLOORS || targetRoom<1 || targetRoom>ROOMS_PER_FLOOR){   //room and floor validation
        cout << " That room/ floor does not exist"<<endl;
        return false;}
    if (targetFloor==currentFloor && targetRoom==currentRoom){                  // if player enter same room/floor number in which he is
        cout << "You are already in that room"<<endl;
        return false;
    }
    char conn=CONN_NONE;
    if(isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, conn)==false){      // if the rooms are not connected it simply cout rooms are not connected and return false
            cout<<"Rooms are not connected"<<endl;
            return false;}
    if(conn=='1' && canUseLift1(currentFloor, targetFloor)==false){                 //if player enter lift as connection type but can not use lift 1 it return false
        cout<<"Lift 1 cannot make that journey"<<endl;
        return false;}
    if (conn=='2' && canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)==false) {
        cout<<"Lift 2 can not be used (needs the Fuse installed and the Lift Pass, or Emergency Card trips)"<<endl;
        return false;}
    if (conn==CONN_LOCKED_DOOR && unlockFloor3Door(inventory, inventoryCount)==false){
        cout << "The door is locked - the Master Key is required"<<endl;
        return false;}
    if (canTraverse(targetFloor, targetRoom, conn, inventory, inventoryCount,emergencyTripsLeft, lift2Operational)==false) {
        cout << "You cannot pass through there"<<endl;
        return false;}
    int delta_E=COST_MOVE_ORDINARY_ENERGY;                              //delta energy and delta time are the variable that store value of time and energy that is minus after one move
    int delta_T=COST_MOVE_ORDINARY_TIME;                               //for ordinary  move cost is  enrtgy -2 time -1
    if (conn==CONN_WINDOW){
        delta_E=COST_MOVE_WINDOW_ENERGY;
        delta_T=COST_MOVE_WINDOW_TIME;                                //differently when move using window or door. 
    } 
    else if (conn=='1' || conn=='2'){                                 //if player uses lift energy and time reduce differently 
        delta_E=COST_MOVE_LIFT_ENERGY;                                
        delta_T=COST_MOVE_LIFT_TIME;
    }
    applyResourceDelta(energy, time, delta_E, delta_T);               //this function changes the value of energy after the move
    if (conn=='2' && lift2Operational==false){
        emergencyTripsLeft--;
    }
    currentFloor = targetFloor;                                    //after the player move to the target floor and target  room, current floor and current room value is change to target because player has already reached there
    currentRoom = targetRoom;
    const char* conn_name="passage";
    if(conn == CONN_DOOR) 
        conn_name="door";
    else if(conn==CONN_WINDOW) 
        conn_name="window";
    else if(conn==CONN_LOCKED_DOOR) 
        conn_name="locked door";
    else if(conn=='S')
         conn_name="staircase";
    else if(conn=='1') 
        conn_name="Lift 1";
    else if(conn=='2') 
        conn_name="Lift 2";
    cout<<"Moved using "<<conn_name<<" to Floor"<<currentFloor<<"-Room"<<currentRoom<<"Energy used: "<<delta_E <<"Time used: "<<delta_T<<endl; 
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,int& energy, int& time,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,bool objectives[NUM_OBJECTIVES], int& score){        //inspect is used to find if there is any entity in room like master key health etc
    
    applyResourceDelta(energy,time,COST_INSPECT_ENERGY,COST_INSPECT_TIME);                      //enrgy and time is again reduced after inspection

      int i=0 ;
      while(i<entityCount){
        char sym=roomEntities[currentFloor-1][currentRoom-1][i];                                //this loop checks store entity if any in room
        int clueIndex=-1;                                                   //we intialize it using -1 because 0 is index and we dont want any garage value here
        if(sym==ENT_CLUE_4)
            clueIndex=OBJ_CLUE_4;                                   //clue index store index of the clue in the array objectiive
        else if(sym==ENT_CLUE_2)
            clueIndex=OBJ_CLUE_2;
        else if(sym==ENT_CLUE_7)
            clueIndex=OBJ_CLUE_7;
        if(clueIndex>=0){
            if(!objectives[clueIndex]){                                //objective array will be boolean  and if we have not already found entity  then status on clue index  will be false in array and this ! will make condition true and in inner condition it will change the status 
                objectives[clueIndex]=true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);             //it add the score
                cout <<"Clue digit is"<<sym<<"found!  "<<endl<<"Current score is"<<score<<endl;
            } 
            else
                cout<<"Clue digit"<<sym<<"already have "<<endl;       //if we already have entity no score is updated or status in bool objective array chsanges
        } 
        else{
            cout<<"Found: "<<sym<<endl;                  
        }
        i++;
    }
    if(entityCount==0) 
    cout <<"Nothing is founded in room."<<endl;
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,int& energy, int& time, int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM]
                        ,int& entityCount,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    int idx=-1;
    for (int i=0; i<entityCount; i++){                                                //this for is used to find index on which item is present and their could be more than one entity
        if (roomEntities[currentFloor-1][currentRoom-1][i]==itemSymbol){               //here 1  is minus froom current floor and room because floor and room start from 1 but index start from 0
            idx=i;
        }
    }
    if (idx<0){
        cout<<"There is nothing like that here"<<endl;
        return false;
    }
    if (itemSymbol==ENT_ENERGY_PACK)
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);                                     //these three are just to give bonus nd not store in inventory
    else if (itemSymbol==ENT_EMERGENCY_TOOLKIT)
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    else if (itemSymbol==ENT_OBSERVATION_TOKEN)
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    else {
        if(itemSymbol!=ENT_MASTER_KEY && itemSymbol!=ENT_FUSE &&
            itemSymbol!=ENT_LIFT_PASS && itemSymbol!=ENT_MEDICAL_KIT &&
            itemSymbol!=ENT_EMERGENCY_CARD && itemSymbol!=ENT_CAT_CARRIER){                        //if this condtion runs it mean that item is not from any of these not from above three nd return false
            cout<<"Item cannot be collected."<<endl;                                             //these are collectable entities  nd are stored in inventory
            return false;
        }
        if(!addItem(inventory, inventoryCount, itemSymbol)){
            cout<<"Inventory is full:"<<endl;                                                     //these remaining item are addded in inventory therefore there must be spacce
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);             //energy is reduced to pick  any entity
        if(itemSymbol==ENT_MASTER_KEY){
            objectives[OBJ_MASTER_KEY]=true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        } 
        else if(itemSymbol==ENT_LIFT_PASS){
            objectives[OBJ_LIFT_PASS]=true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
        } 
        else if(itemSymbol==ENT_FUSE)
            objectives[OBJ_FUSE_COLLECTED]=true;

        else if(itemSymbol==ENT_CAT_CARRIER)
            objectives[OBJ_CAT_CARRIER]=true;
    
    }
    for(int i=idx; i<entityCount-1; i++)                                                                         //this loop is used to remove the collected item from roomentities array
        roomEntities[currentFloor-1][currentRoom-1][i]=roomEntities[currentFloor-1][currentRoom-1][i + 1];         //this loop start from the inex item was found and run till entityCount-1 it shift the items from left to right 
    entityCount--;                                                                                                //here entitycount is reduced because item has been collected 
    roomEntities[currentFloor-1][currentRoom-1][entityCount]=ENT_NONE;
    cout<<"Collected: "<< getEntityName(itemSymbol)<<endl;
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    if(itemSymbol==ENT_CABINET_TRAIN_KEY){                                                                            //here itemSymbol is the item player wants to use to prepared tr\in this conditon check if it ctrain cabinet key
        if(!objectives[OBJ_TRAIN_KEY]){
            cout<<"You do not have the Train Key yet"<<endl;
            return false;
        }
        if(currentFloor!=5 || currentRoom!=2){
            cout<<"The train must be prepared at the Boarding Platform (Floor5-Room2)"<<endl;
            return false;
        }
        if (objectives[OBJ_TRAIN_PREPARED]){
            cout<<"The train is already prepared"<<endl;
            return false;
        }
        if (objectives[OBJ_PASSENGER_RESCUED]==false || objectives[OBJ_CAT_SECURED]==false){
            cout<<"Cannot depart yet"<<endl;
            if (objectives[OBJ_PASSENGER_RESCUED]==false) 
                cout<<"passenger not rescued"<<endl;
            if (objectives[OBJ_CAT_SECURED]==false) 
            cout<<" cat not secured"<<endl;
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);                              //yusing a item reduce energy and time
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        return true;
    }                                                                                                                   //all the following conditions are easy to understand
    if(!hasItem(inventory, inventoryCount, itemSymbol)){
        cout<<"You are not having the item"<<endl;
        return false;
    }
    if(itemSymbol==ENT_FUSE){
        if(currentFloor!=3 || currentRoom!=4){
            cout<<"The Fuse should be used at Floor3-Room4"<<endl;
            return false;
        }
        if(!installFuseControlPanel(inventory, inventoryCount, objectives, score)){
            cout<<"The Fuse could not be installed"<<endl;
            return false;
        }
        cout<<"Fuse installed "<<SCORE_INSTALL_FUSE<<" Points are added"<<endl;
    }
    else if(itemSymbol==ENT_MEDICAL_KIT){
        if (currentFloor!=4 || currentRoom!=1){
            cout<<"The injured passenger is in Floor4-Room1"<<endl;
            return false;
        }
        if(objectives[OBJ_PASSENGER_RESCUED]){
            cout<<"The passenger is already rescued"<<endl;
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED]=true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        cout<<"The passenger is treated and rescued "<< SCORE_RESCUE_PASSENGER << " Points are added"<<endl;
    }
    else if(itemSymbol==ENT_CAT_CARRIER){
        if(currentFloor!=3 || currentRoom!=3){
            cout<<"The stranded cat is in the Animal Room (Floor3-Room3)" << endl;
            return false;
        }
        if(objectives[OBJ_CAT_SECURED]){
            cout<<"The cat is already secured"<<endl;
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED]=true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        cout<<"The cat is safely secured in the carrier "<<SCORE_SECURE_CAT<< "Points are added"<<endl;
    }
    else if(itemSymbol==ENT_MASTER_KEY){
        cout<<"The Master Key is used to opens the Floor3-Room1/Floor3-Room2 door"<<endl;
        return false;
    } 
    else if(itemSymbol==ENT_EMERGENCY_CARD){
        cout<<"The Emergency Access Card powers Lift 2 automatically while the Fuse is missing"<<endl;
        return false;
    } 
    else if(itemSymbol==ENT_LIFT_PASS){
        cout<<"The Lift Pass is checked automatically for lift 2"<<endl;
        return false;
    } 
    else{
        cout<<"Nothing to use that on here"<<endl;
        return false;
    }
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount){
    if(currentFloor!=5 || currentRoom!=1){
        cout<<"The security cabinet is in Floor5-Room1"<<endl;
        return false;
    }
    if(objectives[OBJ_CABINET_UNLOCKED]){
        cout << "The cabinet is already open"<<endl;
        return false;
    }
    if(!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]){
        cout<<"The keypad needs a three-digit code - find all clue digits first"<<endl;
        return false;
    }
    if (!verifyCabinetCode(code, objectives)){
        cout<<"Incorrect code"<<endl;
        return false;
    }
    objectives[OBJ_CABINET_UNLOCKED]=true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    objectives[OBJ_TRAIN_KEY]=true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    int floorIndex=currentFloor - 1;
    int roomIndex=currentRoom - 1;
    for(int idx = 0; idx < entityCount; idx++){
        if(roomEntities[floorIndex][roomIndex][idx]==ENT_CABINET_TRAIN_KEY){
            for(int i=idx; i<entityCount-1; i++)
                roomEntities[floorIndex][roomIndex][i]=roomEntities[floorIndex][roomIndex][i + 1];
            roomEntities[floorIndex][roomIndex][entityCount - 1] = ENT_NONE;
            entityCount--;
        }}
    cout<<"Cabinet unlocked "<<SCORE_CABINET_UNLOCK<< " Points are added "<<endl;
    cout<<"Train Key acquired"<< SCORE_TRAIN_KEY << " Points are added"<<endl;
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON]) 
    return true;
    if(energy<=0 || time<=0)
        return true;
    return false;
}


void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY],
                   int& inventoryCount,bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char line[MAX_LINE_LEN];
    int steps=0;
    bool leaveRequest=false;

    objectives[OBJ_LIFT2_ACTIVE]=objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];

    ///Player selects the room to start game (START_ROOM: PLAYER_SELECTS)
    if (playerFloor<1 || playerRoom<1){
        bool chosen=false;
        while (!chosen){
            cout<<"Choose your starting room (e.g. 1 1 or F1-R1): " <<endl;
            if (!cin.getline(line, MAX_LINE_LEN)) {
                cout<<"No starting room supplied. Exiting."<<endl;
                return;
            }
            trimWhitespace(line);
            if (line[0] == '\0') continue;
            cout<<line<<endl;
            int numbers[2]={0, 0};
            int found=0;
            int i=0;
            while(line[i]!='\0' && found<2){
                if(line[i]>='0' && line[i]<='9'){
                    int number = 0;
                    while(line[i]>='0' && line[i]<='9'){
                        if (number<1000)
                            number=number * 10 + line[i] - '0';
                        i++;
                    }
                    numbers[found] = number;
                    found++;
                } 
                else{
                    i++;
                }
            }
            int f=numbers[0], r=numbers[1];
            if(found==2 && validateStartingRoom(f, r, horizontalConn)){
                playerFloor=f;
                playerRoom=r;
                chosen=true;
            }
            else{
                cout << "[REJECTED] Invalid starting room."<<endl;
            }
        }
        cout<<"Starting room set to Floor"<<playerFloor<<"-Room"<<playerRoom<<endl;
    }

    const char help[]="Commands: MOVE 2 3 or MOVE F2-R3, INSPECT, COLLECT symbol, USE symbol,UNLOCK code, LOOK, STATUS, MAP, OBJECTIVES, HELP, CLEAR, SAVE, LOAD, QUIT";
    cout<<help;
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
    renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);

    while(!checkEndConditions(energy, time, objectives) && !leaveRequest){
        if (!cin.getline(line, MAX_LINE_LEN)){
            cout<<"End of input reached - ending session."<<endl;
            leaveRequest=true;
        }
        trimWhitespace(line);
        if (line[0]=='\0')
        continue;
        steps++;
        cout <<steps<<" "<<line<<endl;
        const char* p = line;
        char cmd[MAX_NAME_LEN];
        int n = 0;
        while (*p && *p != ' ' && *p != '\t'){
            if (n<MAX_NAME_LEN-1){
                char c = *p;
                if(c>='a' && c<='z') c=c-'a'+'A';
                cmd[n++] = c;
            }
            p++;
        }
        cmd[n]='\0';
        while(*p==' '|| *p =='\t')
        p++;

        bool actionDone = false; // a resource-affecting action succeeded -> log line
        if (stringEquals(cmd, "MOVE") || stringEquals(cmd, "GO")){
            int numbers[2]={0, 0};
            int found=0;
            int i=0;
            while (p[i]!='\0' && found<2){
                if (p[i]>='0' && p[i]<='9'){
                    int number=0;
                    while (p[i]>='0' && p[i]<='9'){
                        if(number<1000)
                            number=number*10+p[i]-'0';
                        i++;
                    }
                    numbers[found]=number;
                    found++;
                } 
                else{
                    i++;
                }
            }
            int tf =numbers[0], tr=numbers[1];
            if (found<2){
                cout<<"Usage: MOVE <floor> <room>"<<endl;
            } 
            else{
                actionDone=handleMoveCommand(tf, tr, playerFloor, playerRoom, energy, time,horizontalConn, inventory, inventoryCount,emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
                if(actionDone)
                    renderRoomDetails(playerFloor, playerRoom, roomEntities,entityCounts[playerFloor - 1][playerRoom - 1]);
            }
        }
         else if(stringEquals(cmd, "INSPECT")){
            actionDone=handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,entityCounts[playerFloor - 1][playerRoom - 1],objectives, score);
        }
        else if(stringEquals(cmd, "COLLECT") || stringEquals(cmd, "TAKE")){
            if (*p=='\0'){
                cout<<"Usage: COLLECT <symbol>"<<endl;
            } 
            else{
                char sym=*p;
                actionDone=handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score,roomEntities,
                                                  entityCounts[playerFloor - 1][playerRoom - 1],inventory, inventoryCount, objectives);
                if(actionDone && sym==ENT_EMERGENCY_CARD){
                    emergencyTripsLeft=EMERGENCY_TRIPS_GRANTED;
                    cout<<"Lift 2 emergency trips available: " << emergencyTripsLeft <<endl;
                }
            }
        } else if(stringEquals(cmd, "USE")){
            if(*p=='\0') {
                cout<<"Usage: USE <symbol>"<<endl;
            } 
            else{
                bool rescueStatus=objectives[OBJ_PASSENGER_RESCUED];
                bool CatRescueStatus=objectives[OBJ_CAT_SECURED];
                actionDone=handleUseCommand(*p, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives);
                char removed=ENT_NONE;
                if(actionDone && !rescueStatus && objectives[OBJ_PASSENGER_RESCUED])
                    removed=ENT_PASSENGER;
                if(actionDone && !CatRescueStatus && objectives[OBJ_CAT_SECURED])
                    removed=ENT_CAT;
                if(removed != ENT_NONE){
                    int f=playerFloor-1, r=playerRoom-1;
                    for (int i=0; i<entityCounts[f][r]; i++){
                        if(roomEntities[f][r][i]==removed){
                            for(int j=i; j<entityCounts[f][r]-1; j++)
                                roomEntities[f][r][j]=roomEntities[f][r][j + 1];
                            entityCounts[f][r]--;
                            roomEntities[f][r][entityCounts[f][r]]=ENT_NONE;
                        }
                    }
                }
            }
        }
         else if(stringEquals(cmd, "UNLOCK")){
            if(*p =='\0') {
                cout << "Usage: UNLOCK <code>"<<endl;
            } 
            else{
                actionDone=handleUnlockCabinetCommand(p, playerFloor, playerRoom, objectives, score,
                                                    roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
                if (actionDone)
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        } else if(stringEquals(cmd, "LOOK"))
            renderRoomDetails(playerFloor, playerRoom, roomEntities,entityCounts[playerFloor - 1][playerRoom - 1]);
        else if(stringEquals(cmd, "STATUS") || stringEquals(cmd, "DASHBOARD") || stringEquals(cmd, "INV")) 
            renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,emergencyTripsLeft);
        else if(stringEquals(cmd, "MAP"))
            renderAsciiBuilding(playerFloor, playerRoom);
         
        else if(stringEquals(cmd, "OBJECTIVES") || stringEquals(cmd, "OBJ") || stringEquals(cmd, "GOALS"))
            renderObjectivesChecklist(objectives);
        else if(stringEquals(cmd, "HELP")) 
            cout << help;
        else if(stringEquals(cmd, "CLEAR"))
            clearScreen();
        else if (stringEquals(cmd, "SAVE")){
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,roomEntities, entityCounts))
                cout<<"Game saved to "<<SAVE_FILE <<endl;
            else
                cout<<"Could not write "<<SAVE_FILE<<"(does the out/ folder exist?)"<<endl;
        } 
        else if(stringEquals(cmd, "LOAD")){
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,roomEntities, entityCounts)){
                objectives[OBJ_LIFT2_ACTIVE]=objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
                cout<<"Game loaded from "<<SAVE_FILE<<endl;
                renderDashboard(playerFloor, playerRoom, energy, time, score, inventory,inventoryCount, emergencyTripsLeft);
                renderRoomDetails(playerFloor, playerRoom, roomEntities,entityCounts[playerFloor - 1][playerRoom - 1]);
            } 
            else{
                cout<<"Could not load a valid save from"<<SAVE_FILE<<endl;
            }
        } 
        else if(stringEquals(cmd, "QUIT") || stringEquals(cmd, "EXIT")){
            leaveRequest = true;
        } 
        else
            cout << "Unknown command. Type HELP for the command list"<<endl;

        objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];

        if(actionDone){
            cout<<"steps="<<steps<<"pos=Floor"<<playerFloor<< "-Room"<<playerRoom<<"energy="<<energy<<" time="<<time<<"score="<<score<<endl;
        }
    }
    bool victory = objectives[OBJ_MISSION_WON];
    if (!victory && !leaveRequest && (energy <= 0 || time <= 0))
     objectives[OBJ_MISSION_FAILED] = true;

    cout <<endl;
    printHeader(victory ? "MISSION COMPLETED-VICTORY" : "GAME OVER");
    if(!victory){
        if(energy <= 0) 
        cout<<"You ran out of Energy before boarding the train"<<endl;
        else if (time<=0) 
        cout<<"You ran out of Time before boarding the train"<<endl;
        else 
        cout<<"Session ended before the mission was completed.";
    }
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
    renderObjectivesChecklist(objectives);

    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
    cout<<endl<<"Final report written to summary file "<<SUMMARY_FILE;
}