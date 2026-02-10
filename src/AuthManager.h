#ifndef AUTHMANAGER_H
#define AUTHMANAGER_H
#include <QObject>
#include <QString>
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QByteArray>

class AuthManager : public QObject {
    Q_OBJECT

public:
    explicit AuthManager(QObject *parent = nullptr);
    ~AuthManager();

    
    QString hashPassword(const QString &password, const QString &salt = ""); //хеширование пароля с солью
    
    bool verifyPassword(const QString &password, const QString &hash, const QString &salt = ""); //проверка пароля
    
    QString generateSalt(int length = 16); //генерация соли
    
    static QString generateRandomString(int length = 16); //генерация случайной строки
    
    QString generateSecurePassword(int length = 12); //генерация пароля
    
    static bool checkPasswordStrength(const QString &password); //проверка сложности пароля
    
    bool saveHashToFile(const QString &filename, const QString &hash); //сохранение хеша в файл
    
    QString loadHashFromFile(const QString &filename); //загрузка хеша из файла
    
    QString getLastError() const { return lastError_; } //геттеры

signals:
    void passwordHashed(const QString &hash);
    void passwordVerified(bool success);
    void saltGenerated(const QString &salt);
    void errorOccurred(const QString &error);

private:
    QString lastError_;
    
    //вспомогательные методы
    QString bytesToHex(const QByteArray &bytes);
    QByteArray hexToBytes(const QString &hex);
    
    //константы для генерации паролей
    static const QString UPPERCASE;
    static const QString LOWERCASE;
    static const QString DIGITS;
    static const QString SPECIAL_CHARS;
};

#endif 
