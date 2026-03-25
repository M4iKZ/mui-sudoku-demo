
#include <random>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <algorithm>

#include <IUI.hpp>

#include <Common/Elements.hpp>
#include <Common/Documents.hpp>

#include "ui/SudokuUI.hpp"

#include "SudokuGame.hpp"

namespace mUI::Demo
{
    SudokuGame::SudokuGame()
    {        
        newGame(Difficulty::EASY);
    }

    bool SudokuGame::isValid(int board[9][9], int r, int c, int num) const
    {
        for (int i = 0; i < 9; i++) 
        {
            if (board[r][i] == num) return false;
            if (board[i][c] == num) return false;
        }

        int br = r - r % 3, bc = c - c % 3;
        for (int dr = 0; dr < 3; dr++) for (int dc = 0; dc < 3; dc++) if (board[br+dr][bc+dc] == num) return false;

        return true;
    }

    bool SudokuGame::solveBoard(int board[9][9])
    {
        for (int r = 0; r < 9; r++) 
        {
            for (int c = 0; c < 9; c++) 
            {
                if (board[r][c] != 0) continue;
                
                std::vector<int> digits = {1, 2, 3, 4, 5, 6, 7, 8, 9};
                std::random_device rd;
                std::mt19937 g(rd());

                std::shuffle(digits.begin(), digits.end(), g);
                
                for (int n : digits) 
                {
                    if (!isValid(board, r, c, n)) continue;

                    board[r][c] = n;

                    if (solveBoard(board)) return true;

                    board[r][c] = 0;
                }

                return false;
            }
        }

        return true;
    }

    int SudokuGame::countSolutions(int board[9][9], int limit) const
    {
        int count = 0;
        
        auto bt = [&](auto& self) -> void 
        {
            if (count >= limit) return;

            for (int r = 0; r < 9; r++) 
            {
                for (int c = 0; c < 9; c++) 
                {
                    if (board[r][c] != 0) continue;

                    for (int n = 1; n <= 9; n++) 
                    {
                        if (!isValid(board, r, c, n)) continue;

                        board[r][c] = n;
                        self(self);
                        board[r][c] = 0;
                    }

                    return;
                }
            }

            count++;
        };
        
        bt(bt);

        return count;
    }

    void SudokuGame::generatePuzzle(Difficulty diff)
    {
        // 1. Solve an empty board
        int full[9][9] = {0};
        solveBoard(full);
        
        for (int r=0; r<9; ++r) for (int c=0; c<9; ++c) solution[r][c] = full[r][c];
                
        // 2. Remove cells
        int target = 36;
        if (diff == Difficulty::MEDIUM) target = 46;
        else if (diff == Difficulty::HARD) target = 52;
        else if (diff == Difficulty::EXPERT) target = 58;
        
        std::vector<std::pair<int,int>> cells;
        for (int i=0; i<81; ++i) cells.push_back({i/9, i%9});
        
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(cells.begin(), cells.end(), g);
        
        int board[9][9];
        for (int r=0; r<9; ++r) for (int c=0; c<9; ++c) board[r][c] = full[r][c];
                
        int removed = 0;
        for (const auto& cell : cells) 
        {
            if (removed >= target) break;

            int r = cell.first;
            int c = cell.second;
            
            int backup = board[r][c];
            board[r][c] = 0;
            
            int copy[9][9];
            for (int i=0; i<9; ++i) for (int j=0; j<9; ++j) copy[i][j] = board[i][j];
            
            if (countSolutions(copy) != 1) 
            {
                board[r][c] = backup;
            } 
            else 
            {
                removed++;
            }
        }
        
        // 3. Setup initial state
        for (int r=0; r<9; ++r) 
        {
            for (int c=0; c<9; ++c)
             {
                userGrid[r][c] = board[r][c];
                prefilled[r][c] = (board[r][c] != 0);
            }
        }
    }

