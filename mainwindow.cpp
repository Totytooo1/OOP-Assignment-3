
#include "mainwindow.h"

#include "Diamond.h"
#include "Fourbyfour.h"
#include "FourInRow.h"
#include "Game13.h"
#include "Game3.h"
#include "Game4.h"
#include "Game8.h"
#include "Infinity_Game.h"
#include "Misere.h"
#include "SUS.h"
#include "numerical.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QFrame>
#include <QResizeEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QLinearGradient>
#include <QFontMetrics>
#include <QPaintEvent>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <utility>

// ==================================================================
//                         TITLE BANNER
// ==================================================================

namespace {

class TitleBanner : public QWidget {
public:
    explicit TitleBanner(QWidget* parent = nullptr)
        : QWidget(parent) {
        setFixedHeight(76);
    }

protected:
    void paintEvent(QPaintEvent*) override {

        QPainter p(this);

        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        QFont font("Segoe UI", 30, QFont::Black);
        font.setLetterSpacing(QFont::AbsoluteSpacing, 8);

        const QString text = "BOARD GAMES";

        QFontMetrics fm(font);

        const int textW = fm.horizontalAdvance(text);

        const qreal x = (width() - textW) / 2.0;

        const qreal y =
            (height() - fm.height()) / 2.0 + fm.ascent();

        QPainterPath path;
        path.addText(x, y, font, text);

        // Purple glow behind the title
        p.setPen(QPen(
            QColor(99, 102, 241, 55),
            10,
            Qt::SolidLine,
            Qt::RoundCap,
            Qt::RoundJoin
            ));

        p.setBrush(Qt::NoBrush);
        p.drawPath(path);

        // Purple gradient text
        QLinearGradient grad(x, 0, x + textW, 0);

        grad.setColorAt(0.0, QColor("#6366f1"));
        grad.setColorAt(0.5, QColor("#8b5cf6"));
        grad.setColorAt(1.0, QColor("#c084fc"));

        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawPath(path);

        // Decorative lines
        const qreal cy = height() / 2.0;
        const qreal gap = 28;
        const qreal len = 240;

        const qreal leftEnd = x - gap;
        const qreal rightStart = x + textW + gap;

        const qreal leftStart = qMax<qreal>(20, leftEnd - len);
        const qreal rightEnd = qMin<qreal>(width() - 20, rightStart + len);

        QLinearGradient lg(leftStart, 0, leftEnd, 0);

        lg.setColorAt(0, QColor(139, 92, 246, 0));
        lg.setColorAt(1, QColor("#8b5cf6"));

        p.setPen(QPen(QBrush(lg), 2));

        p.drawLine(
            QPointF(leftStart, cy),
            QPointF(leftEnd - 12, cy)
            );

        QLinearGradient rg(rightStart, 0, rightEnd, 0);

        rg.setColorAt(0, QColor("#8b5cf6"));
        rg.setColorAt(1, QColor(139, 92, 246, 0));

        p.setPen(QPen(QBrush(rg), 2));

        p.drawLine(
            QPointF(rightStart + 12, cy),
            QPointF(rightEnd, cy)
            );

        // Small decorative diamonds
        auto diamond = [&](qreal cx) {

            QPolygonF d;

            d << QPointF(cx, cy - 6)
              << QPointF(cx + 6, cy)
              << QPointF(cx, cy + 6)
              << QPointF(cx - 6, cy);

            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#8b5cf6"));

            p.drawPolygon(d);
        };

        diamond(leftEnd);
        diamond(rightStart);
    }
};

} // namespace


// ==================================================================
//                         GameBoardWidget
// ==================================================================

GameBoardWidget::GameBoardWidget(QWidget* parent)
    : QWidget(parent),
    statusLabel(new QLabel(this)),
    gridLayout(new QGridLayout) {

    auto* mainLayout = new QVBoxLayout(this);

    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(8);

    statusLabel->setObjectName("status");
    statusLabel->setAlignment(Qt::AlignCenter);

    gridLayout->setSpacing(8);

    auto* boardRow = new QHBoxLayout;

    boardRow->setContentsMargins(0, 0, 0, 0);

    boardRow->addStretch(1);
    boardRow->addLayout(gridLayout);
    boardRow->addStretch(1);

    mainLayout->addWidget(statusLabel, 0, Qt::AlignHCenter);
    mainLayout->addStretch(1);
    mainLayout->addLayout(boardRow);
    mainLayout->addStretch(1);
}


