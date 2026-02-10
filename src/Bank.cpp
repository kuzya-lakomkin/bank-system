#include "Bank.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
using namespace std;

Bank::Bank() : id(0), name("Неизвестный банк"), ownership("Не указана"), address("Не указан"), phone("Не указан") {
    deposits.reserve(MAX_DEPOSITS);
}

Bank::Bank(int id, const string& name, const string& ownership, const string& address, const string& phone) {
    setId(id);
    setName(name);
    setOwnership(ownership);
    setAddress(address);
    setPhone(phone);
    deposits.reserve(MAX_DEPOSITS);
}

//геттеры
int Bank::getId() const { return id; }
string Bank::getName() const { return name; }
string Bank::getOwnership() const { return ownership; }
string Bank::getAddress() const { return address; }
string Bank::getPhone() const { return phone; }

//сеттеры
void Bank::setId(int newId) {
    if (newId >= 0) {
        id = newId;
    } else {
        id = 0;
        cerr << "Предупреждение: ID не может быть отрицательным. Установлено значение 0.\n";
    }
}

void Bank::setName(const string& newName) {
    if (!newName.empty()) {
        name = newName;
    } else {
        name = "Неизвестный банк";
        cerr << "Предупреждение: название банка не может быть пустым.\n";
    }
}

void Bank::setOwnership(const string& newOwnership) {
    if (!newOwnership.empty()) {
        ownership = newOwnership;
    } else {
        ownership = "Не указана";
        cerr << "Предупреждение: форма собственности не может быть пустой." << endl;
    }
}

void Bank::setAddress(const string& newAddress) {
    if (!newAddress.empty()) {
        address = newAddress;
    } else {
        address = "Не указан";
        cerr << "Предупреждение: адрес не может быть пустым." << endl;
    }
}

void Bank::setPhone(const string& newPhone) {
    if (!newPhone.empty()) {
        phone = newPhone;
    } else {
        phone = "Не указан";
        cerr << "Предупреждение: телефон не может быть пустым." << endl;
    }
}

//проверка корректности данных
bool Bank::isValidRate(double rate) {
    return rate >= 0.0 && rate <= 100.0;
}

bool Bank::isValidAmount(double amount) {
    return amount >= 0.0;
}

bool Bank::isValidTerm(int term) {
    return term > 0;
}

bool Bank::isValidCashback(double cashback) {
    return cashback >= 0.0 && cashback <= 100.0;
}

//добавление вклада
bool Bank::addDeposit(const string& type, double rate) {
    if (deposits.size() >= MAX_DEPOSITS) {
        cerr << "Ошибка: невозможно добавить вклад. Достигнут максимум (" << MAX_DEPOSITS << ") вкладов." << endl;
        return false;
    }
    
    //корректность типа вклада
    if (type.empty()) {
        cerr << "Ошибка: тип вклада не может быть пустым." << endl;
        return false;
    }
    
    //корректность процентной ставки
    if (!isValidRate(rate)) {
        cerr << "Ошибка: некорректная процентная ставка (" << rate << "%)." << endl;
        return false;
    }
    
    //+ новый вклад
    deposits.push_back(Deposit(type, rate));
    return true;
}

//проверка наличия вклада с процентной ставкой выше заданной
bool Bank::hasDepositRateAbove(double rate) const {
    for (const auto& deposit : deposits) {
        if (deposit.rate > rate) {
            return true;
        }
    }
    return false;
}

//кол-во вкладов
int Bank::getDepositCount() const {
    return static_cast<int>(deposits.size());
}

//добавление кредита
bool Bank::addCredit(const string& type, double rate, double maxAmount, int termYears) {
    if (type.empty()) {
        cerr << "Ошибка: тип кредита не может быть пустым." << endl;
        return false;
    }
    
    //корректность процентной ставки
    if (!isValidRate(rate)) {
        cerr << "Ошибка: некорректная процентная ставка (" << rate << "%)." << endl;
        return false;
    }
    
    if (!isValidAmount(maxAmount)) {
        cerr << "Ошибка: некорректная максимальная сумма" << endl;
        return false;
    }
    
    //корректность срока
    if (!isValidTerm(termYears)) {
        cerr << "Ошибка: некорректный срок кредита (" << termYears << " лет)." << endl;
        return false;
    }
    
    //добавляем новый кредит
    credits.push_back(Credit(type, rate, maxAmount, termYears));
    return true;
}

