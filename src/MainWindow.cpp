#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QFileDialog>
#include <QTextEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDateEdit>
#include <QTimeEdit>
#include <QCompleter>
#include <QSortFilterProxyModel>
#include <QClipboard>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QPrinter>
#include <QPrintDialog>
#include <QPainter>
#include <QTextDocument>
#include <QTextCursor>
#include <QTextTable>
#include <QTextTableFormat>
#include <QTextCharFormat>
#include <QTextBlockFormat>
#include <QTextFrame>
#include <QTextFrameFormat>
#include <algorithm>
using namespace std;

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), bankDAO(nullptr), authManager(nullptr) {
    //инициализация компонентов
    bankDAO = new BankDAO(this);
    authManager = new AuthManager(this);
    
    //настройка интерфейса
    initUI();
    
    //подключение сигналов BankDAO
    connect(bankDAO, &BankDAO::operationCompleted, this, &MainWindow::onOperationCompleted);
    connect(bankDAO, &BankDAO::errorOccurred, this, &MainWindow::onErrorOccurred);
    connect(bankDAO, &BankDAO::userLoggedIn, this, &MainWindow::onUserLoggedIn);
    connect(bankDAO, &BankDAO::userLoggedOut, this, &MainWindow::onUserLoggedOut);
    
    //инициализация BankDAO
    if (bankDAO->initialize()) {
        onOperationCompleted("Система инициализирована");
    } else {
        onErrorOccurred("Ошибка инициализации системы");
    }
    
    loadBanksData(); //загрузка данных
}

MainWindow::~MainWindow() {}

//инициализация интерфейса
void MainWindow::initUI() {
    setWindowTitle("Банковская информационная система");
    setWindowIcon(QIcon(":/icons/bank.png"));
    resize(1200, 800);
    
    initMenuBar();
    initToolBar();
    initCentralWidget();
    initStatusBar();
}

void MainWindow::initMenuBar() {
    //меню файл
    menuFile = menuBar()->addMenu("Файл");
    menuFile->addAction("Создать бинарный файл", this, &MainWindow::onOperationCreateBinaryFile);
    menuFile->addAction("Показать бинарный файл", this, &MainWindow::onOperationDisplayBinaryFile);
    menuFile->addAction("Создать сокращенный файл", this, &MainWindow::onOperationCreateShortBinaryFile);
    menuFile->addAction("Показать сокращенный файл", this, &MainWindow::onOperationDisplayShortBinaryFile);
    menuFile->addSeparator();
    menuFile->addAction("Экспорт в CSV", this, &MainWindow::onOperationExportCSV);
    menuFile->addSeparator();
    menuFile->addAction("Выход", this, &MainWindow::onFileExit);
    
    //меню операции
    menuOperations = menuBar()->addMenu("Операции");
    menuOperations->addAction("Добавить банк", this, &MainWindow::onOperationAddBank);
    menuOperations->addAction("Редактировать банк", this, &MainWindow::onOperationEditBank);
    menuOperations->addAction("Удалить банк", this, &MainWindow::onOperationDeleteBank);
    menuOperations->addSeparator();
    menuOperations->addAction("Обновить данные", this, &MainWindow::onOperationRefresh);
    
    //меню анализ
    menuAnalysis = menuBar()->addMenu("Анализ");
    menuAnalysis->addAction("Лучший вклад", this, &MainWindow::onAnalysisBestDeposit);
    menuAnalysis->addAction("Лучший кредит", this, &MainWindow::onAnalysisBestCredit);
    menuAnalysis->addAction("Сравнить банки", this, &MainWindow::onAnalysisCompareBanks);
    menuAnalysis->addAction("Статистика", this, &MainWindow::onAnalysisStatistics);
    menuAnalysis->addAction("Сгенерировать отчет", this, &MainWindow::onAnalysisGenerateReport);
    
    //меню пользователь
    menuUsers = menuBar()->addMenu("Пользователь");
    menuUsers->addAction("Вход", this, &MainWindow::onUserLogin);
    menuUsers->addAction("Регистрация", this, &MainWindow::onUserRegister);
    menuUsers->addAction("Сменить пароль", this, &MainWindow::onUserChangePassword);
    menuUsers->addAction("Выход", this, &MainWindow::onUserLogout);
    
    //меню помощь
    menuHelp = menuBar()->addMenu("Помощь");
    menuHelp->addAction("О программе", []() {
        QMessageBox::about(nullptr, "О программе", 
            "Банковская информационная система\n"
            "Версия 1.0\n\n"
            "Разработано для управления банковскими данными.\n"
            "Поддержка бинарных файлов и PostgreSQL.");
    });
}

void MainWindow::initToolBar() {
    mainToolBar = addToolBar("Основные операции");
    mainToolBar->setMovable(false);
    
    QAction *actAdd = mainToolBar->addAction(QIcon(":/icons/add.png"), "Добавить банк");
    connect(actAdd, &QAction::triggered, this, &MainWindow::onOperationAddBank);
    
    QAction *actEdit = mainToolBar->addAction(QIcon(":/icons/edit.png"), "Редактировать банк");
    connect(actEdit, &QAction::triggered, this, &MainWindow::onOperationEditBank);
    
    QAction *actDelete = mainToolBar->addAction(QIcon(":/icons/delete.png"), "Удалить банк");
    connect(actDelete, &QAction::triggered, this, &MainWindow::onOperationDeleteBank);
    
    mainToolBar->addSeparator();
    
    QAction *actRefresh = mainToolBar->addAction(QIcon(":/icons/refresh.png"), "Обновить");
    connect(actRefresh, &QAction::triggered, this, &MainWindow::onOperationRefresh);
    
    QAction *actExport = mainToolBar->addAction(QIcon(":/icons/export.png"), "Экспорт");
    connect(actExport, &QAction::triggered, this, &MainWindow::onOperationExportCSV);
    
    mainToolBar->addSeparator();
    
    QAction *actLogin = mainToolBar->addAction(QIcon(":/icons/login.png"), "Вход");
    connect(actLogin, &QAction::triggered, this, &MainWindow::onUserLogin);
    
    QAction *actLogout = mainToolBar->addAction(QIcon(":/icons/logout.png"), "Выход");
    connect(actLogout, &QAction::triggered, this, &MainWindow::onUserLogout);
}