    void SudokuGame::newGame(Difficulty diff)
    {
        m_difficulty = diff;
        gameWon = false;
        cheated = false;
        mistakes = 0;
        hintsLeft = 3;
        history.clear();
        selected_r = -1;
        selected_c = -1;
        numpadOpen = false;
        winOverlayHidden = false;
        pencilMode = false;
        
        for (int r=0; r<9; ++r) 
        {
            for (int c=0; c<9; ++c) 
            {
                pencil[r][c].clear();
            }
        }
        
        generatePuzzle(m_difficulty);
    }
    
    void SudokuGame::selectCell(int r, int c)
    {
        selected_r = r;
        selected_c = c;
        
        if (!prefilled[r][c] && !gameWon)
        {
            numpadOpen = true;
        }
    }
    
    void SudokuGame::enterNumber(int n)
    {
        numpadOpen = false;

        if (gameWon || selected_r == -1) return;

        if (prefilled[selected_r][selected_c]) return;
        
        if (pencilMode) 
        {
            if (pencil[selected_r][selected_c].count(n)) pencil[selected_r][selected_c].erase(n);
            else pencil[selected_r][selected_c].insert(n);

            return;
        }
        
        history.push_back({selected_r, selected_c, userGrid[selected_r][selected_c], pencil[selected_r][selected_c]});
        
        pencil[selected_r][selected_c].clear();
        
        int br = selected_r - selected_r%3;
        int bc = selected_c - selected_c%3;
        for (int i=0; i<9; ++i) 
        {
            pencil[selected_r][i].erase(n);
            pencil[i][selected_c].erase(n);
        }

        for (int dr=0; dr<3; ++dr) for (int dc=0; dc<3; ++dc) pencil[br+dr][bc+dc].erase(n);
                
        userGrid[selected_r][selected_c] = n;
        
        if (n != solution[selected_r][selected_c]) 
        {
            mistakes++;
        }
        
        checkWin();
    }
    
    void SudokuGame::togglePencil()
    {
        pencilMode = !pencilMode;
    }
    
    void SudokuGame::eraseCell()
    {
        numpadOpen = false;

        if (gameWon || selected_r == -1) return;

        if (prefilled[selected_r][selected_c]) return;

        history.push_back({selected_r, selected_c, userGrid[selected_r][selected_c], pencil[selected_r][selected_c]});
        userGrid[selected_r][selected_c] = 0;
        pencil[selected_r][selected_c].clear();
    }
    
    void SudokuGame::giveHint()
    {
        if (hintsLeft <= 0 || gameWon) return;
        
        std::vector<std::pair<int,int>> empties;
        for (int r=0; r<9; ++r) 
        {
            for (int c=0; c<9; ++c) 
            {
                if (!prefilled[r][c] && userGrid[r][c] != solution[r][c]) 
                {
                    empties.push_back({r,c});
                }
            }
        }
        
        if (empties.empty()) return;
        
        std::random_device rd;
        std::mt19937 g(rd());
        std::uniform_int_distribution<size_t> dist(0, empties.size() - 1);
        int idx = dist(g);
        
        int r = empties[idx].first;
        int c = empties[idx].second;
        
        history.push_back({r, c, userGrid[r][c], pencil[r][c]});
        userGrid[r][c] = solution[r][c];
        pencil[r][c].clear();
        hintsLeft--;
        selected_r = r;
        selected_c = c;
        
        checkWin();
    }
    
    void SudokuGame::solveAuto()
    {
        if (gameWon) return;

        cheated = true;

        clearUserGrid();

        for (int r = 0; r < 9; ++r)
        {
            for (int c = 0; c < 9; ++c)
            {
                if (!prefilled[r][c])
                {
                    userGrid[r][c] = solution[r][c];
                    pencil[r][c].clear();
                }
            }
        }

        checkWin();
    }

    void SudokuGame::clearUserGrid()
    {
        for (int r = 0; r < 9; ++r)
        {
            for (int c = 0; c < 9; ++c)
            {
                if (!prefilled[r][c])
                {
                    userGrid[r][c] = 0;
                    pencil[r][c].clear();
                }
            }
        }

        gameWon = false;
        
        mistakes = 0;
    }