// ==================================================================
//                         START GAME
// ==================================================================

void GameBoardWidget::startGame(std::unique_ptr<GameSession> newSession) {

    session = std::move(newSession);

    selectedRow = -1;
    selectedCol = -1;

    clearBoard();
    buildBoard();

    updateCellSizes();
    refresh();

    scheduleNextTurn();
}


// ==================================================================
//                         CLEAR BOARD
// ==================================================================

void GameBoardWidget::clearBoard() {

    for (auto& row : cells) {

        for (QPushButton* button : row) {

            button->hide();

            gridLayout->removeWidget(button);

            button->deleteLater();
        }
    }

    cells.clear();
}


// ==================================================================
//                         BUILD BOARD
// ==================================================================

void GameBoardWidget::buildBoard() {

    int rows = session->rows();
    int columns = session->columns();

    cells.resize(rows);

    for (int r = 0; r < rows; ++r) {

        cells[r].resize(columns);

        for (int c = 0; c < columns; ++c) {

            auto* button = new QPushButton(this);

            button->setCursor(Qt::PointingHandCursor);
            button->setFocusPolicy(Qt::NoFocus);

            button->setFixedSize(cellSize, cellSize);

            if (session->isBlocked(r, c)) {
                button->setVisible(false);
            }

            connect(button, &QPushButton::clicked, this, [this, r, c]() {
                onCellClicked(r, c);
            });

            gridLayout->addWidget(button, r, c);

            cells[r][c] = button;
        }
    }
}


// ==================================================================
//                         REFRESH BOARD
// ==================================================================

void GameBoardWidget::refresh() {

    if (!session) return;

    int rows = session->rows();
    int columns = session->columns();

    bool finished = session->isFinished();

    for (int r = 0; r < rows; ++r) {

        for (int c = 0; c < columns; ++c) {

            QPushButton* button = cells[r][c];

            button->setText(
                QString::fromStdString(session->cellText(r, c))
                );

            bool selected =
                (r == selectedRow && c == selectedCol);

            button->setStyleSheet(
                cellStyle(button->text(), selected)
                );

            button->setEnabled(!finished);
        }
    }

    if (finished) {

        statusLabel->setText(
            QString::fromStdString(session->statusMessage())
            );

    } else if (session->inputKind() == InputKind::ChosenLetter) {

        statusLabel->setText(
            QString("Turn: %1")
                .arg(QString::fromStdString(session->currentPlayerName()))
            );

    } else {

        statusLabel->setText(
            QString("Turn: %1 (%2)")
                .arg(
                    QString::fromStdString(session->currentPlayerName()),
                    QString::fromStdString(session->currentPlayerSymbol())
                    )
            );
    }
}


// ==================================================================
//                         RESIZE BOARD
// ==================================================================

void GameBoardWidget::resizeEvent(QResizeEvent* event) {

    QWidget::resizeEvent(event);

    if (!session) return;

    updateCellSizes();
}


// ==================================================================
//                         UPDATE CELL SIZES
// ==================================================================

void GameBoardWidget::updateCellSizes() {

    if (!session || cells.empty()) return;

    int rows = session->rows();
    int columns = session->columns();

    if (rows <= 0 || columns <= 0) return;

    int spacing = gridLayout->spacing();

    int availableWidth = width() - 40;

    int availableHeight =
        height() - statusLabel->sizeHint().height() - 60;

    int sizeByWidth =
        (availableWidth - spacing * (columns - 1)) / columns;

    int sizeByHeight =
        (availableHeight - spacing * (rows - 1)) / rows;

    int size = std::min(sizeByWidth, sizeByHeight);

    cellSize = std::clamp(size, 24, 140);

    for (auto& row : cells) {

        for (QPushButton* button : row) {

            button->setFixedSize(cellSize, cellSize);
        }
    }
}


// ==================================================================
//                         CELL STYLE
// ==================================================================