void MainWindow::initCentralWidget() {
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    
    //создаем QTabWidget
    tabWidget = new QTabWidget(this);
    
    //инициализация вкладок
    initBanksTab();
    initDepositsTab();
    initCreditsTab();
    initCardsTab();
    
    mainLayout->addWidget(tabWidget);
    
    //подключение сигнала смены вкладки
    connect(tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
}

void MainWindow::initBanksTab() {
    QWidget *banksTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(banksTab);
    
    //панель инструментов для банков
    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    
    btnAddBank = new QPushButton("Добавить банк", this);
    btnEditBank = new QPushButton("Редактировать", this);
    btnDeleteBank = new QPushButton("Удалить", this);
    btnRefreshBanks = new QPushButton("Обновить", this);
    btnExportBanks = new QPushButton("Экспорт в CSV", this);
    
    toolbarLayout->addWidget(btnAddBank);
    toolbarLayout->addWidget(btnEditBank);
    toolbarLayout->addWidget(btnDeleteBank);
    toolbarLayout->addStretch();
    toolbarLayout->addWidget(btnRefreshBanks);
    toolbarLayout->addWidget(btnExportBanks);
    
    //таблица банков
    banksTableView = new QTableView(this);
    banksModel = new QStandardItemModel(this);
    
    //настройка модели - убираем "ID" из заголовков
    QStringList headers = {"Название", "Форма собственности", "Адрес", 
                           "Вклады", "Кредиты", "Карты", "Телефон"}; // Убрали "ID"
    banksModel->setHorizontalHeaderLabels(headers);
    
    banksTableView->setModel(banksModel);
    banksTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    banksTableView->setSelectionMode(QAbstractItemView::SingleSelection);
    banksTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    //настройка колонок
    banksTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    banksTableView->verticalHeader()->setVisible(false);
    
    //добавление в layout
    layout->addLayout(toolbarLayout);
    layout->addWidget(banksTableView);
    
    //добавление вкладки
    tabWidget->addTab(banksTab, "Банки");
    
    //подключение сигналов
    connect(btnAddBank, &QPushButton::clicked, this, &MainWindow::onOperationAddBank);
    connect(btnEditBank, &QPushButton::clicked, this, &MainWindow::onOperationEditBank);
    connect(btnDeleteBank, &QPushButton::clicked, this, &MainWindow::onOperationDeleteBank);
    connect(btnRefreshBanks, &QPushButton::clicked, this, &MainWindow::onOperationRefresh);
    connect(btnExportBanks, &QPushButton::clicked, this, &MainWindow::onOperationExportCSV);
    connect(banksTableView, &QTableView::clicked, this, &MainWindow::onTableClicked);
    connect(banksTableView, &QTableView::doubleClicked, this, &MainWindow::onTableDoubleClicked);
}

void MainWindow::initDepositsTab() {
    QWidget *depositsTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(depositsTab);
    
    //панель фильтров
    QGroupBox *filterGroup = new QGroupBox("Фильтр по ставке", this);
    QFormLayout *filterLayout = new QFormLayout(filterGroup);
    
    depositFilterMinRate = new QLineEdit(this);
    depositFilterMaxRate = new QLineEdit(this);
    depositFilterMinRate->setPlaceholderText("Минимальная ставка");
    depositFilterMaxRate->setPlaceholderText("Максимальная ставка");
    
    btnFilterDeposits = new QPushButton("Применить фильтр", this);
    btnFindBestDeposits = new QPushButton("Найти лучшие вклады", this);
    
    filterLayout->addRow("От (%):", depositFilterMinRate);
    filterLayout->addRow("До (%):", depositFilterMaxRate);
    
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(btnFilterDeposits);
    buttonLayout->addWidget(btnFindBestDeposits);
    
    filterLayout->addRow(buttonLayout);
    
    //информационная панель
    lblDepositCount = new QLabel("Всего вкладов: 0", this);
    
    //таблица вкладов
    depositsTableView = new QTableView(this);
    depositsModel = new QStandardItemModel(this);
    
    QStringList headers = {"Банк", "Тип вклада", "Ставка (%)", "Мин. сумма", "Срок", "Особенности"};
    depositsModel->setHorizontalHeaderLabels(headers);
    
    depositsTableView->setModel(depositsModel);
    depositsTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    depositsTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    depositsTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    
    //добавление в layout
    layout->addWidget(filterGroup);
    layout->addWidget(lblDepositCount);
    layout->addWidget(depositsTableView);
    
    //добавление вкладки
    tabWidget->addTab(depositsTab, "Вклады");
    
    //подключение сигналов
    connect(btnFilterDeposits, &QPushButton::clicked, this, &MainWindow::onDepositFilterChanged);
    connect(btnFindBestDeposits, &QPushButton::clicked, this, &MainWindow::onAnalysisBestDeposit);
}

void MainWindow::initCreditsTab() {
    QWidget *creditsTab = new QWidget();
    QHBoxLayout *mainLayout = new QHBoxLayout(creditsTab);
    
    //левая панель: калькулятор
    QWidget *calculatorPanel = new QWidget(this);
    QVBoxLayout *calculatorLayout = new QVBoxLayout(calculatorPanel);
    
    creditCalculatorGroup = new QGroupBox("Кредитный калькулятор", this);
    QFormLayout *calculatorForm = new QFormLayout(creditCalculatorGroup);
    
    creditAmount = new QLineEdit(this);
    creditAmount->setPlaceholderText("1000000");
    
    creditTerm = new QSpinBox(this);
    creditTerm->setRange(1, 30);
    creditTerm->setValue(5);
    creditTerm->setSuffix(" лет");
    
    creditBank = new QComboBox(this);
    creditType = new QComboBox(this);
    creditType->addItems({"Ипотека", "Потребительский", "Автокредит", "Образовательный"});
    
    btnCalculateCredit = new QPushButton("Рассчитать", this);
    
    lblMonthlyPayment = new QLabel("Ежемесячный платеж: -", this);
    lblTotalPayment = new QLabel("Общая сумма: -", this);
    lblOverpayment = new QLabel("Переплата: -", this);
    
    calculatorForm->addRow("Сумма кредита:", creditAmount);
    calculatorForm->addRow("Срок:", creditTerm);
    calculatorForm->addRow("Банк:", creditBank);
    calculatorForm->addRow("Тип кредита:", creditType);
    calculatorForm->addRow(btnCalculateCredit);
    calculatorForm->addRow(lblMonthlyPayment);
    calculatorForm->addRow(lblTotalPayment);
    calculatorForm->addRow(lblOverpayment);
    
    calculatorLayout->addWidget(creditCalculatorGroup);
    calculatorLayout->addStretch();
    
    //правая панель: таблица кредитов
    QWidget *tablePanel = new QWidget(this);
    QVBoxLayout *tableLayout = new QVBoxLayout(tablePanel);
    
    creditsTableView = new QTableView(this);
    creditsModel = new QStandardItemModel(this);
    
    QStringList headers = {"Банк", "Тип кредита", "Ставка (%)", "Макс. сумма", "Срок (лет)", "Ежемесячный платеж"};
    creditsModel->setHorizontalHeaderLabels(headers);
    
    creditsTableView->setModel(creditsModel);
    creditsTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    creditsTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    creditsTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    
    tableLayout->addWidget(creditsTableView);
    
    //разделение панелей
    mainLayout->addWidget(calculatorPanel, 1);
    mainLayout->addWidget(tablePanel, 2);
    
    //добавление вкладки
    tabWidget->addTab(creditsTab, "Кредиты");
    
    //подключение сигналов
    connect(btnCalculateCredit, &QPushButton::clicked, this, &MainWindow::onCreditCalculate);
    connect(creditBank, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onCreditCalculate);
}

void MainWindow::initCardsTab() {
    QWidget *cardsTab = new QWidget();
    QVBoxLayout *layout = new QVBoxLayout(cardsTab);
    
    //панель управления
    QHBoxLayout *controlLayout = new QHBoxLayout();
    
    cardsSortCombo = new QComboBox(this);
    cardsSortCombo->addItems({"По кэшбэку (убывание)", "По годовой плате (возрастание)", "По названию банка"});
    
    chkZeroAnnualFee = new QCheckBox("Только без годовой платы", this);
    
    lblCardsCount = new QLabel("Всего карт: 0", this);
    
    controlLayout->addWidget(new QLabel("Сортировка:", this));
    controlLayout->addWidget(cardsSortCombo);
    controlLayout->addWidget(chkZeroAnnualFee);
    controlLayout->addStretch();
    controlLayout->addWidget(lblCardsCount);
    
    //таблица карт
    cardsTableView = new QTableView(this);
    cardsModel = new QStandardItemModel(this);
    
    QStringList headers = {"Банк", "Тип карты", "Годовая плата", "Кэшбэк (%)", "Льготный период", "Дополнительные услуги"};
    cardsModel->setHorizontalHeaderLabels(headers);
    
    cardsTableView->setModel(cardsModel);
    cardsTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    cardsTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    cardsTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    
    //добавление в layout
    layout->addLayout(controlLayout);
    layout->addWidget(cardsTableView);
    
    //добавление вкладки
    tabWidget->addTab(cardsTab, "Карты");
    
    //подключение сигналов
    connect(cardsSortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onCardSortChanged);
    connect(chkZeroAnnualFee, &QCheckBox::stateChanged, this, &MainWindow::onCardSortChanged);
}

void MainWindow::initStatusBar() {
    statusBar()->showMessage("Готово");
    
    //создание виджетов для статусбара
    lblStatusBanks = new QLabel("Банков: 0", this);
    lblStatusDeposits = new QLabel("Вкладов: 0", this);
    lblStatusCredits = new QLabel("Кредитов: 0", this);
    lblStatusCards = new QLabel("Карт: 0", this);
    lblUserInfo = new QLabel("Гость", this);
    
    progressBar = new QProgressBar(this);
    progressBar->setVisible(false);
    progressBar->setMaximumWidth(200);
    
    //добавление в статусбар
    statusBar()->addPermanentWidget(lblStatusBanks);
    statusBar()->addPermanentWidget(lblStatusDeposits);
    statusBar()->addPermanentWidget(lblStatusCredits);
    statusBar()->addPermanentWidget(lblStatusCards);
    statusBar()->addPermanentWidget(lblUserInfo);
    statusBar()->addPermanentWidget(progressBar);
}

//загрузка данных
void MainWindow::loadBanksData() {
    progressBar->setVisible(true);
    progressBar->setRange(0, 0); //индикатор процесса
    
    currentBanks = bankDAO->getAllBanksFromDB();
    updateBanksTable();
    updateStatusBar();
    
    progressBar->setVisible(false);
}

void MainWindow::loadDepositsData() {
    currentDeposits.clear();
    
    //для каждого банка получаем его вклады
    for (const Bank &bank : currentBanks) {
        QString bankName = QString::fromStdString(bank.getName());
        QVector<Deposit> bankDeposits = bankDAO->getDepositsForBank(bankName);
        
        for (const Deposit &deposit : bankDeposits) {
            currentDeposits.append(deposit);
        }
    }
    updateDepositsTable();
}

void MainWindow::loadCreditsData() {
    currentCredits.clear();
    creditBank->clear();
    
    //для каждого банка получаем его кредиты
    for (const Bank &bank : currentBanks) {
        QString bankName = QString::fromStdString(bank.getName());
        creditBank->addItem(bankName);
        
        QVector<Credit> bankCredits = bankDAO->getCreditsForBank(bankName);
        
        for (const Credit &credit : bankCredits) {
            currentCredits.append(credit);
        }
    }
    updateCreditsTable();
}

void MainWindow::loadCardsData() {
    currentCards.clear();
    
    //для каждого банка получаем его карты
    for (const Bank &bank : currentBanks) {
        QString bankName = QString::fromStdString(bank.getName());
        QVector<Card> bankCards = bankDAO->getCardsForBank(bankName);
        
        for (const Card &card : bankCards) {
            currentCards.append(card);
        }
    } 
    updateCardsTable();
}

//обновление таблиц
void MainWindow::updateBanksTable() {
    banksModel->removeRows(0, banksModel->rowCount());
    
    for (const Bank &bank : currentBanks) {
        QList<QStandardItem*> row;
        
        //айди не отображаем
        QStandardItem* nameItem = new QStandardItem(QString::fromStdString(bank.getName()));
        QStandardItem* ownershipItem = new QStandardItem(QString::fromStdString(bank.getOwnership()));
        QStandardItem* addressItem = new QStandardItem(QString::fromStdString(bank.getAddress()));
        QStandardItem* depositsItem = new QStandardItem(QString::number(bank.getDepositCount()));
        QStandardItem* creditsItem = new QStandardItem(QString::number(bank.getCreditCount()));
        QStandardItem* cardsItem = new QStandardItem(QString::number(bank.getCardCount()));
        QStandardItem* phoneItem = new QStandardItem(QString::fromStdString(bank.getPhone()));
        
        //сохраняем айди в данных элемента (скрыт от пользователя)
        nameItem->setData(bank.getId(), Qt::UserRole);
        
        row.append(nameItem);
        row.append(ownershipItem);
        row.append(addressItem);
        row.append(depositsItem);
        row.append(creditsItem);
        row.append(cardsItem);
        row.append(phoneItem);
        
        banksModel->appendRow(row);
    }
    
    lblStatusBanks->setText(QString("Банков: %1").arg(currentBanks.size()));
}

void MainWindow::updateDepositsTable() {
    depositsModel->removeRows(0, depositsModel->rowCount());
    
    //применение фильтра
    QVector<Deposit> filteredDeposits = currentDeposits;
    
    if (!depositFilterMinRate->text().isEmpty()) {
        double minRate = depositFilterMinRate->text().toDouble();
        filteredDeposits.erase(remove_if(filteredDeposits.begin(), filteredDeposits.end(),
            [minRate](const Deposit &d) { return d.rate < minRate; }), filteredDeposits.end());
    }
    
    if (!depositFilterMaxRate->text().isEmpty()) {
        double maxRate = depositFilterMaxRate->text().toDouble();
        filteredDeposits.erase(remove_if(filteredDeposits.begin(), filteredDeposits.end(),
            [maxRate](const Deposit &d) { return d.rate > maxRate; }), filteredDeposits.end());
    }
    
    //сортировка по ставке (убывание)
    sort(filteredDeposits.begin(), filteredDeposits.end(),
        [](const Deposit &a, const Deposit &b) { return a.rate > b.rate; });
    
    for (const Deposit &deposit : filteredDeposits) {
        QList<QStandardItem*> row;
        
        //временные данные (в реальной системе нужно получить банк)
        row.append(new QStandardItem("Банк")); // Заменить на реальный банк
        row.append(new QStandardItem(deposit.type));
        row.append(new QStandardItem(QString::number(deposit.rate, 'f', 2)));
        row.append(new QStandardItem("от 1000")); // Временные данные
        row.append(new QStandardItem("12 мес.")); // Временные данные
        row.append(new QStandardItem("Капитализация")); // Временные данные
        
        depositsModel->appendRow(row);
    }
    
    lblDepositCount->setText(QString("Всего вкладов: %1 (отфильтровано: %2)")
        .arg(currentDeposits.size()).arg(filteredDeposits.size()));
    lblStatusDeposits->setText(QString("Вкладов: %1").arg(currentDeposits.size()));
}

void MainWindow::updateCreditsTable() {
    creditsModel->removeRows(0, creditsModel->rowCount());
    
    for (const Credit &credit : currentCredits) {
        QList<QStandardItem*> row;
        
        //временные данные (в реальной системе нужно получить банк)
        row.append(new QStandardItem("Банк")); // Заменить на реальный банк
        row.append(new QStandardItem(credit.type));
        row.append(new QStandardItem(QString::number(credit.rate, 'f', 2)));
        row.append(new QStandardItem(QString::number(credit.maxAmount, 'f', 2)));
        row.append(new QStandardItem(QString::number(credit.termYears)));
        
        //расчет ежемесячного платежа (упрощенный)
        double monthlyRate = credit.rate / 12 / 100;
        int months = credit.termYears * 12;
        double monthlyPayment = credit.maxAmount * monthlyRate * 
            pow(1 + monthlyRate, months) / (pow(1 + monthlyRate, months) - 1);
        
        row.append(new QStandardItem(QString::number(monthlyPayment, 'f', 2)));
        
        creditsModel->appendRow(row);
    }
    
    lblStatusCredits->setText(QString("Кредитов: %1").arg(currentCredits.size()));
}

void MainWindow::updateCardsTable()
{
    cardsModel->removeRows(0, cardsModel->rowCount());
    
    QVector<Card> filteredCards = currentCards;
    
    //фильтрация по годовой плате
    if (chkZeroAnnualFee->isChecked()) {
        filteredCards.erase(remove_if(filteredCards.begin(), filteredCards.end(),
            [](const Card &c) { return c.annualFee > 0; }), filteredCards.end());
    }
    
    //сортировка
    int sortIndex = cardsSortCombo->currentIndex();
    if (sortIndex == 0) { // По кэшбэку (убывание)
        sort(filteredCards.begin(), filteredCards.end(),
            [](const Card &a, const Card &b) { return a.cashback > b.cashback; });
    } else if (sortIndex == 1) { // По годовой плате (возрастание)
        sort(filteredCards.begin(), filteredCards.end(),
            [](const Card &a, const Card &b) { return a.annualFee < b.annualFee; });
    }
    
    for (const Card &card : filteredCards) {
        QList<QStandardItem*> row;
        
        //временные данные
        row.append(new QStandardItem("Банк")); // Заменить на реальный банк
        row.append(new QStandardItem(card.type));
        row.append(new QStandardItem(QString::number(card.annualFee, 'f', 2)));
        row.append(new QStandardItem(QString::number(card.cashback, 'f', 2)));
        row.append(new QStandardItem("55 дней")); // Временные данные
        row.append(new QStandardItem("Страхование")); // Временные данные
        
        cardsModel->appendRow(row);
    }
    
    lblCardsCount->setText(QString("Всего карт: %1 (отфильтровано: %2)")
        .arg(currentCards.size()).arg(filteredCards.size()));
    lblStatusCards->setText(QString("Карт: %1").arg(currentCards.size()));
}

void MainWindow::updateStatusBar() {
    //подсчет общего кол-ва продуктов
    int totalDeposits = 0;
    int totalCredits = 0;
    int totalCards = 0;
    
    for (const Bank &bank : currentBanks) {
        totalDeposits += bank.getDepositCount();
        totalCredits += bank.getCreditCount();
        totalCards += bank.getCardCount();
    }
    
    lblStatusDeposits->setText(QString("Вкладов: %1").arg(totalDeposits));
    lblStatusCredits->setText(QString("Кредитов: %1").arg(totalCredits));
    lblStatusCards->setText(QString("Карт: %1").arg(totalCards));
}

void MainWindow::updateUserInfo() {
    if (currentUserLogin.isEmpty()) {
        lblUserInfo->setText("Гость");
    } else {
        lblUserInfo->setText(QString("%1 (%2)").arg(currentUserLogin).arg(currentUserRole));
    }
}

//меню файл
void MainWindow::onFileNew() {
    //создание нового файла
}

void MainWindow::onFileOpen() {
    QString fileName = QFileDialog::getOpenFileName(this, "Открыть файл", "", 
        "Бинарные файлы (*.dat);;Все файлы (*.*)");
    
    if (!fileName.isEmpty()) {
        //загрузка данных из файла
    }
}

void MainWindow::onFileSave() {
    //сохранение данных
}

void MainWindow::onFileSaveAs() {
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить как", "", 
        "CSV файлы (*.csv);;Все файлы (*.*)");
    
    if (!fileName.isEmpty()) {
        bankDAO->exportToCSV(fileName);
    }
}

