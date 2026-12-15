#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "GameSession.h"

#include <QMainWindow>
#include <QString>
#include <QWidget>
#include <memory>
#include <vector>

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QResizeEvent;

// ------------------------------------------------------------------
// GameBoardWidget: draws the board of ANY game through GameSession.
// It never knows which game it is showing.
// ------------------------------------------------------------------
class GameBoardWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameBoardWidget(QWidget* parent = nullptr);

    void startGame(std::unique_ptr<GameSession> newSession);
protected:
    void resizeEvent(QResizeEvent* event) override;
signals:
    void gameFinished(const QString& message);

private slots:
    void runComputerTurn();

private:
    void updateCellSizes();
    QString cellStyle(const QString& text, bool selected) const;
    int cellSize = 90;
    void clearBoard();
    void buildBoard();
    void refresh();
    void onCellClicked(int row, int col);
    bool askForValue(int& value);
    void scheduleNextTurn();

    std::unique_ptr<GameSession> session;
    QLabel* statusLabel;
    QGridLayout* gridLayout;
    std::vector<std::vector<QPushButton*>> cells;
    int selectedRow = -1;
    int selectedCol = -1;
};

// ------------------------------------------------------------------
// MainWindow: game picker + player setup + the board.
// ------------------------------------------------------------------
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onGameChanged();
    void onNewGame();
    void onGameFinished(const QString& message);

private:
    void fillPlayerTypes();

    QComboBox* gameBox;
    QLabel* rulesLabel;
    QLineEdit* name1Edit;
    QLineEdit* name2Edit;
    QComboBox* type1Box;
    QComboBox* type2Box;
    GameBoardWidget* boardWidget;
};

#endif // MAINWINDOW_H