QString GameBoardWidget::cellStyle(
    const QString& text,
    bool selected
    ) const {

    const QString indigo = "#818cf8";
    const QString pink = "#f472b6";

    QString color = "#e2e8f0";

    bool isNumber = false;

    int n = text.toInt(&isNumber);

    const QString t = text.toUpper();

    if (isNumber) {

        color = (n % 2 != 0) ? indigo : pink;

    } else if (t == "X" || t == "S") {

        color = indigo;

    } else if (t == "O" || t == "U") {

        color = pink;
    }

    const int fontPx =
        static_cast<int>(cellSize * 0.45);

    const QString bg =
        selected ? "#6366f1" : "#1e293b";

    const QString border =
        selected ? "#818cf8" : "#334155";

    const QString hover =
        selected ? "#6366f1" : "#273449";

    return QString(
               "QPushButton {"
               " background-color: %1;"
               " border: 2px solid %2;"
               " border-radius: 5px;"
               " color: %3;"
               " font-size: %4px;"
               " font-weight: 700;"
               " padding: 0;"
               "}"
               "QPushButton:hover:enabled {"
               " background-color: %5;"
               " border: 2px solid #6366f1;"
               "}"
               "QPushButton:disabled {"
               " color: %3;"
               "}"
               )
        .arg(bg, border, color)
        .arg(fontPx)
        .arg(hover);
}


// ==================================================================
//                         CELL CLICKED
// ==================================================================

void GameBoardWidget::onCellClicked(int row, int col) {

    if (!session || session->isFinished() ||
        !session->currentPlayerIsHuman()) {
        return;
    }

    if (session->isBlocked(row, col)) return;

    InputKind kind = session->inputKind();

    if (kind == InputKind::MovePiece) {

        bool isOwnPiece =
            session->cellText(row, col) ==
            session->currentPlayerSymbol();

        if (isOwnPiece) {

            selectedRow = row;
            selectedCol = col;

            refresh();

            return;
        }

        if (selectedRow < 0) return;

        int fromRow = selectedRow;
        int fromCol = selectedCol;

        selectedRow = -1;
        selectedCol = -1;

        bool ok = session->play(
            row, col, 0, fromRow, fromCol
            );

        refresh();

        if (!ok) {

            statusLabel->setText(
                "Invalid move, try again"
                );

            return;
        }

        scheduleNextTurn();

        return;
    }

    int value = 0;

    if (kind != InputKind::PlayerSymbol) {

        if (!askForValue(value)) return;
    }

    bool ok = session->play(row, col, value, -1, -1);

    refresh();

    if (!ok) {

        statusLabel->setText(
            "Invalid move, try again"
            );

        return;
    }

    scheduleNextTurn();
}


// ==================================================================
//                         ASK FOR VALUE
// ==================================================================

bool GameBoardWidget::askForValue(int& value) {

    bool ok = false;

    if (session->inputKind() == InputKind::ChosenLetter) {

        QString text = QInputDialog::getText(
            this,
            "Choose a letter",
            "Enter a letter (A-Z):",
            QLineEdit::Normal,
            "",
            &ok
            );

        text = text.trimmed().toUpper();

        char letter =
            (text.size() == 1) ? text[0].toLatin1() : '\0';

        if (!ok || letter < 'A' || letter > 'Z') {
            return false;
        }

        value = letter;

        return true;
    }

    int number = QInputDialog::getInt(
        this,
        "Choose a number",
        "Pick a number from 1 to 9 (Player 1: odd, Player 2: even):",
        1,
        1,
        9,
        1,
        &ok
        );

    if (!ok) return false;

    value = number;

    return true;
}


// ==================================================================
//                         SCHEDULE NEXT TURN
// ==================================================================

void GameBoardWidget::scheduleNextTurn() {

    if (!session) return;

    if (session->isFinished()) {

        emit gameFinished(
            QString::fromStdString(session->statusMessage())
            );

        return;
    }

    if (!session->currentPlayerIsHuman()) {

        QTimer::singleShot(
            500,
            this,
            &GameBoardWidget::runComputerTurn
            );
    }
}


// ==================================================================
//                         COMPUTER TURN
// ==================================================================