void MainWindow::onFileExit() {
    QApplication::quit();
}

//слоты для меню Операции
void MainWindow::onOperationAddBank() {
    showAddBankDialog();
}

void MainWindow::onOperationEditBank() {
    Bank bank = getSelectedBank();
    if (!bank.getName().empty()) {
        showEditBankDialog(bank);
    } else {
        QMessageBox::warning(this, "Предупреждение", "Выберите банк для редактирования");
    }
}

void MainWindow::onOperationDeleteBank() {
    Bank bank = getSelectedBank();
    if (!bank.getName().empty()) {
        QMessageBox::StandardButton reply = QMessageBox::question(this, "Подтверждение",
            QString("Вы уверены, что хотите удалить банк '%1'?").arg(QString::fromStdString(bank.getName())),
            QMessageBox::Yes | QMessageBox::No);
        
        if (reply == QMessageBox::Yes) {
            if (bankDAO->deleteBank(QString::fromStdString(bank.getName()))) {
                loadBanksData();
                onOperationCompleted("Банк удален");
            }
        }
    } else {
        QMessageBox::warning(this, "Предупреждение", "Выберите банк для удаления");
    }
}

void MainWindow::onOperationRefresh() {
    loadBanksData();
    onTabChanged(tabWidget->currentIndex());
    onOperationCompleted("Данные обновлены");
}

