#include "welcomewidget.h"

#include <QPixmap>
#include <QShowEvent>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QEasingCurve>
#include <QDebug>

WelcomeWidget::WelcomeWidget(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(R"(
        WelcomeWidget {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #0b1020, stop:0.55 #14103a, stop:1 #0a0e18);
        }
    )");

    // Main layout with exact specifications
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(20);

    // Vertical centering
    mainLayout->addStretch(1);

    // Robot image label
    robotImageLabel = new QLabel(this);
    robotImageLabel->setObjectName("robotLabel");
    robotImageLabel->setMinimumSize(300, 400);
    robotImageLabel->setMaximumSize(300, 400);
    robotImageLabel->setAlignment(Qt::AlignCenter);
    robotImageLabel->setAttribute(Qt::WA_TranslucentBackground, true);
    robotImageLabel->setScaledContents(true);

    QPixmap robotPx(":/robot.png");
    robotImageLabel->setPixmap(robotPx.scaled(300, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // Title label
    welcomeLabel = new QLabel("Welcome to SmartPDFChat", this);
    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold;");

    // Subtitle label
    messageLabel = new QLabel(this);
    messageLabel->setAlignment(Qt::AlignCenter);
    messageLabel->setStyleSheet("color: rgba(255,255,255,0.65); font-size: 14px; line-height: 1.4;");

    // Get Started button
    getStartedButton = new QPushButton("Get Started", this);
    getStartedButton->setCursor(Qt::PointingHandCursor);
    getStartedButton->setObjectName("primaryButton");
    getStartedButton->setMinimumHeight(44);
    getStartedButton->setMinimumWidth(200);
    getStartedButton->setMaximumWidth(300);
    getStartedButton->setEnabled(false);

    auto *btnOpacity = new QGraphicsOpacityEffect(getStartedButton);
    btnOpacity->setOpacity(0.0);
    getStartedButton->setGraphicsEffect(btnOpacity);

    // Add widgets to layout in exact order with center alignment
    mainLayout->addWidget(robotImageLabel, 0, Qt::AlignCenter);
    mainLayout->addWidget(welcomeLabel, 0, Qt::AlignCenter);
    mainLayout->addWidget(messageLabel, 0, Qt::AlignCenter);
    mainLayout->addWidget(getStartedButton, 0, Qt::AlignCenter);

    // Vertical centering
    mainLayout->addStretch(1);

    fullMessage = "Initializing your Private AI assistant...";
    typingTimer.setInterval(22);
    connect(&typingTimer, &QTimer::timeout, this, &WelcomeWidget::updateTypingFrame);
    connect(getStartedButton, &QPushButton::clicked, this, &WelcomeWidget::getStartedClicked);
}

void WelcomeWidget::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    if (introStarted)
        return;
    introStarted = true;
    QTimer::singleShot(0, this, &WelcomeWidget::startIntro);
}

void WelcomeWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    // Layout is handled by QVBoxLayout, no need for manual positioning
}

void WelcomeWidget::startIntro() {
    startTyping();
    startFloatingAnimation();
}

void WelcomeWidget::startTyping() {
    typedChars = 0;
    messageLabel->setText(QString());
    typingTimer.start();
}

void WelcomeWidget::updateTypingFrame() {
    if (typedChars >= fullMessage.size()) {
        typingTimer.stop();
        startButtonFadeIn();
        return;
    }

    typedChars = qMin(fullMessage.size(), typedChars + 2);
    messageLabel->setText(fullMessage.left(typedChars));
}

void WelcomeWidget::startButtonFadeIn() {
    auto *effect = qobject_cast<QGraphicsOpacityEffect *>(getStartedButton->graphicsEffect());
    if (!effect)
        return;

    getStartedButton->setEnabled(true);

    auto *fade = new QPropertyAnimation(effect, "opacity", this);
    fade->setDuration(650);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void WelcomeWidget::startFloatingAnimation() {
    if (!robotImageLabel)
        return;

    floatingAnimation = new QPropertyAnimation(robotImageLabel, "geometry", this);
    floatingAnimation->setDuration(3000);
    floatingAnimation->setLoopCount(-1);
    floatingAnimation->setEasingCurve(QEasingCurve::InOutSine);

    QRect currentRect = robotImageLabel->geometry();
    floatingAnimation->setKeyValueAt(0.0, currentRect);
    floatingAnimation->setKeyValueAt(0.25, currentRect.adjusted(0, -20, 0, -20));
    floatingAnimation->setKeyValueAt(0.5, currentRect);
    floatingAnimation->setKeyValueAt(0.75, currentRect.adjusted(0, 20, 0, 20));
    floatingAnimation->setKeyValueAt(1.0, currentRect);

    floatingAnimation->start();
}
