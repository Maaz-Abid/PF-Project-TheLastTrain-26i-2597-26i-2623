// Modular implementation using primitive arrays for map parsing and verification
#include<iostream>
#include<fstream>
#include"../../include/level.h"
#include"../../include/util.h"
#include<cstring>
#include<cstdlib>

using namespace std;

const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:
            return "Master Key";
        case ENT_ENERGY_PACK:
            return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT:
            return "Emergency Toolkit";
        case ENT_CLUE_4:
            return "Clue Digit 4";
        case ENT_FUSE:
            return "Fuse";
        case ENT_CAT:
            return "Cat";
        case ENT_CONTROL_PANEL:
            return "Control Panel";
        case ENT_LIFT_PASS:
            return "Lift Pass";
        case ENT_PASSENGER:
            return "Injured Passenger";
        case ENT_MEDICAL_KIT:
            return "Medical Kit";
        case ENT_EMERGENCY_CARD:
            return "Emergency Access Card";
        case ENT_CLUE_2:
            return "Clue Digit 2";
        case ENT_CLUE_7:
            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY:
            return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:
            return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN:
            return "Observation Token";
        default:
            return "Unknown";
    }
}

void lineEnd(char* ch){
    int len = static_cast<int>(strlen(ch));
    
    while (len > 0 && (ch[len - 1] == '\n' || ch[len - 1] == '\r' || ch[len - 1] == ' '  || ch[len - 1] == '\t')){
        ch[len - 1] = '\0';
        len--;
    }
}

bool isRoomNameLine(const char* compLine){
    int a = static_cast<int>(strlen(compLine));
    
    if (a <= 56){
        return false;
    }

    bool elegcheck = compLine[10] == 'F' && compLine[11] >= '0' && compLine[11] <= '9' && compLine[12] == '-' && compLine[13] == 'R' && compLine[14] >= '0' && compLine[14] <= '9';
    
    return elegcheck;
}

bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

    for (int i = 0; i < NUM_FLOORS; i++){
        for(int j = 0; j < ROOMS_PER_FLOOR - 1; j++){
            horizontalConn[i][j] = CONN_NONE;
        }
    }

    for (int i = 0; i < NUM_FLOORS; i++){
        for(int j = 0; j < ROOMS_PER_FLOOR; j++){
            for(int k = 0; k < MAX_ENTITIES_PER_ROOM; k++){
                roomEntities[i][j][k] = ENT_NONE;
            }
        }
    }

    for (int i = 0; i < NUM_FLOORS; i++){
        for(int j = 0; j < ROOMS_PER_FLOOR; j++){
            entityCounts[i][j] = 0;
        }
    }

    ifstream file(filename);
    if(!file){
        cout<<"Error while opening the file: "<<filename<<endl;
        return false;
    }

    bool floorLoaded[NUM_FLOORS] = {false, false, false, false, false};
    int floorCount = 0;
    char line[MAX_LINE_LEN];
    char itemLine[MAX_LINE_LEN];
    int borderPosition[ROOMS_PER_FLOOR + 1] = {8, 20, 32, 44, 56};
    int roomLinks[ROOMS_PER_FLOOR - 1] = {20, 32, 44};

    while (file.getline(line, MAX_LINE_LEN)){
        lineEnd(line);

        if(floorCount > 0 && line[0] == '\0'){
            break;
        }

        if (!isRoomNameLine(line)){
            continue;
        }

        int floor = line[11] - '0';

        if (floor < 1 || floor > NUM_FLOORS){
            cout<<"Error: Invalid floor number."<<endl;
            
            file.close();
            
            return false;
        }

        int ind = floor - 1;

        if (floorLoaded[ind] == true){
            cout<<"Error: Floor "<<floor<<" appears twice"<<endl;
            
            file.close();
            
            return false;
        }

        floorLoaded[ind] = true;
        floorCount++;

        for(int i = 0; i < ROOMS_PER_FLOOR - 1; i++){
            char storeLinks = line[roomLinks[i]];
            
            if (storeLinks == 'D' || storeLinks == 'W' || storeLinks == 'L' || storeLinks == '#'){
                horizontalConn[ind][i] = storeLinks;
            }else if(storeLinks == '1'){
                horizontalConn[ind][i] = CONN_NONE;
            }else{
                cout<<"Error: no such link exists on floor "<<floor<<endl;
                
                file.close();

                return false;
            }           
        }

        if (!file.getline(itemLine, MAX_LINE_LEN)){
            cout<<"Error: Unexpected end of file while reading items on floor "<<floor<<endl;
            file.close();
            return false;
        }

        lineEnd(itemLine);
        int itemLineLen = static_cast<int>(strlen(itemLine));

        for (int i = 0; i < ROOMS_PER_FLOOR; i++){
            for (int pos = borderPosition[i] + 1; pos < borderPosition[i + 1]; pos++){
                if (pos >= itemLineLen){
                    break;
                }

                char symbol = itemLine[pos];

                if (symbol == ' '){
                    continue;
                }

                if (strcmp(getEntityName(symbol), "Unknown") == 0){
                    cout<<"Error: Unknown item symbol on floor "<<floor<<", room "<<(i + 1)<<endl;
                    file.close();
                    return false;
                }

                if (entityCounts[ind][i] >= MAX_ENTITIES_PER_ROOM){
                    cout<<"Error: Too many items in room "<<(i + 1)<<" on floor "<<floor<<endl;
                    file.close();
                    return false;
                }

                roomEntities[ind][i][entityCounts[ind][i]] = symbol;
                entityCounts[ind][i]++;
            }
        }
        
        // cout<<"Found floor "<<floor<<endl;
    }
    file.close();

    for (int i = 0; i < NUM_FLOORS; i++){
        if (!floorLoaded[i]){
            cout<<"Error: Floor "<<i+1<<" is missing from the map."<<endl;
            return false;
        }
    }

    if (entityCounts[0][3] >= MAX_ENTITIES_PER_ROOM){
        cout<<"Error: No 2nd energy pack in room."<<endl;
        return false;
    }
    roomEntities[0][3][entityCounts[0][3]] = ENT_ENERGY_PACK;
    entityCounts[0][3]++;

    return true;
}


