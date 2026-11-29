#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Modular simulation loop using primitive variables

static const char saveFileName[] = "out/savegame.txt";
static const char summaryFileName[] = "out/game_summary.txt";
static const int emergencyCardTrips = 3;

// handles player movement bwtween the connected rooms
//check destination, connection type, required items
// deducts energy and time and update player position
bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational){
                        // validation of the target floor and room
                        if (targetFloor < 1 || targetFloor > NUM_FLOORS ||  targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
                        {cout << "the room is unavailable ";
                        return false;}
                        if (targetFloor == currentFloor && targetRoom == currentRoom) {cout << "You are already here" << endl; 
                        return false;}
                        //checks  whether current room is directly connected
                         char ctype;   
                         if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, ctype)) {cout << "Can't reach that room from here." << endl;      
                         return false;}
                         // checks if the connection can be crossed
                         if (!canTraverse(targetFloor, targetRoom, ctype, inventory, inventoryCount,emergencyTripsLeft, lift2Operational)) {
                        cout << "You cannot use this connection." << endl;
                        return false;}
                        // applies movement costs according to the connection type
                        if (ctype == CONN_WINDOW) {applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);}
                        else if (ctype == '1' || ctype == '2') {
                         applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);}
                         else {applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);}
                        // updates the player's position
                        currentFloor = targetFloor;
                        currentRoom = targetRoom;
                        cout << "Movement successful." << endl;
                        return true;
                        }

// handles inspection of the current room
// displays room entities and discovers clues while deducting energy and time
bool handleInspectCommand(int currentFloor, int currentRoom,
                         int& energy, int& time,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         int entityCount,
                         bool objectives[NUM_OBJECTIVES], int& score) {
                            // validates room information and entity count
                         if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
                         cout << "Invalid room information." << endl;
                         return false;}
                         // checks available resources
                         if (energy <= 0 || time <= 0) {
                         cout << "Not enough resources to inspect." << endl;
                         return false; }
                         // deducts inspection cost
                        applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
                        cout << "You inspect Floor " << currentFloor << ", Room " << currentRoom << "." << endl;
                        if (entityCount == 0) {
                        cout << "Nothing found in this room." << endl;
                        return true;}
                        cout << "Items and objects in this room:" << endl;
                        // displays entities and checks for clues
                        for (int i = 0; i < entityCount; i++) {
                        char entity = roomEntities[currentFloor - 1][currentRoom - 1][i];
                        cout << getEntityName(entity) << endl;
                        if (entity == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]) {
                        objectives[OBJ_CLUE_4] = true;
                        applyScoreDelta(score, SCORE_CLUE_FOUND);
                        cout << "Clue 4 discovered!" << endl;}
                        else if (entity == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]) {
                        objectives[OBJ_CLUE_2] = true;
                        applyScoreDelta(score, SCORE_CLUE_FOUND);
                        cout << "Clue 2 discovered!" << endl; }
                        else if (entity == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]) {
                        objectives[OBJ_CLUE_7] = true;
                        applyScoreDelta(score, SCORE_CLUE_FOUND);
                        cout << "Clue 7 discovered!" << endl;
                      }
                    }
                    return true;
                  }
             
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]){
                            if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR || entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM){
                               cout << "Invalid room information." << endl;
                               return false;}
                            int itemindex = -1;
                            for (int i = 0; i < entityCount; i++) {
                            if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol) {
                            itemindex = i;
                            break;}}
                            if (itemindex == -1) {
                            cout << "Item not found in this room." << endl;
                            return false;}
                            if (inventoryCount < 0 ||inventoryCount >= MAX_INVENTORY_CAPACITY) {
                            cout << "Inventory is full or invalid" << endl;
                            return false;}
                            if (energy <= 0 || time <= 0) {
                            cout << "Not enough resources to collect" << endl;
                            return false;}
                            if (!addItem(inventory, inventoryCount, itemSymbol)) {
                            cout << "Unable to collect item" << endl;
                            return false;}
                            int i = itemindex;
                            while (i < entityCount - 1){
                            roomEntities[currentFloor - 1][currentRoom - 1][i] = roomEntities[currentFloor - 1][currentRoom - 1][i + 1];
                            i++;}
                            entityCount--;
                            applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
                            
                            if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) {
                            objectives[OBJ_MASTER_KEY] = true;
                            applyScoreDelta(score, SCORE_KEY_COLLECT);}
                            else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) {
                            objectives[OBJ_LIFT_PASS] = true;
                            applyScoreDelta(score, SCORE_LIFT_PASS);}
                            else if (itemSymbol == ENT_FUSE) {
                            objectives[OBJ_FUSE_COLLECTED] = true;}
                            else if (itemSymbol == ENT_CAT_CARRIER) {
                            objectives[OBJ_CAT_CARRIER] = true;}
                            cout << "Item collected successfully." << endl;

                            return true;
                          }


