#include "authwindow.h"
#include "welcomewidget.h"
#include "logindialog.h"
#include "signupwidget.h"
#include "databasemanager.h"
#include <QFile>
#include <QApplication>

AuthWindow::AuthWindow(QWidget *parent) : QDialog(parent)
{
    setMinimumSize(900, 700);
    setWindowTitle("SmartPDFChat | Auth");

    // Load and apply unified theme
    loadUnifiedTheme();

    // Create database manager
    DatabaseManager *dbManager = new DatabaseManager(this);

    // Create stacked widget
    stackedWidget = new QStackedWidget(this);

    // Initialize pages
    WelcomeWidget *welcome = new WelcomeWidget(this);
    loginDialog = new LoginDialog(this);
    signUpWidget = new SignUpWidget(dbManager, this);

    // Add pages to stack
    stackedWidget->addWidget(welcome);      // Index 0
    stackedWidget->addWidget(loginDialog);  // Index 1
    stackedWidget->addWidget(signUpWidget); // Index 2

    // Navigation: Welcome to Login
    connect(welcome, &WelcomeWidget::getStartedClicked, [=]()
            { stackedWidget->setCurrentIndex(1); });

    // Navigation: Login to Sign Up
    connect(loginDialog, &LoginDialog::goToSignUp, [=]()
            { stackedWidget->setCurrentIndex(2); });

    // Navigation: Sign Up to Login (back)
    connect(signUpWidget, &SignUpWidget::backRequested, [=]()
            { stackedWidget->setCurrentIndex(1); });

    // Navigation: Registration Success to Login
    connect(signUpWidget, &SignUpWidget::registrationFinished, [=]()
            { stackedWidget->setCurrentIndex(1); });

    // Forward login success signal
    connect(loginDialog, &LoginDialog::loginSucceeded, this, &AuthWindow::loginSucceeded);

    // Main layout with zero margins for full background
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(stackedWidget, 1);

    // Show window maximized by default
    showMaximized();
}

void AuthWindow::loadUnifiedTheme()
{
    QFile file(":/style.qss");
    if (!file.open(QFile::ReadOnly))
    {
        qWarning("Could not open style.qss file");
        return;
    }

    QString styleData = QString::fromUtf8(file.readAll());
    qApp->setStyleSheet(styleData);
    file.close();
}