bool readNumber(const char* text, int& out) {
    int len = static_cast<int>(strlen(text));

    if(len == 0 || len > 6){
        return false;
    }

    for (int i = 0; i < len; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }

    out = atoi(text);
    return true;
}

bool readYesNo(const char* text, bool& out) {
    if (stringEquals(text, "YES")) {
        out = true;
        return true;
    }

    if (stringEquals(text, "NO")) {
        out = false;
        return true;
    }

    return false;
}

bool loadInitialState(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft){   

    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;

    for(int i = 0; i < MAX_INVENTORY_CAPACITY; i++){
        inventory[i] = ENT_NONE;
    }
    inventoryCount = 0;

    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }
    emergencyTripsLeft = 0;

    ifstream file(filename);
    if (!file) {
        cout<<"Error: Could not open file "<<filename<<endl;
        return false;
    }

    char line[MAX_LINE_LEN];
    int lineNo = 0;

    while (file.getline(line, MAX_LINE_LEN)){
        lineNo++;
        trimWhitespace(line);

        if(line[0] == '\0'){
            continue;
        }

        char* col = strchr(line, ':');
        if(col == nullptr){
            cout<<"Error: Invalid format (missing ':') on line "<<lineNo<<endl;
            file.close();
            return false;
        }

        *col = '\0';
        char* key = line;
        char* value = col + 1;

        trimWhitespace(key);
        trimWhitespace(value);

        bool ok = true;

        if(stringEquals(key, "GAME_STATUS")){
            ok = stringEquals(value, "NOT_STARTED");
        }else if(stringEquals(key, "START_ROOM")){
            ok = stringEquals(value, "PLAYER_SELECTS");
        }else if(stringEquals(key, "INITIAL_ENERGY")){
            ok = readNumber(value, energy);
            if(ok && energy > MAX_ENERGY){
                ok = false;
            }
        }else if(stringEquals(key, "INITIAL_TIME")){
            ok = readNumber(value, time);
            if(ok && time > MAX_TIME){
                ok = false;
            }
        }else if(stringEquals(key, "INITIAL_SCORE")){
            ok = readNumber(value, score);
        }else if(stringEquals(key, "MAX_ENERGY")){
            int check;
            ok = readNumber(value, check);
            if(ok && check != MAX_ENERGY){
                ok = false;
            }
        }else if(stringEquals(key, "MAX_TIME")){
            int check;
            ok = readNumber(value, check);
            if(ok && check != MAX_TIME){
                ok = false;
            }
        }else if(stringEquals(key, "INITIAL_INVENTORY")){
            ok = stringEquals(value, "NONE");
        }else if(stringEquals(key, "CLUES_COLLECTED")){
            ok = stringEquals(value, "NONE");
        }else if(stringEquals(key, "PASSENGER_RESCUED")){
            ok = readYesNo(value, objectives[OBJ_PASSENGER_RESCUED]);
        }else if(stringEquals(key, "CAT_RESCUED")){
            ok = readYesNo(value, objectives[OBJ_CAT_SECURED]);
        }else if(stringEquals(key, "CABINET_UNLOCKED")){
            ok = readYesNo(value, objectives[OBJ_CABINET_UNLOCKED]);
        }else if(stringEquals(key, "TRAIN_KEY_COLLECTED")){
            ok = readYesNo(value, objectives[OBJ_TRAIN_KEY]);
        }else if(stringEquals(key, "FUSE_INSTALLED")){
            ok = readYesNo(value, objectives[OBJ_FUSE_INSTALLED]);
        } else if(stringEquals(key, "LIFT_PASS_COLLECTED")){
            ok = readYesNo(value, objectives[OBJ_LIFT_PASS]);
        }else if(stringEquals(key, "TRAIN_PREPARED")){
            ok = readYesNo(value, objectives[OBJ_TRAIN_PREPARED]);
        }else if(stringEquals(key, "PLAYER_AT_TRAIN")){
            bool atTrain;
            ok = readYesNo(value, atTrain);
        }else{
            cout<<"Error: unknown key '"<<key<<"' on line "<<lineNo<<endl;
            file.close();
            return false;
        }

        if(!ok){
            cout<<"Error: invalid value '"<<value<<"' for key '"<<key<<"' on line "<<lineNo<<endl;
            file.close();
            return false;
        }
    }

    file.close();
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){
    (void)horizontalConn;

    if (startFloor < 1 || startFloor > NUM_FLOORS) {
        return false;
    }

    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    return true;
}