bool handleUseCommand(char itemSymbol,int currentFloor,int currentRoom,int& energy,int& time,int& score,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {return false;}

    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);

        energy += BONUS_ENERGY_PACK;
        if (energy > MAX_ENERGY) {energy = MAX_ENERGY;}

        removeItem(inventory, inventoryCount, ENT_ENERGY_PACK);
        return true;}

    if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        energy += BONUS_EMERGENCY_TOOLKIT;
        if (energy > MAX_ENERGY) {energy = MAX_ENERGY;}

        removeItem(inventory, inventoryCount, ENT_EMERGENCY_TOOLKIT);
        return true;}

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != 3 || currentRoom != 4) {return false;}

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {return false;}

        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        return true;}
    return false;}

bool handleUnlockCabinetCommand(const char* code,int currentFloor,int currentRoom,bool objectives[NUM_OBJECTIVES],int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount){

    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {return false;}
    bool foundControlPanel = false;
    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] ==ENT_CONTROL_PANEL) {foundControlPanel = true;}}

    if (!foundControlPanel || objectives[OBJ_CABINET_UNLOCKED]) {return false;}
    if (!verifyCabinetCode(code, objectives)) {return false;}
    objectives[OBJ_CABINET_UNLOCKED] = true;
    score = score + SCORE_CABINET_UNLOCK;
    return true;}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (energy <= 0 || time <= 0) {return true;}
    if (objectives[OBJ_MISSION_WON] ||objectives[OBJ_MISSION_FAILED]) {return true;}
    return false;}

// controls player actions, state of game, and mission progress and runs main game
void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
                     
cout << "==================================" << endl;
cout << "       THE LAST TRAIN" << endl;
cout << "==================================" << endl;
cout << "Mission started" << endl;
bool run = true;
while (run) {renderAsciiBuilding(playerFloor, playerRoom);
cout << "Current Floor: " << playerFloor << endl;
cout << "Current Room: " << playerRoom << endl;
cout << "Energy: " << energy << endl;
cout << "Time: " << time << endl;
cout << "Score: " << score << endl;

cout << endl;
cout << "1. Move" << "  ";
cout << "2. Inspect" << "  ";
cout << "3. Collect" << "  ";
cout << "4. Use Item" <<"  ";
cout << "5. Unlock Cabinet" << "  ";
cout << "6. Save Game" << "  ";
cout << "7. Load Game" <<"  ";
cout << "8. Exit" << endl;
int choice;
cout << "Enter your choice: ";
cin >> choice;
if (choice == 8) {run = false;}
else if (choice < 1 || choice > 8) {
cout << "Invalid choice. try again" << endl;}
else if (choice == 1) {
    int targetFloor, targetRoom;
    cout << "Enter target floor: ";
    cin >> targetFloor;
    cout << "Enter target room: ";
    cin >> targetRoom;
    handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,energy, time,horizontalConn,inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
}
else if (choice == 2) {
handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],objectives, score);
}
else if (choice == 3) {
char itemSymbol;
cout << "Enter item symbol to collect: ";
cin >> itemSymbol;
handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], inventory, inventoryCount, objectives);
}
else if (choice == 4) {
char itemSymbol;
cout << "Enter item symbol to use: ";
cin >> itemSymbol;
handleUseCommand(itemSymbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
}
else if (choice == 5) {
char code[10];
cout << "Enter cabinet code: ";
cin >> code;
handleUnlockCabinetCommand(code, playerFloor, playerRoom,objectives, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
}
else if (choice == 6) {
    if (saveGameStateToFile(saveFileName, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) {
    cout << "Game saved successfully" << endl;}
    else {cout << "Unable to save game" << endl;}
}
else if (choice == 7) {
    if (loadGameStateFromFile(saveFileName, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) {
        cout << "Game loaded successfully" << endl; }
    else {
        cout << "Unable to load game" << endl; }
}
if (checkEndConditions(energy, time, objectives)){ run = false;}
}
bool victory = objectives[OBJ_MISSION_WON];
writeGameSummaryReport(summaryFileName, score, energy,time, objectives, victory);
}

                  
