#pragma once
#include "GUI_GameDescriptor.h"
#include <memory>
#include <string>
#include <vector>

#include "SUS_Game.h"
#include "Misere_Game.h"
#include "FiveBoard.h"
#include "ObsBoard.h"
#include "InfinityBoard.h"
#include "game8.h"
#include "Diamond_Game.h"
#include "FourInARow_Game.h"
#include "WordBoard.h"
#include "NumBoard.h"
#include "FourBoard.h"

namespace gui {

class SusDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class MisereDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class FiveDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class ObsDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class InfinityDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class PyramidDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    std::vector<std::pair<int,int>> playableCells() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class DiamondDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    std::vector<std::pair<int,int>> playableCells() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class FourInARowDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class WordDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

class NumDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
    std::vector<int> availableNumbers(const bgf::Board<char>& board, char symbol) const override;
};

class FourDescriptor : public GameDescriptor {
public:
    std::string name() const override;
    std::string tagline() const override;
    std::string category() const override;
    std::string rulesText() const override;
    int rows() const override;
    int columns() const override;
    MoveMode moveMode() const override;
    std::array<char,2> symbols() const override;
    std::shared_ptr<bgf::Board<char>> makeBoard() const override;
    std::shared_ptr<bgf::Player<char>> makePlayer(
        const std::string& name, char symbol, bgf::PlayerType type) const override;
    std::string sideInfo(const bgf::Board<char>& board) const override;
};

} // namespace gui