void GameBoardWidget::runComputerTurn() {

    if (!session || session->isFinished() ||
        session->currentPlayerIsHuman()) {
        return;
    }

    if (!session->playComputerTurn()) {

        statusLabel->setText(
            "The computer could not make a move"
            );

        return;
    }

    refresh();

    scheduleNextTurn();
}


// ==================================================================
//                         GAME CATALOG
// ==================================================================

namespace {

struct PlayerConfig {

    std::string name;

    bgf::PlayerType type;
};

using SessionFactory =
    std::function<std::unique_ptr<GameSession>(
        const PlayerConfig&,
        const PlayerConfig&
        )>;

struct GameInfo {

    QString title;

    QString rules;

    bool hasAI;

    SessionFactory create;
};


// ==================================================================
//                         MAKE PLAYER
// ==================================================================

template <typename T, typename AI>
std::shared_ptr<bgf::Player<T>> makePlayer(
    const PlayerConfig& cfg,
    T symbol
    ) {

    switch (cfg.type) {

    case bgf::PlayerType::AI:

        return std::make_shared<AI>(
            cfg.name, symbol
            );

    case bgf::PlayerType::RANDOM:

        return std::make_shared<bgf::RandomPlayer<T>>(
            cfg.name, symbol
            );

    case bgf::PlayerType::HUMAN:
    default:

        return std::make_shared<bgf::Player<T>>(
            cfg.name,
            symbol,
            bgf::PlayerType::HUMAN
            );
    }
}


// ==================================================================
//                         MAKE SESSION
// ==================================================================

template <typename T, typename BoardType, typename AI>
std::unique_ptr<GameSession> makeSession(
    const PlayerConfig& p1,
    const PlayerConfig& p2,
    T symbol1,
    T symbol2,
    InputKind kind,
    T blank,
    std::function<bool(int, int)> blocked = nullptr
    ) {

    std::shared_ptr<bgf::Board<T>> board =
        std::make_shared<BoardType>();

    std::array<std::shared_ptr<bgf::Player<T>>, 2> players = {

    makePlayer<T, AI>(p1, symbol1),

        makePlayer<T, AI>(p2, symbol2)
};

return std::make_unique<EngineSession<T>>(
    board,
    players,
    kind,
    blank,
    std::move(blocked)
    );
}


// ==================================================================
//                         GAMES LIST
// ==================================================================

const std::vector<GameInfo>& games() {

    static const std::vector<GameInfo> list = {

    {
        "Numerical Tic-Tac-Toe",
        "Player 1 plays odd numbers, Player 2 plays even numbers. Each number once. Make a line that sums to 15.",
        false,

        [](const PlayerConfig& a, const PlayerConfig& b) {

            return makeSession<int, NumericalBoard, bgf::RandomPlayer<int>>(
                a, b, 1, 2, InputKind::ChosenNumber, 0
                );
        }
    },

        {
            "Memory Tic-Tac-Toe",
            "Moves are hidden after they are played. Remember where everything is!",
            false,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, Game13Board, bgf::RandomPlayer<char>>(
                    a, b, 'X', 'O', InputKind::PlayerSymbol, ' '
                    );
            }
        },

        {
            "SUS",
            "Player 1 places S, Player 2 places U. Score by forming S-U-S.",
            false,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, SUSBoard, bgf::RandomPlayer<char>>(
                    a, b, 'S', 'U', InputKind::PlayerSymbol, ' '
                    );
            }
        },

