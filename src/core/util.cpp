#include<iostream>
#include"../../include/util.h"
#include<cstring>

using namespace std;

int clampInt(int val, int minVal, int maxVal){
    if (val < minVal){
        return minVal;
    }else if (val > maxVal){
        return maxVal;
    }
    else{
        return val;
    }
}

void trimWhitespace(char* str){
    if (str == nullptr){
        return;
    }
    
    int len = static_cast<int>(strlen(str));
    
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r' || str[len - 1] == ' '  || str[len - 1] == '\t')){
        str[len - 1] = '\0';
        len--;
    }

    int beg = 0, i = 0;
    while(str[beg] != '\0' && (str[beg] == ' ' || str[beg] == '\t' || str[beg] == '\r' || str[beg] == '\n')){
        beg++;
    }

    if (beg > 0){
        while(str[beg + i] != '\0'){
            str[i] = str[beg + i];
            i++;
        }
        str[i] = '\0';
    }
}

bool stringEquals(const char* a, const char* b){
    if (a == nullptr || b == nullptr){
        return false;
    }
    
    return strcmp(a, b) == 0;
}

void printHeader(const char* title){
    for(int i = 0; i < 40; i++){
        cout<<"=";
    }

    cout<<"\n  "<<title<<endl;

    for(int i = 0; i < 40; i++){
        cout<<"=";
    }
    cout<<endl;
}

void clearScreen(){
    for(int i = 0; i < 30; i++){
        cout<<endl;
    }
}