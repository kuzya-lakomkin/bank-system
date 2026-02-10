#include "BankDAO.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
using namespace std;

BankDAO::BankDAO(QObject *parent) : QObject(parent), database_(nullptr), authManager_(nullptr) {
    database_ = new Database(this);
    authManager_ = new AuthManager(this);
}

BankDAO::BankDAO(Database* db, QObject *parent) : QObject(parent), database_(db), authManager_(nullptr) {
    authManager_ = new AuthManager(this);
}

BankDAO::~BankDAO() {
    if (database_ && database_->isConnected()) {
        database_->disconnect();
    }
}

// Инициализация
bool BankDAO::initialize() {
    lastError_.clear();
    
    if (!database_->connect()) {
        lastError_ = "Ошибка подключения к БД: " + database_->getLastError();
        emit errorOccurred(lastError_);
        return false;
    }
    
    emit operationCompleted("Инициализация завершена");
    return true;
}

// Проверка прав пользователя
bool BankDAO::checkUserPermission() {
    if (currentUserLogin_.isEmpty()) {
        lastError_ = "Требуется авторизация";
        return false;
    }
    return true;
}

// Получить ID банка по названию
int BankDAO::getBankIdByName(const QString& bankName) {
    QString sql = database_->getSQLManager()->getQuery("select_bank_by_name");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return -1;
    }
    
    QVariantList params;
    params << bankName;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    if (query.next()) {
        return query.value("id").toInt();
    }
    return -1;
}

// Получить название банка по ID
QString BankDAO::getBankNameById(int bankId) {
    QString sql = database_->getSQLManager()->getQuery("select_bank_by_id");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return "";
    }
    
    QVariantList params;
    params << bankId;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    if (query.next()) {
        return query.value("name").toString();
    }
    return "";
}

// Проверить существование банка перед сохранением
bool BankDAO::checkBankExistsBeforeSave(const QString& bankName) {
    QString sql = database_->getSQLManager()->getQuery("check_bank_exists");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << bankName;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    if (query.next()) {
        return query.value(0).toInt() > 0;
    }
    return false;
}

// Операции с бинарными файлами

// Создание бинарного файла с реальными данными из БД
bool BankDAO::createBinaryFile() {
    lastError_.clear();
    
    // Загружаем банки из БД
    QVector<Bank> banks = getAllBanksFromDB();
    
    if (banks.isEmpty()) {
        // Если в БД нет банков, создаем один примерный для демонстрации
        Bank exampleBank(1, "Мой банк", "Частный", 
                        "ул. Примерная, 123", "+7 (999) 123-45-67");
        exampleBank.addDeposit("Накопительный", 5.5);
        exampleBank.addCredit("Потребительский", 12.0, 500000, 5);
        banks.append(exampleBank);
    }
    
    // Конвертируем QVector в std::vector
    vector<Bank> stdBanks;
    stdBanks.reserve(banks.size());
    for (const Bank& bank : banks) {
        stdBanks.push_back(bank);
    }
    
    // Сохраняем в бин файл
    if (!FileManager::writeAllBanks(binaryFilename_.toStdString(), stdBanks)) {
        lastError_ = "Ошибка создания бинарного файла: " + QString::fromStdString(FileManager::getLastError());
        emit errorOccurred(lastError_);
        return false;
    }
    
    QString message = QString("Создан бинарный файл с %1 банками").arg(banks.size());
    emit operationCompleted(message);
    return true;
}

