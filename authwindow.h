#ifndef AUTHWINDOW_H
#define AUTHWINDOW_H

#include <QDialog>
#include <QStackedWidget>
#include <QVBoxLayout>

class LoginDialog;
class SignUpWidget;

class AuthWindow : public QDialog
{
    Q_OBJECT
public:
    explicit AuthWindow(QWidget *parent = nullptr);
    void loadUnifiedTheme();

signals:
    void loginSucceeded(const QString &email);

private:
    QStackedWidget *stackedWidget;
    LoginDialog *loginDialog;
    SignUpWidget *signUpWidget;
};

#endif
