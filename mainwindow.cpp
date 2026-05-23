#include "mainwindow.h"
#include "chatwidget.h"
#include "welcomewidget.h"
#include "logindialog.h" // Hadu huma li muhimin

#include <QApplication>
#include <QFile>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setupUI();
}

MainWindow::~MainWindow() {}

void MainWindow::setUserName(const QString &username)
{
    currentUserName = username;
    setWindowTitle(QLatin1String("Private-AI | Welcome, ") + currentUserName);
}

void MainWindow::setupUI()
{
    // Load theme
    QFile file(QStringLiteral(":/style.qss"));
    if (file.open(QFile::ReadOnly))
        qApp->setStyleSheet(QString::fromUtf8(file.readAll()));

    stack = new QStackedWidget(this);
    setCentralWidget(stack);

    // Initialisation dial l-pages
    welcomePage = new WelcomeWidget(this);
    loginPage = new LoginDialog(this); // Hna khedmna b loginPage li f .h[cite: 8, 9]
    chatWidget = new ChatWidget(this);

    // Add to stack
    stack->addWidget(welcomePage);
    stack->addWidget(loginPage);
    stack->addWidget(chatWidget);

    stack->setCurrentWidget(welcomePage);

    // Connections
    connect(welcomePage, &WelcomeWidget::getStartedClicked, this, &MainWindow::showLoginPage);

    // Connect l-signal dial loginSucceeded dial LoginDialog
    connect(loginPage, &LoginDialog::loginSucceeded, this, &MainWindow::onLoginSucceeded);

    resize(980, 680);
}

void MainWindow::showLoginPage()
{
    if (stack && loginPage)
        stack->setCurrentWidget(loginPage);
}

void MainWindow::onLoginSucceeded(const QString &username)
{
    if (username.isEmpty()) {
        // Ila kant empty, rejja3 l-welcome screen
        if (stack)
            stack->setCurrentWidget(welcomePage);
    } else {
        // Login daz mzyan - mchi l-chat
        setUserName(username);
        if (chatWidget)
            chatWidget->setUsername(username); // Connecti user m3a l-chat[cite: 4]
        if (stack)
            stack->setCurrentWidget(chatWidget);
    }
}
