#include "SQLManager.h"

SQLManager::SQLManager(QObject *parent) : QObject(parent) {}

bool SQLManager::loadFromFile(const QString &filename) {
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Не удалось открыть SQL файл:" << filename;
        return false;
    }
    
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QString content = in.readAll();
    file.close();
    
    parseSQLFile(content);
    return true;
}

void SQLManager::parseSQLFile(const QString &content) {
    queries.clear();
    
    QStringList lines = content.split('\n');
    QString currentQuery;
    QString currentQueryName;
    bool inQuery = false;
    
    for (const QString &line : lines) {
        QString trimmed = line.trimmed();
        
        if (trimmed.startsWith("-- :name_")) {
            // Начало именованного запроса
            if (inQuery && !currentQueryName.isEmpty()) {
                queries[currentQueryName] = currentQuery.trimmed();
                currentQuery.clear();
            }
            
            // Извлекаем имя запроса
            int start = trimmed.indexOf(":name_") + 6;
            int end = trimmed.indexOf(":", start);
            if (end > start) {
                currentQueryName = trimmed.mid(start, end - start);
                inQuery = true;
            }
        } else if (inQuery && !trimmed.startsWith("--") && !trimmed.isEmpty()) {
            // Добавляем строку к текущему запросу
            currentQuery += line + "\n";
        }
    }
    
    // Добавляем последний запрос
    if (inQuery && !currentQueryName.isEmpty() && !currentQuery.isEmpty()) {
        queries[currentQueryName] = currentQuery.trimmed();
    }
    
    qDebug() << "Загружено SQL запросов:" << queries.size();
}

QString SQLManager::getQuery(const QString &queryName) const {
    return queries.value(queryName, "");
}

bool SQLManager::hasQuery(const QString &queryName) const {
    return queries.contains(queryName);
}