void MainWindow::onOperationExportCSV() {
    QString fileName = QFileDialog::getSaveFileName(this, "Экспорт в CSV", "banks.csv", 
        "CSV файлы (*.csv);;Все файлы (*.*)");
    
    if (!fileName.isEmpty()) {
        if (bankDAO->exportToCSV(fileName)) {
            onOperationCompleted("Данные экспортированы в CSV");
        }
    }
}

void MainWindow::onOperationCreateBinaryFile() {
    if (bankDAO->createBinaryFile()) {
        loadBanksData();
    }
}

void MainWindow::onOperationDisplayBinaryFile() {
    bankDAO->displayBinaryFile();
}

void MainWindow::onOperationCreateShortBinaryFile() {
    // В текущей версии BankDAO поддерживает только banks.dat.
    // Чтобы не ломать сборку/интерфейс, переиспользуем обычный бинарный файл.
    if (bankDAO->createBinaryFile()) {
        onOperationCompleted("Бинарный файл создан");
    }
}

void MainWindow::onOperationDisplayShortBinaryFile() {
    // В текущей версии BankDAO поддерживает только banks.dat.
    bankDAO->displayBinaryFile();
}

//меню анализ
void MainWindow::onAnalysisBestDeposit() {
    Bank bestBank = bankDAO->getBestDepositOffer();
    if (!bestBank.getName().empty()) {
        showBankDetails(bestBank);
        onOperationCompleted("Найден банк с лучшим вкладом");
    } else {
        QMessageBox::information(this, "Информация", "Нет данных о вкладах");
    }
}

