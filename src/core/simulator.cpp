#include "../../include/simulator.h"
#include "../../include/physics.h"
#include "../../include/switches.h"
#include "../../include/logger.h"
#include "../../include/level.h"
#include "../../include/viewer_iface.h"
#include "../../include/util.h"
#include<iostream>
#include<fstream>
#include<sstream>
#include<string>
#include<cstring>
using namespace std;
// Modular simulation loop using primitive variables
static void printHelp() {
    printHeader("COMMANDS");
    cout<< "  MOVE <floor> <room>  - move to an adjacent room (e.g. MOVE 1 2)\n"
        << "  INSPECT              - search the current room for clues/details\n"
        << "  COLLECT <symbol>     - pick up an item lying in the current room\n"
        << "  USE <symbol>         - use an inventory item on the current room's puzzle\n"
        << "  UNLOCK <code>        - enter the security cabinet code (F5-R1 only)\n"
        << "  BOARD                - prepare and board the train (F5-R2 only)\n"
        << "  MAP                  - show the facility map\n"
        << "  STATUS               - show the objectives checklist\n"
        << "  SAVE / LOAD          - save or load your progress\n"
        << "  QUIT                 - exit the simulation\n";
}

static void printSummaryFile(const char* filename){
    ifstream file(filename);
    if(!file){
        cout<<"Could not open "<<filename<<endl;
        return;
    }
    printHeader("GAME SUMMARY");
    char line[MAX_LINE_LEN];
    while(file.getline(line, MAX_LINE_LEN)){
        cout<<line<<endl;
    }
    file.close();
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    return energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED];
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational){
                        if(targetFloor<1 || targetFloor>NUM_FLOORS || targetRoom<1 || targetRoom>ROOMS_PER_FLOOR){
                            cout << "Invalid Room.\n";
                            return 0;
                        }
                        char connType=CONN_NONE;
                        if(!(isDirectlyConnected(currentFloor,currentRoom,targetFloor,targetRoom,horizontalConn,connType))){
                            if(targetFloor==currentFloor && targetRoom==currentRoom){
                                cout << "You are already in F" << targetFloor << "-R" << targetRoom << ".\n";
                                return 0;
                            }
                            cout << "There is no direct path from F" << currentFloor << "-R" << currentRoom
                            << " to F" << targetFloor << "-R" << targetRoom << ".\n";
                            return 0;
                        }
                        if(connType=='2'){
                            if(!(canUseLift2(currentFloor,targetFloor,lift2Operational,emergencyTripsLeft))){
                                cout << "Lift 2 is not operational and you have no emergency trips left.\n";
                                return 0;
                            }
                        }else if(!(canTraverse(targetFloor,targetRoom,connType,inventory, inventoryCount, emergencyTripsLeft, lift2Operational))){
                            if(connType==CONN_LOCKED_DOOR){
                                cout << "That door is locked. You need the Master Key.\n";
                            }else if(connType==CONN_SOLID_WALL){
                                cout << "A solid wall blocks that path.\n";
                            }else{
                                cout << "You can not go that way.\n";
                            }
                            return 0;
                        }
                        int deltaEnergy=0, deltaTime=0;
                        if(connType==CONN_WINDOW){
                            deltaEnergy=COST_MOVE_WINDOW_ENERGY;
                            deltaTime=COST_MOVE_WINDOW_TIME;
                        }else if(connType=='3'){
                            deltaEnergy=COST_MOVE_ORDINARY_ENERGY;
                            deltaTime=COST_MOVE_ORDINARY_TIME;
                        }else if(connType=='1' || connType=='2'){
                            deltaEnergy=COST_MOVE_LIFT_ENERGY;
                            deltaTime=COST_MOVE_LIFT_TIME;
                        }else{
                            deltaEnergy=COST_MOVE_ORDINARY_ENERGY;
                            deltaTime=COST_MOVE_ORDINARY_TIME;
                        }
                        if(connType==CONN_LOCKED_DOOR){
                            deltaEnergy+=COST_ITEM_USE_ENERGY;
                            deltaTime+=COST_ITEM_USE_TIME;
                            cout<<"You use the Master Key to open the locked door.\n";
                        }
                        applyResourceDelta(energy,time,deltaEnergy,deltaTime);
                        if (connType == '2' && !lift2Operational) {
                            emergencyTripsLeft--;
                        }
                        currentFloor=targetFloor;
                        currentRoom=targetRoom;
                       const char* connName = "a connection";
                        if (connType == CONN_DOOR) connName = "a door";
                        else if (connType == CONN_WINDOW) connName = "a window";
                        else if (connType == CONN_LOCKED_DOOR) connName = "the unlocked door";
                        else if (connType == 'S') connName = "the staircase";
                        else if (connType == '1') connName = "Lift 1";
                        else if (connType == '2') connName = "Lift 2";
                        else if (connType == '3') connName = "the lift shaft";

                        cout << "You move to F" << targetFloor << "-R" << targetRoom << " via " << connName << ".\n";
                        return 1;
                       }

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score){
                            if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
                                return 0;
                            }
                            applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
                            const char* entities = roomEntities[currentFloor - 1][currentRoom - 1];
                            bool foundSomethingNew = 0;
                            for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; i++) {
                                char sym = entities[i];
                                int objIdx = -1;
                                if (sym == ENT_CLUE_4){
                                    objIdx = OBJ_CLUE_4;
                                }else if (sym == ENT_CLUE_2){
                                    objIdx = OBJ_CLUE_2;
                                }else if (sym == ENT_CLUE_7){
                                    objIdx = OBJ_CLUE_7;
                                }
                                if (objIdx >= 0 && !objectives[objIdx]) {
                                    objectives[objIdx] = true;
                                    applyScoreDelta(score, SCORE_CLUE_FOUND);
                                    cout << "You discover the " << getEntityName(sym) << "! (+10 score)\n";
                                    foundSomethingNew = 1;
                                }
                            }
                            renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);
                            if (!foundSomethingNew){
                                cout << "(Inspection complete.)\n";
                            }
                            return true;
                        }

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]){
                            if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
                                return 0;
                            }
                            char* entities=roomEntities[currentFloor-1][currentRoom-1];
                            int foundIndex=-1;
                            for(int i=0;i < entityCount && i< MAX_ENTITIES_PER_ROOM;i++){
                                if(itemSymbol==entities[i]){
                                    foundIndex=i;
                                    break;
                                }
                            }
                            if (foundIndex < 0) {
                                cout << "That item is not here.\n";
                                return 0;
                            }
                            if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7 ||
                                itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CAT ||
                                itemSymbol == ENT_CABINET_TRAIN_KEY) {
                                    cout << "You cannot pick that up directly. Try INSPECT, USE or UNLOCK instead.\n";
                                    return 0;
                            }
                            bool AutoConsumed= (itemSymbol==ENT_EMERGENCY_TOOLKIT || itemSymbol==ENT_ENERGY_PACK || itemSymbol==ENT_OBSERVATION_TOKEN);
                            if(!AutoConsumed && inventoryCount>=MAX_INVENTORY_CAPACITY){
                                cout << "Can not pick, Your inventory is full.\n";
                                return 0;
                            }
                            for (int j = foundIndex; j < entityCount - 1; j++){
                                entities[j] = entities[j + 1];
                            }
                            entityCount--;

                            applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

                            if(itemSymbol==ENT_EMERGENCY_TOOLKIT){
                                applyResourceDelta(energy,time,BONUS_EMERGENCY_TOOLKIT,0);
                                cout << "You collect the Emergency Toolkit. (+15 energy)\n";
                            }else if(itemSymbol==ENT_ENERGY_PACK){
                                applyResourceDelta(energy,time,BONUS_ENERGY_PACK,0);
                                cout << "You collect an Energy Pack. (+25 energy)\n";
                            }else if(itemSymbol==ENT_OBSERVATION_TOKEN){
                                applyResourceDelta(energy,time,0,BONUS_OBSERVATION_TOKEN);
                                cout << "You collect the Observation Token. (+15 time)\n";
                            }else{
                                addItem(inventory,inventoryCount,itemSymbol);
                                cout << "You collect the " << getEntityName(itemSymbol) << ".\n";
                                if(itemSymbol==ENT_FUSE){
                                    objectives[OBJ_FUSE_COLLECTED]=1;
                                }else if(itemSymbol==ENT_LIFT_PASS && !(objectives[OBJ_LIFT_PASS])){
                                    objectives[OBJ_LIFT_PASS]=1;
                                    applyScoreDelta(score,SCORE_LIFT_PASS);
                                }else if(itemSymbol==ENT_MASTER_KEY){
                                    objectives[OBJ_MASTER_KEY]=1;
                                    applyScoreDelta(score,SCORE_KEY_COLLECT);
                                }else if(itemSymbol==ENT_CAT_CARRIER){
                                    objectives[OBJ_CAT_CARRIER]=1;
                                }
                            }
                            return 1;
                        }

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]){
                        if(!(hasItem(inventory,inventoryCount,itemSymbol))){
                            cout << "You don't have the item.\n";
                            return 0;
                        }
                        if(itemSymbol==ENT_MEDICAL_KIT){
                            if(currentFloor!=4 || currentRoom!=1){
                                cout << "There is no one here to treat.\n";
                                return 0;
                            }
                            if(objectives[OBJ_PASSENGER_RESCUED]){
                                cout << "The passenger has already been rescued.\n";
                                return 0;
                            }
                            objectives[OBJ_PASSENGER_RESCUED]=1;
                            applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
                            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
                            cout << "You treat and rescue the injured passenger! (+100 score)\n";
                            return 1;
                        }
                        if(itemSymbol==ENT_CAT_CARRIER){
                             if(currentFloor!=3 || currentRoom!=3){
                                cout << "There is no cat here to secure.\n";
                                return 0;
                            }
                            if(objectives[OBJ_CAT_SECURED]){
                                cout << "The cat has already been secured.\n";
                                return 0;
                            }
                            objectives[OBJ_CAT_SECURED]=1;
                            applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
                            applyScoreDelta(score, SCORE_SECURE_CAT);
                            cout << "You Secure the stranded cat in the carrier! (+100 score)\n";
                            return 1;
                        }
                        if(itemSymbol==ENT_FUSE){
                             if(currentFloor!=3 || currentRoom!=4){
                                cout << "There is no control panel here.\n";
                                return 0;
                            }
                            if(installFuseControlPanel(inventory,inventoryCount,objectives,score)){
                                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                                cout << "You insert the fuse into the control panel. Lift 2 is now operational! (+20 score)\n";
                                return 1;
                            }
                            cout << "The fuse cannot be installed here.\n";
                            return 0;
                        }
                        cout << "Nothing Happens.\n";
                        return 0;
                      }

