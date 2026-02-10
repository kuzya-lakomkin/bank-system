#include <QApplication>
#include <QStyleFactory>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QStandardPaths>
#include <QDir>
#include <QLibraryInfo>
#include <QPluginLoader>
#include <QSqlDatabase>
#include <QDebug>
#include "MainWindow.h"
#include "DialogAuth.h"
#include "Database.h"
#include "AuthManager.h"
#include "SQLManager.h"
using namespace std;

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Установка путей к плагинам
    QString pluginPath = QLibraryInfo::path(QLibraryInfo::PluginsPath);
    qDebug() << "Путь к плагинам Qt:" << pluginPath;
    
    QStringList pluginPaths;
    pluginPaths << pluginPath
                << "/usr/lib/x86_64-linux-gnu/qt6/plugins"
                << "/usr/local/lib/qt6/plugins"
                << QCoreApplication::applicationDirPath() + "/plugins";
    
    for (const QString &path : pluginPaths) {
        if (QDir(path).exists()) {
            qDebug() << "Добавляем путь к плагинам:" << path;
            app.addLibraryPath(path);
        }
    }
    
    // Проверяем плагин PostgreSQL
    QString psqlPlugin = "/usr/lib/x86_64-linux-gnu/qt6/plugins/sqldrivers/libqsqlpsql.so";
    if (QFile::exists(psqlPlugin)) {
        qDebug() << "Плагин PostgreSQL найден:" << psqlPlugin;
    } else {
        qDebug() << "Плагин PostgreSQL не найден по пути:" << psqlPlugin;
        // Ищем в других местах
        QStringList possiblePaths = {
            "/usr/lib/qt6/plugins/sqldrivers/libqsqlpsql.so",
            "/opt/qt6/plugins/sqldrivers/libqsqlpsql.so",
            QCoreApplication::applicationDirPath() + "/sqldrivers/libqsqlpsql.so"
        };
        
        for (const QString& path : possiblePaths) {
            if (QFile::exists(path)) {
                qDebug() << "Найден плагин PostgreSQL:" << path;
                psqlPlugin = path;
                break;
            }
        }
    }
    
    app.setStyle(QStyleFactory::create("Fusion"));
    
    // Стилизация (можно оставить ваш существующий CSS)
    QString styleSheet = R"(
        QDialog {
            background-color: #f5f5f5;
        }
        QLabel {
            color: #333;
        }
        QLineEdit {
            padding: 5px;
            border: 1px solid #ccc;
            border-radius: 3px;
            background-color: white;
        }
        QPushButton {
            padding: 8px 16px;
            background-color: #4CAF50;
            color: white;
            border: none;
            border-radius: 3px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #45a049;
        }
    )";
    
    app.setStyleSheet(styleSheet);
    
    // Настройка шрифта
    QFont defaultFont("Arial", 10);
    app.setFont(defaultFont);
    
    try {
        // Создаем объекты
        Database* database = new Database();
        AuthManager* authManager = new AuthManager();
        SQLManager* sqlManager = database->getSQLManager();
        
        // Проверяем загрузку SQL
        if (!sqlManager->loadFromFile("init.sql")) {
            qWarning() << "Не удалось загрузить SQL файл. Создаем пустой файл...";
            
            // Создаем файл с базовыми SQL запросами
            QFile sqlFile("init.sql");
            if (sqlFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&sqlFile);
                out << "-- Базовые SQL запросы\n";
                out << "SELECT 1;";
                sqlFile.close();
            }
        }
        
        // Показываем диалог авторизации
        DialogAuth authDialog(database, authManager, sqlManager);
        if (authDialog.exec() != QDialog::Accepted) {
            // Если не авторизовались, выходим
            delete authManager;
            delete database;
            return 0;
        }
        
        // Получаем логин авторизованного пользователя
        QString currentUser = authDialog.getCurrentUser();
        
        // Проверяем подключение к БД
        if (!database->isConnected() && !database->connect()) {
            QMessageBox::critical(nullptr, "Ошибка", 
                "Не удалось подключиться к базе данных.\n"
                "Проверьте:\n"
                "1. Установлен ли PostgreSQL\n"
                "2. Запущена ли служба PostgreSQL\n"
                "3. Правильность параметров подключения");
            delete authManager;
            delete database;
            return 1;
        }
        
        // Создаем главное окно
        MainWindow* window = new MainWindow(database, authManager, currentUser);
        window->setWindowTitle("Банковская система - " + currentUser);
        window->show();
        
        int result = app.exec();
        
        // Очистка
        delete window;
        delete authManager;
        delete database;
        
        return result;
        
    } catch (const exception &e) {
        QMessageBox::critical(nullptr, "Критическая ошибка", 
            QString("Произошла ошибка при запуске приложения:\n%1").arg(e.what()));
        return 1;
    }
}