void MainWindow::onAnalysisBestCredit() {
    Bank bestBank = bankDAO->getBestCreditOffer();
    if (!bestBank.getName().empty()) {
        showBankDetails(bestBank);
        onOperationCompleted("Найден банк с лучшим кредитом");
    } else {
        QMessageBox::information(this, "Информация", "Нет данных о кредитах");
    }
}

void MainWindow::onAnalysisCompareBanks() {
    QVector<Bank> banks = bankDAO->compareBanks();
    
    QDialog dialog(this);
    dialog.setWindowTitle("Сравнение банков");
    dialog.resize(800, 600);
    
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    
    QTextEdit *textEdit = new QTextEdit(&dialog);
    textEdit->setReadOnly(true);
    
    QString report = "Сравнение банков\n\n";
    report += "Банки отсортированы по количеству продуктов и условиям:\n\n";
    
    for (int i = 0; i < banks.size(); ++i) {
        const Bank &bank = banks[i];
        report += QString("%1. %2\n").arg(i + 1).arg(QString::fromStdString(bank.getName()));
        report += QString("   Форма собственности: %1\n").arg(QString::fromStdString(bank.getOwnership()));
        report += QString("   Вклады: %1 шт.\n").arg(bank.getDepositCount());
        report += QString("   Кредиты: %1 шт.\n").arg(bank.getCreditCount());
        report += QString("   Карты: %1 шт.\n\n").arg(bank.getCardCount());
    }
    
    textEdit->setText(report);
    
    layout->addWidget(textEdit);
    dialog.exec();
}

