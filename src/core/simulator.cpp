#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <iomanip>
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
                         applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
                         // Lift 2 not repaired yet: this trip uses up one emergency trip
                         if (ctype == '2' && !lift2Operational) {
                         emergencyTripsLeft--;
                         cout << "Emergency trip used. Trips left: " << emergencyTripsLeft << endl;}}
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
                            // things that are part of the building cannot be picked up
                            if (itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CAT || itemSymbol == ENT_CONTROL_PANEL) {
                            cout << "That cannot be picked up. Use the right item on it instead." << endl;
                            return false;}
                            if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
                            cout << "Clue digits cannot be picked up. Inspect the room to discover them." << endl;
                            return false;}
                            if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
                            cout << "The cabinet is locked. Unlock it first with option 5." << endl;
                            return false;}
                            // Energy Pack, Emergency Toolkit and Observation Token work instantly and are never stored
                            bool isInstantItem = (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN);
                            if (!isInstantItem && (inventoryCount < 0 ||inventoryCount >= MAX_INVENTORY_CAPACITY)) {
                            cout << "Inventory is full or invalid" << endl;
                            return false;}
                            if (energy <= 0 || time <= 0) {
                            cout << "Not enough resources to collect" << endl;
                            return false;}
                            if (!isInstantItem && !addItem(inventory, inventoryCount, itemSymbol)) {
                            cout << "Unable to collect item" << endl;
                            return false;}
                            int i = itemindex;
                            while (i < entityCount - 1){
                            roomEntities[currentFloor - 1][currentRoom - 1][i] = roomEntities[currentFloor - 1][currentRoom - 1][i + 1];
                            i++;}
                            entityCount--;
                            applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
                            // instant bonuses are applied right after the pickup cost (clamped to 0..100)
                            if (itemSymbol == ENT_ENERGY_PACK) {
                            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
                            cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy." << endl;}
                            else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
                            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
                            cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy." << endl;}
                            else if (itemSymbol == ENT_OBSERVATION_TOKEN) {
                            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
                            cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time." << endl;}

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
                            else if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_TRAIN_KEY]) {
                            objectives[OBJ_TRAIN_KEY] = true;
                            applyScoreDelta(score, SCORE_TRAIN_KEY);
                            cout << "You took the Train Key from the cabinet!" << endl;}
                            cout << "Item collected successfully." << endl;

                            return true;
                          }


// handles using an item from the inventory
// Medical Kit rescues the passenger, Cat Carrier secures the cat,
// Fuse repairs the lift, Train Key prepares and boards the train
bool handleUseCommand(char itemSymbol,int currentFloor,int currentRoom,int& energy,int& time,int& score,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    // the player may type the symbol of the passenger or the cat instead of the tool
    if (itemSymbol == ENT_PASSENGER) {itemSymbol = ENT_MEDICAL_KIT;}
    else if (itemSymbol == ENT_CAT) {itemSymbol = ENT_CAT_CARRIER;}

    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        cout << "You do not have that item in your inventory." << endl;
        return false;}

    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        removeItem(inventory, inventoryCount, ENT_ENERGY_PACK);
        return true;}

    if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        removeItem(inventory, inventoryCount, ENT_EMERGENCY_TOOLKIT);
        return true;}

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != 3 || currentRoom != 4) {
            cout << "The Fuse must be installed at the Control Panel in F3-R4." << endl;
            return false;}
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            cout << "The Fuse is already installed." << endl;
            return false;}
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        cout << "Fuse installed. Lift 2 will work once you also hold the Lift Pass." << endl;
        return true;}

    if (itemSymbol == ENT_MEDICAL_KIT) {
        if (currentFloor != 4 || currentRoom != 1) {
            cout << "The injured passenger is in F4-R1." << endl;
            return false;}
        if (objectives[OBJ_PASSENGER_RESCUED]) {
            cout << "The passenger is already rescued." << endl;
            return false;}
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        cout << "You treated the passenger. Passenger rescued!" << endl;
        return true;}

    if (itemSymbol == ENT_CAT_CARRIER) {
        if (currentFloor != 3 || currentRoom != 3) {
            cout << "The stranded cat is in F3-R3." << endl;
            return false;}
        if (objectives[OBJ_CAT_SECURED]) {
            cout << "The cat is already secured." << endl;
            return false;}
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        cout << "You put the cat in the carrier. Cat secured!" << endl;
        return true;}

    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor != 5 || currentRoom != 2) {
            cout << "The train is at the Boarding Platform, F5-R2." << endl;
            return false;}
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
            cout << "The train cannot leave yet:";
            if (!objectives[OBJ_PASSENGER_RESCUED]) {cout << " the passenger is not rescued.";}
            if (!objectives[OBJ_CAT_SECURED]) {cout << " the cat is not secured.";}
            cout << endl;
            return false;}
        applyResourceDelta(energy, time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
        if (energy <= 0 || time <= 0) {
            cout << "You ran out of resources before the train could leave." << endl;
            return true;}
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        cout << "Train prepared and boarded! MISSION COMPLETE." << endl;
        return true;}

    cout << "That item cannot be used." << endl;
    return false;}

