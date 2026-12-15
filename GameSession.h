#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <functional>
#include <memory>
#include <string>
#include <utility>

enum class InputKind {
    PlayerSymbol,
    ChosenLetter,
    ChosenNumber,
    MovePiece
};

inline std::string toCellText(char c) {
    return std::string(1, c);
}

inline std::string toCellText(int v) {
    return std::to_string(v);
}

class GameSession {
public:
    virtual ~GameSession() = default;

    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual std::string cellText(int row, int col) const = 0;
    virtual bool isBlocked(int row, int col) const = 0;
    virtual InputKind inputKind() const = 0;
    virtual std::string currentPlayerName() const = 0;
    virtual std::string currentPlayerSymbol() const = 0;
    virtual bool currentPlayerIsHuman() const = 0;
    virtual bool play(int row, int col, int value, int fromRow, int fromCol) = 0;
    virtual bool playComputerTurn() = 0;
    virtual bool isFinished() const = 0;
    virtual std::string statusMessage() const = 0;
};

template <typename T>
class EngineSession : public GameSession {
private:
    bgf::GameEngine<T> engine;
    InputKind kind;
    T blank;
    std::function<bool(int, int)> blocked;

public:
    EngineSession(std::shared_ptr<bgf::Board<T>> board,
                  std::array<std::shared_ptr<bgf::Player<T>>, 2> players,
                  InputKind kind,
                  T blank,
                  std::function<bool(int, int)> blocked = nullptr)
        : engine(board, players), kind(kind), blank(blank), blocked(std::move(blocked)) {
    }

    int rows() const override {
        return engine.get_board().get_rows();
    }

    int columns() const override {
        return engine.get_board().get_columns();
    }

    bool isBlocked(int row, int col) const override {
        return blocked && blocked(row, col);
    }

    std::string cellText(int row, int col) const override {
        if (isBlocked(row, col)) return "";
        T value = engine.get_board().get_display_matrix()[row][col];
        if (value == blank) return "";
        return toCellText(value);
    }

    InputKind inputKind() const override {
        return kind;
    }

    std::string currentPlayerName() const override {
        return engine.get_current_player().get_name();
    }

    std::string currentPlayerSymbol() const override {
        return toCellText(engine.get_current_player().get_symbol());
    }

    bool currentPlayerIsHuman() const override {
        return engine.get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    bool play(int row, int col, int value, int fromRow, int fromCol) override {
        T own = engine.get_current_player().get_symbol();
        if (kind == InputKind::MovePiece) {
            return engine.submit_move(bgf::Move<T>(row, col, own, fromRow, fromCol));
        }
        T symbol = (kind == InputKind::PlayerSymbol) ? own : static_cast<T>(value);
        return engine.submit_move(bgf::Move<T>(row, col, symbol));
    }

    bool playComputerTurn() override {
        return engine.step_ai();
    }

    bool isFinished() const override {
        return engine.get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    std::string statusMessage() const override {
        return engine.get_status_message();
    }
};