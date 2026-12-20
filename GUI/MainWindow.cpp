#include "MainWindow.h"

#include <QApplication>
#include <QFile>
#include <QSettings>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "GameWindow.h"
#include "Theme.h"
#include "Tr.h"
#include "VisualizerWindow.h"

namespace {

// Decorative background: blueprint grid + soft cyan/purple glows.
class GlowBackground : public QWidget {
public:
    explicit GlowBackground(QWidget* parent = nullptr) : QWidget(parent) { setObjectName(QStringLiteral("page")); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), theme::background());
        QColor line = theme::grid();
        p.setPen(QPen(line, 1));
        for (int x = 0; x < width(); x += 40) p.drawLine(x, 0, x, height());
        for (int y = 0; y < height(); y += 40) p.drawLine(0, y, width(), y);

        auto glow = [&](QPointF c, qreal r, QColor col) {
            col.setAlpha(70);
            QRadialGradient g(c, r);
            g.setColorAt(0, col);
            g.setColorAt(1, Qt::transparent);
            p.fillRect(rect(), g);
        };
        glow(QPointF(width() * 0.22, height() * 0.25), width() * 0.35, theme::cyan());
        glow(QPointF(width() * 0.80, height() * 0.75), width() * 0.38, theme::purple());
    }
};

QPushButton* menuButton(const QString& text, const char* name = "menuButton") {
    auto* b = new QPushButton(text);
    b->setObjectName(QString::fromLatin1(name));
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumWidth(320);
    return b;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), manager(std::make_unique<game::GameManager>()),
      labModel(std::make_unique<VisualizerModel>()) {
    setMinimumSize(1200, 760);
    resize(1440, 880);

    // Restore the saved language (QSettings = the desktop equivalent of localStorage).
    const QString saved = QSettings().value(QStringLiteral("language"), QStringLiteral("en")).toString();
    i18n::setLanguage(i18n::languageFromCode(saved.toStdString()));
    applyStyle();

    auto* root = new QWidget;
    root->setObjectName(QStringLiteral("page"));
    auto* v = new QVBoxLayout(root);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);
    header = buildHeader();
    v->addWidget(header);
    stack = new QStackedWidget;
    v->addWidget(stack, 1);
    setCentralWidget(root);

    buildPages();
    goToMenu();
}

// ============================================================================
//  Global header with the language switcher
// ============================================================================
QWidget* MainWindow::buildHeader() {
    auto* bar = new QFrame;
    bar->setObjectName(QStringLiteral("header"));
    auto* h = new QHBoxLayout(bar);
    h->setContentsMargins(18, 8, 18, 8);
    auto* brand = new QLabel(QStringLiteral("<span style='color:#22d3ee;font-weight:800;font-size:20px;'>Escape</span>"
                                            "<span style='color:#a855f7;font-weight:800;font-size:20px;'>X</span>"));
    brand->setLayoutDirection(Qt::LeftToRight);
    h->addWidget(brand);
    h->addStretch();
    englishButton = new QPushButton(QStringLiteral("English"));
    arabicButton = new QPushButton(QStringLiteral("العربية"));   // العربية
    for (QPushButton* b : {englishButton, arabicButton}) {
        b->setObjectName(QStringLiteral("langButton"));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        h->addWidget(b);
    }
    connect(englishButton, &QPushButton::clicked, this, [this]() { setLanguage(i18n::Language::English); });
    connect(arabicButton, &QPushButton::clicked, this, [this]() { setLanguage(i18n::Language::Arabic); });
    updateLanguageButtons();
    return bar;
}

void MainWindow::updateLanguageButtons() {
    englishButton->setChecked(i18n::language() == i18n::Language::English);
    arabicButton->setChecked(i18n::language() == i18n::Language::Arabic);
}

void MainWindow::applyStyle() {
    QString css;
    QFile style(QStringLiteral(":/styles/dark.qss"));
    if (style.open(QIODevice::ReadOnly | QIODevice::Text)) css = QString::fromUtf8(style.readAll());
    if (i18n::isRightToLeft()) {
        QFile rtl(QStringLiteral(":/styles/rtl.qss"));
        if (rtl.open(QIODevice::ReadOnly | QIODevice::Text)) css += QString::fromUtf8(rtl.readAll());
    }
    qApp->setStyleSheet(css);
    QApplication::setLayoutDirection(i18n::isRightToLeft() ? Qt::RightToLeft : Qt::LeftToRight);
    setWindowTitle(T("main.001"));
}

