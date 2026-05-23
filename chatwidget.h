#ifndef CHATWIDGET_H
#define CHATWIDGET_H

#include <QWidget>

#include <QNetworkAccessManager>
#include <QString>

#include "databasemanager.h"

class QEvent;
class QNetworkReply;

class QLabel;
class QTextBrowser;
class QPlainTextEdit;
class QPushButton;

class ChatWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChatWidget(QWidget *parent = nullptr);

    void setUsername(const QString &username);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void sendMessage();
    void onReplyFinished();
    void attachPdf();

private:
    QString htmlEscape(const QString &text) const;
    QString bubbleFragment(const QString &role,
                           const QString &pillEscaped,
                           const QString &escapedBody) const;
    void appendMessage(const QString &role, const QString &displayName, const QString &plainBody);
    void persistAndShow(const QString &role, const QString &displayName, const QString &plainBody);
    void loadHistoryFromDatabase();
    void scrollHistoryToBottom();

    QString username;
    DatabaseManager db;

    QLabel *subtitleLabel = nullptr;
    QTextBrowser *historyBrowser = nullptr;
    QPlainTextEdit *composer = nullptr;
    QPushButton *attachButton = nullptr;
    QPushButton *sendButton = nullptr;

    QNetworkAccessManager *networkManager = nullptr;
    QNetworkReply *activeReply = nullptr;

    static constexpr const char *kApiUrl = "http://127.0.0.1:8000/api/v1/chat/stream";
};

#endif