// Показать содержимое бинарного файла
void BankDAO::displayBinaryFile() {
    lastError_.clear();
    
    if (!FileManager::fileExists(binaryFilename_.toStdString())) {
        lastError_ = "Бинарный файл не существует";
        emit errorOccurred(lastError_);
        return;
    }
    
    vector<Bank> stdBanks = FileManager::readAllBanks(binaryFilename_.toStdString());
    QVector<Bank> banks;
    banks.reserve(stdBanks.size());
    for (const Bank& bank : stdBanks) {
        banks.append(bank);
    }
    
    qDebug() << "=== Содержимое бинарного файла (" << binaryFilename_ << ") ===";
    
    if (banks.isEmpty()) {
        qDebug() << "Файл пуст";
        return;
    }
    
    for (const Bank& bank : banks) {
        qDebug() << "Банк:" << QString::fromStdString(bank.getName());
        qDebug() << "  Форма собственности:" << QString::fromStdString(bank.getOwnership());
        qDebug() << "  Адрес:" << QString::fromStdString(bank.getAddress());
        qDebug() << "  Телефон:" << QString::fromStdString(bank.getPhone());
        qDebug() << "  Вклады:" << bank.getDepositCount() << "шт.";
        qDebug() << "  Кредиты:" << bank.getCreditCount() << "шт.";
        qDebug() << "  Карты:" << bank.getCardCount() << "шт.";
        qDebug() << "---";
    }
    
    emit operationCompleted(QString("Отображено %1 банков").arg(banks.size()));
}

// Банки с вкладами >= указанной ставки
QVector<Bank> BankDAO::findInBinaryByRate(double rate) {
    lastError_.clear();
    QVector<Bank> result;
    
    if (!FileManager::fileExists(binaryFilename_.toStdString())) {
        lastError_ = "Бинарный файл не существует";
        return result;
    }
    
    vector<Bank> allStdBanks = FileManager::readAllBanks(binaryFilename_.toStdString());
    QVector<Bank> allBanks;
    allBanks.reserve(allStdBanks.size());
    for (const Bank& bank : allStdBanks) {
        allBanks.append(bank);
    }
    
    for (const Bank& bank : allBanks) {
        if (bank.hasDepositRateAbove(rate)) {
            result.append(bank);
        }
    }
    
    emit operationCompleted(QString("Найдено %1 банков с вкладами >= %2%").arg(result.size()).arg(rate));
    return result;
}

// Добавить банк в бинарный файл
bool BankDAO::addToBinaryFile(const Bank& bank) {
    lastError_.clear();
    
    if (!FileManager::appendBank(binaryFilename_.toStdString(), bank)) {
        lastError_ = "Ошибка добавления банка в файл: " + QString::fromStdString(FileManager::getLastError());
        return false;
    }
    
    emit operationCompleted(QString("Банк добавлен в файл: %1").arg(QString::fromStdString(bank.getName())));
    return true;
}

// Удалить банки где ВСЕ вклады <= rate
bool BankDAO::removeFromBinaryByRate(double rate) {
    lastError_.clear();
    
    if (!FileManager::fileExists(binaryFilename_.toStdString())) {
        lastError_ = "Бинарный файл не существует";
        return false;
    }
    
    vector<Bank> allStdBanks = FileManager::readAllBanks(binaryFilename_.toStdString());
    QVector<Bank> allBanks;
    allBanks.reserve(allStdBanks.size());
    for (const Bank& bank : allStdBanks) {
        allBanks.append(bank);
    }
    
    QVector<Bank> filteredBanks;
    
    int removedCount = 0;
    for (const Bank& bank : allBanks) {
        bool shouldKeep = true;
        
        if (bank.getDepositCount() > 0) {
            // Проверяем, что у банка есть хотя бы один вклад с ставкой выше указанной
            if (!bank.hasDepositRateAbove(rate)) {
                removedCount++;
                shouldKeep = false;
            }
        }
        
        if (shouldKeep) {
            filteredBanks.append(bank);
        }
    }
    
    // Конвертируем QVector в vector
    vector<Bank> filteredStdBanks;
    filteredStdBanks.reserve(filteredBanks.size());
    for (const Bank& bank : filteredBanks) {
        filteredStdBanks.push_back(bank);
    }
    
    if (!FileManager::writeAllBanks(binaryFilename_.toStdString(), filteredStdBanks)) {
        lastError_ = "Ошибка обновления файла: " + QString::fromStdString(FileManager::getLastError());
        return false;
    }
    
    emit operationCompleted(QString("Удалено %1 банков, осталось %2").arg(removedCount).arg(filteredBanks.size()));
    return true;
}