void MainWindow::setLanguage(i18n::Language language) {
    if (language == i18n::language()) {
        updateLanguageButtons();
        return;
    }
    QWidget* current = stack->currentWidget();
    const int page = current == game ? 1 : current == visualizer ? 2 : current == instructions ? 3
                   : current == result ? 4 : 0;
    const int labTab = visualizer ? visualizer->tabWidget()->currentIndex() : 0;

    i18n::setLanguage(language);
    QSettings().setValue(QStringLiteral("language"), QString::fromLatin1(i18n::languageCode()));
    applyStyle();
    updateLanguageButtons();
    buildPages();                      // every text is created again in the new language

    switch (page) {
    case 1:
        game->attachToRunningGame();
        game->resumeSession();
        showPage(game);
        break;
    case 2:
        visualizer->tabWidget()->setCurrentIndex(labTab);
        showPage(visualizer);
        break;
    case 3: showPage(instructions); break;
    case 4: onGameFinished(lastWon); break;
    default: goToMenu(); break;
    }
}

void MainWindow::buildPages() {
    if (game) game->pauseSession();
    for (QWidget* w : {menu, static_cast<QWidget*>(game), static_cast<QWidget*>(visualizer), instructions, result}) {
        if (w) {
            stack->removeWidget(w);
            w->deleteLater();
        }
    }
    menu = buildMenu();
    game = new GameWindow(manager.get());
    visualizer = new VisualizerWindow(labModel.get());
    instructions = buildInstructions();
    result = buildResult();
    for (QWidget* w : {menu, static_cast<QWidget*>(game), static_cast<QWidget*>(visualizer), instructions, result}) {
        stack->addWidget(w);
    }
    connect(game, &GameWindow::finished, this, &MainWindow::onGameFinished);
    connect(game, &GameWindow::menuRequested, this, &MainWindow::goToMenu);
    connect(game, &GameWindow::restartRequested, this, &MainWindow::startNewGame);
    connect(visualizer, &VisualizerWindow::backRequested, this, &MainWindow::goToMenu);
}

MainWindow::~MainWindow() = default;

void MainWindow::showPage(QWidget* page) { stack->setCurrentWidget(page); }

// ============================================================================
//  Main menu
// ============================================================================
QWidget* MainWindow::buildMenu() {
    auto* page = new GlowBackground;
    auto* outer = new QVBoxLayout(page);
    outer->addStretch(2);

    auto* title = new QLabel(QStringLiteral(
        "<span style='color:#22d3ee;'>Escape</span><span style='color:#a855f7;'>X</span>"));
    title->setObjectName(QStringLiteral("logo"));
    title->setAlignment(Qt::AlignCenter);
    outer->addWidget(title);

    auto* subtitle = new QLabel(T("main.002"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    outer->addWidget(subtitle);

    auto* tagline = new QLabel(T("main.003"));
    tagline->setObjectName(QStringLiteral("muted"));
    tagline->setAlignment(Qt::AlignCenter);
    outer->addWidget(tagline);
    outer->addSpacing(34);

    auto* buttons = new QVBoxLayout;
    buttons->setSpacing(12);
    auto* start = menuButton(T("main.004"), "menuPrimary");
    continueButton = menuButton(T("main.005"));
    auto* lab = menuButton(T("main.006"));
    auto* help = menuButton(T("main.007"));
    auto* exit = menuButton(T("main.008"));
    for (QPushButton* b : {start, continueButton, lab, help, exit}) buttons->addWidget(b, 0, Qt::AlignHCenter);
    outer->addLayout(buttons);
    outer->addStretch(3);

    auto* footer = new QLabel(T("main.009"));
    footer->setObjectName(QStringLiteral("muted"));
    footer->setAlignment(Qt::AlignCenter);
    outer->addWidget(footer);
    outer->addSpacing(14);

    connect(start, &QPushButton::clicked, this, &MainWindow::startNewGame);
    connect(continueButton, &QPushButton::clicked, this, &MainWindow::continueGame);
    connect(lab, &QPushButton::clicked, this, &MainWindow::openVisualizer);
    connect(help, &QPushButton::clicked, this, &MainWindow::openInstructions);
    connect(exit, &QPushButton::clicked, qApp, &QApplication::quit);
    return page;
}

// ============================================================================
//  Instructions
// ============================================================================
QWidget* MainWindow::buildInstructions() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("page"));
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(60, 24, 60, 30);
    v->setSpacing(14);

    auto* top = new QHBoxLayout;
    auto* back = new QPushButton(T("vis.001"));
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QPushButton::clicked, this, &MainWindow::goToMenu);
    auto* title = new QLabel(T("main.010"));
    title->setObjectName(QStringLiteral("roomTitle"));
    top->addWidget(back);
    top->addSpacing(14);
    top->addWidget(title, 1);
    v->addLayout(top);

    auto* text = new QTextBrowser;
    text->setOpenExternalLinks(false);
    const int minutes = game::GAME_DURATION_SECONDS / 60;
    text->setHtml(T("main.011")
                      .arg(minutes));
    v->addWidget(text, 1);
    return page;
}

