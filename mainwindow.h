#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>

// Forward declarations
class WelcomeWidget;
class ChatWidget;
class LoginDialog; // Khallina ghir LoginDialog li 3ndek aslan f l-project

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void setUserName(const QString &username);

private slots:
    void showLoginPage();
    void onLoginSucceeded(const QString &username);

private:
    QStackedWidget *stack = nullptr;
    WelcomeWidget *welcomePage = nullptr;
    LoginDialog *loginPage = nullptr;
    ChatWidget *chatWidget = nullptr;

    QString currentUserName;

    void setupUI();
};

#endif
