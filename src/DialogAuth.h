#ifndef DIALOGAUTH_H
#define DIALOGAUTH_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QInputDialog>
#include "AuthManager.h"
#include "Database.h"
#include "SQLManager.h"

class DialogAuth : public QDialog {
    Q_OBJECT

public:
    explicit DialogAuth(Database* db, AuthManager* auth, SQLManager* sql, QWidget* parent = nullptr);
    bool isAuthenticated() const { return authenticated; }
    QString getCurrentUser() const { return currentUser; }
    
private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onChangePasswordClicked();

private:
    QLineEdit* editLogin;
    QLineEdit* editPassword;
    QLineEdit* editConfirmPassword;
    QPushButton* btnLogin;
    QPushButton* btnRegister;
    QPushButton* btnChangePassword;
    
    Database* database;
    AuthManager* authManager;
    SQLManager* sqlManager;
    bool authenticated = false;
    QString currentUser;
    bool registerMode = false;
};

#endif
