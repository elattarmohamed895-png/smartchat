#include "chatwidget.h"

#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextBrowser>
#include <QTextCursor>
#include <QUrl>
#include <QVBoxLayout>
#include <QEvent>

ChatWidget::ChatWidget(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("chatRoot"));
    setAttribute(Qt::WA_StyledBackground, true);

    networkManager = new QNetworkAccessManager(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 16, 20, 18);
    root->setSpacing(14);

    auto *top = new QHBoxLayout();
    top->setSpacing(12);

    auto *titleColumn = new QVBoxLayout();
    titleColumn->setSpacing(2);

    auto *title = new QLabel(tr("Conversation"), this);
    title->setObjectName(QStringLiteral("chatTitle"));

    subtitleLabel = new QLabel(QLatin1String(" "), this);
    subtitleLabel->setObjectName(QStringLiteral("chatSubtitle"));

    titleColumn->addWidget(title);
    titleColumn->addWidget(subtitleLabel);
    top->addLayout(titleColumn, 1);
    root->addLayout(top);

    auto *historyFrame = new QFrame(this);
    historyFrame->setObjectName(QStringLiteral("chatHistoryFrame"));

    auto *historyLay = new QVBoxLayout(historyFrame);
    historyLay->setContentsMargins(12, 12, 12, 12);

    historyBrowser = new QTextBrowser(historyFrame);
    historyBrowser->setObjectName(QStringLiteral("chatHistory"));
    historyBrowser->setReadOnly(true);
    historyBrowser->setOpenLinks(false);
    historyBrowser->setPlaceholderText(tr("Ask a question about your document. Messages sync to this device."));

    historyLay->addWidget(historyBrowser);
    root->addWidget(historyFrame, 1);

    auto *composerFrame = new QFrame(this);
    composerFrame->setObjectName(QStringLiteral("chatComposerFrame"));

    auto *composerLay = new QVBoxLayout(composerFrame);
    composerLay->setContentsMargins(12, 12, 12, 12);
    composerLay->setSpacing(10);

    composer = new QPlainTextEdit(composerFrame);
    composer->setObjectName(QStringLiteral("chatComposer"));
    composer->setPlaceholderText(tr("Write a message… (Enter to send • Shift+Enter newline)"));
    composer->setFixedHeight(92);
    composer->setTabChangesFocus(false);
    composer->installEventFilter(this);

    auto *row = new QHBoxLayout();
    row->setSpacing(10);

    attachButton = new QPushButton(tr("Attach PDF"), composerFrame);
    attachButton->setObjectName(QStringLiteral("chatGhostButton"));
    attachButton->setCursor(Qt::PointingHandCursor);

    sendButton = new QPushButton(tr("Send"), composerFrame);
    sendButton->setObjectName(QStringLiteral("primaryButton"));
    sendButton->setCursor(Qt::PointingHandCursor);
    sendButton->setMinimumWidth(120);
    sendButton->setMinimumHeight(44);

    row->addWidget(attachButton, 0, Qt::AlignTop);
    row->addWidget(composer, 1);
    row->addWidget(sendButton, 0, Qt::AlignTop);

    composerLay->addLayout(row);
    root->addWidget(composerFrame, 0);

    connect(sendButton, &QPushButton::clicked, this, &ChatWidget::sendMessage);
    connect(attachButton, &QPushButton::clicked, this, &ChatWidget::attachPdf);
}

