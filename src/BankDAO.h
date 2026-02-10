#ifndef BANKDAO_H
#define BANKDAO_H

#include <QObject>
#include <QVector>
#include <QMap>
#include <QString>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include "Bank.h"
#include "FileManager.h"
#include "Database.h"
#include "User.h"
#include "AuthManager.h"

// Структуры для работы с банковскими продуктами
struct Deposit {
    QString type;
    double rate;
    double minAmount;
    int termMonths;
    QString features;
    
    Deposit() : type(""), rate(0.0), minAmount(0.0), termMonths(12), features("") {}
    Deposit(const QString& t, double r) : type(t), rate(r), minAmount(0.0), termMonths(12), features("") {}
    Deposit(const QString& t, double r, double ma, int tm, const QString& f = "") 
        : type(t), rate(r), minAmount(ma), termMonths(tm), features(f) {}
};

struct Credit {
    QString type;
    double rate;
    double maxAmount;
    int termYears;
    double minIncome;
    
    Credit() : type(""), rate(0.0), maxAmount(0.0), termYears(1), minIncome(0.0) {}
    Credit(const QString& t, double r, double ma, int ty) 
        : type(t), rate(r), maxAmount(ma), termYears(ty), minIncome(0.0) {}
    Credit(const QString& t, double r, double ma, int ty, double mi) 
        : type(t), rate(r), maxAmount(ma), termYears(ty), minIncome(mi) {}
};

struct Card {
    QString type;
    double annualFee;
    double cashback;
    int gracePeriodDays;
    QString additionalServices;
    
    Card() : type(""), annualFee(0.0), cashback(0.0), gracePeriodDays(55), additionalServices("") {}
    Card(const QString& t, double af, double cb) 
        : type(t), annualFee(af), cashback(cb), gracePeriodDays(55), additionalServices("") {}
    Card(const QString& t, double af, double cb, int gpd, const QString& as = "") 
        : type(t), annualFee(af), cashback(cb), gracePeriodDays(gpd), additionalServices(as) {}
};

class BankDAO : public QObject {
    Q_OBJECT

public:
    explicit BankDAO(QObject *parent = nullptr);
    explicit BankDAO(Database* db, QObject *parent = nullptr);
    ~BankDAO();

    // Инициализация
    bool initialize();
    
    // Операции с бинарными файлами 
    bool createBinaryFile();
    void displayBinaryFile();
    QVector<Bank> findInBinaryByRate(double rate);
    bool addToBinaryFile(const Bank& bank);
    bool removeFromBinaryByRate(double rate);
    bool updateAddressInBinary(const QString& bankName, const QString& newAddress);
    
    // Операции с PostgreSQL
    bool addBank(const QString& name, const QString& ownership, const QString& address, const QString& phone);
    bool updateBank(const QString& oldName, const QString& newName, const QString& ownership, const QString& address, const QString& phone);
    bool deleteBank(const QString& bankName);
    
    bool addDeposit(const QString& bankName, const Deposit& deposit);
    bool addCredit(const QString& bankName, const Credit& credit);
    bool addCard(const QString& bankName, const Card& card);
    
    Bank getBestDepositOffer();
    Bank getBestCreditOffer();
    QVector<Bank> compareBanks();
    QMap<QString, double> getStatistics();
    bool exportToCSV(const QString& filename);
    QString generateReport();
    
    // Работа с пользователями
    bool registerUser(const QString& login, const QString& password);
    bool loginUser(const QString& login, const QString& password);
    bool changePassword(const QString& login, const QString& newPassword);
    
    // Получение данных
    QVector<Bank> getAllBanksFromDB();
    QVector<Deposit> getDepositsForBank(const QString& bankName);
    QVector<Credit> getCreditsForBank(const QString& bankName);
    QVector<Card> getCardsForBank(const QString& bankName);
    
    // Геттеры
    QString getLastError() const { return lastError_; }
    QString getCurrentUserLogin() const { return currentUserLogin_; }
    
    // Методы для работы с пользователями
    bool isUserLoggedIn() const { return !currentUserLogin_.isEmpty(); }
    void logoutUser();
    
    // Утилиты
    bool testConnection();
    bool bankExists(const QString& bankName);
    
signals:
    void operationCompleted(const QString& message);
    void errorOccurred(const QString& error);
    void userLoggedIn(const QString& login);
    void userLoggedOut();

private:
    Database* database_;
    AuthManager* authManager_;
    QString lastError_;
    
    // Текущий пользователь
    QString currentUserLogin_;
    
    // Файловые пути
    QString binaryFilename_ = "banks.dat";
    
    // Вспомогательные методы
    bool checkUserPermission();
    int getBankIdByName(const QString& bankName);
    QString getBankNameById(int bankId);
    
    // Методы для работы с PostgreSQL
    bool saveDepositsToDB(int bankId, const QVector<Deposit>& deposits);
    bool saveCreditsToDB(int bankId, const QVector<Credit>& credits);
    bool saveCardsToDB(int bankId, const QVector<Card>& cards);
    
    // Проверка существования банка
    bool checkBankExistsBeforeSave(const QString& bankName);
};

#endif
