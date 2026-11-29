#include "../../include/viewer_iface.h"
#include <iostream>
#include<iomanip>
#include "../../include/util.h"
#include "../../include/level.h"
using namespace std;

static const char* roomName(int floor, int room){
    static const char* names[NUM_FLOORS][ROOMS_PER_FLOOR] = {
        { "Entrance Lobby", "Reception", "Waiting Area", "Utility Room" },
        { "Lounge", "Archive", "Lab", "Meeting Room" },
        { "Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room" },
        { "First Aid Station", "Medical Room", "Maintenance Corridor", "Office" },
        { "Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck" }
    };
    if(floor<1 || floor> NUM_FLOORS || room<1 || room >ROOMS_PER_FLOOR){
        return "Unknown Area.";
    }
    return names[floor-1][room-1];
}

static void printBar(const char* resource, int value, int maxValue){
    const int full=20;
    int fill=0;
    if(maxValue>0){
        fill= value*full/maxValue;
    }else{
        fill=0;
    }
    cout << resource << "[";
    for(int i=0; i< full;i++){
        if(i<fill){
            cout << "#";
        }else{
            cout << "-";
        }
    }
    cout << "]" << value << "/" << maxValue << endl;
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft){
                        printHeader("STATUS DASHBOARD");
                        cout << "Location: F" << playerFloor << "-R" << playerRoom << "(" << roomName(playerFloor, playerRoom) << ")\n";
                        printBar("Energy", energy, MAX_ENERGY);
                        printBar("Time", time, MAX_TIME);
                        cout << "Score: "<< score << endl;
                        cout << "Emergency Lift-2 Trips left: " << emergencyTripsLeft << endl;
                        cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
                        if(inventoryCount==0){
                            cout << "(empty)" << endl;
                        }else{
                            for(int i=0; i<inventoryCount; i++){
                                cout << "[" << inventory[i] << "] " << getEntityName(inventory[i]);
                                if(i+1<inventoryCount){
                                    cout << ", ";
                                }
                            }
                            cout << endl;
                        }

                     }

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount){
                           if(floor<1 || floor > NUM_FLOORS || room < 1 || room >ROOMS_PER_FLOOR){
                            return;
                           }
                            cout << "\n--- F" << floor << "-R" << room << ": " << roomName(floor, room) << " ---\n";
                           if(entityCount<=0){
                                cout << "Nothing of note here.\n";
                                return;
                            }
                            const char* entities = roomEntities[floor - 1][room - 1];
                            cout << "You notice:\n";
                            for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; i++) {
                                cout << "  [" << entities[i] << "] " << getEntityName(entities[i]) << "\n";
                            }
                       }

void renderAsciiBuilding(int playerFloor, int playerRoom){
    printHeader("FACILITY MAP");
    for(int i=0,floor=5; i<16;i++){
        if(i%3==0){
            for(int j=0; j<49; j++){
                if(j%12==0){
                    cout << "+";
                }else{
                   cout << "-";
                }
            }
        }
        if((i-1)%3==0){
            for(int j=0, room=1; j<ROOMS_PER_FLOOR;j++,room++){
                cout << "| ";
                if(room==playerRoom && floor==playerFloor){
                    cout <<"**F" << playerFloor << "-R" << playerRoom << "** ";
                }else{
                    cout <<"  F" << floor << "-R" << room << "   ";    
                }
            }
            cout << "|";
            floor--;
        }
        if((i-2)%3==0){
            for(int j=0; j<49; j++){
                if(j%12==0){
                    cout << "|";
                }else{
                    cout << " ";
                }
            }
        }
        cout << endl;
    }
    cout << "\nLegend: **F_-R_** = your current room\n";
    cout << "Staircases link room 1 of floors (1,2), (2,3) and (4,5).\n";
    cout << "Lift 1 links rooms 2/3 of floors 1 and 2.\n";
    cout << "Lift 2 links room 4 of floors 2, 4 and 5 (bypasses floor 3).\n";
}

void show(const char* label,const bool objectives[NUM_OBJECTIVES],  int idx){
    cout << "  [" << (objectives[idx] ? 'X' : ' ') << "] " << label << "\n";
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]){
    printHeader("OBJECTIVES CHECKLIST");
    show("Master Key Collected",objectives, OBJ_MASTER_KEY);
    show("Clue Digit 4 Found",objectives, OBJ_CLUE_4);
    show("Clue Digit 2 Found",objectives, OBJ_CLUE_2);
    show("Clue Digit 7 Found",objectives, OBJ_CLUE_7);
    show("Cabinet Unlocked",objectives, OBJ_CABINET_UNLOCKED);
    show("Train Key Acquired",objectives, OBJ_TRAIN_KEY);
    show("Fuse Installed",objectives, OBJ_FUSE_INSTALLED);
    show("Lift Pass Collected",objectives, OBJ_LIFT_PASS);
    show("Passenger Rescued",objectives, OBJ_PASSENGER_RESCUED);
    show("Cat Secured",objectives, OBJ_CAT_SECURED);
    show("Train Prepared & Boarded",objectives, OBJ_TRAIN_PREPARED);
}