// Изменить адрес банка по названию
bool BankDAO::updateAddressInBinary(const QString& bankName, const QString& newAddress) {
    lastError_.clear();
    
    if (!FileManager::fileExists(binaryFilename_.toStdString())) {
        lastError_ = "Бинарный файл не существует";
        return false;
    }
    
    vector<Bank> allStdBanks = FileManager::readAllBanks(binaryFilename_.toStdString());
    QVector<Bank> allBanks;
    allBanks.reserve(allStdBanks.size());
    for (const Bank& bank : allStdBanks) {
        allBanks.append(bank);
    }
    
    bool found = false;
    
    for (Bank& bank : allBanks) {
        if (QString::fromStdString(bank.getName()) == bankName) {
            bank.setAddress(newAddress.toStdString());
            found = true;
            break;
        }
    }
    
    if (!found) {
        lastError_ = "Банк с таким названием не найден";
        return false;
    }
    
    // Конвертируем QVector в std::vector
    vector<Bank> allStdBanks2;
    allStdBanks2.reserve(allBanks.size());
    for (const Bank& bank : allBanks) {
        allStdBanks2.push_back(bank);
    }
    
    if (!FileManager::writeAllBanks(binaryFilename_.toStdString(), allStdBanks2)) {
        lastError_ = "Ошибка обновления файла: " + QString::fromStdString(FileManager::getLastError());
        return false;
    }
    
    emit operationCompleted(QString("Обновлен адрес банка: %1").arg(bankName));
    return true;
}

// Операции с PostgreSQL

// Добавить банк
bool BankDAO::addBank(const QString& name, const QString& ownership, const QString& address, const QString& phone) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    if (checkBankExistsBeforeSave(name)) {
        lastError_ = QString("Банк '%1' уже существует").arg(name);
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("insert_bank");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << name << ownership << address << phone;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    
    if (query.lastError().isValid()) {
        lastError_ = "Ошибка добавления банка: " + query.lastError().text();
        return false;
    }
    
    // Также добавляем в бинарный файл
    Bank bank(0, name.toStdString(), ownership.toStdString(), address.toStdString(), phone.toStdString());
    addToBinaryFile(bank);
    
    emit operationCompleted(QString("Банк '%1' добавлен").arg(name));
    return true;
}

// Обновить банк
bool BankDAO::updateBank(const QString& oldName, const QString& newName, const QString& ownership, 
                        const QString& address, const QString& phone) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("update_bank");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << ownership << address << phone << oldName;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка обновления банка: " + database_->getLastError();
        return false;
    }
    
    // Также обновляем в бинарном файле
    if (oldName != newName) {
        // Если имя изменилось, нужно удалить старый и добавить новый
        // Пока просто обновим адрес
        updateAddressInBinary(oldName, address);
    } else {
        updateAddressInBinary(oldName, address);
    }
    
    emit operationCompleted(QString("Банк '%1' обновлен").arg(oldName));
    return true;
}

// Удалить банк
bool BankDAO::deleteBank(const QString& bankName) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("delete_bank");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << bankName;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка удаления банка: " + database_->getLastError();
        return false;
    }
    
    emit operationCompleted(QString("Банк '%1' удален").arg(bankName));
    return true;
}

// Добавить вклад
bool BankDAO::addDeposit(const QString& bankName, const Deposit& deposit) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    int bankId = getBankIdByName(bankName);
    if (bankId == -1) {
        lastError_ = QString("Банк '%1' не найден").arg(bankName);
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("insert_deposit");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << bankId << deposit.type << deposit.rate << deposit.minAmount 
           << deposit.termMonths << deposit.features;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка добавления вклада: " + database_->getLastError();
        return false;
    }
    
    emit operationCompleted(QString("Вклад '%1' добавлен для банка '%2'").arg(deposit.type).arg(bankName));
    return true;
}