void MainWindow::onAnalysisStatistics() {
    QMap<QString, double> stats = bankDAO->getStatistics();
    
    QDialog dialog(this);
    dialog.setWindowTitle("Статистика");
    dialog.resize(400, 300);
    
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    
    QTextEdit *textEdit = new QTextEdit(&dialog);
    textEdit->setReadOnly(true);
    
    QString report = "Статистика системы\n\n";
    
    for (auto it = stats.begin(); it != stats.end(); ++it) {
        QString key = it.key();
        double value = it.value();
        
        //преобразование ключей для читаемости
        if (key == "total_banks") report += QString("Всего банков: %1\n").arg(value);
        else if (key == "total_deposits") report += QString("Всего вкладов: %1\n").arg(value);
        else if (key == "total_credits") report += QString("Всего кредитов: %1\n").arg(value);
        else if (key == "avg_deposit_rate") report += QString("Средняя ставка по вкладам: %1%\n").arg(QString::number(value, 'f', 2));
        else if (key == "avg_credit_rate") report += QString("Средняя ставка по кредитам: %1%\n").arg(QString::number(value, 'f', 2));
        else if (key == "deposit_types") report += QString("Типов вкладов: %1\n").arg(value);
        else if (key == "credit_types") report += QString("Типов кредитов: %1\n").arg(value);
        else if (key == "avg_cashback") report += QString("Средний кэшбэк по картам: %1%\n").arg(QString::number(value, 'f', 2));
    }
    
    textEdit->setText(report);
    
    layout->addWidget(textEdit);
    dialog.exec();
}

void MainWindow::onAnalysisGenerateReport() {
    QString report = bankDAO->generateReport();
    
    QDialog dialog(this);
    dialog.setWindowTitle("Отчет");
    dialog.resize(600, 500);
    
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    
    QTextEdit *textEdit = new QTextEdit(&dialog);
    textEdit->setReadOnly(true);
    textEdit->setText(report);
    
    QPushButton *btnPrint = new QPushButton("Печать", &dialog);
    QPushButton *btnSave = new QPushButton("Сохранить", &dialog);
    QPushButton *btnClose = new QPushButton("Закрыть", &dialog);
    
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addWidget(btnPrint);
    buttonLayout->addWidget(btnSave);
    buttonLayout->addStretch();
    buttonLayout->addWidget(btnClose);
    
    layout->addWidget(textEdit);
    layout->addLayout(buttonLayout);
    
    connect(btnClose, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(btnSave, &QPushButton::clicked, [&]() {
        QString fileName = QFileDialog::getSaveFileName(&dialog, "Сохранить отчет", "report.txt", 
            "Текстовые файлы (*.txt);;Все файлы (*.*)");
        if (!fileName.isEmpty()) {
            QFile file(fileName);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                out.setEncoding(QStringConverter::Utf8);
                out << report;
                file.close();
                onOperationCompleted("Отчет сохранен");
            }
        }
    });
    
    connect(btnPrint, &QPushButton::clicked, [&]() {
        QPrinter printer;
        QPrintDialog printDialog(&printer, &dialog);
        if (printDialog.exec() == QDialog::Accepted) {
            QTextDocument document;
            document.setHtml("<pre>" + report + "</pre>");
            document.print(&printer);
        }
    });
    
    dialog.exec();
}

//меню пользователь
void MainWindow::onUserLogin() {
    showLoginDialog();
}

