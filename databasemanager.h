#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVector>

class DatabaseManager : public QObject {
    Q_OBJECT
public:
    struct ChatMessageRow {
        QString role;
        QString content;
    };

    explicit DatabaseManager(QObject *parent = nullptr);

    bool init();
    bool checkCredentials(const QString &username, const QString &password);
    bool registerUser(const QString &username, const QString &password, const QString &email, const QString &fullName);

    bool insertChatMessage(const QString &username, const QString &role, const QString &content);
    QVector<ChatMessageRow> chatMessagesForUser(const QString &username, int maxRows = 2000);

private:
    QString databasePath() const;
    bool ensureSchema();
    bool ensureDefaultUser();

    static QString randomSaltHex(int bytes = 16);
    static QString hashPasswordHex(const QString &password, const QString &saltHex);

    QSqlDatabase db;
};

#endif