// Добавить кредит
bool BankDAO::addCredit(const QString& bankName, const Credit& credit) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    int bankId = getBankIdByName(bankName);
    if (bankId == -1) {
        lastError_ = QString("Банк '%1' не найден").arg(bankName);
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("insert_credit");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << bankId << credit.type << credit.rate << credit.maxAmount 
           << credit.termYears << credit.minIncome;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка добавления кредита: " + database_->getLastError();
        return false;
    }
    
    emit operationCompleted(QString("Кредит '%1' добавлен для банка '%2'").arg(credit.type).arg(bankName));
    return true;
}

// Добавить карту
bool BankDAO::addCard(const QString& bankName, const Card& card) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    int bankId = getBankIdByName(bankName);
    if (bankId == -1) {
        lastError_ = QString("Банк '%1' не найден").arg(bankName);
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("insert_card");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << bankId << card.type << card.annualFee << card.cashback 
           << card.gracePeriodDays << card.additionalServices;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка добавления карты: " + database_->getLastError();
        return false;
    }
    
    emit operationCompleted(QString("Карта '%1' добавлена для банка '%2'").arg(card.type).arg(bankName));
    return true;
}

// Получить банк с лучшим вкладом
Bank BankDAO::getBestDepositOffer() {
    lastError_.clear();
    Bank bestBank;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return bestBank;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_best_deposit");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return bestBank;
    }
    
    QSqlQuery query = database_->executeQuery(sql);
    
    if (query.next()) {
        QString name = query.value("bank_name").toString();
        QString type = query.value("type").toString();
        double rate = query.value("rate").toDouble();
        int termMonths = query.value("term_months").toInt();
        
        // Получаем полную информацию о банке
        int bankId = getBankIdByName(name);
        if (bankId != -1) {
            QString bankInfoSql = database_->getSQLManager()->getQuery("select_bank_by_id");
            QSqlQuery bankQuery = database_->executeQuery(bankInfoSql, QVariantList() << bankId);
            
            if (bankQuery.next()) {
                QString ownership = bankQuery.value("ownership").toString();
                QString address = bankQuery.value("address").toString();
                QString phone = bankQuery.value("phone").toString();
                
                bestBank = Bank(bankId, name.toStdString(), ownership.toStdString(), 
                               address.toStdString(), phone.toStdString());
                bestBank.addDeposit(type.toStdString(), rate);
            }
        }
    }
    
    return bestBank;
}

// Получить банк с лучшим кредитом
Bank BankDAO::getBestCreditOffer() {
    lastError_.clear();
    Bank bestBank;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return bestBank;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_best_credit");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return bestBank;
    }
    
    QSqlQuery query = database_->executeQuery(sql);
    
    if (query.next()) {
        QString name = query.value("bank_name").toString();
        QString type = query.value("type").toString();
        double rate = query.value("rate").toDouble();
        double maxAmount = query.value("max_amount").toDouble();
        int termYears = query.value("term_years").toInt();
        
        // Получаем полную информацию о банке
        int bankId = getBankIdByName(name);
        if (bankId != -1) {
            QString bankInfoSql = database_->getSQLManager()->getQuery("select_bank_by_id");
            QSqlQuery bankQuery = database_->executeQuery(bankInfoSql, QVariantList() << bankId);
            
            if (bankQuery.next()) {
                QString ownership = bankQuery.value("ownership").toString();
                QString address = bankQuery.value("address").toString();
                QString phone = bankQuery.value("phone").toString();
                
                bestBank = Bank(bankId, name.toStdString(), ownership.toStdString(), 
                               address.toStdString(), phone.toStdString());
                bestBank.addCredit(type.toStdString(), rate, maxAmount, termYears);
            }
        }
    }
    
    return bestBank;
}