    bool SudokuGame::solveStep(std::vector<std::pair<int, int>>& flashes)
    {
        cheated = true;

        if (gameWon) 
        {
            selected_r = -1;
            selected_c = -1;
            return false;
        }

        std::vector<std::pair<int, int>> emptyCells;
        for (int r = 0; r < 9; ++r)
        {
            for (int c = 0; c < 9; ++c)
            {
                if (!prefilled[r][c] && userGrid[r][c] == 0)
                {
                    emptyCells.push_back({r, c});
                }
            }
        }

        if (emptyCells.empty()) 
        {
            selected_r = -1;
            selected_c = -1;
            return false;
        }

        for (int i = 0; i < 4; ++i)
        {
            flashes.push_back(emptyCells[rand() % emptyCells.size()]);
        }

        // Pick one to fill
        int idx = rand() % emptyCells.size();
        int r = emptyCells[idx].first;
        int c = emptyCells[idx].second;

        selected_r = r;
        selected_c = c;
        userGrid[r][c] = solution[r][c];
        pencil[r][c].clear();

        return true;
    }
    
    void SudokuGame::undo()
    {
        if (history.empty()) return;

        const auto& move = history.back();
        userGrid[move.r][move.c] = move.prev;
        pencil[move.r][move.c] = move.prevPencil;

        selected_r = move.r;
        selected_c = move.c;

        history.pop_back();
    }
    
    void SudokuGame::checkWin()
    {
        for (int r=0; r<9; ++r) for (int c=0; c<9; ++c) if (userGrid[r][c] != solution[r][c]) return;

        gameWon = true;
    }

