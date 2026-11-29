// File persistence for savegame.txt and game_summary.txt using primitive variables
#include<iostream>
#include<fstream>
#include<cstring>
#include "../../include/logger.h"
#include "../../include/util.h"
#include"../../include/level.h"

using namespace std;

bool readNumber(const char* text, int& out);
bool readYesNo(const char* text, bool& out);

void writeGameSummaryReport(const char* filename, int score, int remainingEnergy, int remainingTime, const bool objectives[NUM_OBJECTIVES], bool victory) {
   
    ofstream newfile(filename);

    if (!newfile){
        cout<<"Error while opening file "<<filename<<endl;
        return;
    }

    newfile<<"The Last Train . Game Summary"<<endl;
    
    if (victory == true){
        newfile<<"You WON, Congratulations!"<<endl;
    }else{
        newfile<<"Better Luck Next Time"<<endl;
    }

    newfile<<"Final Score: "<<score<<" / 520"<<endl;
    newfile<<"Remaining Energy: "<<remainingEnergy<<endl;
    newfile<<"Remaining time: "<<remainingTime<<endl;
    
    const char* objNames[NUM_OBJECTIVES] = {"Master Key collected", "Clue digit 4 found", "Clue digit 2 found", "Clue digit 7 found", "Cabinet unlocked", "Train Key acquired", "Fuse collected", "Fuse installed", "Lift Pass collected", "Lift 2 activated", "Passenger rescued", "Cat Carrier collected", "Cat secured", "Train prepared", "Mission won", "Mission failed"};
    int count = 0;
    
    newfile<<"SESSION AUDIT: OBJECTIVES"<<endl;

    const int NUM_MAIN_OBJECTIVES = 11;
    const int mainObjectives[NUM_MAIN_OBJECTIVES] = {OBJ_MASTER_KEY, OBJ_CLUE_4, OBJ_CLUE_2, OBJ_CLUE_7, OBJ_CABINET_UNLOCKED, OBJ_TRAIN_KEY, OBJ_FUSE_INSTALLED, OBJ_LIFT_PASS, OBJ_PASSENGER_RESCUED, OBJ_CAT_SECURED, OBJ_TRAIN_PREPARED};

    for (int i = 0; i < NUM_MAIN_OBJECTIVES; i++){
        int index = mainObjectives[i];
        if (objectives[index]){
            newfile<<"Completed "<<objNames[index]<<endl;
            count++;
        }else{
            newfile<<"Not Done  "<<objNames[index]<<endl;
        }
    }
    newfile<<"Objectives Completed: "<<count<<" / "<<NUM_MAIN_OBJECTIVES<<endl;

    newfile.close();
}

bool saveGameStateToFile(const char* filename, int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    
    ofstream newfile(filename);

    if (!newfile){
        cout<<"Error while opening file "<<filename<<endl;
        return false;
    }

    newfile<<"PLAYER FLOOR: "<<playerFloor<<endl;
    newfile<<"PLAYER ROOM: "<<playerRoom<<endl;
    newfile<<"ENERGY: "<<energy<<endl;
    newfile<<"TIME: "<<time<<endl;
    newfile<<"SCORE: "<<score<<endl;
    newfile<<"EMERGENCY TRIPS: "<<emergencyTripsLeft<<endl;

    newfile<<"INVENTORY: ";
    if (inventoryCount == 0){
        newfile<<"NONE"<<endl;
    }else{
        for (int i = 0; i < inventoryCount; i++){
            newfile<<inventory[i];
        }
        newfile<<endl;
    }

    newfile<<"OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++){
        if (objectives[i]){
            newfile<<'1';
        }else{
            newfile<<'0';
        }
    }
    newfile<<endl;

    for (int i = 0; i < NUM_FLOORS; i++){
        for (int j = 0; j < ROOMS_PER_FLOOR; j++){
            newfile<<"F-"<<i + 1<<"_R-"<<j + 1<<": ";
            if (entityCounts[i][j] == 0){
                newfile<<"NONE"<<endl;
            }else{
                for (int k = 0; k < entityCounts[i][j]; k++){
                    newfile<<roomEntities[i][j][k];
                }
                newfile<<endl;
            }
        }
    }

    newfile.close();

    return true;
}

