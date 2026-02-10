#ifndef BANK_H
#define BANK_H
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>
#include <iomanip>
using namespace std;

class Bank {
private:
    int id;
    string name; 
    string ownership; //форма собственности
    string address; 
    string phone; //телефон банка
    
    struct Deposit { //вклад
        string type; 
        double rate; //процентная ставка
        
        Deposit() : type(""), rate(0.0) {}
        Deposit(const string& t, double r) : type(t), rate(r) {}
    };
    
    struct Credit { //кредит
        string type; 
        double rate; //процентная ставка
        double maxAmount; //макс сумма
        int termYears; //срок в годах
        
        Credit() : type(""), rate(0.0), maxAmount(0.0), termYears(0) {}
        Credit(const string& t, double r, double ma, int ty) : type(t), rate(r), maxAmount(ma), termYears(ty) {}
    };
    
    struct Card { //карта
        string type;
        double annualFee; //годовая плата
        double cashback; //кэшбэк в процентах
        
        Card() : type(""), annualFee(0.0), cashback(0.0) {}
        Card(const std::string& t, double af, double cb) : type(t), annualFee(af), cashback(cb) {}
    };
    
    vector<Deposit> deposits; 
    vector<Credit> credits;
    vector<Card> cards;
    static const int MAX_DEPOSITS = 5;
    
public:
    Bank();
    Bank(int id, const string& name, const string& ownership, const string& address, const string& phone);
    
    //геттеры
    int getId() const;
    string getName() const;
    string getOwnership() const;
    string getAddress() const;
    string getPhone() const;
    
    //сеттеры
    void setId(int newId);
    void setName(const string& newName);
    void setOwnership(const string& newOwnership);
    void setAddress(const string& newAddress);
    void setPhone(const string& newPhone);
    
    //работа с вкладами
    bool addDeposit(const string& type, double rate);
    bool hasDepositRateAbove(double rate) const;
    int getDepositCount() const;
    
    //работа с кредитами
    bool addCredit(const string& type, double rate, double maxAmount, int termYears);
    double getMaxCreditRate() const;
    int getCreditCount() const;
    
    //работа с картами
    bool addCard(const string& type, double annualFee, double cashback);
    int getCardCount() const;
    
    void print() const;
    void printShort() const;
    
    //работа с бин файлами
    bool serialize(ofstream& out) const;
    bool deserialize(ifstream& in);
    
    //методы проверки корректности данных
    static bool isValidRate(double rate);
    static bool isValidAmount(double amount);
    static bool isValidTerm(int term);
    static bool isValidCashback(double cashback);
    
private:
    //методы для сериализации/десериализации
    static void writeString(ofstream& out, const string& str);
    static string readString(ifstream& in);
};

#endif