// Сравнить условия банков
QVector<Bank> BankDAO::compareBanks() {
    lastError_.clear();
    QVector<Bank> banks;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return banks;
    }
    
    QString sql = database_->getSQLManager()->getQuery("compare_banks");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return banks;
    }
    
    QSqlQuery query = database_->executeQuery(sql);
    
    while (query.next()) {
        QString name = query.value("name").toString();
        QString ownership = query.value("ownership").toString();
        QString address = query.value("address").toString();
        int depositCount = query.value("deposit_count").toInt();
        int creditCount = query.value("credit_count").toInt();
        int cardCount = query.value("card_count").toInt();
        double avgDepositRate = query.value("avg_deposit_rate").toDouble();
        
        // Получаем ID банка
        int bankId = getBankIdByName(name);
        
        Bank bank(bankId, name.toStdString(), ownership.toStdString(), address.toStdString(), "");
        
        if (depositCount > 0) {
            bank.addDeposit("Средний вклад", avgDepositRate);
        }
        
        banks.append(bank);
    }
    
    emit operationCompleted(QString("Сравнено %1 банков").arg(banks.size()));
    return banks;
}

// Получить статистику
QMap<QString, double> BankDAO::getStatistics() {
    lastError_.clear();
    QMap<QString, double> stats;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return stats;
    }
    
    // Банки
    QString bankSql = database_->getSQLManager()->getQuery("bank_stats");
    QSqlQuery bankQuery = database_->executeQuery(bankSql);
    if (bankQuery.next()) {
        stats["total_banks"] = bankQuery.value("total_banks").toDouble();
    }
    
    // Вклады
    QString depositSql = database_->getSQLManager()->getQuery("deposit_stats");
    QSqlQuery depositQuery = database_->executeQuery(depositSql);
    if (depositQuery.next()) {
        stats["total_deposits"] = depositQuery.value("total_deposits").toDouble();
        stats["deposit_types"] = depositQuery.value("deposit_types").toDouble();
    }
    
    QString avgDepositSql = database_->getSQLManager()->getQuery("average_deposit_rate");
    QSqlQuery avgDepositQuery = database_->executeQuery(avgDepositSql);
    if (avgDepositQuery.next()) {
        stats["avg_deposit_rate"] = avgDepositQuery.value("avg_rate").toDouble();
    }
    
    // Кредиты
    QString creditSql = database_->getSQLManager()->getQuery("credit_stats");
    QSqlQuery creditQuery = database_->executeQuery(creditSql);
    if (creditQuery.next()) {
        stats["total_credits"] = creditQuery.value("total_credits").toDouble();
        stats["credit_types"] = creditQuery.value("credit_types").toDouble();
    }
    
    QString avgCreditSql = database_->getSQLManager()->getQuery("average_credit_rate");
    QSqlQuery avgCreditQuery = database_->executeQuery(avgCreditSql);
    if (avgCreditQuery.next()) {
        stats["avg_credit_rate"] = avgCreditQuery.value("avg_rate").toDouble();
    }
    
    // Карты
    QString cardSql = database_->getSQLManager()->getQuery("card_stats");
    QSqlQuery cardQuery = database_->executeQuery(cardSql);
    if (cardQuery.next()) {
        stats["total_cards"] = cardQuery.value("total_cards").toDouble();
        stats["card_types"] = cardQuery.value("card_types").toDouble();
    }
    
    QString avgCashbackSql = database_->getSQLManager()->getQuery("average_cashback");
    QSqlQuery avgCashbackQuery = database_->executeQuery(avgCashbackSql);
    if (avgCashbackQuery.next()) {
        stats["avg_cashback"] = avgCashbackQuery.value("avg_cashback").toDouble();
    }
    
    emit operationCompleted("Статистика получена");
    return stats;
}