        {
            "Four in a Row",
            "Click a column: the piece drops to the lowest free cell. Connect four to win.",
            false,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, FourInRowBoard, bgf::RandomPlayer<char>>(
                    a, b, 'x', 'o', InputKind::PlayerSymbol, ' '
                    );
            }
        },

        {
            "Infinity Tic-Tac-Toe",
            "Old marks disappear as new ones are placed. Get three in a row.",
            false,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, InfinityBoard, bgf::RandomPlayer<char>>(
                    a, b, 'X', 'O', InputKind::PlayerSymbol, ' '
                    );
            }
        },

        {
            "5x5 Tic-Tac-Toe",
            "Whoever makes the most three-in-a-rows wins.",
            true,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, Game3Board, Game3AIPlayer>(
                    a, b, 'X', 'O', InputKind::PlayerSymbol, ' '
                    );
            }
        },

        {
            "Word Tic-Tac-Toe",
            "Click a cell, then enter a letter. Form a valid 3-letter word to win.",
            true,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, Game4Board, Game4AIPlayer>(
                    a, b, 'X', 'O', InputKind::ChosenLetter, ' '
                    );
            }
        },

        {
            "Pyramid Tic-Tac-Toe",
            "Play on the pyramid board. Get three in a row.",
            true,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, Game8Board, Game8AIPlayer>(
                    a, b, 'X', 'O', InputKind::PlayerSymbol, ' ',
                    [](int r, int c) {
                        return std::abs(c - 2) > r;
                    }
                    );
            }
        },

        {
            "Diamond Tic-Tac-Toe",
            "Make a line of 3 AND a line of 4 (in different directions) to win.",
            true,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, DiamondBoard, DiamondMinimaxPlayer>(
                    a, b, 'X', 'O', InputKind::PlayerSymbol, '.',
                    [](int r, int c) {
                        return !DiamondBoard::in_diamond(r, c);
                    }
                    );
            }
        },

        {
            "4x4 Tic-Tac-Toe",
            "Select one of your pieces, then click an adjacent empty cell. Get three in a row.",
            true,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, FourByFourBoard, FourByFourMinimaxPlayer>(
                    a, b, 'X', 'O', InputKind::MovePiece, ' '
                    );
            }
        },

    {
        "Misere Tic-Tac-Toe",
            "Whoever makes three in a row LOSES.",
            true,

            [](const PlayerConfig& a, const PlayerConfig& b) {

                return makeSession<char, MisereBoard, MisereMinimaxPlayer>(
                    a, b, 'X', 'O', InputKind::PlayerSymbol, ' '
                    );
            }
    }
};

return list;
}

} // namespace


// ==================================================================
//                         MAIN WINDOW
// ==================================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    gameBox(new QComboBox(this)),
    rulesLabel(new QLabel(this)),
    name1Edit(new QLineEdit(this)),
    name2Edit(new QLineEdit(this)),
    type1Box(new QComboBox(this)),
    type2Box(new QComboBox(this)),
    boardWidget(new GameBoardWidget(this)) {

    setWindowTitle("Board Games");

    // Add games
    for (const GameInfo& g : games()) {
        gameBox->addItem(g.title);
    }

    // Title
    auto* banner = new TitleBanner(this);

    auto* subtitle = new QLabel(
        "Pick a game, set up the players, and play.",
        this
        );

    subtitle->setObjectName("subtitle");
    subtitle->setAlignment(Qt::AlignCenter);

    // Field captions
    auto makeCaption = [this](const QString& text) {

        auto* label = new QLabel(text, this);

        label->setObjectName("fieldLabel");

        return label;
    };

    rulesLabel->setObjectName("rules");
    rulesLabel->setWordWrap(true);

    // New Game button
    auto* newGameButton = new QPushButton("New Game", this);

    newGameButton->setObjectName("primaryButton");
    newGameButton->setCursor(Qt::PointingHandCursor);

    // Player names: placeholders, not actual text
    name1Edit->setPlaceholderText("Player 1");
    name2Edit->setPlaceholderText("Player 2");

    // Game selection row
    auto* gameColumn = new QVBoxLayout;

    gameColumn->setSpacing(6);

    gameColumn->addWidget(makeCaption("GAME"));
    gameColumn->addWidget(gameBox);

    auto* gameRow = new QHBoxLayout;

    gameRow->setSpacing(16);

    gameRow->addLayout(gameColumn, 1);

    gameRow->addWidget(
        newGameButton,
        0,
        Qt::AlignBottom
        );

    // Player setup row
    auto makePlayerColumn = [&](
                                const QString& caption,
                                QLineEdit* nameEdit,
                                QComboBox* typeBox
                                ) {

        auto* inputs = new QHBoxLayout;

        inputs->setSpacing(8);

        inputs->addWidget(nameEdit, 1);
        inputs->addWidget(typeBox);

        auto* column = new QVBoxLayout;

        column->setSpacing(6);

        column->addWidget(makeCaption(caption));
        column->addLayout(inputs);

        return column;
    };

    auto* playersRow = new QHBoxLayout;

    playersRow->setSpacing(24);

    playersRow->addLayout(
        makePlayerColumn("PLAYER 1", name1Edit, type1Box),
        1
        );

    playersRow->addLayout(
        makePlayerColumn("PLAYER 2", name2Edit, type2Box),
        1
        );

    // Main setup card
    auto* card = new QFrame(this);

    card->setObjectName("card");

    auto* cardLayout = new QVBoxLayout(card);

    cardLayout->setContentsMargins(24, 16, 24, 16);
    cardLayout->setSpacing(12);

    cardLayout->addLayout(gameRow);
    cardLayout->addWidget(rulesLabel);
    cardLayout->addLayout(playersRow);

    // Exit button
    auto* exitButton = new QPushButton("Exit", this);

    exitButton->setObjectName("dangerButton");
    exitButton->setCursor(Qt::PointingHandCursor);

    connect(
        exitButton,
        &QPushButton::clicked,
        this,
        &QWidget::close
        );

    auto* bottomRow = new QHBoxLayout;

    bottomRow->addStretch(1);
    bottomRow->addWidget(exitButton);

    // Main page layout
    auto* central = new QWidget(this);

    auto* layout = new QVBoxLayout(central);

    layout->setContentsMargins(40, 12, 40, 16);
    layout->setSpacing(10);

    layout->addWidget(banner);
    layout->addWidget(subtitle);
    layout->addWidget(card);
    layout->addWidget(boardWidget, 1);
    layout->addLayout(bottomRow);

    setCentralWidget(central);

    // Connections
    connect(
        gameBox,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        &MainWindow::onGameChanged
        );

    connect(
        newGameButton,
        &QPushButton::clicked,
        this,
        &MainWindow::onNewGame
        );

    connect(
        boardWidget,
        &GameBoardWidget::gameFinished,
        this,
        &MainWindow::onGameFinished
        );

    onGameChanged();
    onNewGame();
}


