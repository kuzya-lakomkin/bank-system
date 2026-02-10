#ifndef DATABASE_H
#define DATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QCryptographicHash>
#include "SQLManager.h"
using namespace std;

class Database : public QObject {
    Q_OBJECT

public:
    explicit Database(QObject *parent = nullptr);
    explicit Database(const QString &connectionName, QObject *parent = nullptr);
    ~Database();

    bool connect();
    bool connect(const QString &host, int port, const QString &dbName, const QString &user, const QString &password);
    void disconnect();
    bool isConnected() const;
    
    // Выполнение запросов
    QSqlQuery executeQuery(const QString &sql, const QVariantList &params = QVariantList());
    bool execute(const QString &sql, const QVariantList &params = QVariantList());
    
    // Управление таблицами
    bool createTables();
    bool dropTables();
    
    // Геттеры
    QString getLastError() const { return lastError_; }
    QString getConnectionName() const { return connectionName_; }
    QString getDatabaseName() const { return databaseName_; }
    
    // SQL менеджер
    SQLManager* getSQLManager() { return sqlManager; }

private:
    QString connectionName_;
    QSqlDatabase db_;
    QString lastError_;
    SQLManager* sqlManager;
    
    // Параметры подключения
    QString host_ = "localhost";
    int port_ = 5432;
    QString databaseName_ = "bankdb";
    QString userName_ = "postgres";
    QString password_ = "postgres";
    
    // Вспомогательные методы
    bool databaseExists();
    bool createDatabase();
    bool tableExists(const QString &tableName);
    
    // Методы создания отдельных таблиц
    bool createBanksTable();
    bool createDepositsTable();
    bool createCreditsTable();
    bool createCardsTable();
    bool createUsersTable();
};

#endif
