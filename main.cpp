#include "mainwindow.h"
#include "authwindow.h"
#include "chatwidget.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    AuthWindow *authWindow = new AuthWindow();

    QObject::connect(authWindow, &AuthWindow::loginSucceeded, [authWindow](const QString &email)
                     {
        authWindow->close();
        
        ChatWidget *chatWidget = new ChatWidget();
        chatWidget->setUsername(email);
        chatWidget->setWindowTitle("SmartPDFChat | AI Document Assistant");
        chatWidget->show(); });

    authWindow->show();
    return a.exec();
}
