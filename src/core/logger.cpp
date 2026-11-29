#include "logger.h"
#include "util.h"
#include <fstream>
using namespace std;
// File persistence for savegame.txt and game_summary.txt using primitive variables

//saves current game into file
//store player position,energy,time,score,inventory,obkjectives,and room entoties
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
                            ofstream file(filename);
                            if (!file) return false;
                            if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) return false;
                            file << "playerfloor " << playerFloor << endl;
                            file << "playerroom " << playerRoom << endl;
                            file << "energy " << energy << endl;
                            file << "time " << time << endl;
                            file << "score " << score << endl;
                             file << "emergencytripsleft " << emergencyTripsLeft << endl;
                            file << "inventorycount " << inventoryCount << endl;
                            file << "inventory";
                            for (int i = 0; i < inventoryCount; i++) {file << " " << inventory[i];}
                            file << endl;
                            file << "objectives";
                            for (int i = 0; i < NUM_OBJECTIVES; i++){ file << " " << objectives[i];}
                            file << endl;
                            file << "entitycounts" << endl;
                            for (int i = 0; i < NUM_FLOORS; i++) {
                              for (int j = 0; j < ROOMS_PER_FLOOR; j++) {
                                 if (entityCounts[i][j] < 0 || entityCounts[i][j] > MAX_ENTITIES_PER_ROOM) return false;
                                }} 
                            for (int i = 0; i < NUM_FLOORS; i++){
                              for (int j = 0; j < ROOMS_PER_FLOOR; j++) {file << entityCounts[i][j] << " ";}
                              file << endl;}
                            file << "roomentities" <<  endl;
                            for (int i = 0; i < NUM_FLOORS; i++){
                                for (int j = 0; j < ROOMS_PER_FLOOR; j++){
                                    for (int k = 0; k < entityCounts[i][j]; k++){file << roomEntities[i][j][k] << " ";}
                                    file << endl;
                                   }
                             }
                           file.close();
                           if (!file) return false;
                           return true;
                           }
      // it loads the saved game from file
//  it restores  player position,energy,time,score,inventory,obkjectives,and room entities
// it checks inventory and entity counts to avoid invalid array access                         
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
                             ifstream file(filename);    
                             if (!file) return false;
                             char label[MAX_NAME_LEN];
                             file >> label >> playerFloor;
                             file >> label >> playerRoom;
                             if (playerFloor < 1 || playerFloor > NUM_FLOORS) return false;
                             if (playerRoom < 1 || playerRoom > ROOMS_PER_FLOOR) return false;
                             file >> label >> energy;
                             file >> label >> time;
                             file >> label >> score;
                             file >> label >> emergencyTripsLeft;
                             file >> label >> inventoryCount;
                             if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) return false;    
                             file >> label;
                             for (int i = 0; i < inventoryCount; i++) {file >> inventory[i];}
                             file >> label;
                             for (int i = 0; i < NUM_OBJECTIVES; i++) {file >> objectives[i];}
                             file >> label;
                             for (int i =0; i < NUM_FLOORS; i++){
                              for (int j = 0; j < ROOMS_PER_FLOOR; j++){ file >> entityCounts[i][j];
                              if (entityCounts[i][j] < 0 || entityCounts[i][j] > MAX_ENTITIES_PER_ROOM) return false;}
                             }
                             file >> label;
                             for (int i = 0; i < NUM_FLOORS; i++){
                              for (int j = 0; j < ROOMS_PER_FLOOR; j++){
                                for (int k = 0; k < entityCounts[i][j]; k++){
                                  file >> roomEntities[i][j][k];
                                  }}}   
                              if (file.fail()) return false;
                              file.close(); 
                              return true;
                            }
// write final summary 
//  it calculate player score, remaining energy and time,completed objectives and final result
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory){
                               ofstream file(filename);   
                               if (!file) return;
                               file << "--------------------------------------" << endl;
                               file << "     THE_LAST_TRAIN_FINAL_SUMMARY     " << endl;
                               file << "--------------------------------------" << endl;
                               file << "score: " << score << endl;
                               file << "remaining energy: " << remainingEnergy << endl;
                               file << "remaining time: " << remainingTime << endl;
                               file << "Objectives Completed:" << endl;
                               static const char* objectiveNames[NUM_OBJECTIVES] = {
                                   "Master Key collected", "Clue digit 4 found", "Clue digit 2 found", "Clue digit 7 found",
                                   "Cabinet unlocked (427)", "Train Key acquired", "Fuse collected", "Fuse installed",
                                   "Lift Pass collected", "Lift 2 active", "Passenger rescued", "Cat Carrier collected",
                                   "Cat secured", "Train prepared and boarded", "Mission won", "Mission failed"};
                               for (int i = 0; i < NUM_OBJECTIVES; i++) {
                                   file << (objectives[i] ? "[X] " : "[ ] ") << objectiveNames[i] << endl;}
                               if (victory) file << "Final result : VICTORY" << endl;
                               else file << "Final Result: DEFEAT" << endl;
                               file.close();
                              }                            


                         