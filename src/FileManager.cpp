#include "FileManager.h"
#include <iostream>
#include <fstream>
#include <filesystem>
using namespace std;

//инициализация переменных
string FileManager::lastError = "";
int FileManager::lastOperationBanksCount = 0;

//проверка существования файла
bool FileManager::fileExists(const string& filename) {
    ifstream file(filename, ios::binary);
    bool exists = file.good();
    file.close();
    return exists;
}

//проверка файла для чтения
bool FileManager::validateFileForReading(const string& filename) {
    if (!fileExists(filename)) {
        lastError = "Файл не существует: " + filename;
        return false;
    }
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        lastError = "Не удалось открыть файл для чтения: " + filename;
        return false;
    }
    
    //проверка что файл не пустой
    file.seekg(0, ios::end);
    if (file.tellg() == 0) {
        lastError = "Файл пустой: " + filename;
        file.close();
        return false;
    }
    file.seekg(0, ios::beg);
    
    file.close();
    return true;
}

//проверка файла для записи
bool FileManager::validateFileForWriting(const string& filename) {
    ofstream file(filename, ios::binary | ios::app);
    if (!file.is_open()) {
        lastError = "Не удалось открыть файл для записи: " + filename;
        return false;
    }
    file.close();
    return true;
}

//создание пустого файла
bool FileManager::createEmptyFile(const string& filename) {
    ofstream file(filename, ios::binary);
    if (!file.is_open()) {
        lastError = "Не удалось создать файл: " + filename;
        return false;
    }
    file.close();
    return true;
}

//копирование файла
bool FileManager::copyFile(const string& sourceFilename, const string& destinationFilename) {
    if (!fileExists(sourceFilename)) {
        lastError = "Исходный файл не существует: " + sourceFilename;
        return false;
    }
    
    try {
        ifstream source(sourceFilename, ios::binary);
        ofstream dest(destinationFilename, ios::binary);
        dest << source.rdbuf();
        source.close();
        dest.close();
        
        return true;
    } catch (const exception& e) {
        lastError = "Ошибка при копировании файла: " + string(e.what());
        return false;
    }
}

//запись одного банка в поток
bool FileManager::writeSingleBank(ofstream& out, const Bank& bank) {
    return bank.serialize(out);
}

//чтение одного банка из потока
Bank FileManager::readSingleBank(ifstream& in) {
    Bank bank;
    bank.deserialize(in);
    return bank;
}

//чтение всех банков из бинарного файла
vector<Bank> FileManager::readAllBanks(const string& filename) {
    lastError = "";
    lastOperationBanksCount = 0;
    vector<Bank> banks;
    
    if (!validateFileForReading(filename)) {
        return banks;
    }
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        lastError = "Не удалось открыть файл для чтения: " + filename;
        return banks;
    }
    
    try {
        while (file.peek() != EOF) {
            Bank bank = readSingleBank(file);
            
            if (file.good()) {
                banks.push_back(bank);
                lastOperationBanksCount++;
                cout << "Прочитан банк: " << bank.getName() << endl;
            } else {
                if (file.eof()) {
                    break;
                } else {
                    lastError = "Ошибка чтения данных банка из файла";
                    cerr << lastError << endl;
                    banks.clear();
                    break;
                }
            }
        }
        
        if (banks.empty() && !lastError.empty()) {
            cerr << "Не удалось прочитать ни одного банка из файла: " << filename << endl;
        } else if (!lastError.empty()) {
            cerr << "Предупреждение: " << lastError << endl;
            lastError = "";
        }
        
    } catch (const exception& e) {
        lastError = "Исключение при чтении файла: " + string(e.what());
        cerr << lastError << endl;
        banks.clear();
    }
    
    file.close();
    
    if (!lastError.empty() && banks.empty()) {
        cerr << "Файл поврежден или имеет неверный формат: " << filename << endl;
    } else if (!banks.empty()) {
        cout << "Успешно прочитано " << banks.size() << " банков из файла: " << filename << endl;
    }
    return banks;
}

//запись всех банков в бин файл 
bool FileManager::writeAllBanks(const string& filename, const vector<Bank>& banks) {
    lastError = "";
    lastOperationBanksCount = 0;
    
    ofstream file(filename, ios::binary | ios::trunc);
    if (!file.is_open()) {
        lastError = "Не удалось открыть файл для записи: " + filename;
        cerr << lastError << endl;
        return false;
    }
    
    try {
        for (const Bank& bank : banks) {
            if (!writeSingleBank(file, bank)) {
                lastError = "Ошибка записи банка: " + bank.getName();
                cerr << lastError << endl;
                file.close();
                return false;
            }
            lastOperationBanksCount++;
            cout << "Записан банк: " << bank.getName() << endl;
        }
        
        if (!file.good()) {
            lastError = "Ошибка записи в файл";
            cerr << lastError << endl;
            file.close();
            return false;
        }
        
    } catch (const std::exception& e) {
        lastError = "Исключение при записи файла: " + string(e.what());
        cerr << lastError << endl;
        file.close();
        return false;
    }
    
    file.close();
    cout << "Успешно записано " << banks.size() << " банков в файл: " << filename << endl;
    return true;
}

//добавление одного банка в конец бинарного файла
bool FileManager::appendBank(const string& filename, const Bank& bank) {
    lastError = "";
    lastOperationBanksCount = 0;
    
    //если не существует создаем 
    if (!fileExists(filename)) {
        if (!createEmptyFile(filename)) {
            cerr << lastError << endl;
            return false;
        }
    }
    
    ofstream file(filename, ios::binary | ios::app);
    if (!file.is_open()) {
        lastError = "Не удалось открыть файл для добавления: " + filename;
        cerr << lastError << endl;
        return false;
    }
    
    try {
        if (!writeSingleBank(file, bank)) {
            lastError = "Ошибка добавления банка: " + bank.getName();
            cerr << lastError << endl;
            file.close();
            return false;
        }
        
        if (!file.good()) {
            lastError = "Ошибка записи в файл при добавлении";
            cerr << lastError << endl;
            file.close();
            return false;
        }
        
        lastOperationBanksCount = 1;
        cout << "Успешно добавлен банк: " << bank.getName() << " в файл: " << filename << endl;
        
    } catch (const exception& e) {
        lastError = "Исключение при добавлении банка: " + string(e.what());
        cerr << lastError << endl;
        file.close();
        return false;
    }
    
    file.close();
    return true;
}