void MainWindow::onUserLogout() {
    bankDAO->logoutUser();
    currentUserLogin.clear();
    currentUserRole.clear();
    updateUserInfo();
    onOperationCompleted("Вы вышли из системы");
}

void MainWindow::onUserRegister() {
    showRegisterDialog();
}

void MainWindow::onUserChangePassword() {
    if (currentUserLogin.isEmpty()) {
        QMessageBox::warning(this, "Предупреждение", "Сначала выполните вход");
        return;
    }
    showChangePasswordDialog();
}

//слоты для вкладок
void MainWindow::onTabChanged(int index) {
    switch (index) {
        case 0: //банки
            break;
        case 1: //вклады
            loadDepositsData();
            break;
        case 2: //кредиты
            loadCreditsData();
            break;
        case 3: //карты
            loadCardsData();
            break;
    }
}

void MainWindow::onDepositFilterChanged() {
    updateDepositsTable();
}

void MainWindow::onCreditCalculate() {
    if (creditAmount->text().isEmpty()) {
        QMessageBox::warning(this, "Предупреждение", "Введите сумму кредита");
        return;
    }
    
    double amount = creditAmount->text().toDouble();
    int termYears = creditTerm->value();
    int termMonths = termYears * 12;
    
    double rate = 10.0;
    
    double monthlyRate = rate / 12 / 100;
    double monthlyPayment = amount * monthlyRate * 
        pow(1 + monthlyRate, termMonths) / (pow(1 + monthlyRate, termMonths) - 1);
    
    double totalPayment = monthlyPayment * termMonths;
    double overpayment = totalPayment - amount;
    
    lblMonthlyPayment->setText(QString("Ежемесячный платеж: %1 руб.").arg(QString::number(monthlyPayment, 'f', 2)));
    lblTotalPayment->setText(QString("Общая сумма: %1 руб.").arg(QString::number(totalPayment, 'f', 2)));
    lblOverpayment->setText(QString("Переплата: %1 руб.").arg(QString::number(overpayment, 'f', 2)));
}

void MainWindow::onCardSortChanged(int index) {
    updateCardsTable();
}

//слоты для таблицы
void MainWindow::onTableClicked(const QModelIndex &index) {
    //обновление кнопок в зависимости от выбора
    bool hasSelection = banksTableView->selectionModel()->hasSelection();
    btnEditBank->setEnabled(hasSelection);
    btnDeleteBank->setEnabled(hasSelection);
}

void MainWindow::onTableDoubleClicked(const QModelIndex &index) {
    Bank bank = getSelectedBank();
    if (!bank.getName().empty()) {
        showBankDetails(bank);
    }
}

//слоты для BankDAO
void MainWindow::onOperationCompleted(const QString &message) {
    statusBar()->showMessage(message, 3000);
    qDebug() << "Operation:" << message;
}

void MainWindow::onErrorOccurred(const QString &error) {
    statusBar()->showMessage("Ошибка: " + error, 5000);
    QMessageBox::critical(this, "Ошибка", error);
    qDebug() << "Error:" << error;
}

void MainWindow::onUserLoggedIn(const QString &login) {
    currentUserLogin = login;
    // Роли в текущей версии BankDAO/таблицы users не используются.
    currentUserRole = "user";
    updateUserInfo();
    onOperationCompleted(QString("Вход выполнен: %1").arg(login));
}

void MainWindow::onUserLoggedOut() {
    currentUserLogin.clear();
    currentUserRole.clear();
    updateUserInfo();
}

//вспомогательные методы
Bank MainWindow::getSelectedBank() {
    QModelIndexList selection = banksTableView->selectionModel()->selectedRows();
    if (selection.isEmpty()) {
        return Bank();
    }
    
    int row = selection.first().row();
    if (row >= 0 && row < currentBanks.size()) {
        return currentBanks[row];
    }
    
    // Альтернативный способ через данные
    QModelIndex index = banksTableView->selectionModel()->currentIndex();
    if (index.isValid()) {
        int id = banksModel->item(index.row(), 0)->data(Qt::UserRole).toInt();
        // Найти банк по ID
        for (const Bank& bank : currentBanks) {
            if (bank.getId() == id) {
                return bank;
            }
        }
    }
    
    return Bank();
}

void MainWindow::showBankDetails(const Bank &bank) {
    QDialog dialog(this);
    dialog.setWindowTitle("Информация о банке");
    dialog.resize(500, 400);
    
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    
    QTextEdit *textEdit = new QTextEdit(&dialog);
    textEdit->setReadOnly(true);
    
    QString details = QString("Банк: %1\n\n").arg(QString::fromStdString(bank.getName()));
    details += QString("Форма собственности: %1\n").arg(QString::fromStdString(bank.getOwnership()));
    details += QString("Адрес: %1\n").arg(QString::fromStdString(bank.getAddress()));
    details += QString("Телефон: %1\n").arg(QString::fromStdString(bank.getPhone()));
    details += QString("\n");
    details += QString("Количество вкладов: %1\n").arg(bank.getDepositCount());
    details += QString("Количество кредитов: %1\n").arg(bank.getCreditCount());
    details += QString("Количество карт: %1\n").arg(bank.getCardCount());
    
    textEdit->setText(details);
    
    layout->addWidget(textEdit);
    dialog.exec();
}

