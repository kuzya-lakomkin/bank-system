#include "AuthManager.h"
#include <QStringConverter>

//инициализация статических констант
const QString AuthManager::UPPERCASE = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
const QString AuthManager::LOWERCASE = "abcdefghijklmnopqrstuvwxyz";
const QString AuthManager::DIGITS = "0123456789";
const QString AuthManager::SPECIAL_CHARS = "!@#$%^&*()_+-=[]{}|;:,.<>?";

AuthManager::AuthManager(QObject *parent) : QObject(parent) {}
AuthManager::~AuthManager() {}

QString AuthManager::hashPassword(const QString &password, const QString &salt) { //хеширование пароля с солью
    lastError_.clear();
    
    if (password.isEmpty()) {
        lastError_ = "Пароль не может быть пустым";
        emit errorOccurred(lastError_);
        return QString();
    }
    
    try {
        QString dataToHash = salt.isEmpty() ? password : password + salt;
        
        QByteArray hash = QCryptographicHash::hash(
            dataToHash.toUtf8(), 
            QCryptographicHash::Sha256
        );
        
        QString result = bytesToHex(hash);
        emit passwordHashed(result);
        return result;
        
    } catch (const std::exception &e) {
        lastError_ = QString("Ошибка хеширования: %1").arg(e.what());
        emit errorOccurred(lastError_);
        return QString();
    }
}

bool AuthManager::verifyPassword(const QString &password, const QString &hash, const QString &salt) { //проверка пароля
    lastError_.clear();
    
    if (password.isEmpty() || hash.isEmpty()) {
        lastError_ = "Пароль или хеш не может быть пустым";
        return false;
    }
    
    QString calculatedHash = hashPassword(password, salt);
    
    bool result = (calculatedHash == hash);
    emit passwordVerified(result);
    
    if (!result) {
        lastError_ = "Пароль неверен";
    }
    
    return result;
}


QString AuthManager::generateSalt(int length) { //генерация соли
    lastError_.clear();
    
    if (length < 8 || length > 64) {
        lastError_ = "Длина соли должна быть от 8 до 64 символов";
        return QString();
    }
    
    QString salt = generateRandomString(length);
    emit saltGenerated(salt);
    return salt;
}


QString AuthManager::generateRandomString(int length) { //генерация случайной строки
    const QString charset = UPPERCASE + LOWERCASE + DIGITS + SPECIAL_CHARS;
    QString result;
    
    //используем криптографически безопасный генератор
    QRandomGenerator *generator = QRandomGenerator::system();
    
    for (int i = 0; i < length; ++i) {
        int index = generator->bounded(charset.length());
        result.append(charset.at(index));
    }
    
    return result;
}

QString AuthManager::generateSecurePassword(int length) { //генерация пароля
    lastError_.clear();
    
    if (length < 8) {
        lastError_ = "Длина пароля должна быть минимум 8 символов";
        return QString();
    }
    
    QRandomGenerator *generator = QRandomGenerator::system();
    QString password;
    
    //гарантируем наличие как минимум одного символа каждого типа
    password.append(UPPERCASE.at(generator->bounded(UPPERCASE.length())));
    password.append(LOWERCASE.at(generator->bounded(LOWERCASE.length())));
    password.append(DIGITS.at(generator->bounded(DIGITS.length())));
    password.append(SPECIAL_CHARS.at(generator->bounded(SPECIAL_CHARS.length())));
    
    //заполняем оставшуюся длину случайными символами
    const QString allChars = UPPERCASE + LOWERCASE + DIGITS + SPECIAL_CHARS;
    for (int i = password.length(); i < length; ++i) {
        password.append(allChars.at(generator->bounded(allChars.length())));
    }
    
    //перемешиваем символы
    QString shuffledPassword;
    while (!password.isEmpty()) {
        int index = generator->bounded(password.length());
        shuffledPassword.append(password.at(index));
        password.remove(index, 1);
    }
    
    return shuffledPassword;
}

bool AuthManager::checkPasswordStrength(const QString &password) { //проверка сложности пароля
    if (password.length() < 8) {
        return false;
    }
    
    bool hasUpper = false;
    bool hasLower = false;
    bool hasDigit = false;
    bool hasSpecial = false;
    
    for (const QChar &ch : password) {
        if (UPPERCASE.contains(ch)) hasUpper = true;
        else if (LOWERCASE.contains(ch)) hasLower = true;
        else if (DIGITS.contains(ch)) hasDigit = true;
        else if (SPECIAL_CHARS.contains(ch)) hasSpecial = true;
    }
    
    return (hasUpper && hasLower && hasDigit && hasSpecial);
}

bool AuthManager::saveHashToFile(const QString &filename, const QString &hash) { //сохранение хеша в файл
    lastError_.clear();
    
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        lastError_ = QString("Не удалось открыть файл %1 для записи").arg(filename);
        return false;
    }
    
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8); // исправлено: setCodec заменен на setEncoding
    out << hash;
    
    file.close();
    return true;
}

QString AuthManager::loadHashFromFile(const QString &filename) { //загрузка хеша из файла
    lastError_.clear();
    
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        lastError_ = QString("Не удалось открыть файл %1 для чтения").arg(filename);
        return QString();
    }
    
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QString hash = in.readAll().trimmed();
    
    file.close();
    return hash;
}

QString AuthManager::bytesToHex(const QByteArray &bytes) { //преобразование байтов в hex строку
    return bytes.toHex();
}

QByteArray AuthManager::hexToBytes(const QString &hex) { //преобразование hex строки в байты
    return QByteArray::fromHex(hex.toUtf8());
}