//получение максимальной ставки по кредитам
double Bank::getMaxCreditRate() const {
    if (credits.empty()) {
        return 0.0;
    }
    
    double maxRate = credits[0].rate;
    for (const auto& credit : credits) {
        if (credit.rate > maxRate) {
            maxRate = credit.rate;
        }
    }
    return maxRate;
}

//получение кол-ва кредитов
int Bank::getCreditCount() const {
    return static_cast<int>(credits.size());
}

//добавление карты
bool Bank::addCard(const string& type, double annualFee, double cashback) {
    if (type.empty()) {
        cerr << "Ошибка: недопустимый тип карты." << endl;
        return false;
    }
    
    //корректность годовой платы
    if (!isValidAmount(annualFee)) {
        cerr << "Ошибка: некорректная годовая плата (" << annualFee << ")." << endl;
        return false;
    }
    
    //корректность кэшбэка
    if (!isValidCashback(cashback)) {
        cerr << "Ошибка: некорректный кэшбэк (" << cashback << "%)." << endl;
        return false;
    }
    
    cards.push_back(Card(type, annualFee, cashback));
    return true;
}

//кол-во карт
int Bank::getCardCount() const {
    return static_cast<int>(cards.size());
}

// Метод для вывода полной информации о банке
void Bank::print() const {
    cout << "Банк № " << id << endl;
    cout << "Название: " << name << endl;
    cout << "Форма собственности: " << ownership << endl;
    cout << "Адрес: " << address << endl;
    cout << "Телефон: " << phone << endl;
    
    cout << "Вклады (" << deposits.size() << "/" << MAX_DEPOSITS << "): " << endl;
    if (deposits.empty()) {
        cout << "  Вклады отсутствуют" << endl;
    } else {
        for (size_t i = 0; i < deposits.size(); ++i) {
            cout << "  " << (i + 1) << ". " << deposits[i].type << " - " << fixed << setprecision(2) << deposits[i].rate << "%" << endl;
        }
    }
    
    cout << "Кредиты (" << credits.size() << "):\n";
    if (credits.empty()) {
        cout << "  Кредиты отсутствуют\n";
    } else {
        for (size_t i = 0; i < credits.size(); ++i) {
            cout << "  " << (i + 1) << ". " << credits[i].type << " - " << std::fixed << setprecision(2) << credits[i].rate << "% годовых, до " << credits[i].maxAmount << " руб., срок до " << credits[i].termYears << " лет" << endl;
        }
    }
    
    cout << "Карты (" << cards.size() << "): " << endl;
    if (cards.empty()) {
        cout << "  Карты отсутствуют" << endl;
    } else {
        for (size_t i = 0; i < cards.size(); ++i) {
            cout << "  " << (i + 1) << ". " << cards[i].type << " - годовая плата: " << fixed << setprecision(2) << cards[i].annualFee << " руб., кэшбэк: " << cards[i].cashback << "%" << endl;
        }
    }
}

//вывод информации о банке
void Bank::printShort() const {
    cout << "Банк №" << id << ": " << name << " (" << address << ")" << endl;
}

//метод для записи строки в бин файл
void Bank::writeString(ofstream& out, const string& str) {
    size_t length = str.size();
    out.write(reinterpret_cast<const char*>(&length), sizeof(length));
    out.write(str.c_str(), length);
}

//метод для чтения строки из бин файла
string Bank::readString(ifstream& in) {
    size_t length;
    in.read(reinterpret_cast<char*>(&length), sizeof(length));
    string str(length, ' ');
    in.read(&str[0], length);
    return str;
}

