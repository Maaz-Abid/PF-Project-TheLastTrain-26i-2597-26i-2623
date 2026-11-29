#include "../../include/physics.h"
#include "../../include/util.h"
#include "../../include/switches.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
                         {    
                        if(fromF<1 || fromF>NUM_FLOORS || toF<1 || toF> NUM_FLOORS){
                             return 0;
                            }
                            if(fromR<1 || fromR>ROOMS_PER_FLOOR || toR<1 || toR> ROOMS_PER_FLOOR){
                                return 0;
                            }
                            if((fromF==1 && toF==1)||(fromF==2 && toF==2)){
                                if((fromR==2 && toR==3)||(fromR==3 && toR==2)){
                                    outConnType='3';
                                    return 1;    
                                }
                            }
                            if(canUseLift1(fromF,toF)&&(fromR==2||fromR==3)&&(toR==2||toR==3)){
                                outConnType='1';
                                return 1;
                            }
                            if(fromF==toF){
                                if(fromR==toR){
                                    return 0;
                                }
                                else if(fromR-toR!=1 && toR-fromR!=1){
                                    return 0;
                                }
                                int floorIndex = fromF-1;
                                int gapIndex=0;
                                if(fromR<toR){
                                    gapIndex=fromR-1;
                                }else{
                                    gapIndex=toR-1;
                                }
                                char connection= horizontalConn[floorIndex][gapIndex];
                                if(connection==CONN_NONE){
                                    return 0;
                                }
                                outConnType=connection;
                                return 1;
                            }
                            if(fromR==1 && toR==1){
                                if(
                                    (fromF==1 && toF==2)||(fromF==2 && toF==1)||
                                    (fromF==2 && toF==3)||(fromF==3 && toF==2)||
                                    (fromF==4 && toF==5)||(fromF==5 && toF==4)
                                ){
                                    outConnType='S';
                                    return 1;
                                }
                            }
                            

                            bool startLift2 = fromR==4 && (fromF==2||fromF==4||fromF==5);
                            bool endLift2 = toR==4 && (toF==2||toF==4||toF==5);
                            if(startLift2==1 && endLift2==1){
                                outConnType='2';
                                return 1;
                            }
                            return 0;
                        }
                        
                    
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational){
                    (void)targetFloor;
                    (void)targetRoom;
                        if(connType==CONN_NONE){
                            return 0;
                        }
                        if(connType==CONN_LOCKED_DOOR){
                            if(unlockFloor3Door(inventory,inventoryCount)){
                                return 1;
                            }else{
                                return 0;
                            }
                        }
                        if(connType==CONN_SOLID_WALL){
                            return 0;
                        }
                        if (connType == CONN_DOOR || connType == CONN_WINDOW ||
                            connType == 'S' || connType == '1' || connType == '3'){
                                return 1;
                        }
                        if(connType=='2' && (lift2Operational || emergencyTripsLeft)){
                                return 1;
                        }
                        return 0;
                 }

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime){
    energy=clampInt(energy+deltaEnergy,0,MAX_ENERGY);
    time=clampInt(time+deltaTime,0,MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore){
    score=clampInt(score+deltaScore,0,520);
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol){
    for(int i=0; i< MAX_INVENTORY_CAPACITY && i< inventoryCount;i++){
        if(inventory[i]==itemSymbol){
            return 1;
        }
    }
    return 0;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
    if(inventoryCount >= MAX_INVENTORY_CAPACITY){
        return 0;
    }
    inventory[inventoryCount]=itemSymbol;
    inventoryCount++;
    return 1;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
    for(int i=0; i<inventoryCount && i<MAX_INVENTORY_CAPACITY;i++){
        if(inventory[i]==itemSymbol){
            for(int j=i; j<inventoryCount-1; j++){
                inventory[j]=inventory[j+1];
            }
            inventoryCount--;
            return 1;
        }
    }
    return 0;
}
