#include "Database.h"

Database::Database(QObject *parent) : QObject(parent), connectionName_("bankdb_connection") {
    sqlManager = new SQLManager(this);
    if (!sqlManager->loadFromFile("init.sql")) {
        qWarning() << "Не удалось загрузить SQL файл";
    }
}

Database::Database(const QString &connectionName, QObject *parent) 
    : QObject(parent), connectionName_(connectionName) {
    sqlManager = new SQLManager(this);
    if (!sqlManager->loadFromFile("init.sql")) {
        qWarning() << "Не удалось загрузить SQL файл";
    }
}

Database::~Database() {
    if (db_.isOpen()) {
        db_.close();
    }
    QSqlDatabase::removeDatabase(connectionName_);
    delete sqlManager;
}

bool Database::connect() {
    return connect(host_, port_, databaseName_, userName_, password_);
}

bool Database::connect(const QString &host, int port, const QString &dbName, const QString &user, const QString &password) {
    lastError_.clear();
    
    host_ = host;
    port_ = port;
    databaseName_ = dbName;
    userName_ = user;
    password_ = password;
    
    if (QSqlDatabase::contains(connectionName_)) {
        db_ = QSqlDatabase::database(connectionName_);
        if (db_.isOpen()) {
            qDebug() << "Используется существующее соединение:" << connectionName_;
            return true;
        }
    }
    
    db_ = QSqlDatabase::addDatabase("QPSQL", connectionName_);
    db_.setHostName(host_);
    db_.setPort(port_);
    db_.setDatabaseName(databaseName_);
    db_.setUserName(userName_);
    db_.setPassword(password_);
    
    if (!db_.open()) {
        lastError_ = db_.lastError().text();
        qWarning() << "Ошибка подключения к БД:" << lastError_;
        
        if (lastError_.contains("does not exist") || lastError_.contains("база данных не существует")) {
            qDebug() << "База данных не существует, пытаемся создать...";
            
            QSqlDatabase tempDb = QSqlDatabase::addDatabase("QPSQL", "temp_connection");
            tempDb.setHostName(host_);
            tempDb.setPort(port_);
            tempDb.setDatabaseName("postgres");
            tempDb.setUserName(userName_);
            tempDb.setPassword(password_);
            
            if (tempDb.open()) {
                qDebug() << "Подключились к БД postgres, создаем базу" << databaseName_;
                
                QString createDbSql = QString("CREATE DATABASE %1").arg(databaseName_);
                QSqlQuery createDbQuery(tempDb);
                
                if (createDbQuery.exec(createDbSql)) {
                    qDebug() << "База данных создана успешно";
                    tempDb.close();
                    QSqlDatabase::removeDatabase("temp_connection");
                    
                    if (db_.open()) {
                        qDebug() << "Подключение к созданной БД успешно";
                        createTables();
                        return true;
                    } else {
                        lastError_ = db_.lastError().text();
                        qWarning() << "Не удалось подключиться к созданной БД:" << lastError_;
                    }
                } else {
                    lastError_ = createDbQuery.lastError().text();
                    qWarning() << "Не удалось создать БД:" << lastError_;
                }
                
                tempDb.close();
                QSqlDatabase::removeDatabase("temp_connection");
            } else {
                lastError_ = tempDb.lastError().text();
                qWarning() << "Не удалось подключиться к БД postgres:" << lastError_;
            }
        }
        return false;
    }
    
    qDebug() << "Успешное подключение к БД:" << databaseName_;
    
    if (!tableExists("banks")) {
        createTables();
    }
    return true;
}

void Database::disconnect() {
    if (db_.isOpen()) {
        db_.close();
        qDebug() << "Отключились от БД";
    }
}

bool Database::isConnected() const {
    return db_.isOpen();
}

bool Database::tableExists(const QString &tableName) {
    QString sql = "SELECT EXISTS ("
                  "SELECT 1 FROM information_schema.tables "
                  "WHERE table_schema = 'public' AND table_name = ?)";
    
    QSqlQuery query = executeQuery(sql, QVariantList() << tableName);
    if (query.exec() && query.next()) {
        return query.value(0).toBool();
    }
    return false;
}

QSqlQuery Database::executeQuery(const QString &sql, const QVariantList &params) {
    lastError_.clear();
    QSqlQuery query(db_);
    
    query.prepare(sql);
    
    for (int i = 0; i < params.size(); ++i) {
        query.bindValue(i, params[i]);
    }
    
    if (!query.exec()) {
        lastError_ = query.lastError().text();
        qWarning() << "Ошибка выполнения запроса:" << lastError_;
        qWarning() << "Запрос:" << sql;
        qWarning() << "Параметры:" << params;
    }
    
    return query;
}

bool Database::execute(const QString &sql, const QVariantList &params) {
    QSqlQuery query = executeQuery(sql, params);
    return !query.lastError().isValid();
}