// Экспорт в CSV
bool BankDAO::exportToCSV(const QString& filename) {
    lastError_.clear();
    
    if (!checkUserPermission()) {
        return false;
    }
    
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        lastError_ = "Не удалось открыть файл для записи";
        return false;
    }
    
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    
    out << "Название;Форма собственности;Адрес;Телефон;Кол-во вкладов;Кол-во кредитов;Кол-во карт\n"; 
    
    QString sql = database_->getSQLManager()->getQuery("export_data");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        file.close();
        return false;
    }
    
    QSqlQuery query = database_->executeQuery(sql);
    
    int exportedCount = 0;
    while (query.next()) {
        QString name = query.value("name").toString();
        QString ownership = query.value("ownership").toString();
        QString address = query.value("address").toString();
        QString phone = query.value("phone").toString();
        int depositCount = query.value("deposit_count").toInt();
        int creditCount = query.value("credit_count").toInt();
        int cardCount = query.value("card_count").toInt();
        
        out << name << ";" 
            << ownership << ";" 
            << address << ";" 
            << phone << ";" 
            << depositCount << ";" 
            << creditCount << ";" 
            << cardCount << "\n";
        
        exportedCount++;
    }
    
    file.close();
    
    emit operationCompleted(QString("Экспортировано %1 банков в %2").arg(exportedCount).arg(filename));
    return true;
}

// Сгенерировать отчет
QString BankDAO::generateReport() {
    lastError_.clear();
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return "";
    }
    
    QString report;
    QTextStream stream(&report);
    
    stream << "Отчет по банковской системе\n";
    stream << "Дата формирования: " << QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm") << "\n";
    
    if (isUserLoggedIn()) {
        stream << "Пользователь: " << currentUserLogin_ << "\n";
    }
    stream << "\n";
    
    QMap<QString, double> stats = getStatistics();
    
    stream << "Общая статистика:\n";
    stream << "   • Всего банков: " << stats.value("total_banks", 0) << "\n";
    stream << "   • Всего вкладов: " << stats.value("total_deposits", 0) << "\n";
    stream << "   • Всего кредитов: " << stats.value("total_credits", 0) << "\n";
    stream << "   • Всего карт: " << stats.value("total_cards", 0) << "\n";
    stream << "   • Средняя ставка по вкладам: " << QString::number(stats.value("avg_deposit_rate", 0), 'f', 2) << "%\n";
    stream << "   • Средняя ставка по кредитам: " << QString::number(stats.value("avg_credit_rate", 0), 'f', 2) << "%\n";
    stream << "   • Типов вкладов: " << stats.value("deposit_types", 0) << "\n";
    stream << "   • Типов кредитов: " << stats.value("credit_types", 0) << "\n";
    stream << "   • Типов карт: " << stats.value("card_types", 0) << "\n";
    stream << "   • Средний кэшбэк по картам: " << QString::number(stats.value("avg_cashback", 0), 'f', 2) << "%\n\n";
    
    Bank bestDepositBank = getBestDepositOffer();
    Bank bestCreditBank = getBestCreditOffer();
    
    stream << "Лучшие предложения:\n";
    if (!bestDepositBank.getName().empty()) {
        stream << "   • Лучший вклад: " << QString::fromStdString(bestDepositBank.getName()) << "\n";
    }
    if (!bestCreditBank.getName().empty()) {
        stream << "   • Лучший кредит: " << QString::fromStdString(bestCreditBank.getName()) << "\n";
    }
    stream << "\n";
    
    stream << "Список банков:\n";
    
    QVector<Bank> banks = getAllBanksFromDB();
    for (int i = 0; i < banks.size(); ++i) {
        const Bank& bank = banks[i];
        stream << "   " << (i + 1) << ". " << QString::fromStdString(bank.getName()) 
               << " (" << QString::fromStdString(bank.getOwnership()) << ")\n";
        stream << "       Адрес: " << QString::fromStdString(bank.getAddress()) << "\n";
        stream << "       Телефон: " << QString::fromStdString(bank.getPhone()) << "\n";
        stream << "       Вклады: " << bank.getDepositCount() << " шт.\n";
        stream << "       Кредиты: " << bank.getCreditCount() << " шт.\n";
        stream << "       Карты: " << bank.getCardCount() << " шт.\n";
    }
    
    emit operationCompleted("Отчет сгенерирован");
    return report;
}

