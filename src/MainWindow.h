#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QTabWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QFileDialog>
#include <QProgressBar>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include "BankDAO.h"
#include "AuthManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    //для меню файл
    void onFileNew();
    void onFileOpen();
    void onFileSave();
    void onFileSaveAs();
    void onFileExit();
    
    //для меню операции
    void onOperationAddBank();
    void onOperationEditBank();
    void onOperationDeleteBank();
    void onOperationRefresh();
    void onOperationExportCSV();
    void onOperationCreateBinaryFile();
    void onOperationDisplayBinaryFile();
    void onOperationCreateShortBinaryFile();
    void onOperationDisplayShortBinaryFile();
    
    //для меню анализ
    void onAnalysisBestDeposit();
    void onAnalysisBestCredit();
    void onAnalysisCompareBanks();
    void onAnalysisStatistics();
    void onAnalysisGenerateReport();
    
    //для меню пользователь
    void onUserLogin();
    void onUserLogout();
    void onUserRegister();
    void onUserChangePassword();
    
    //для вкладок
    void onTabChanged(int index);
    void onDepositFilterChanged();
    void onCreditCalculate();
    void onCardSortChanged(int index);
    
    //для таблицы
    void onTableClicked(const QModelIndex &index);
    void onTableDoubleClicked(const QModelIndex &index);
    
    //для BankDAO
    void onOperationCompleted(const QString &message);
    void onErrorOccurred(const QString &error);
    void onUserLoggedIn(const QString &login, const QString &role);
    void onUserLoggedOut();

private:
    //инициализация интерфейса
    void initUI();
    void initMenuBar();
    void initToolBar();
    void initStatusBar();
    void initCentralWidget();
    void initBanksTab();
    void initDepositsTab();
    void initCreditsTab();
    void initCardsTab();
    
    //методы для работы с данными
    void loadBanksData();
    void loadDepositsData();
    void loadCreditsData();
    void loadCardsData();
    
    void updateBanksTable();
    void updateDepositsTable();
    void updateCreditsTable();
    void updateCardsTable();
    
    void updateStatusBar();
    void updateUserInfo();
    
    //вспомогательные методы
    Bank getSelectedBank();
    void showBankDetails(const Bank &bank);
    void showAddBankDialog();
    void showEditBankDialog(const Bank &bank);
    void showLoginDialog();
    void showRegisterDialog();
    void showChangePasswordDialog();
    
    //члены класса
    BankDAO *bankDAO;
    AuthManager *authManager;
    
    //UI элементы
    QTabWidget *tabWidget;
    
    //вкладка банки
    QTableView *banksTableView;
    QStandardItemModel *banksModel;
    QPushButton *btnAddBank;
    QPushButton *btnEditBank;
    QPushButton *btnDeleteBank;
    QPushButton *btnRefreshBanks;
    QPushButton *btnExportBanks;
    
    //вкладка вклады
    QTableView *depositsTableView;
    QStandardItemModel *depositsModel;
    QLineEdit *depositFilterMinRate;
    QLineEdit *depositFilterMaxRate;
    QPushButton *btnFilterDeposits;
    QPushButton *btnFindBestDeposits;
    QLabel *lblDepositCount;
    
    //вкладка кредиты
    QTableView *creditsTableView;
    QStandardItemModel *creditsModel;
    QGroupBox *creditCalculatorGroup;
    QLineEdit *creditAmount;
    QSpinBox *creditTerm;
    QComboBox *creditBank;
    QComboBox *creditType;
    QLabel *lblMonthlyPayment;
    QLabel *lblTotalPayment;
    QLabel *lblOverpayment;
    QPushButton *btnCalculateCredit;
    
    //вкладка карты
    QTableView *cardsTableView;
    QStandardItemModel *cardsModel;
    QComboBox *cardsSortCombo;
    QCheckBox *chkZeroAnnualFee;
    QLabel *lblCardsCount;
    
    //статусбар
    QLabel *lblStatusBanks;
    QLabel *lblStatusDeposits;
    QLabel *lblStatusCredits;
    QLabel *lblStatusCards;
    QLabel *lblUserInfo;
    QProgressBar *progressBar;
    
    //меню
    QMenu *menuFile;
    QMenu *menuEdit;
    QMenu *menuOperations;
    QMenu *menuAnalysis;
    QMenu *menuUsers;
    QMenu *menuHelp;
    
    //панель инструментов
    QToolBar *mainToolBar;
    
    //данные
    QVector<Bank> currentBanks;
    QVector<Deposit> currentDeposits;
    QVector<Credit> currentCredits;
    QVector<Card> currentCards;
    
    //фильтры
    double minDepositRate;
    double maxDepositRate;
    
    //текущий пользователь
    QString currentUserLogin;
    QString currentUserRole;
};

#endif
