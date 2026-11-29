#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"




bool handleCollectCommand(char itemSymbol,int currentFloor,int currentRoom,int& energy,int& time,int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {return false;}
    int itemIndex = -1;
    for (int i = 0; i < entityCount; i++) {if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol) {itemIndex = i;break;}}

    if (itemIndex == -1 ||inventoryCount >= MAX_INVENTORY_CAPACITY) {return false;}
        if (!addItem(inventory, inventoryCount, itemSymbol)) {return false;}

    for (int i = itemIndex; i < entityCount - 1; i++) {roomEntities[currentFloor - 1][currentRoom - 1][i] =roomEntities[currentFloor - 1][currentRoom - 1][i + 1];}
    entityCount--;
    roomEntities[currentFloor - 1][currentRoom - 1][entityCount] =' ';
    applyResourceDelta(energy, time,COST_ITEM_PICKUP_ENERGY,COST_ITEM_PICKUP_TIME);

    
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
    score += SCORE_CABINET_UNLOCK;
    return true;}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (energy <= 0 || time <= 0) {return true;}
    if (objectives[OBJ_MISSION_WON] ||objectives[OBJ_MISSION_FAILED]) {return true;}
    return false;}
