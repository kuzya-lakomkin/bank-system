#ifndef USER_H
#define USER_H
#include <QString>
#include <QDateTime>
#include <QMetaType>

class User {
public:
    User();
    User(int id, const QString &login, const QString &passwordHash, const QString &role = "user", const QDateTime &createdAt = QDateTime::currentDateTime());
    User(const User &other);
    ~User();
    
    User &operator=(const User &other);
    bool operator==(const User &other) const;
    bool operator!=(const User &other) const;
    
    //геттеры
    int getId() const { return id_; }
    QString getLogin() const { return login_; }
    QString getPasswordHash() const { return passwordHash_; }
    QString getRole() const { return role_; }
    QDateTime getCreatedAt() const { return createdAt_; }
    QDateTime getUpdatedAt() const { return updatedAt_; }
    bool isActive() const { return isActive_; }
    
    //сеттеры
    void setId(int id) { 
        if (id >= 0) id_ = id; 
        updatedAt_ = QDateTime::currentDateTime();
    }
    
    void setLogin(const QString &login);
    void setPasswordHash(const QString &passwordHash);
    void setRole(const QString &role);
    void setCreatedAt(const QDateTime &createdAt) { createdAt_ = createdAt; }
    void setUpdatedAt(const QDateTime &updatedAt) { updatedAt_ = updatedAt; }
    void setActive(bool active) { 
        isActive_ = active; 
        updatedAt_ = QDateTime::currentDateTime();
    }
    
    //валидация
    bool isValid() const;
    static bool isValidLogin(const QString &login);
    static bool isValidPassword(const QString &password);
    static bool isValidRole(const QString &role);
    static bool isValidId(int id);
    
    //статические методы для преобразования
    static QString roleToString(const QString &role);
    static QString statusToString(bool isActive);
    static QString formatDateTime(const QDateTime &dt);
    
    //сериализация
    QString toString() const;
    QString toJson() const;
    QString toCsv() const;
    
    //работа с паролями
    void changePassword(const QString &newPasswordHash);
    bool checkPasswordExpiry(int maxDays = 90) const;
    
    //права доступа
    bool hasPermission(const QString &permission) const;
    bool isAdmin() const { return role_ == "admin"; }
    bool isManager() const { return role_ == "manager"; }
    bool isUser() const { return role_ == "user"; }
    
private:
    int id_;
    QString login_;
    QString passwordHash_;
    QString role_;
    QDateTime createdAt_;
    QDateTime updatedAt_;
    bool isActive_;
    
    //инициализация
    void init();
    
    //вспомогательные методы валидации
    static bool containsOnlyAllowedChars(const QString &str, const QString &allowedChars);
    static bool isValidEmail(const QString &email);
};

Q_DECLARE_METATYPE(User)

#endif 
