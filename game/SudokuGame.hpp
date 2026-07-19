#pragma once

#include <set>
#include <vector>
#include <string>
#include <memory>
#include <random>

#include <Common/Elements/Documents.hpp>

namespace M4::UI::Demo
{
    enum class Difficulty 
    { 
        EASY, 
        MEDIUM, 
        HARD, 
        EXPERT 
    };

    class SudokuGame
    {
    public:

        SudokuGame();

        void newGame(Difficulty diff);
        void startGame(Difficulty diff);
        void selectCell(int r, int c);
        void enterNumber(int n);
        void togglePencil();
        void eraseCell();
        void closeNumpad() { numpadOpen = false; }
        void giveHint();
        void solveAuto();
        bool solveStep(std::vector<std::pair<int, int>>& flashes);
        void clearUserGrid();
        void undo();
        void checkWin();

        // Full document sync — call on new game / initial load
        void syncDocument(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);

        // Targeted sync — call directly after each interaction
        void syncAllCell(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);
        void syncCellAt(std::shared_ptr<M4::UI::Parser::DOM::Document> doc, int r, int c);
        void syncCellAt(std::shared_ptr<M4::UI::Parser::DOM::Document> doc, std::shared_ptr<M4::UI::Parser::DOM::Element> board, int r, int c);
        void syncAllCellClasses(std::shared_ptr<M4::UI::Parser::DOM::Document> doc, bool showSelected = true);
        void syncAllCellClasses(std::shared_ptr<M4::UI::Parser::DOM::Document> doc, std::shared_ptr<M4::UI::Parser::DOM::Element> board, bool showSelected = true);
        void syncNumpadState(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);
        void syncWinState(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);
        void syncMetaState(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);
        void syncExhaustedState(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);
        void syncStartState(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);

        void toggleWinOverlay() { winOverlayHidden = !winOverlayHidden; }

        void renderHtml();

        bool isPencilMode() const { return pencilMode; }
        bool isWon() const { return gameWon; }
        bool isStarted() const { return gameStarted; }
        Difficulty getDifficulty() const { return m_difficulty; }
        int getSelectedRow() const { return selected_r; }
        int getSelectedCol() const { return selected_c; }

        void setDifficulty(Difficulty diff);
        void resetToStart();
        void updateTimerDisplay(std::shared_ptr<M4::UI::Parser::DOM::Document> doc);

        bool isSolving = false;

    private:

        std::mt19937 m_rng;

        bool winOverlayHidden = false;
        bool numpadOpen = false;
        bool gameStarted = false;

        int solution[9][9];
        int userGrid[9][9];
        bool prefilled[9][9];
        std::set<int> pencil[9][9];

        int selected_r = -1;
        int selected_c = -1;

        bool pencilMode = false;
        bool cheated = false;
        int mistakes = 0;
        int hintsLeft = 3;
        bool gameWon = false;
        Difficulty m_difficulty = Difficulty::EASY;

        std::chrono::steady_clock::time_point startTime;
        std::string formattedTime;

        struct Move 
        { 
            int r, c, prev; 
            std::set<int> prevPencil; 
        };

        std::vector<Move> history;

        bool isValid(int board[9][9], int r, int c, int num) const;
        bool solveBoard(int board[9][9]);
        int countSolutions(int board[9][9], int limit = 2) const;
        void generatePuzzle(Difficulty diff);
        std::string formatTime(double seconds) const;

        void setTextContent(std::shared_ptr<M4::UI::Parser::DOM::Document> doc, std::shared_ptr<M4::UI::Parser::DOM::Element> el, const std::string& val);
    };
}