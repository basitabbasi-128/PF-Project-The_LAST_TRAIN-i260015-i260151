#include "physics.h"
#include "util.h"
#include "switches.h"
// Movement validation and resource adjustments without structures

// these connection types are only used by this file 
static const char STAIRS_CONN = 'S';
static const char LIFT1_CONN = '1';
static const char LIFT2_CONN = '2';

// check if two rooms are connected and gives the connection type
// it also identifies doors windows chairs and lift
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {

                         outConnType = CONN_NONE;
                         if (fromF < 1 || fromF > NUM_FLOORS ||
                         toF < 1 || toF > NUM_FLOORS ||
                         fromR < 1 || fromR > ROOMS_PER_FLOOR ||
                         toR < 1 || toR > ROOMS_PER_FLOOR) {
                         return false; }
                       // checks connections between adjacent rooms on the same floor
                         if (fromF == toF && (fromR + 1 == toR || toR + 1 == fromR)) {
                         int roomIndex = fromR - 1;
                         if (toR < fromR)
                         roomIndex = toR - 1;
                         outConnType = horizontalConn[fromF - 1][roomIndex];
                         if (outConnType == CONN_NONE || outConnType == CONN_SOLID_WALL) return false;

                         return true;
                         }
                        // checks connection between stairs
                       if (fromR == 1 && toR == 1) {
                       if ((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1) ||
                       (fromF == 2 && toF == 3) || (fromF == 3 && toF == 2) ||
                       (fromF == 4 && toF == 5) || (fromF == 5 && toF == 4)) {
                       outConnType = 'S';
                       return true; }}
                       // checks Lift 1 connection
                      bool fromLift1Room = (fromR == 2 || fromR == 3);
                      bool toLift1Room = (toR == 2 || toR == 3);
                      if (((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1)) && fromLift1Room && toLift1Room) {
                      outConnType = '1';
                      return true;}
                      // checks Lift 2 connection
                     if (fromR == 4 && toR == 4 && fromF != toF) {
                     bool validFromFloor = (fromF == 2 || fromF == 4 || fromF == 5);
                     bool validToFloor = (toF == 2 || toF == 4 || toF == 5);
                     if (validFromFloor && validToFloor) {
                     outConnType = '2';
                    return true;}}

                    return false;
                    }

                         // takes coonection type and checks if palyer is allowed to pass through it or not, it also checks required items in inventory,remaining emergency trips, if lift 2 is operational
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
                 {
                   if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) return false;
                   if (connType == CONN_SOLID_WALL) return false;
                   if (connType == CONN_DOOR) return true;
                   if (connType == CONN_WINDOW) return true;
                   if (connType == CONN_LOCKED_DOOR)
                   return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
                   if (connType == STAIRS_CONN) return true;
                   if (connType == LIFT1_CONN) return true;
                   if (connType == LIFT2_CONN) return lift2Operational || emergencyTripsLeft > 0;

                   return false;
                  }
// updates players energy and time when they gain or lose resources
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime){
  energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
  time = clampInt(time + deltaTime, 0, MAX_TIME);
}
//updates players score by adding or subtracting the given score
void applyScoreDelta(int& score, int deltaScore){
  score = score + deltaScore;
}
//checks if the particular item exists in palyers inventory
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol){
  int i = 0;
  while (i < inventoryCount){
    if (inventory[i] == itemSymbol) return true;
    i++; }
return false;
}
//adds item in players inventory and increses inventory count 
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
  if (inventoryCount >= MAX_INVENTORY_CAPACITY) return false;
  inventory[inventoryCount] = itemSymbol;
  inventoryCount++;
  return true;
}
// it removes a particular item from players inventory
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
  for (int i = 0; i < inventoryCount; i++){
    if (inventory[i] == itemSymbol){
      for (int j = i; j < inventoryCount - 1; j++) inventory[j] = inventory[j+1];
      inventoryCount--;
      return true;}
  }
  return false;
}