    void SudokuGame::syncDocument(std::shared_ptr<mUI::Parser::DOM::Document> doc)
    {
        if (!doc) return;

        // Ensure Grid Infrastructure
        auto board = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));
        if (board && board->children.empty())
        {
            for (int r = 0; r < 9; ++r)
            {
                for (int c = 0; c < 9; ++c)
                {
                    auto cell = doc->createElement("div");
                    
                    std::string cls = "cell cell-" + std::to_string(r) + "-" + std::to_string(c);
                    
                    if (c == 2 || c == 5) cls += " b-r";
                    if (r == 2 || r == 5) cls += " b-b";
                    
                    cell->setClassName(cls);
                    board->appendChild(cell);
                }
            }
        }

        auto diffBtns = doc->querySelectorAll(".diff-btn");
        for (auto& btn : diffBtns)
        {
            btn->removeClass("active");
            
            if ((m_difficulty == Difficulty::EASY && btn->hasClass("diff-easy"))     ||
                (m_difficulty == Difficulty::MEDIUM && btn->hasClass("diff-medium")) ||
                (m_difficulty == Difficulty::HARD && btn->hasClass("diff-hard"))     ||
                (m_difficulty == Difficulty::EXPERT && btn->hasClass("diff-expert")))
            {
                btn->addClass("active");
            }
        }

        // 1. Sync All Targeted States
        syncMetaState(doc);
        syncNumpadState(doc);
        syncWinState(doc);
        syncExhaustedState(doc);
        
        // 2. Sync Full Board
        syncAllCell(doc);
        syncAllCellClasses(doc, true);
    }

    void SudokuGame::renderHtml()
    {
        auto orchestrator = mUI::artist ? mUI::artist->getOrchestrator() : nullptr;
        if (!orchestrator) 
        {
            std::cout << "Orchestrator not found" << std::endl;
            return;
        }

		auto doc = orchestrator->prepareDocument(sudokuHTML, "", [this](std::shared_ptr<mUI::Parser::DOM::Document> document) 
        {
            auto npGrid = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(document->querySelector(".numpad-grid"));
            if (npGrid && npGrid->children.empty())
            {
                for (int i = 1; i <= 9; ++i)
                {
                    auto btn = document->createElement("button");

                    btn->setClassName("num-btn np-btn");
                    btn->appendChild(document->createTextNode(std::to_string(i)));
                    
                    npGrid->appendChild(btn);
                }
            }

            syncDocument(document);
        });
    }

    // ── Targeted sync helpers ──────────────────────────────────────────────────

    void SudokuGame::syncAllCell(std::shared_ptr<mUI::Parser::DOM::Document> doc)
    {
        for (int r = 0; r < 9; ++r) for (int c = 0; c < 9; ++c) syncCellAt(doc, r, c);
    }

    void SudokuGame::syncCellAt(std::shared_ptr<mUI::Parser::DOM::Document> doc, int r, int c)
    {
        if (!doc) return;

        auto board = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));
        if (!board || (int)board->children.size() < 81) return;

        auto cellEl = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(board->children[r * 9 + c]);
        if (!cellEl) return;

        int val = userGrid[r][c];

        if (prefilled[r][c]) cellEl->addClass("prefilled");
        else cellEl->removeClass("prefilled");

        if (val != 0 && !prefilled[r][c]) cellEl->addClass("user-entry");
        else cellEl->removeClass("user-entry");

        if (!prefilled[r][c] && val != 0 && val != solution[r][c]) cellEl->addClass("error");
        else cellEl->removeClass("error");

        // Build expected child
        std::string tag, cls, textVal;
        if (prefilled[r][c]) 
        { 
            tag = "span"; 
            cls = "prefill-val"; 
            textVal = std::to_string(val); 
        }
        else if (val != 0)   
        { 
            tag = "span"; 
            cls = "user-val";    
            textVal = std::to_string(val); 
        }
        else if (!pencil[r][c].empty())
        {
            tag = "span"; cls = "pencil-marks";
            textVal += "(";
            for (int n = 1; n <= 9; ++n) if (pencil[r][c].count(n)) textVal += std::to_string(n);
            textVal += ")";
        }

        auto firstChild = cellEl->children.empty() ? nullptr : std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(cellEl->children[0]);

        if (!tag.empty())
        {
            if (!firstChild || firstChild->tagName != tag)
            {
                while (!cellEl->children.empty()) cellEl->removeChild(cellEl->children.back());
                auto span = doc->createElement(tag);
                span->setClassName(cls);
                span->appendChild(doc->createTextNode(textVal));
                cellEl->appendChild(span);
            }
            else
            {
                if (firstChild->getClassName() != cls) firstChild->setClassName(cls);

                auto txt = std::dynamic_pointer_cast<mUI::Parser::DOM::Text>(firstChild->children.empty() ? nullptr : firstChild->children[0]);
                if (txt && txt->data != textVal) txt->setNodeValue(textVal);
            }
        }
        else if (firstChild)
        {
            while (!cellEl->children.empty()) cellEl->removeChild(cellEl->children.back());
        }
    }

    void SudokuGame::syncAllCellClasses(std::shared_ptr<mUI::Parser::DOM::Document> doc, bool showSelected)
    {
        if (!doc) return;

        auto board = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));
        if (!board || (int)board->children.size() < 81) return;

        int selVal = (selected_r != -1 && selected_c != -1) ? userGrid[selected_r][selected_c] : 0;

        for (int i = 0; i < 81; ++i)
        {
            int r = i / 9, c = i % 9;

            auto cellEl = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(board->children[i]);

            if (!cellEl) continue;

            if (showSelected && selected_r == r && selected_c == c) cellEl->addClass("selected");
            else cellEl->removeClass("selected");

            int val = userGrid[r][c];

            if (selVal != 0 && val != 0 && val == selVal) cellEl->addClass("same-num");
            else cellEl->removeClass("same-num");
        }
    }

    void SudokuGame::syncNumpadState(std::shared_ptr<mUI::Parser::DOM::Document> doc)
    {
        if (!doc) return;

        if (auto el = doc->getElementById("numpad-overlay"))
        {
            if (numpadOpen && !gameWon) el->removeClass("display-none");
            else el->addClass("display-none");
        }
    }

    void SudokuGame::syncWinState(std::shared_ptr<mUI::Parser::DOM::Document> doc)
    {
        if (!doc) return;

        auto setTextContent = [&](std::shared_ptr<mUI::Parser::DOM::Element> el, const std::string& val)
        {
            if (!el) return;

            if (el->children.empty()) 
            { 
                el->appendChild(doc->createTextNode(val)); 
                return; 
            }

            auto txt = std::dynamic_pointer_cast<mUI::Parser::DOM::Text>(el->children[0]);
            if (txt) 
            { 
                if (txt->data != val) txt->setNodeValue(val); 
            }
            else 
            { 
                while (!el->children.empty()) el->removeChild(el->children.back()); 
                el->appendChild(doc->createTextNode(val)); 
            }
        };

        if (auto el = doc->getElementById("win-overlay"))
        {
            if (gameWon && !winOverlayHidden) el->removeClass("display-none");
            else el->addClass("display-none");
        }

        if (auto el = doc->getElementById("hide-win-overlay"))
        {
            if (gameWon) el->removeClass("display-none");
            else el->addClass("display-none");

            setTextContent(el, winOverlayHidden ? "🙈" : "👁️");
        }

        std::string mistakeText = cheated ? "cheated" : std::to_string(mistakes);
        setTextContent(doc->getElementById("mistakes-final-count"), mistakeText);
    }

    void SudokuGame::syncMetaState(std::shared_ptr<mUI::Parser::DOM::Document> doc)
    {
        if (!doc) return;

        auto setTextContent = [&](std::shared_ptr<mUI::Parser::DOM::Element> el, const std::string& val)
        {
            if (!el) return;

            if (el->children.empty()) 
            { 
                el->appendChild(doc->createTextNode(val));  
                return; 
            }

            auto txt = std::dynamic_pointer_cast<mUI::Parser::DOM::Text>(el->children[0]);
            if (txt) 
            { 
                if (txt->data != val) txt->setNodeValue(val); 
            }
            else 
            { 
                while (!el->children.empty()) el->removeChild(el->children.back()); 
                el->appendChild(doc->createTextNode(val)); 
            }
        };

        std::string mistakeText = cheated ? "cheated" : std::to_string(mistakes);
        setTextContent(doc->getElementById("mistakes-count"), mistakeText);
        setTextContent(doc->getElementById("hint-btn"), "💡 Hint (" + std::to_string(hintsLeft) + ")");

        if (auto el = doc->getElementById("pencil-btn"))
        {
            if (pencilMode) el->addClass("pencil-active");
            else el->removeClass("pencil-active");
        }
    }

    void SudokuGame::syncExhaustedState(std::shared_ptr<mUI::Parser::DOM::Document> doc)
    {
        if (!doc) return;

        int counts[10] = { 0 };
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                if (userGrid[r][c] != 0 && userGrid[r][c] == solution[r][c])
                    counts[userGrid[r][c]]++;

        auto numBtns = doc->querySelectorAll(".num-btn");

        int i = 1;
        for (auto& btn : numBtns)
        {
            if (counts[i] >= 9) btn->addClass("exhausted");
            else btn->removeClass("exhausted");

            if (++i > 9) break;
        }
    }

    void SudokuGame::updateTextNode(std::shared_ptr<mUI::Parser::DOM::Document> doc, std::shared_ptr<mUI::Parser::DOM::Element> el, const std::string& val)
    {
        if (!el) return;

        if (el->children.empty())
        {
            el->appendChild(doc->createTextNode(val));
        }
        else
        {
            auto txt = std::dynamic_pointer_cast<mUI::Parser::DOM::Text>(el->children[0]);
            if (txt)
            {
                if (txt->data != val) txt->setNodeValue(val);
            }
            else
            {
                while (!el->children.empty()) el->removeChild(el->children.back());
                el->appendChild(doc->createTextNode(val));
            }
        }
    }
}