bool handleBoardCommand(int currentFloor, int currentRoom, int& score,
                        bool objectives[NUM_OBJECTIVES]){
                            if(currentFloor!=5 || currentRoom!=2){
                                cout << "The train can only be boarded from the Train Boarding Platform (F5-R2).\n";
                                return 0;
                            }
                            if(!(objectives[OBJ_TRAIN_KEY])){
                                cout << "You need the train key to board the train.\n";
                                return 0;
                            }
                            
                            
                            bool allDone = objectives[OBJ_MASTER_KEY] && objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] &&
                            objectives[OBJ_CLUE_7] && objectives[OBJ_CABINET_UNLOCKED] && objectives[OBJ_TRAIN_KEY] &&
                                objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS] &&
                                objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED];
                            if (!allDone) {
                                cout << "You can't leave yet. Some objectives are still incomplete.\n";
                                return 0;
                            }
                            objectives[OBJ_TRAIN_PREPARED] = true;
                            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
                            cout << "You prepare the final train and board it! (+100 score)\n";
                            objectives[OBJ_MISSION_WON] = 1;
                            applyScoreDelta(score, SCORE_MISSION_VICTORY);
                            cout << "\n*** FULL MISSION VICTORY! THE LAST TRAIN DEPARTS SAFELY! (+100 bonus) ***\n";
                        return 1;
                        }