//для сериализации объекта в бин файл
bool Bank::serialize(ofstream& out) const {
    if (!out.is_open()) {
        cerr << "Ошибка: файл не открыт для записи.\n";
        return false;
    }
    
    try {
        //записываем простые поля
        out.write(reinterpret_cast<const char*>(&id), sizeof(id));
        
        //записываем строки
        writeString(out, name);
        writeString(out, ownership);
        writeString(out, address);
        writeString(out, phone);
        
        //записываем вклады
        size_t depositCount = deposits.size();
        out.write(reinterpret_cast<const char*>(&depositCount), sizeof(depositCount));
        for (const auto& deposit : deposits) {
            writeString(out, deposit.type);
            out.write(reinterpret_cast<const char*>(&deposit.rate), sizeof(deposit.rate));
        }
        
        //записываем кредиты
        size_t creditCount = credits.size();
        out.write(reinterpret_cast<const char*>(&creditCount), sizeof(creditCount));
        for (const auto& credit : credits) {
            writeString(out, credit.type);
            out.write(reinterpret_cast<const char*>(&credit.rate), sizeof(credit.rate));
            out.write(reinterpret_cast<const char*>(&credit.maxAmount), sizeof(credit.maxAmount));
            out.write(reinterpret_cast<const char*>(&credit.termYears), sizeof(credit.termYears));
        }
        
        //записываем карты
        size_t cardCount = cards.size();
        out.write(reinterpret_cast<const char*>(&cardCount), sizeof(cardCount));
        for (const auto& card : cards) {
            writeString(out, card.type);
            out.write(reinterpret_cast<const char*>(&card.annualFee), sizeof(card.annualFee));
            out.write(reinterpret_cast<const char*>(&card.cashback), sizeof(card.cashback));
        }
        
        return out.good();
    } catch (const exception& e) {
        cerr << "Ошибка при сериализации: " << e.what() << endl;
        return false;
    }
}

//для десериализации объекта из бинарного файла
bool Bank::deserialize(ifstream& in) {
    if (!in.is_open()) {
        cerr << "Ошибка: файл не открыт для чтения." << endl;
        return false;
    }
    
    try {
        deposits.clear();
        credits.clear();
        cards.clear();
        
        in.read(reinterpret_cast<char*>(&id), sizeof(id));
        name = readString(in);
        ownership = readString(in);
        address = readString(in);
        phone = readString(in);
        
        size_t depositCount;
        in.read(reinterpret_cast<char*>(&depositCount), sizeof(depositCount));
        if (depositCount > MAX_DEPOSITS) {
            cerr << "Ошибка: количество вкладов в файле (" << depositCount 
                      << ") превышает максимально допустимое (" << MAX_DEPOSITS << ")." << endl;
            return false;
        }
        
        for (size_t i = 0; i < depositCount; ++i) {
            string type = readString(in);
            double rate;
            in.read(reinterpret_cast<char*>(&rate), sizeof(rate));
            
            if (!isValidRate(rate)) {
                cerr << "Ошибка: некорректная процентная ставка в файле." << endl;
                return false;
            }
            deposits.push_back(Deposit(type, rate));
        }
        
        //кредиты
        size_t creditCount;
        in.read(reinterpret_cast<char*>(&creditCount), sizeof(creditCount));
        
        for (size_t i = 0; i < creditCount; ++i) {
            string type = readString(in);
            double rate, maxAmount;
            int termYears;
            
            in.read(reinterpret_cast<char*>(&rate), sizeof(rate));
            in.read(reinterpret_cast<char*>(&maxAmount), sizeof(maxAmount));
            in.read(reinterpret_cast<char*>(&termYears), sizeof(termYears));
            
            if (!isValidRate(rate) || !isValidAmount(maxAmount) || !isValidTerm(termYears)) {
                cerr << "Ошибка: некорректные данные кредита в файле." << endl;
                return false;
            }
            credits.push_back(Credit(type, rate, maxAmount, termYears));
        }
        
        //карты
        size_t cardCount;
        in.read(reinterpret_cast<char*>(&cardCount), sizeof(cardCount));
        
        for (size_t i = 0; i < cardCount; ++i) {
            string type = readString(in);
            double annualFee, cashback;
            
            in.read(reinterpret_cast<char*>(&annualFee), sizeof(annualFee));
            in.read(reinterpret_cast<char*>(&cashback), sizeof(cashback));
            
            if (!isValidAmount(annualFee) || !isValidCashback(cashback)) {
                cerr << "Ошибка: некорректные данные карты в файле." << endl;
                return false;
            }
            cards.push_back(Card(type, annualFee, cashback));
        }
        
        return in.good();
    } catch (const exception& e) {
        cerr << "Ошибка при десериализации: " << e.what() << "\n";
        return false;
    }
}