void MainWindow::showAddBankDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle("Добавление банка");
    dialog.resize(400, 300);
    
    QFormLayout *formLayout = new QFormLayout(&dialog);
    
    QLineEdit *editName = new QLineEdit(&dialog);
    QLineEdit *editOwnership = new QLineEdit(&dialog);
    QLineEdit *editAddress = new QLineEdit(&dialog);
    QLineEdit *editPhone = new QLineEdit(&dialog);
    
    formLayout->addRow("Название банка:", editName);
    formLayout->addRow("Форма собственности:", editOwnership);
    formLayout->addRow("Адрес:", editAddress);
    formLayout->addRow("Телефон:", editPhone);
    
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    formLayout->addRow(buttonBox);
    
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    
    if (dialog.exec() == QDialog::Accepted) {
        Bank bank(0, 
                  editName->text().toStdString(),
                  editOwnership->text().toStdString(),
                  editAddress->text().toStdString(),
                  editPhone->text().toStdString());
        
        if (bankDAO->addToBinaryFile(bank)) {
            loadBanksData();
        }
    }
}

void MainWindow::showEditBankDialog(const Bank &bank) {
    QDialog dialog(this);
    dialog.setWindowTitle("Редактирование банка");
    dialog.resize(400, 300);
    
    QFormLayout *formLayout = new QFormLayout(&dialog);
    
    QLineEdit *editName = new QLineEdit(QString::fromStdString(bank.getName()), &dialog);
    QLineEdit *editOwnership = new QLineEdit(QString::fromStdString(bank.getOwnership()), &dialog);
    QLineEdit *editAddress = new QLineEdit(QString::fromStdString(bank.getAddress()), &dialog);
    QLineEdit *editPhone = new QLineEdit(QString::fromStdString(bank.getPhone()), &dialog);
    
    editName->setReadOnly(true); // Название банка нельзя менять
    
    formLayout->addRow("Название банка:", editName);
    formLayout->addRow("Форма собственности:", editOwnership);
    formLayout->addRow("Адрес:", editAddress);
    formLayout->addRow("Телефон:", editPhone);
    
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    formLayout->addRow(buttonBox);
    
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    
    if (dialog.exec() == QDialog::Accepted) {
        //создаем обновленный банк
        Bank updatedBank(bank.getId(),
                        bank.getName(),
                        editOwnership->text().toStdString(),
                        editAddress->text().toStdString(),
                        editPhone->text().toStdString());
        
        //обновляем в бинарном файле
        if (bankDAO->updateAddressInBinary(editName->text(), editAddress->text())) {
            loadBanksData();
        }
    }
}

void MainWindow::showLoginDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle("Вход в систему");
    dialog.resize(300, 200);
    
    QFormLayout *formLayout = new QFormLayout(&dialog);
    
    QLineEdit *editLogin = new QLineEdit(&dialog);
    QLineEdit *editPassword = new QLineEdit(&dialog);
    editPassword->setEchoMode(QLineEdit::Password);
    
    formLayout->addRow("Логин:", editLogin);
    formLayout->addRow("Пароль:", editPassword);
    
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    formLayout->addRow(buttonBox);
    
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    
    if (dialog.exec() == QDialog::Accepted) {
        if (bankDAO->loginUser(editLogin->text(), editPassword->text())) {
            //авторизация успешна
        }
    }
}

void MainWindow::showRegisterDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle("Регистрация");
    dialog.resize(300, 250);
    
    QFormLayout *formLayout = new QFormLayout(&dialog);
    
    QLineEdit *editLogin = new QLineEdit(&dialog);
    QLineEdit *editPassword = new QLineEdit(&dialog);
    QLineEdit *editConfirmPassword = new QLineEdit(&dialog);
    
    editPassword->setEchoMode(QLineEdit::Password);
    editConfirmPassword->setEchoMode(QLineEdit::Password);
    
    formLayout->addRow("Логин:", editLogin);
    formLayout->addRow("Пароль:", editPassword);
    formLayout->addRow("Подтвердите пароль:", editConfirmPassword);
    
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    formLayout->addRow(buttonBox);
    
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    
    if (dialog.exec() == QDialog::Accepted) {
        if (editPassword->text() != editConfirmPassword->text()) {
            QMessageBox::warning(this, "Ошибка", "Пароли не совпадают");
            return;
        }
        
        if (editPassword->text().length() < 6) {
            QMessageBox::warning(this, "Ошибка", "Пароль должен содержать минимум 6 символов");
            return;
        }
        
        if (bankDAO->registerUser(editLogin->text(), editPassword->text())) {
            QMessageBox::information(this, "Успешно", "Регистрация завершена");
        }
    }
}

void MainWindow::showChangePasswordDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle("Смена пароля");
    dialog.resize(300, 250);
    
    QFormLayout *formLayout = new QFormLayout(&dialog);
    
    QLineEdit *editOldPassword = new QLineEdit(&dialog);
    QLineEdit *editNewPassword = new QLineEdit(&dialog);
    QLineEdit *editConfirmPassword = new QLineEdit(&dialog);
    
    editOldPassword->setEchoMode(QLineEdit::Password);
    editNewPassword->setEchoMode(QLineEdit::Password);
    editConfirmPassword->setEchoMode(QLineEdit::Password);
    
    formLayout->addRow("Старый пароль:", editOldPassword);
    formLayout->addRow("Новый пароль:", editNewPassword);
    formLayout->addRow("Подтвердите пароль:", editConfirmPassword);
    
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    formLayout->addRow(buttonBox);
    
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    
    if (dialog.exec() == QDialog::Accepted) {
        if (editNewPassword->text() != editConfirmPassword->text()) {
            QMessageBox::warning(this, "Ошибка", "Пароли не совпадают");
            return;
        }
        
        if (editNewPassword->text().length() < 6) {
            QMessageBox::warning(this, "Ошибка", "Пароль должен содержать минимум 6 символов");
            return;
        }
        
        if (bankDAO->changePassword(currentUserLogin, editNewPassword->text())) {
            QMessageBox::information(this, "Успешно", "Пароль изменен");
        }
    }
}