bool loadGameStateFromFile(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

    ifstream file(filename);
    if(!file){
        return false;
    }
  
    for(int i = 0; i < NUM_FLOORS; i++){
        for(int j = 0; j < ROOMS_PER_FLOOR; j++){
            for(int k = 0; k < MAX_ENTITIES_PER_ROOM; k++){
                roomEntities[i][j][k] = ENT_NONE;
            }
        }
    }
    
    for(int i = 0; i < NUM_FLOORS; i++){
        for(int j = 0; j < ROOMS_PER_FLOOR; j++){
            entityCounts[i][j] = 0;
        }
    }
    
    for(int i = 0; i < MAX_INVENTORY_CAPACITY; i++){
        inventory[i] = ENT_NONE;
    }
    
    inventoryCount = 0;
    int mainKeysCount = 0;
    int roomCount = 0;
    char line[MAX_LINE_LEN];
    int lineNo = 0;
    
    while(file.getline(line, MAX_LINE_LEN)){
        lineNo++;
        trimWhitespace(line);
    
        if(line[0] == '\0'){
            continue;
        }
    
        char* colon = strchr(line, ':');
        if(colon == nullptr){
            file.close();
            return false;
        }
    
        *colon = '\0';
        char* key = line;
        char* value = colon + 1;
    
        trimWhitespace(key);
        trimWhitespace(value);
    
        bool ok = true;
    
        if(stringEquals(key, "PLAYER FLOOR")){
            ok = readNumber(value, playerFloor);
        
            if(ok && (playerFloor < 1 || playerFloor > NUM_FLOORS)){
                ok = false;
            }
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "PLAYER ROOM")){
            ok = readNumber(value, playerRoom);
        
            if(ok && (playerRoom < 1 || playerRoom > ROOMS_PER_FLOOR)){
                ok = false;
            }
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "ENERGY")){
            ok = readNumber(value, energy);
        
            if(ok && energy > MAX_ENERGY){
                ok = false;
            }
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "TIME")){
            ok = readNumber(value, time);
        
            if(ok && time > MAX_TIME){
                ok = false;
            }
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "SCORE")){
            ok = readNumber(value, score);
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "EMERGENCY TRIPS")){
            ok = readNumber(value, emergencyTripsLeft);
        
            if(ok && emergencyTripsLeft > 3){
                ok = false;
            }
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "INVENTORY")){
            if(!stringEquals(value, "NONE")){
                int len = static_cast<int>(strlen(value));
        
                if(len > MAX_INVENTORY_CAPACITY){
                    ok = false;
                }else{
                    for(int i = 0; i < len; i++){
                        if(stringEquals(getEntityName(value[i]), "Unknown")){
                            ok = false;
                            break;
                        }
                        inventory[inventoryCount] = value[i];
                        inventoryCount++;
                    }
                }
            }
        
            if(ok){
                mainKeysCount++;
            }
        }else if(stringEquals(key, "OBJECTIVES")){
            int len = static_cast<int>(strlen(value));
        
            if(len != NUM_OBJECTIVES){
                ok = false;
            }else{
                for(int i = 0; i < NUM_OBJECTIVES; i++){
                    if(value[i] == '1'){
                        objectives[i] = true;
                    }else if(value[i] == '0'){
                        objectives[i] = false;
                    }else{
                        ok = false;
                        break;
                    }
                }
            }
        
            if(ok){
                mainKeysCount++;
            }
        
        }else if(static_cast<int>(strlen(key)) == 7 && key[0] == 'F' && key[1] == '-' && key[3] == '_' && key[4] == 'R' && key[5] == '-'){
            int floor = key[2] - '0';
            int room = key[6] - '0';
        
            if(floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR){
                ok = false;
            }else{
                int f = floor - 1;
                int r = room - 1;
        
                if(!stringEquals(value, "NONE")){
                    int len = static_cast<int>(strlen(value));
                    for(int i = 0; i < len; i++){
        
                        if(stringEquals(getEntityName(value[i]), "Unknown") || entityCounts[f][r] >= MAX_ENTITIES_PER_ROOM){
                            ok = false;
                            break;
                        }
        
                        roomEntities[f][r][entityCounts[f][r]] = value[i];
                        entityCounts[f][r]++;
                    }
                }
            }
        
            if(ok){
                roomCount++;
            }
        
        }else{
            cout<<"Error: unknown key '"<<key<<"' on line "<<lineNo<<endl;
            file.close();
            return false;
        }
        
        if(!ok){
            cout<<"Error: invalid value for key '"<<key<<"' on line "<<lineNo<<endl;
            file.close();
            return false;
        }
    }
    file.close();
    
    if(mainKeysCount != 8 || roomCount != 20){
        return false;
    }
    
    return true;
}