// handles entering the cabinet code in F5-R1
// the code is accepted only after the clue digits 4, 2 and 7 are found
bool handleUnlockCabinetCommand(const char* code,int currentFloor,int currentRoom,bool objectives[NUM_OBJECTIVES],int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount){

    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {return false;}
    bool foundCabinet = false;
    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == ENT_CABINET_TRAIN_KEY) {foundCabinet = true;}}

    if (currentFloor != 5 || currentRoom != 1) {
        cout << "There is no cabinet here. The cabinet is in F5-R1." << endl;
        return false;}
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already unlocked. Collect the Train Key (^)." << endl;
        return false;}
    if (!foundCabinet) {
        cout << "No cabinet found in this room." << endl;
        return false;}
    if (!verifyCabinetCode(code, objectives)) {
        cout << "Wrong code, or you have not discovered all three clue digits yet." << endl;
        return false;}
    objectives[OBJ_CABINET_UNLOCKED] = true;
    score = score + SCORE_CABINET_UNLOCK;
    cout << "Cabinet unlocked! The Train Key is inside. Collect it with option 3 (symbol ^)." << endl;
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
while (run) {
// Lift 2 works normally only when the fuse is installed and the lift pass is in the inventory
objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_FUSE_INSTALLED] && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
renderAsciiBuilding(playerFloor, playerRoom);
cout << "Current Floor: " << playerFloor << endl;
cout << "Current Room: " << playerRoom << endl;
cout << "Energy: " << energy << endl;
cout << "Time: " << time << endl;
cout << "Score: " << score << endl;
cout << "Inventory: ";
if (inventoryCount == 0) {cout << "Empty";}
for (int i = 0; i < inventoryCount; i++) {cout << getEntityName(inventory[i]) << " ";}
cout << endl;
cout << "Emergency trips left: " << emergencyTripsLeft << endl;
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
// bad input (letters) or end of input must not freeze the loop
string line;
cout << "Enter your choice: ";
if (!getline(cin, line)) {      // input ended, stop the game
    break;
}
 choice = 0;
if (line == "1") choice = 1;
else if (line == "2") choice = 2;
else if (line == "3") choice = 3;
else if (line == "4") choice = 4;
else if (line == "5") choice = 5;
else if (line == "6") choice = 6;
else if (line == "7") choice = 7;
else if (line == "8") choice = 8;
else {cout << "Invalid input. Enter a number from 1 to 8." << endl;
    continue;
}
    if (choice == 8) {run = false;}
else if (choice < 1 || choice > 8) {
cout << "Invalid choice. try again" << endl;}
else if (choice == 1) {
    string floorText, roomText;
cout << "Enter target floor: ";
cin >> floorText;
cout << "Enter target room: ";
cin >> roomText;
if (floorText.size() != 1 || roomText.size() != 1 || floorText[0] < '0' || floorText[0] > '9' || roomText[0] < '0' || roomText[0] > '9') {
    cout << "Invalid floor or room. Numbers only." << endl;
    continue;}
int targetFloor = floorText[0] - '0';
int targetRoom = roomText[0] - '0';
    handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,energy, time,horizontalConn,inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
}
else if (choice == 2) {
handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],objectives, score);
}
else if (choice == 3) {
 int itemSymbol;
string itemText;
cout << "Enter item symbol to collect: ";
cin >> itemText;
 itemSymbol = itemText[0];
if (handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], inventory, inventoryCount, objectives)
    && itemSymbol == ENT_EMERGENCY_CARD) {
    emergencyTripsLeft = emergencyCardTrips;
    cout << "Emergency Access Card: " << emergencyTripsLeft << " emergency trips on Lift 2." << endl;}
}
else if (choice == 4) {
int itemSymbol;
string itemText;
cout << "Enter item symbol to collect: ";
cin >> itemText;
 itemSymbol = itemText[0];  
handleUseCommand(itemSymbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
}
else if (choice == 5) {
char code[10];
cout << "Enter cabinet code: ";
cin >> setw(10) >> code;  
// a successful code entry is a puzzle interaction, so it costs energy and time
if (handleUnlockCabinetCommand(code, playerFloor, playerRoom,objectives, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1])) {
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);}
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
// running out of energy or time before winning fails the mission
if (!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0)) {
    objectives[OBJ_MISSION_FAILED] = true;
    cout << "MISSION FAILED: you ran out of " << (energy <= 0 ? "energy" : "time") << "." << endl;}
if (checkEndConditions(energy, time, objectives)){ run = false;}
}
bool victory = objectives[OBJ_MISSION_WON];
cout << endl << (victory ? "VICTORY!" : "GAME OVER.") << " Final score: " << score << "  Energy left: " << energy << "  Time left: " << time << endl;
cout << "Summary written to " << summaryFileName << endl;
writeGameSummaryReport(summaryFileName, score, energy,time, objectives, victory);
}

                  