bool Database::createBanksTable() {
    QString sql = sqlManager->getQuery("create_banks_table");
    if (sql.isEmpty()) {
        sql = "CREATE TABLE IF NOT EXISTS banks ("
              "    id SERIAL PRIMARY KEY,"
              "    name VARCHAR(255) NOT NULL UNIQUE,"
              "    ownership VARCHAR(100) NOT NULL,"
              "    address VARCHAR(500) NOT NULL,"
              "    phone VARCHAR(50),"
              "    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
              ");";
    }
    return execute(sql);
}

bool Database::createDepositsTable() {
    QString sql = sqlManager->getQuery("create_deposits_table");
    if (sql.isEmpty()) {
        sql = "CREATE TABLE IF NOT EXISTS deposits ("
              "    id SERIAL PRIMARY KEY,"
              "    bank_id INTEGER NOT NULL REFERENCES banks(id) ON DELETE CASCADE,"
              "    type VARCHAR(100) NOT NULL,"
              "    rate DECIMAL(5,2) NOT NULL CHECK (rate >= 0 AND rate <= 100),"
              "    min_amount DECIMAL(15,2) DEFAULT 0,"
              "    term_months INTEGER DEFAULT 12,"
              "    features TEXT,"
              "    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
              ");";
    }
    return execute(sql);
}

bool Database::createCreditsTable() {
    QString sql = sqlManager->getQuery("create_credits_table");
    if (sql.isEmpty()) {
        sql = "CREATE TABLE IF NOT EXISTS credits ("
              "    id SERIAL PRIMARY KEY,"
              "    bank_id INTEGER NOT NULL REFERENCES banks(id) ON DELETE CASCADE,"
              "    type VARCHAR(100) NOT NULL,"
              "    rate DECIMAL(5,2) NOT NULL CHECK (rate >= 0 AND rate <= 100),"
              "    max_amount DECIMAL(15,2) NOT NULL CHECK (max_amount >= 0),"
              "    term_years INTEGER NOT NULL CHECK (term_years > 0),"
              "    min_income DECIMAL(15,2) DEFAULT 0,"
              "    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
              ");";
    }
    return execute(sql);
}

bool Database::createCardsTable() {
    QString sql = sqlManager->getQuery("create_cards_table");
    if (sql.isEmpty()) {
        sql = "CREATE TABLE IF NOT EXISTS cards ("
              "    id SERIAL PRIMARY KEY,"
              "    bank_id INTEGER NOT NULL REFERENCES banks(id) ON DELETE CASCADE,"
              "    type VARCHAR(100) NOT NULL,"
              "    annual_fee DECIMAL(10,2) NOT NULL CHECK (annual_fee >= 0),"
              "    cashback DECIMAL(5,2) NOT NULL CHECK (cashback >= 0 AND cashback <= 100),"
              "    grace_period_days INTEGER DEFAULT 55,"
              "    additional_services TEXT,"
              "    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
              ");";
    }
    return execute(sql);
}

bool Database::createUsersTable() {
    QString sql = sqlManager->getQuery("create_users_table");
    if (sql.isEmpty()) {
        sql = "CREATE TABLE IF NOT EXISTS users ("
              "    id SERIAL PRIMARY KEY,"
              "    login VARCHAR(50) UNIQUE NOT NULL,"
              "    password_hash VARCHAR(128) NOT NULL,"
              "    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
              ");";
    }
    return execute(sql);
}

bool Database::createTables() {
    qDebug() << "Создание таблиц базы данных...";
    
    bool success = true;
    
    success = success && createBanksTable();
    success = success && createDepositsTable();
    success = success && createCreditsTable();
    success = success && createCardsTable();
    success = success && createUsersTable();
    
    // Добавляем тестового пользователя admin/admin (хеш пароля "admin")
    QString adminHash = "8c6976e5b5410415bde908bd4dee15dfb167a9c873fc4bb8a81f6f2ab448a918";
    QString insertAdminSql = "INSERT INTO users (login, password_hash) VALUES ('admin', ?) "
                           "ON CONFLICT (login) DO NOTHING;";
    execute(insertAdminSql, QVariantList() << adminHash);
    
    if (success) {
        qDebug() << "Все таблицы успешно созданы";
    } else {
        qWarning() << "Ошибка при создании таблиц";
    }
    
    return success;
}

bool Database::dropTables() {
    qDebug() << "Удаление таблиц базы данных...";
    
    QStringList tables = {"cards", "credits", "deposits", "banks", "users"};
    
    bool success = true;
    for (const QString &table : tables) {
        QString sql = QString("DROP TABLE IF EXISTS %1 CASCADE").arg(table);
        success = success && execute(sql);
    }
    
    if (success) {
        qDebug() << "Все таблицы успешно удалены";
    } else {
        qWarning() << "Ошибка при удалении таблиц";
    }
    
    return success;
}
