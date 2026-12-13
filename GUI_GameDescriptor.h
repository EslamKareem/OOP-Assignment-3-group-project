#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace gui {

enum class MoveMode {
    SingleCell,
    ColumnClick,
    Slide,
    LetterPick,
    NumberPick
};

class GameDescriptor {
public:
    virtual ~GameDescriptor() = default;

    virtual std::string name() const = 0;
    virtual std::string tagline() const = 0;
    virtual std::string category() const = 0;
    virtual std::string rulesText() const = 0;

    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual std::vector<std::pair<int,int>> playableCells() const {
        return {};
    }

    virtual MoveMode moveMode() const = 0;

    virtual std::array<char,2> symbols() const = 0;

    virtual std::shared_ptr<bgf::Board<char>> makeBoard() const = 0;
    virtual std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name,
        char symbol,
        bgf::PlayerType type) const = 0;

    virtual std::string sideInfo(const bgf::Board<char>& board) const {
        return {};
    }

    virtual std::vector<int> availableNumbers(const bgf::Board<char>& board, char symbol) const {
        return {};
    }
};

} // namespace gui