bool parseRoomId(const char* text, int& floor, int& room){
    if(static_cast<int>(strlen(text)) != 5){
        return false;
    }
    
    if(text[0] != 'F' || text[1] < '1' || text[1] > '5' || text[2] != '-' || text[3] != 'R' || text[4] < '1' || text[4] > '4'){
        return false;
    }
    
    floor = text[1] - '0';
    room = text[4] - '0';
    return true;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    const char* saveFile = "./out/savegame.txt";
    const char* summaryFile = "./out/game_summary.txt";
    int startFloor, startRoom;
    while (true) {
    cout << "Enter the room you want to start from (floor room): ";

    if (cin >> startFloor >> startRoom) {
        cin.ignore(10000, '\n');
        if (validateStartingRoom(startFloor, startRoom, horizontalConn)) {
            break; 
        }
    } else {
        if(cin.eof()){
            return;
        }
        cin.clear();
        cin.ignore(10000, '\n');
    }

    cout << "Invalid starting room.\n";
    }
    playerFloor = startFloor;
    playerRoom = startRoom;
    cout << "\nType HELP for the list of commands.\n";
    bool running = 1;
    bool summaryWritten = false;
    while (running) {
        bool lift2Operational = objectives[OBJ_FUSE_INSTALLED] && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);

        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);

        std::cout << "\nEnter command> (Type help for the list of commands) ";
        std::string lineStr;
        if (!std::getline(std::cin, lineStr)) {
            running = false;
            break;
        }

        char buffer[MAX_LINE_LEN];
        size_t len = lineStr.size() < static_cast<size_t>(MAX_LINE_LEN - 1) ? lineStr.size() : static_cast<size_t>(MAX_LINE_LEN - 1);
        for (size_t i = 0; i < len; i++) buffer[i] = lineStr[i];
        buffer[len] = '\0';
        trimWhitespace(buffer);

        std::istringstream iss(buffer);
        std::string cmd;
        iss >> cmd;
        for (char& c : cmd) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));

        if (cmd.empty()) {
            // no-op, re-render
        } else if (cmd == "HELP") {
            printHelp();
        } else if (cmd == "MOVE") {
            int tf, tr;
            if (!(iss >> tf >> tr)) {
                std::cout << "Usage: MOVE <floor> <room>\n";
            } else {
                handleMoveCommand(tf, tr, playerFloor, playerRoom, energy, time,
                                  horizontalConn, inventory, inventoryCount,
                                  emergencyTripsLeft, lift2Operational);
            }
        } else if (cmd == "INSPECT") {
            handleInspectCommand(playerFloor, playerRoom, energy, time,
                                 roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                                 objectives, score);
        } else if (cmd == "COLLECT") {
            std::string sym;
            if (!(iss >> sym) || sym.empty()) {
                std::cout << "Usage: COLLECT <symbol>\n";
            } else {
                char itemSymbol = sym[0];
                bool wasCard = (itemSymbol == ENT_EMERGENCY_CARD);
                if (handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score,
                                         roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                                         inventory, inventoryCount, objectives) && wasCard) {
                    emergencyTripsLeft = 3;
                    std::cout << "The Emergency Access Card grants you 3 emergency Lift-2 trips.\n";
                }
            }
        } else if (cmd == "USE") {
            std::string sym;
            if (!(iss >> sym) || sym.empty()) {
                std::cout << "Usage: USE <symbol>\n";
            } else {
                handleUseCommand(sym[0], playerFloor, playerRoom, energy, time, score,
                                 inventory, inventoryCount, objectives);
            }
        } else if (cmd == "UNLOCK") {
            std::string code;
            if (!(iss >> code)) {
                std::cout << "Usage: UNLOCK <code>\n";
            } else {
                if(handleUnlockCabinetCommand(code.c_str(), playerFloor, playerRoom, objectives, score,
                                          roomEntities, entityCounts[playerFloor - 1][playerRoom - 1])){
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }
        } else if (cmd == "BOARD") {
            if(handleBoardCommand(playerFloor, playerRoom, score, objectives)){
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            }
        } else if (cmd == "MAP") {
            renderAsciiBuilding(playerFloor, playerRoom);
        } else if (cmd == "STATUS") {
            renderObjectivesChecklist(objectives);
        } else if (cmd == "SAVE") {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts)) {
                std::cout << "Game saved to " << saveFile << "\n";
            } else {
                std::cout << "Failed to save game.\n";
            }
        } else if (cmd == "LOAD") {
            if (loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {
                std::cout << "Game loaded from " << saveFile << "\n";
            } else {
                std::cout << "No valid save file found at " << saveFile << "\n";
            }
        } else if (cmd == "QUIT" || cmd == "EXIT") {
            std::cout << "Save before quitting? (Y/N): ";
            std::string ans;
            std::getline(std::cin, ans);
            if (!ans.empty() && (ans[0] == 'Y' || ans[0] == 'y')) {
                saveGameStateToFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts);
                std::cout << "Game saved to " << saveFile << "\n";
            }
            running = false;
        } else {
            std::cout << "Unknown command. Type HELP for the list of commands.\n";
        }

        if (!running) break;

        if ((energy <= 0 || time <= 0) && !objectives[OBJ_MISSION_WON]) {
            objectives[OBJ_MISSION_FAILED] = true;
        }

        if (checkEndConditions(energy, time, objectives)) {
            bool victory = objectives[OBJ_MISSION_WON];
            renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
            if (victory) {
                std::cout << "\n=== MISSION COMPLETE: YOU CAUGHT THE LAST TRAIN! ===\n";
            } else {
                std::cout << "\n=== MISSION FAILED: "
                          << (energy <= 0 ? "YOU RAN OUT OF ENERGY." : "YOU RAN OUT OF TIME.")
                          << " ===\n";
            }
            writeGameSummaryReport(summaryFile, score, energy, time, objectives, victory);
            printSummaryFile(summaryFile);
            std::cout << "Session summary written to " << summaryFile << "\n";
            summaryWritten = true;
            running = false;
        }
    }

    if(!summaryWritten){
        writeGameSummaryReport(summaryFile, score, energy, time, objectives, false);
        printSummaryFile(summaryFile);
        cout<<"Session summary written to "<<summaryFile<<endl;
    }
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    if (currentFloor != 5 || currentRoom != 1) {
        std::cout << "There is no cabinet here.\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        std::cout << "The cabinet is already unlocked.\n";
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        std::cout << "The code is incorrect, or you haven't found all the clue digits yet.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);

    char* entities = roomEntities[currentFloor - 1][currentRoom - 1];
    for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; i++) {
        if (entities[i] == ENT_CABINET_TRAIN_KEY) {
            for (int j = i; j < entityCount - 1; j++) entities[j] = entities[j + 1];
            entityCount--;
            break;
        }
    }

    std::cout << "The cabinet unlocks! You obtain the Train Key! (+40 score)\n";
    return true;
}