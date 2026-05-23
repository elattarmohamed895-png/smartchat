#include "databasemanager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

bool DatabaseManager::init()
{
    if (db.isValid() && db.isOpen())
        return true;

    const QString connectionName = "smartpdfchat_auth";
    if (QSqlDatabase::contains(connectionName))
    {
        db = QSqlDatabase::database(connectionName);
    }
    else
    {
        db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    }

    db.setDatabaseName(databasePath());
    qDebug() << "Database path:" << db.databaseName();

    if (!db.open())
    {
        qDebug() << "DB Open Error:" << db.lastError().text();
        return false;
    }

    if (!ensureSchema())
    {
        qDebug() << "Failed to ensure schema:" << db.lastError().text();
        return false;
    }

    if (!ensureDefaultUser())
        return false;

    return true;
}

QString DatabaseManager::databasePath() const
{
    const QString path = QCoreApplication::applicationDirPath() + "/smartpdfchat.db";
    qDebug() << "Database Path:" << path;
    return path;
}

bool DatabaseManager::ensureSchema()
{
    QSqlQuery q(db);
    if (!q.exec(R"(
        CREATE TABLE IF NOT EXISTS users (
            username TEXT PRIMARY KEY,
            email TEXT UNIQUE,
            full_name TEXT,
            pass_hash TEXT NOT NULL,
            salt TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT (datetime('now'))
        )
    )"))
    {
        return false;
    }

    QSqlQuery c(db);
    if (!c.exec(R"(
        CREATE TABLE IF NOT EXISTS chat_messages (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            username TEXT NOT NULL,
            role TEXT NOT NULL,
            content TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT (datetime('now'))
        )
    )"))
        return false;

    QSqlQuery idx(db);
    if (!idx.exec(R"(CREATE INDEX IF NOT EXISTS idx_chat_user_time ON chat_messages(username, created_at))"))
        return false;

    return true;
}

bool DatabaseManager::ensureDefaultUser()
{
    QSqlQuery q(db);
    q.prepare("SELECT COUNT(1) FROM users");
    if (!q.exec() || !q.next())
        return false;

    const int count = q.value(0).toInt();
    if (count > 0)
        return true;

    const QString username = "admin";
    const QString salt = randomSaltHex(16);
    const QString hash = hashPasswordHex("admin", salt);

    QSqlQuery ins(db);
    ins.prepare("INSERT INTO users(username, pass_hash, salt) VALUES(?, ?, ?)");
    ins.addBindValue(username);
    ins.addBindValue(hash);
    ins.addBindValue(salt);
    return ins.exec();
}

bool DatabaseManager::checkCredentials(const QString &username, const QString &password)
{
    if (!init())
        return false;

    QSqlQuery q(db);
    q.prepare("SELECT pass_hash, salt FROM users WHERE username = ?");
    q.addBindValue(username.trimmed());
    if (!q.exec() || !q.next())
        return false;

    const QString storedHash = q.value(0).toString();
    const QString salt = q.value(1).toString();

    const QString computed = hashPasswordHex(password, salt);
    return QString::compare(storedHash, computed, Qt::CaseSensitive) == 0;
}

bool DatabaseManager::registerUser(const QString &username, const QString &password, const QString &email, const QString &fullName)
{
    if (!init())
        return false;

    // Check if username already exists
    QSqlQuery checkUsernameQuery(db);
    checkUsernameQuery.prepare("SELECT COUNT(1) FROM users WHERE username = ?");
    checkUsernameQuery.addBindValue(username.trimmed());
    if (!checkUsernameQuery.exec() || !checkUsernameQuery.next())
        return false;

    const int usernameCount = checkUsernameQuery.value(0).toInt();
    if (usernameCount > 0)
        return false; // Username already exists

    // Check if email already exists
    QSqlQuery checkEmailQuery(db);
    checkEmailQuery.prepare("SELECT COUNT(1) FROM users WHERE email = ?");
    checkEmailQuery.addBindValue(email.trimmed());
    if (!checkEmailQuery.exec() || !checkEmailQuery.next())
        return false;

    const int emailCount = checkEmailQuery.value(0).toInt();
    if (emailCount > 0)
        return false; // Email already exists

    // Generate random salt
    const QString salt = randomSaltHex();

    // Hash the password with salt
    const QString hash = hashPasswordHex(password, salt);

    // Insert the new user
    QSqlQuery insertQuery(db);
    insertQuery.prepare("INSERT INTO users (username, email, full_name, pass_hash, salt) VALUES (?, ?, ?, ?, ?)");
    insertQuery.addBindValue(username.trimmed());
    insertQuery.addBindValue(email.trimmed());
    insertQuery.addBindValue(fullName.trimmed());
    insertQuery.addBindValue(hash);
    insertQuery.addBindValue(salt);

    return insertQuery.exec();
}

bool DatabaseManager::insertChatMessage(const QString &username, const QString &role, const QString &content)
{
    if (!init())
        return false;

    QSqlQuery ins(db);
    ins.prepare("INSERT INTO chat_messages(username, role, content) VALUES(?, ?, ?)");
    ins.addBindValue(username.trimmed());
    ins.addBindValue(role);
    ins.addBindValue(content);
    return ins.exec();
}

QVector<DatabaseManager::ChatMessageRow> DatabaseManager::chatMessagesForUser(const QString &username, int maxRows)
{
    QVector<ChatMessageRow> rows;
    if (!init())
        return rows;

    QSqlQuery q(db);
    q.prepare("SELECT role, content FROM chat_messages WHERE username = ? "
              "ORDER BY datetime(created_at) ASC "
              "LIMIT ?");
    q.addBindValue(username.trimmed());
    q.addBindValue(maxRows);

    if (!q.exec())
        return rows;

    while (q.next())
    {
        ChatMessageRow row;
        row.role = q.value(0).toString();
        row.content = q.value(1).toString();
        rows.append(row);
    }

    return rows;
}

QString DatabaseManager::randomSaltHex(int bytes)
{
    QByteArray buf;
    buf.resize(bytes);
    for (int i = 0; i < bytes; ++i)
    {
        buf[i] = static_cast<char>(QRandomGenerator::global()->generate() & 0xFF);
    }
    return QString::fromLatin1(buf.toHex());
}

QString DatabaseManager::hashPasswordHex(const QString &password, const QString &saltHex)
{
    const QByteArray salt = QByteArray::fromHex(saltHex.toLatin1());
    const QByteArray input = salt + password.toUtf8();
    const QByteArray digest = QCryptographicHash::hash(input, QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.toHex());
}
