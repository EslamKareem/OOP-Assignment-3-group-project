#include "GUI_GameDescriptors.h"
#include <sstream>
namespace gui {
// SUS
std::string SusDescriptor::name() const { return "SUS"; }
std::string SusDescriptor::tagline() const { return "Score S-U-S lines"; }
std::string SusDescriptor::category() const { return "2 players"; }
std::string SusDescriptor::rulesText() const {
    return "Place S or U. Each S-U-S line scores a point. Highest score after 9 moves wins.";
}
int SusDescriptor::rows() const { return 3; }
int SusDescriptor::columns() const { return 3; }
MoveMode SusDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> SusDescriptor::symbols() const { return {'S', 'U'}; }
std::shared_ptr<bgf::Board<char>> SusDescriptor::makeBoard() const {
    return std::make_shared<SUSBoard>();
}
std::shared_ptr<bgf::Player<char>> SusDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<SUSMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string SusDescriptor::sideInfo(const bgf::Board<char>& board) const {
    const SUSBoard* sb = dynamic_cast<const SUSBoard*>(&board);
    if (!sb) return {};
    std::ostringstream os;
    os << "S: " << sb->get_score('S') << "  |  U: " << sb->get_score('U');
    return os.str();
}
// Misere
std::string MisereDescriptor::name() const { return "Misere"; }
std::string MisereDescriptor::tagline() const { return "Avoid three in a row"; }
std::string MisereDescriptor::category() const { return "2 players"; }
std::string MisereDescriptor::rulesText() const {
    return "Place X or O. Making three in a row loses you the game.";
}
int MisereDescriptor::rows() const { return 3; }
int MisereDescriptor::columns() const { return 3; }
MoveMode MisereDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> MisereDescriptor::symbols() const { return {'X', 'O'}; }
std::shared_ptr<bgf::Board<char>> MisereDescriptor::makeBoard() const {
    return std::make_shared<MisereBoard>();
}
std::shared_ptr<bgf::Player<char>> MisereDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    // TODO: no Smart AI exists for Misere yet — fall back to Random like the console UI.
    if (type == bgf::PlayerType::AI)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string MisereDescriptor::sideInfo(const bgf::Board<char>& board) const {
    return {};
}
// Five
std::string FiveDescriptor::name() const { return "5x5 Tic-Tac-Toe"; }
std::string FiveDescriptor::tagline() const { return "Most three-in-a-rows wins"; }
std::string FiveDescriptor::category() const { return "2 players"; }
std::string FiveDescriptor::rulesText() const {
    return "Most three-in-a-rows wins once the board is full.";
}
int FiveDescriptor::rows() const { return 5; }
int FiveDescriptor::columns() const { return 5; }
MoveMode FiveDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> FiveDescriptor::symbols() const { return {'X', 'O'}; }
std::shared_ptr<bgf::Board<char>> FiveDescriptor::makeBoard() const {
    return std::make_shared<FiveBoard>();
}
std::shared_ptr<bgf::Player<char>> FiveDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<FiveMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string FiveDescriptor::sideInfo(const bgf::Board<char>& board) const {
    const FiveBoard* fb = dynamic_cast<const FiveBoard*>(&board);
    if (!fb) return {};
    std::ostringstream os;
    os << "X: " << fb->count_sequences('X') << "  |  O: " << fb->count_sequences('O');
    return os.str();
}
// Obstacles
std::string ObsDescriptor::name() const { return "Obstacles Tic-Tac-Toe"; }
std::string ObsDescriptor::tagline() const { return "Connect 4 through appearing obstacles"; }
std::string ObsDescriptor::category() const { return "2 players"; }
std::string ObsDescriptor::rulesText() const {
    return "Connect 4. Two obstacles appear after every even move.";
}
int ObsDescriptor::rows() const { return 6; }
int ObsDescriptor::columns() const { return 6; }
MoveMode ObsDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> ObsDescriptor::symbols() const { return {'X', 'O'}; }
std::shared_ptr<bgf::Board<char>> ObsDescriptor::makeBoard() const {
    return std::make_shared<ObsBoard>();
}
std::shared_ptr<bgf::Player<char>> ObsDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<ObsMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string ObsDescriptor::sideInfo(const bgf::Board<char>& board) const {
    return {};
}
// Infinity
std::string InfinityDescriptor::name() const { return "Infinity Tic-Tac-Toe"; }
std::string InfinityDescriptor::tagline() const { return "Oldest marks vanish, connect 3"; }
std::string InfinityDescriptor::category() const { return "2 players"; }
std::string InfinityDescriptor::rulesText() const {
    return "Connect 3. Oldest marks vanish once 6 are active; no draws.";
}
int InfinityDescriptor::rows() const { return 3; }
int InfinityDescriptor::columns() const { return 3; }
MoveMode InfinityDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> InfinityDescriptor::symbols() const { return {'X', 'O'}; }
std::shared_ptr<bgf::Board<char>> InfinityDescriptor::makeBoard() const {
    return std::make_shared<InfinityBoard>();
}
std::shared_ptr<bgf::Player<char>> InfinityDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<InfinityMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string InfinityDescriptor::sideInfo(const bgf::Board<char>& board) const {
    return {};
}
// Pyramid
std::string PyramidDescriptor::name() const { return "Pyramid Tic-Tac-Toe"; }
std::string PyramidDescriptor::tagline() const { return "Three-in-a-row on a pyramid"; }
std::string PyramidDescriptor::category() const { return "2 players"; }
std::string PyramidDescriptor::rulesText() const {
    return "Connect 3 on the pyramid-shaped board.";
}
int PyramidDescriptor::rows() const { return 3; }
int PyramidDescriptor::columns() const { return 5; }
std::vector<std::pair<int,int>> PyramidDescriptor::playableCells() const {
    std::vector<std::pair<int,int>> cells;
    for (int r = 0; r < 3; ++r)
        for (int c = 2 - r; c <= 2 + r; ++c)
            cells.push_back({r, c});
    return cells;
}
MoveMode PyramidDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> PyramidDescriptor::symbols() const { return {'X', 'O'}; }
std::shared_ptr<bgf::Board<char>> PyramidDescriptor::makeBoard() const {
    return std::make_shared<game8::PyramidBoard>();
}
std::shared_ptr<bgf::Player<char>> PyramidDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<game8::PyramidAIPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string PyramidDescriptor::sideInfo(const bgf::Board<char>& board) const {
    return {};
}
// Diamond
std::string DiamondDescriptor::name() const { return "Diamond Tic-Tac-Toe"; }
std::string DiamondDescriptor::tagline() const { return "A 3-line and a 4-line at once"; }
std::string DiamondDescriptor::category() const { return "2 players"; }
std::string DiamondDescriptor::rulesText() const {
    return "Complete a line of 3 and a line of 4 sharing one cell.";
}
int DiamondDescriptor::rows() const { return 5; }
int DiamondDescriptor::columns() const { return 5; }
std::vector<std::pair<int,int>> DiamondDescriptor::playableCells() const {
    std::vector<std::pair<int,int>> cells;
    cells.push_back({0, 2});
    for (int c = 1; c <= 3; ++c) { cells.push_back({1, c}); cells.push_back({3, c}); }
    for (int c = 0; c <= 4; ++c) cells.push_back({2, c});
    cells.push_back({4, 2});
    return cells;
}
MoveMode DiamondDescriptor::moveMode() const { return MoveMode::SingleCell; }
std::array<char,2> DiamondDescriptor::symbols() const { return {'X', 'O'}; }
std::shared_ptr<bgf::Board<char>> DiamondDescriptor::makeBoard() const {
    return std::make_shared<DiamondBoard>();
}
std::shared_ptr<bgf::Player<char>> DiamondDescriptor::makePlayer(
    const std::string& name, char symbol, bgf::PlayerType type) const {
    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    // TODO: no Smart AI exists for Diamond yet — fall back to Random like the console UI.
    if (type == bgf::PlayerType::AI)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}
std::string DiamondDescriptor::sideInfo(const bgf::Board<char>& board) const {
    return {};
}
} // namespace gui
