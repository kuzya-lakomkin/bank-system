#ifndef FILEMANAGER_H
#define FILEMANAGER_H
#include <vector>
#include <string>
#include <fstream>
#include "Bank.h"
using namespace std;

class FileManager {
public:
    static vector<Bank> readAllBanks(const std::string& filename);
    static bool writeAllBanks(const string& filename, const vector<Bank>& banks);
    static bool appendBank(const string& filename, const Bank& bank);
    
    static bool fileExists(const string& filename);
    static bool createEmptyFile(const string& filename);
    static bool copyFile(const string& sourceFilename, const string& destinationFilename);
    
    static int getLastOperationBanksCount() { return lastOperationBanksCount; }
    static string getLastError() { return lastError; }
    
private:
    static string lastError;
    static int lastOperationBanksCount;
    
    static bool writeSingleBank(ofstream& out, const Bank& bank);
    static Bank readSingleBank(ifstream& in);
    static bool validateFileForReading(const string& filename);
    static bool validateFileForWriting(const string& filename);
};

#endif