// Работа с пользователями

// Регистрация пользователя
bool BankDAO::registerUser(const QString& login, const QString& password) {
    lastError_.clear();
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    QString checkSql = database_->getSQLManager()->getQuery("check_user_exists");
    if (checkSql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList checkParams;
    checkParams << login;
    
    QSqlQuery checkQuery = database_->executeQuery(checkSql, checkParams);
    if (checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        lastError_ = "Пользователь с таким логином уже существует";
        return false;
    }
    
    if (password.length() < 6) {
        lastError_ = "Пароль должен содержать минимум 6 символов";
        return false;
    }
    
    QString hashedPassword = authManager_->hashPassword(password, "");
    
    QString sql = database_->getSQLManager()->getQuery("insert_user");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << login << hashedPassword;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка регистрации: " + database_->getLastError();
        return false;
    }
    
    emit operationCompleted(QString("Пользователь %1 зарегистрирован").arg(login));
    return true;
}

// Авторизация пользователя
bool BankDAO::loginUser(const QString& login, const QString& password) {
    lastError_.clear();
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_user_by_login");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << login;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    
    if (query.next()) {
        QString storedHash = query.value("password_hash").toString();
        
        if (authManager_->verifyPassword(password, storedHash, "")) {
            currentUserLogin_ = login;
            
            emit userLoggedIn(currentUserLogin_);
            emit operationCompleted(QString("Пользователь %1 авторизован").arg(login));
            return true;
        }
    }
    
    lastError_ = "Неверный логин или пароль";
    return false;
}

// Изменение пароля
bool BankDAO::changePassword(const QString& login, const QString& newPassword) {
    lastError_.clear();
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    if (newPassword.length() < 6) {
        lastError_ = "Пароль должен содержать минимум 6 символов";
        return false;
    }
    
    QString hashedPassword = authManager_->hashPassword(newPassword, "");
    
    QString sql = database_->getSQLManager()->getQuery("update_user_password");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return false;
    }
    
    QVariantList params;
    params << hashedPassword << login;
    
    if (!database_->execute(sql, params)) {
        lastError_ = "Ошибка изменения пароля: " + database_->getLastError();
        return false;
    }
    
    emit operationCompleted("Пароль успешно изменен");
    return true;
}

// Доп методы

// Получить все банки из БД
QVector<Bank> BankDAO::getAllBanksFromDB() {
    lastError_.clear();
    QVector<Bank> banks;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return banks;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_all_banks");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return banks;
    }
    
    QSqlQuery query = database_->executeQuery(sql);
    
    while (query.next()) {
        int id = query.value("id").toInt();
        QString name = query.value("name").toString();
        QString ownership = query.value("ownership").toString();
        QString address = query.value("address").toString();
        QString phone = query.value("phone").toString();
        
        Bank bank(id, name.toStdString(), ownership.toStdString(), 
                 address.toStdString(), phone.toStdString());
        banks.append(bank);
    }
    
    return banks;
}

// Получить вклады для банка
QVector<Deposit> BankDAO::getDepositsForBank(const QString& bankName) {
    lastError_.clear();
    QVector<Deposit> deposits;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return deposits;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_deposits_by_bank");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return deposits;
    }
    
    QVariantList params;
    params << bankName;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    
    while (query.next()) {
        QString type = query.value("type").toString();
        double rate = query.value("rate").toDouble();
        double minAmount = query.value("min_amount").toDouble();
        int termMonths = query.value("term_months").toInt();
        QString features = query.value("features").toString();
        
        deposits.append(Deposit(type, rate, minAmount, termMonths, features));
    }
    
    return deposits;
}

