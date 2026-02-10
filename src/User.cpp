#include "User.h"
#include <QRegularExpression>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <cmath>

User::User() : id_(0), role_("user"), isActive_(true) {
    init();
}

User::User(int id, const QString &login, const QString &passwordHash, const QString &role, const QDateTime &createdAt) : id_(id), login_(login), passwordHash_(passwordHash), role_(role), createdAt_(createdAt), isActive_(true) {
    init();
    if (createdAt_.isNull()) {
        createdAt_ = QDateTime::currentDateTime();
    }
    updatedAt_ = createdAt_;
}

User::User(const User &other) : id_(other.id_), login_(other.login_), passwordHash_(other.passwordHash_), role_(other.role_), createdAt_(other.createdAt_), updatedAt_(other.updatedAt_), isActive_(other.isActive_) {}

User::~User() {}

User &User::operator=(const User &other) {
    if (this != &other) {
        id_ = other.id_;
        login_ = other.login_;
        passwordHash_ = other.passwordHash_;
        role_ = other.role_;
        createdAt_ = other.createdAt_;
        updatedAt_ = other.updatedAt_;
        isActive_ = other.isActive_;
    }
    return *this;
}

bool User::operator==(const User &other) const {
    return id_ == other.id_ &&
           login_ == other.login_ &&
           passwordHash_ == other.passwordHash_ &&
           role_ == other.role_ &&
           isActive_ == other.isActive_;
}

bool User::operator!=(const User &other) const {
    return !(*this == other);
}

//инициализация
void User::init() {
    if (login_.isEmpty()) login_ = "guest";
    if (role_.isEmpty()) role_ = "user";
    if (!createdAt_.isValid()) createdAt_ = QDateTime::currentDateTime();
    if (!updatedAt_.isValid()) updatedAt_ = createdAt_;
}

void User::setLogin(const QString &login) { //сеттер для логина с валидацией
    if (isValidLogin(login)) {
        login_ = login;
        updatedAt_ = QDateTime::currentDateTime();
    } else {
        qWarning() << "Неверный формат логина:" << login;
    }
}

void User::setPasswordHash(const QString &passwordHash) { //сеттер для хеша пароля
    if (passwordHash.length() == 64) { // SHA-256 hex длина
        passwordHash_ = passwordHash;
        updatedAt_ = QDateTime::currentDateTime();
    } else {
        qWarning() << "Неверная длина хеша пароля. Ожидается 64 символа, получено:" 
                   << passwordHash.length();
    }
}

void User::setRole(const QString &role) { //сеттер для роли с валидацией
    if (isValidRole(role)) {
        role_ = role;
        updatedAt_ = QDateTime::currentDateTime();
    } else {
        qWarning() << "Неверная роль:" << role << ". Установлена роль 'user'";
        role_ = "user";
    }
}

bool User::isValid() const { //проверка валидности пользователя
    return isValidId(id_) && 
           isValidLogin(login_) && 
           !passwordHash_.isEmpty() && 
           isValidRole(role_) &&
           createdAt_.isValid() &&
           updatedAt_.isValid();
}

bool User::isValidId(int id) { //валидация ID
    return id >= 0;
}

bool User::isValidLogin(const QString &login) { //валидация логина
    if (login.isEmpty() || login.length() < 3 || login.length() > 50) {
        return false;
    }
    
    //логин должен начинаться с буквы
    if (!login[0].isLetter()) {
        return false;
    }
    
    //логин должен содержать только буквы, цифры, подчеркивание и точку
    QRegularExpression regex("^[a-zA-Z][a-zA-Z0-9_.]*$");
    return regex.match(login).hasMatch();
}

bool User::isValidPassword(const QString &password) { //валидация пароля
    if (password.length() < 8) {
        return false;
    }
    
    bool hasUpper = false;
    bool hasLower = false;
    bool hasDigit = false;
    
    for (const QChar &ch : password) {
        if (ch.isUpper()) hasUpper = true;
        else if (ch.isLower()) hasLower = true;
        else if (ch.isDigit()) hasDigit = true;
    }
    
    return hasUpper && hasLower && hasDigit;
}

bool User::isValidRole(const QString &role){ //валидация роли
    return role == "user" || role == "admin" || role == "manager" || role == "guest";
}

QString User::roleToString(const QString &role) { //преобразование роли в строку
    if (role == "admin") return "Администратор";
    if (role == "manager") return "Менеджер";
    if (role == "user") return "Пользователь";
    if (role == "guest") return "Гость";
    return "Неизвестная роль";
}

QString User::statusToString(bool isActive) { //преобразование статуса в строку
    return isActive ? "Активен" : "Заблокирован";
}

QString User::formatDateTime(const QDateTime &dt) { //форматирование даты и времени
    return dt.toString("dd.MM.yyyy HH:mm:ss");
}

QString User::toString() const { //преобразование в строку
    return QString("User[id=%1, login=%2, role=%3, active=%4, created=%5, updated=%6]")
        .arg(id_)
        .arg(login_)
        .arg(role_)
        .arg(isActive_ ? "yes" : "no")
        .arg(formatDateTime(createdAt_))
        .arg(formatDateTime(updatedAt_));
}

QString User::toJson() const { //преобразование в JSON
    QJsonObject json;
    json["id"] = id_;
    json["login"] = login_;
    json["role"] = role_;
    json["is_active"] = isActive_;
    json["created_at"] = createdAt_.toString(Qt::ISODate);
    json["updated_at"] = updatedAt_.toString(Qt::ISODate);
    
    QJsonDocument doc(json);
    return QString::fromUtf8(doc.toJson(QJsonDocument::Compact));
}

QString User::toCsv() const { //преобразование в CSV
    return QString("%1;%2;%3;%4;%5;%6")
        .arg(id_)
        .arg(login_)
        .arg(role_)
        .arg(isActive_ ? "active" : "inactive")
        .arg(createdAt_.toString("yyyy-MM-dd HH:mm:ss"))
        .arg(updatedAt_.toString("yyyy-MM-dd HH:mm:ss"));
}

void User::changePassword(const QString &newPasswordHash) { //изменение пароля
    if (newPasswordHash.length() == 64) {
        passwordHash_ = newPasswordHash;
        updatedAt_ = QDateTime::currentDateTime();
    }
}

bool User::checkPasswordExpiry(int maxDays) const { //проверка срока действия пароля
    QDateTime expiryDate = updatedAt_.addDays(maxDays);
    return QDateTime::currentDateTime() < expiryDate;
}

bool User::hasPermission(const QString &permission) const { //проверка прав доступа
    if (role_ == "admin") {
        return true; // Администратор имеет все права
    }
    
    if (role_ == "manager") {
        // Менеджер имеет ограниченные права
        QStringList managerPermissions = {
            "view_banks", "add_banks", "edit_banks",
            "view_users", "edit_users"
        };
        return managerPermissions.contains(permission);
    }
    
    if (role_ == "user") {
        // Обычный пользователь
        QStringList userPermissions = {
            "view_banks", "view_users"
        };
        return userPermissions.contains(permission);
    }
    
    return false; // Гость не имеет прав
}

bool User::isValidEmail(const QString &email) { //проверка email
    QRegularExpression regex(
        "^[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@"
        "[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?"
        "(?:\\.[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)*$"
    );
    return regex.match(email).hasMatch();
}

bool User::containsOnlyAllowedChars(const QString &str, const QString &allowedChars) { //проверка символов
    for (const QChar &ch : str) {
        if (!allowedChars.contains(ch)) {
            return false;
        }
    }
    return true;
}