// ==================================================================
//                         PLAYER TYPES
// ==================================================================

void MainWindow::fillPlayerTypes() {

    const GameInfo& g = games()[gameBox->currentIndex()];

    for (QComboBox* box : { type1Box, type2Box }) {

        box->clear();

        box->addItem(
            "Human",
            static_cast<int>(bgf::PlayerType::HUMAN)
            );

        box->addItem(
            "Random Computer",
            static_cast<int>(bgf::PlayerType::RANDOM)
            );

        if (g.hasAI) {

            box->addItem(
                "Smart AI",
                static_cast<int>(bgf::PlayerType::AI)
                );
        }
    }
}


// ==================================================================
//                         GAME CHANGED
// ==================================================================

void MainWindow::onGameChanged() {

    int index = gameBox->currentIndex();

    if (index < 0) return;

    rulesLabel->setText(games()[index].rules);

    fillPlayerTypes();
}


// ==================================================================
//                         NEW GAME
// ==================================================================

void MainWindow::onNewGame() {

    int index = gameBox->currentIndex();

    if (index < 0) return;

    auto makeConfig = [](
                          QLineEdit* nameEdit,
                          QComboBox* typeBox,
                          const QString& fallback
                          ) {

        QString name = nameEdit->text().trimmed();

        if (name.isEmpty()) {
            name = fallback;
        }

        return PlayerConfig{
            name.toStdString(),
            static_cast<bgf::PlayerType>(
                typeBox->currentData().toInt()
                )
        };
    };

    PlayerConfig p1 = makeConfig(
        name1Edit,
        type1Box,
        "Player 1"
        );

    PlayerConfig p2 = makeConfig(
        name2Edit,
        type2Box,
        "Player 2"
        );

    boardWidget->startGame(
        games()[index].create(p1, p2)
        );
}


// ==================================================================
//                         GAME FINISHED
// ==================================================================

void MainWindow::onGameFinished(const QString& message) {

    QMessageBox::information(
        this,
        "Game over",
        message
        );
}
