#include "../../include/switches.h"
#include "../../include/physics.h"
#include "../../include/util.h"

// Door lock mechanics, lifts, and cabinet verification without structures
bool canUseLift1(int fromFloor, int toFloor){
    if((fromFloor==1 && toFloor==2)||(fromFloor==2 && toFloor==1)){
        return 1;
    }
    return 0;
}
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft){
    bool startF=(fromFloor==2||fromFloor==4||fromFloor==5);
    bool endF=(toFloor==2||toFloor==4||toFloor==5);
    if(fromFloor==toFloor || startF==0|| endF==0){
        return 0;
    }
    if(startF==1 && endF==1){
        if(emergencyTripsLeft){
            return 1;
        }
        else if(lift2Operational){
            return 1;
        }
    }
    return 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount){
    if(hasItem(inventory, inventoryCount,ENT_MASTER_KEY)){
        return 1;
    }
    return 0;
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score){
                                if(!(hasItem(inventory, inventoryCount,ENT_FUSE))){
                                   return 0;
                                }
                                if(objectives[OBJ_FUSE_INSTALLED]){
                                    return 0;
                                }
                                removeItem(inventory,inventoryCount,ENT_FUSE);
                                objectives[OBJ_FUSE_INSTALLED]=1;
                                objectives[OBJ_LIFT2_ACTIVE]=1;
                                applyScoreDelta(score, SCORE_INSTALL_FUSE);
                                return 1;
                                
                            }
                             
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]){
        if(objectives[OBJ_CABINET_UNLOCKED]){
            return 0;
        }
        if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
        {
            return 0;
        }
        return stringEquals(enteredCode, "427");
    }