bool ChatWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress)
    {
        auto *kp = static_cast<QKeyEvent *>(event);
        if (watched == composer)
        {
            if (kp->key() == Qt::Key_Return || kp->key() == Qt::Key_Enter)
            {
                if ((kp->modifiers() & Qt::ShiftModifier) == Qt::NoModifier)
                {
                    sendMessage();
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

QString ChatWidget::htmlEscape(const QString &text) const
{
    return text.toHtmlEscaped().replace(QLatin1Char('\n'), QLatin1String("<br/>"));
}

void ChatWidget::scrollHistoryToBottom()
{
    historyBrowser->moveCursor(QTextCursor::End);
    historyBrowser->ensureCursorVisible();
}

QString ChatWidget::bubbleFragment(const QString &role,
                                   const QString &pillEscaped,
                                   const QString &escapedBody) const
{
    QString border;
    QString bg;
    QString metaColor = QLatin1String("rgba(255,255,255,0.70)");
    QString bodyColor = QLatin1String("rgba(235,237,246,0.95)");
    QString outerMargin = QLatin1String("margin: 10px 14px 10px 0;");

    if (role == QLatin1String("user"))
    {
        border = QLatin1String("rgba(108, 92, 231, 0.82)");
        bg = QLatin1String("rgba(108, 92, 231, 0.14)");
        outerMargin = QLatin1String("margin: 10px 0 10px 64px;");
        metaColor = QLatin1String("rgba(229,229,255,0.88)");
        bodyColor = QLatin1String("rgba(245,246,255,0.96)");
    }
    else if (role == QLatin1String("assistant"))
    {
        border = QLatin1String("rgba(162, 155, 254, 0.45)");
        bg = QLatin1String("rgba(255, 255, 255, 0.06)");
        outerMargin = QLatin1String("margin: 10px 68px 10px 0;");
    }
    else if (role == QLatin1String("system"))
    {
        border = QLatin1String("rgba(253, 203, 110, 0.55)");
        bg = QLatin1String("rgba(253, 203, 110, 0.10)");
        outerMargin = QLatin1String("margin: 10px 22px;");
        metaColor = QLatin1String("rgba(255, 234, 167, 0.92)");
        bodyColor = QLatin1String("rgba(255,243,207,0.96)");
    }

    const QString tmpl = QStringLiteral(
        "<div style=\"%7\">"
        "<div style=\"padding:11px 12px; border-radius:14px; border:1px solid rgba(255,255,255,0.08); "
        "border-left: 3px solid %1; background: %2;\">"
        "<div style=\"font-size:11px; font-weight:750; letter-spacing:0.2px; color:%3;\">%4</div>"
        "<div style=\"margin-top:6px; font-size:13px; line-height:1.42; color:%5;\">%6</div>"
        "</div></div>");

    return tmpl.arg(border)
        .arg(bg)
        .arg(metaColor)
        .arg(pillEscaped)
        .arg(bodyColor)
        .arg(escapedBody)
        .arg(outerMargin);
}

void ChatWidget::appendMessage(const QString &role, const QString &displayName, const QString &plainBody)
{
    const QString escapedBody = htmlEscape(plainBody);
    const QString pill = htmlEscape(displayName.isEmpty() ? QLatin1String("You") : displayName);

    QTextCursor cursor = historyBrowser->textCursor();
    cursor.movePosition(QTextCursor::End);
    cursor.insertHtml(bubbleFragment(role, pill, escapedBody));
    cursor.insertBlock();

    scrollHistoryToBottom();
}

void ChatWidget::persistAndShow(const QString &role, const QString &displayName, const QString &plainBody)
{
    if (!username.isEmpty() && db.init())
        db.insertChatMessage(username, role, plainBody);
    appendMessage(role, displayName, plainBody);
}

void ChatWidget::setUsername(const QString &uname)
{
    username = uname.trimmed();
    subtitleLabel->setText(tr("Signed in as %1 • localhost:8000").arg(username));

    historyBrowser->clear();
    loadHistoryFromDatabase();

    QTextCursor(historyBrowser->document()).movePosition(QTextCursor::End);
    scrollHistoryToBottom();
}

void ChatWidget::loadHistoryFromDatabase()
{
    if (username.isEmpty())
    {
        historyBrowser->setPlaceholderText(tr("Sign in to view your saved conversation."));
        return;
    }

    if (!db.init())
    {
        historyBrowser->setPlaceholderText(tr("Unable to open local database for history."));
        return;
    }

    const QVector<DatabaseManager::ChatMessageRow> rows = db.chatMessagesForUser(username);

    historyBrowser->clear();

    if (rows.isEmpty())
    {
        QTextCursor c(historyBrowser->document());
        c.movePosition(QTextCursor::End);
        c.insertHtml(
            QLatin1String("<p style=\"color:rgba(235,237,246,0.62);padding:14px;"
                          "margin:18px;"
                          "border-radius:14px;"
                          "background:rgba(255,255,255,0.04);"
                          "border:1px dashed rgba(255,255,255,0.10);\">") +
            tr("No saved messages yet — everything you send or receive here is stored privately on disk.")
                .toHtmlEscaped() +
            QLatin1String("</p>"));
        scrollHistoryToBottom();
        return;
    }

    for (const DatabaseManager::ChatMessageRow &row : rows)
    {
        QString displayName;
        if (row.role == QLatin1String("assistant"))
            displayName = QLatin1String("Private-AI");
        else if (row.role == QLatin1String("system"))
            displayName = QLatin1String("System");
        else
            displayName = username.isEmpty() ? QLatin1String("You") : username;

        appendMessage(row.role, displayName, row.content);
    }
}

void ChatWidget::attachPdf()
{
    const QString path = QFileDialog::getOpenFileName(this,
                                                      tr("Select PDF"),
                                                      QString(),
                                                      tr("PDF files (*.pdf)"));
    if (path.isEmpty())
        return;

    persistAndShow(QLatin1String("system"),
                   QLatin1String("System"),
                   tr("Attached PDF (local selection): %1").arg(path));
}

void ChatWidget::sendMessage()
{
    if (username.isEmpty())
    {
        persistAndShow(QLatin1String("system"), QLatin1String("System"),
                       tr("Not signed in; cannot chat."));
        return;
    }

    const QString text = composer->toPlainText().trimmed();
    if (text.isEmpty())
        return;

    composer->clear();

    persistAndShow(QLatin1String("user"), username, text);

    if (activeReply)
    {
        activeReply->abort();
        activeReply->deleteLater();
        activeReply = nullptr;
    }

    QNetworkRequest req{QUrl{QLatin1String(kApiUrl)}};
    req.setHeader(QNetworkRequest::ContentTypeHeader, QLatin1String("application/json"));

    QJsonObject json;
    json[QStringLiteral("question")] = text;
    json[QStringLiteral("user")] = username;

    QNetworkReply *reply = networkManager->post(req, QJsonDocument(json).toJson());
    activeReply = reply;
    connect(reply, &QNetworkReply::finished, this, &ChatWidget::onReplyFinished);

    sendButton->setEnabled(false);
    composer->setEnabled(false);
    attachButton->setEnabled(false);
}

void ChatWidget::onReplyFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;

    reply->deleteLater();
    if (reply == activeReply)
        activeReply = nullptr;

    sendButton->setEnabled(true);
    composer->setEnabled(true);
    attachButton->setEnabled(true);

    if (reply->error() != QNetworkReply::NoError)
    {
        persistAndShow(QLatin1String("system"), QLatin1String("System"),
                       tr("Unable to reach backend at http://localhost:8000 — %1.").arg(reply->errorString()));
        return;
    }

    const QByteArray bodyBytes = reply->readAll();

    QString answerStorage;
    const QJsonDocument doc = QJsonDocument::fromJson(bodyBytes);
    if (doc.isObject())
        answerStorage = doc.object().value(QStringLiteral("answer")).toString().trimmed();
    if (answerStorage.isEmpty())
        answerStorage = QString::fromUtf8(bodyBytes).trimmed();
    if (answerStorage.isEmpty())
        answerStorage = tr("(No text returned by the backend.)");

    persistAndShow(QLatin1String("assistant"), QLatin1String("Private-AI"), answerStorage);
}