// ============================================================================
//  Result (victory / game over)
// ============================================================================
QWidget* MainWindow::buildResult() {
    auto* page = new GlowBackground;
    auto* outer = new QVBoxLayout(page);
    outer->addStretch(2);

    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("panel"));
    card->setFixedWidth(620);
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(40, 34, 40, 34);
    v->setSpacing(14);

    resultTitle = new QLabel;
    resultTitle->setObjectName(QStringLiteral("resultTitle"));
    resultTitle->setAlignment(Qt::AlignCenter);
    v->addWidget(resultTitle);
    resultSubtitle = new QLabel;
    resultSubtitle->setAlignment(Qt::AlignCenter);
    resultSubtitle->setWordWrap(true);
    resultSubtitle->setObjectName(QStringLiteral("muted"));
    v->addWidget(resultSubtitle);
    auto* statsBox = new QFrame;
    statsBox->setObjectName(QStringLiteral("card"));
    resultGrid = new QGridLayout(statsBox);
    resultGrid->setContentsMargins(24, 14, 24, 14);
    resultGrid->setHorizontalSpacing(30);
    resultGrid->setVerticalSpacing(8);
    v->addWidget(statsBox);

    auto* row = new QHBoxLayout;
    resultPrimary = new QPushButton;
    resultPrimary->setObjectName(QStringLiteral("primary"));
    resultPrimary->setCursor(Qt::PointingHandCursor);
    resultPrimary->setMinimumHeight(42);
    auto* toMenu = new QPushButton(T("main.012"));
    toMenu->setCursor(Qt::PointingHandCursor);
    toMenu->setMinimumHeight(42);
    row->addWidget(resultPrimary);
    row->addWidget(toMenu);
    v->addSpacing(8);
    v->addLayout(row);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch(3);

    connect(resultPrimary, &QPushButton::clicked, this, &MainWindow::startNewGame);
    connect(toMenu, &QPushButton::clicked, this, &MainWindow::goToMenu);
    return page;
}

void MainWindow::onGameFinished(bool won) {
    lastWon = won;
    const game::GameManager& gm = *manager;
    const QString time = QString::fromStdString(game::GameManager::formatTime(gm.elapsedSeconds()));
    if (won) {
        resultTitle->setText(T("main.013"));
        resultTitle->setStyleSheet(QStringLiteral("color:#34d399;"));
        resultSubtitle->setText(T("main.014").arg(QString::fromStdString(gm.getPlayerName())));
        resultPrimary->setText(T("main.015"));
    } else {
        resultTitle->setText(T("main.016"));
        resultTitle->setStyleSheet(QStringLiteral("color:#f87171;"));
        resultSubtitle->setText(T("main.017"));
        resultPrimary->setText(T("main.018"));
    }

    const game::Room* room = gm.getCurrentRoom();
    while (QLayoutItem* item = resultGrid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    int line = 0;
    auto row = [this, &line](const QString& k, const QString& v) {
        auto* key = new QLabel(k);
        key->setObjectName(QStringLiteral("muted"));
        auto* value = new QLabel(v);
        value->setStyleSheet(QStringLiteral("font-weight:700;"));
        resultGrid->addWidget(key, line, 0);
        resultGrid->addWidget(value, line, 1, Qt::AlignRight);
        ++line;
    };
    row(T("vis.009"), won ? T("main.019") : T("main.020"));
    row(T("main.021"), time + T("main.022") + QString::fromStdString(game::GameManager::formatTime(gm.totalSeconds())));
    row(T("main.023"), QStringLiteral("%1 / %2").arg(gm.puzzlesSolved()).arg(gm.totalPuzzles()));
    row(T("main.024"), QString::number(gm.getInventory().size()));
    row(T("main.025"), QString::number(gm.getClues().size()));
    row(T("main.026"), QString::number(gm.hintsUsed()));
    row(T("main.027"), QString::number(gm.wrongAnswers()));
    if (room) row(T("main.028"), QString::fromStdString(room->getName()));
    showPage(result);
}

// ============================================================================
//  Navigation
// ============================================================================
void MainWindow::startNewGame() {
    manager->startGame("Agent");
    game->beginSession();
    showPage(game);
}

void MainWindow::continueGame() {
    if (!manager->isPlaying()) return;
    game->resumeSession();
    showPage(game);
}

void MainWindow::openVisualizer() {
    game->pauseSession();
    showPage(visualizer);
}

void MainWindow::openInstructions() {
    game->pauseSession();
    showPage(instructions);
}

void MainWindow::goToMenu() {
    game->pauseSession();
    continueButton->setVisible(manager->isPlaying());
    showPage(menu);
}