// Получить кредиты для банка
QVector<Credit> BankDAO::getCreditsForBank(const QString& bankName) {
    lastError_.clear();
    QVector<Credit> credits;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return credits;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_credits_by_bank");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return credits;
    }
    
    QVariantList params;
    params << bankName;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    
    while (query.next()) {
        QString type = query.value("type").toString();
        double rate = query.value("rate").toDouble();
        double maxAmount = query.value("max_amount").toDouble();
        int termYears = query.value("term_years").toInt();
        double minIncome = query.value("min_income").toDouble();
        
        credits.append(Credit(type, rate, maxAmount, termYears, minIncome));
    }
    
    return credits;
}

// Получить карты для банка
QVector<Card> BankDAO::getCardsForBank(const QString& bankName) {
    lastError_.clear();
    QVector<Card> cards;
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return cards;
    }
    
    QString sql = database_->getSQLManager()->getQuery("select_cards_by_bank");
    if (sql.isEmpty()) {
        lastError_ = "SQL запрос не найден";
        return cards;
    }
    
    QVariantList params;
    params << bankName;
    
    QSqlQuery query = database_->executeQuery(sql, params);
    
    while (query.next()) {
        QString type = query.value("type").toString();
        double annualFee = query.value("annual_fee").toDouble();
        double cashback = query.value("cashback").toDouble();
        int gracePeriodDays = query.value("grace_period_days").toInt();
        QString additionalServices = query.value("additional_services").toString();
        
        cards.append(Card(type, annualFee, cashback, gracePeriodDays, additionalServices));
    }
    
    return cards;
}

// Сохранить вклады в БД
bool BankDAO::saveDepositsToDB(int bankId, const QVector<Deposit>& deposits) {
    for (const Deposit& deposit : deposits) {
        QString sql = database_->getSQLManager()->getQuery("insert_deposit");
        if (sql.isEmpty()) return false;
        
        QVariantList params;
        params << bankId << deposit.type << deposit.rate << deposit.minAmount 
               << deposit.termMonths << deposit.features;
        
        if (!database_->execute(sql, params)) {
            return false;
        }
    }
    return true;
}

// Сохранить кредиты в БД
bool BankDAO::saveCreditsToDB(int bankId, const QVector<Credit>& credits) {
    for (const Credit& credit : credits) {
        QString sql = database_->getSQLManager()->getQuery("insert_credit");
        if (sql.isEmpty()) return false;
        
        QVariantList params;
        params << bankId << credit.type << credit.rate << credit.maxAmount 
               << credit.termYears << credit.minIncome;
        
        if (!database_->execute(sql, params)) {
            return false;
        }
    }
    return true;
}

// Сохранить карты в БД
bool BankDAO::saveCardsToDB(int bankId, const QVector<Card>& cards) {
    for (const Card& card : cards) {
        QString sql = database_->getSQLManager()->getQuery("insert_card");
        if (sql.isEmpty()) return false;
        
        QVariantList params;
        params << bankId << card.type << card.annualFee << card.cashback 
               << card.gracePeriodDays << card.additionalServices;
        
        if (!database_->execute(sql, params)) {
            return false;
        }
    }
    return true;
}

// Проверить существование банка
bool BankDAO::bankExists(const QString& bankName) {
    return checkBankExistsBeforeSave(bankName);
}

// Выход пользователя
void BankDAO::logoutUser() {
    currentUserLogin_.clear();
    emit userLoggedOut();
    emit operationCompleted("Пользователь вышел из системы");
}

// Проверить соединение с БД
bool BankDAO::testConnection() {
    lastError_.clear();
    
    if (!database_->isConnected()) {
        lastError_ = "Нет подключения к БД";
        return false;
    }
    
    QSqlQuery query = database_->executeQuery("SELECT 1");
    if (query.next() && query.value(0).toInt() == 1) {
        emit operationCompleted("Соединение с БД установлено");
        return true;
    }
    
    lastError_ = "Тестовый запрос не выполнен";
    return false;
}
