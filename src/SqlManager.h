#ifndef SQLMANAGER_H
#define SQLMANAGER_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QFile>
#include <QTextStream>
#include <QDebug>

class SQLManager : public QObject {
    Q_OBJECT

public:
    explicit SQLManager(QObject *parent = nullptr);
    
    // Загрузка SQL из файла
    bool loadFromFile(const QString &filename);
    
    // Получение SQL запроса по имени
    QString getQuery(const QString &queryName) const;
    
    // Проверка наличия запроса
    bool hasQuery(const QString &queryName) const;
    
    // Получение всех запросов
    QMap<QString, QString> getAllQueries() const { return queries; }

private:
    QMap<QString, QString> queries;
    
    // Парсинг SQL файла
    void parseSQLFile(const QString &content);
};

#endif
