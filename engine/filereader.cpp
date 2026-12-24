#include <iostream>
#include <fstream>
#include <string>

#include <stdexcept>

#include "filereader.h"


int GetFileLines(std::string FileName) {

    std::ifstream myfile = std::ifstream(FileName);
    
    if (!myfile.is_open()) {
        std::cerr << "File could not be opened\n ";
        return -1;
    }

    int count = 0;

    std::string line;
    
    while (std::getline(myfile,line)) {
        count++;
    } 


    myfile.close();
    return count;
}

