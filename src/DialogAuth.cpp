#include "DialogAuth.h"

DialogAuth::DialogAuth(Database* db, AuthManager* auth, SQLManager* sql, QWidget* parent) 
    : QDialog(parent), database(db), authManager(auth), sqlManager(sql) {
    
    setWindowTitle("Авторизация");
    setModal(true);
    setFixedSize(350, 220);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    
    // Заголовок
    QLabel* lblTitle = new QLabel("Банковская система", this);
    lblTitle->setAlignment(Qt::AlignCenter);
    QFont titleFont = lblTitle->font();
    titleFont.setPointSize(14);
    titleFont.setBold(true);
    lblTitle->setFont(titleFont);
    
    // Логин
    editLogin = new QLineEdit(this);
    editLogin->setPlaceholderText("Введите логин");
    
    // Пароль
    editPassword = new QLineEdit(this);
    editPassword->setEchoMode(QLineEdit::Password);
    editPassword->setPlaceholderText("Введите пароль");
    
    // Подтверждение пароля (скрытое, для регистрации)
    editConfirmPassword = new QLineEdit(this);
    editConfirmPassword->setEchoMode(QLineEdit::Password);
    editConfirmPassword->setPlaceholderText("Подтвердите пароль");
    editConfirmPassword->hide();
    
    // Кнопки
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    btnLogin = new QPushButton("Вход", this);
    btnRegister = new QPushButton("Регистрация", this);
    btnChangePassword = new QPushButton("Сменить пароль", this);
    
    btnLogin->setMinimumHeight(30);
    btnRegister->setMinimumHeight(30);
    btnChangePassword->setMinimumHeight(30);
    
    buttonLayout->addWidget(btnLogin);
    buttonLayout->addWidget(btnRegister);
    buttonLayout->addWidget(btnChangePassword);
    
    // Добавление на форму
    mainLayout->addWidget(lblTitle);
    mainLayout->addWidget(new QLabel("Логин:", this));
    mainLayout->addWidget(editLogin);
    mainLayout->addWidget(new QLabel("Пароль:", this));
    mainLayout->addWidget(editPassword);
    mainLayout->addLayout(buttonLayout);
    
    // Подключение сигналов
    connect(btnLogin, &QPushButton::clicked, this, &DialogAuth::onLoginClicked);
    connect(btnRegister, &QPushButton::clicked, this, &DialogAuth::onRegisterClicked);
    connect(btnChangePassword, &QPushButton::clicked, this, &DialogAuth::onChangePasswordClicked);
}

void DialogAuth::onLoginClicked() {
    if (registerMode) {
        // Возврат из режима регистрации
        setFixedSize(350, 220);
        editConfirmPassword->hide();
        btnLogin->setText("Вход");
        btnRegister->setText("Регистрация");
        registerMode = false;
        return;
    }
    
    QString login = editLogin->text().trimmed();
    QString password = editPassword->text();
    
    if (login.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Заполните все поля");
        return;
    }
    
    // Проверка в БД
    if (!database->isConnected()) {
        if (!database->connect()) {
            QMessageBox::critical(this, "Ошибка", "Не удалось подключиться к БД");
            return;
        }
    }
    
    QString sql = sqlManager->getQuery("select_user_by_login");
    QSqlQuery query = database->executeQuery(sql, QVariantList() << login);
    
    if (query.next()) {
        QString storedHash = query.value("password_hash").toString();
        
        if (authManager->verifyPassword(password, storedHash, "")) {
            authenticated = true;
            currentUser = login;
            accept();
        } else {
            QMessageBox::warning(this, "Ошибка", "Неверный пароль");
            editPassword->clear();
            editPassword->setFocus();
        }
    } else {
        QMessageBox::warning(this, "Ошибка", "Пользователь не найден");
    }
}

void DialogAuth::onRegisterClicked() {
    if (!registerMode) {
        // Переключаемся в режим регистрации
        setFixedSize(350, 270);
        editConfirmPassword->show();
        btnLogin->setText("Назад");
        btnRegister->setText("Зарегистрироваться");
        registerMode = true;
        editConfirmPassword->clear();
        return;
    }
    
    // Выполняем регистрацию
    QString login = editLogin->text().trimmed();
    QString password = editPassword->text();
    QString confirmPassword = editConfirmPassword->text();
    
    if (login.isEmpty() || password.isEmpty() || confirmPassword.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Заполните все поля");
        return;
    }
    
    if (password != confirmPassword) {
        QMessageBox::warning(this, "Ошибка", "Пароли не совпадают");
        editConfirmPassword->clear();
        editConfirmPassword->setFocus();
        return;
    }
    
    if (password.length() < 6) {
        QMessageBox::warning(this, "Ошибка", "Пароль должен содержать минимум 6 символов");
        return;
    }
    
    // Проверяем, существует ли пользователь
    QString checkSql = sqlManager->getQuery("check_user_exists");
    QSqlQuery checkQuery = database->executeQuery(checkSql, QVariantList() << login);
    
    if (checkQuery.next() && checkQuery.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Ошибка", "Пользователь с таким логином уже существует");
        return;
    }
    
    // Хешируем пароль
    QString hashedPassword = authManager->hashPassword(password, "");
    if (hashedPassword.isEmpty()) {
        QMessageBox::critical(this, "Ошибка", "Ошибка хеширования пароля");
        return;
    }
    
    // Добавляем пользователя
    QString insertSql = sqlManager->getQuery("insert_user");
    QSqlQuery insertQuery = database->executeQuery(insertSql, QVariantList() << login << hashedPassword);
    
    if (insertQuery.lastError().isValid()) {
        QMessageBox::critical(this, "Ошибка", "Ошибка регистрации: " + insertQuery.lastError().text());
    } else {
        QMessageBox::information(this, "Успешно", "Регистрация завершена");
        // Возвращаемся в режим входа
        onLoginClicked(); // Вызовем нажатие "Назад"
    }
}

void DialogAuth::onChangePasswordClicked() {
    QString login = editLogin->text().trimmed();
    
    if (login.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите логин");
        return;
    }
    
    // Проверяем существование пользователя
    QString checkSql = sqlManager->getQuery("check_user_exists");
    QSqlQuery checkQuery = database->executeQuery(checkSql, QVariantList() << login);
    
    if (!checkQuery.next() || checkQuery.value(0).toInt() == 0) {
        QMessageBox::warning(this, "Ошибка", "Пользователь не найден");
        return;
    }
    
    // Запрашиваем новый пароль
    bool ok;
    QString newPassword = QInputDialog::getText(this, "Смена пароля", 
        "Введите новый пароль:", QLineEdit::Password, "", &ok);
    
    if (!ok || newPassword.isEmpty()) {
        return;
    }
    
    if (newPassword.length() < 6) {
        QMessageBox::warning(this, "Ошибка", "Пароль должен содержать минимум 6 символов");
        return;
    }
    
    // Хешируем и обновляем
    QString hashedPassword = authManager->hashPassword(newPassword, "");
    
    QString updateSql = sqlManager->getQuery("update_user_password");
    QSqlQuery updateQuery = database->executeQuery(updateSql, QVariantList() << hashedPassword << login);
    
    if (updateQuery.lastError().isValid()) {
        QMessageBox::critical(this, "Ошибка", "Ошибка смены пароля: " + updateQuery.lastError().text());
    } else {
        QMessageBox::information(this, "Успешно", "Пароль успешно изменен");
    }
}
