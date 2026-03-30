
#include <regex>
#include <iostream>

#include <Logger.hpp>

#include <IInputs.hpp>
#include <IEvents.hpp>

#include <IWindowManager.hpp>

#include <ILayoutOrchestrator.hpp>

#include "ui/Fonts/DMMono.hpp"
#include "ui/Fonts/PlayFairDisplay.hpp"

#include "SudokuApp.hpp"

namespace mUI::Demo
{
    SudokuApp::SudokuApp() {}

    SudokuApp::~SudokuApp()
    {
        m_isSolving = false;

        if (m_solveThread && m_solveThread->joinable()) m_solveThread->join();

        if (m_keyCallbackId != 0 && mUI::Events::events) mUI::Events::events->UnregisterCallback(m_keyCallbackId);
       
        mUI::shutdownUI();
    }

    bool SudokuApp::initialize()
    {
        // 1. Initialize mUI artist and window
        mUI::UIConfig config;
        config.windowConfig.title  = L"mUI Sudoku Demo";
        config.windowConfig.width  = 650;
        config.windowConfig.height = 950;

        config.windowConfig.style = mUI::WindowStyle::BORDERED | mUI::WindowStyle::MINIMIZABLE;

        if (!mUI::initializeUI(config))
        {
            PulseERROR("SudokuApp") << "Failed to initialize mUI"; 
            return false;
        }

        // 2. Register fonts
        auto canvas = mUI::artist->getCanvas();
        if (canvas)
        {
            // Register DM Mono
            for (uint32_t i = 0; i < mUI::Fonts::DMMono::FontCount; ++i)
            {
                const auto& f = mUI::Fonts::DMMono::AllFonts[i];
                canvas->addFontFromMemory(mUI::Fonts::DMMono::FamilyName, f.data, f.size);
            }

            // Register Playfair Display
            for (uint32_t i = 0; i < mUI::Fonts::PlayFairDisplay::FontCount; ++i)
            {
                const auto& f = mUI::Fonts::PlayFairDisplay::AllFonts[i];
                canvas->addFontFromMemory(mUI::Fonts::PlayFairDisplay::FamilyName, f.data, f.size);
            }
        }

        // 3. Register key event callback
        mUI::Events::eventConfiguration keyCfg;
        keyCfg.type = mUI::Events::eventType::SIGNAL_KEY_DOWN;
        keyCfg.callback = [this](const mUI::Events::eventData& event) 
        { 
            onKeyEvent(event); 
        };
        
        if (mUI::Events::events) m_keyCallbackId = mUI::Events::events->RegisterCallback(keyCfg);

        // Get layout orchestrator
        m_orchestrator = mUI::artist->getOrchestrator();

        if (!m_orchestrator) return false;

        // 4. Register callbacks
        m_orchestrator->onButtonClick([this](const std::string& cssClasses, const std::string& text) 
        {
            auto doc = m_orchestrator->getDocument();

            // ── Cell selection ──────────────────────────────────────────────
            if (cssClasses.find("cell-") != std::string::npos) 
            {
                std::regex re("cell-(\\d)-(\\d)");
                std::smatch match;
                if (std::regex_search(cssClasses, match, re)) 
                {
                    std::lock_guard<std::mutex> lock(m_gameMutex);

                    int r = std::stoi(match[1]);
                    int c = std::stoi(match[2]);

                    m_game.selectCell(r, c);

                    if (doc)
                    {
                        m_game.syncAllCellClasses(doc);
                        m_game.syncNumpadState(doc);
                    }
                }
            }

            // ── Numpad number entry ──────────────────────────────────────────
            else if (cssClasses.find("num-btn") != std::string::npos && cssClasses.find("exhausted") == std::string::npos) 
            {
                try { onEnterNumber(std::stoi(text)); } catch (...) {}
            }

            // ── Difficulty buttons ──────────────────────────────────────────
            else if (cssClasses.find("diff-easy")   != std::string::npos ||
                     cssClasses.find("diff-medium") != std::string::npos ||
                     cssClasses.find("diff-hard")   != std::string::npos ||
                     cssClasses.find("diff-expert") != std::string::npos)
            {
                m_isSolving = false;
                Difficulty diff = Difficulty::EASY;
                if      (cssClasses.find("diff-medium") != std::string::npos) diff = Difficulty::MEDIUM;
                else if (cssClasses.find("diff-hard")   != std::string::npos) diff = Difficulty::HARD;
                else if (cssClasses.find("diff-expert") != std::string::npos) diff = Difficulty::EXPERT;
                {
                    std::lock_guard<std::mutex> lock(m_gameMutex);
                    m_game.newGame(diff);
                }

                updatePage();
            }

            // ── Action buttons ──────────────────────────────────────────────
            else if (cssClasses.find("btn-undo") != std::string::npos) 
            { 
                std::lock_guard<std::mutex> lock(m_gameMutex);
                m_game.undo();

                if (doc) m_game.syncDocument(doc);
            }
            else if (cssClasses.find("btn-pencil") != std::string::npos) 
            { 
                std::lock_guard<std::mutex> lock(m_gameMutex);
                m_game.togglePencil();

                if (doc) m_game.syncMetaState(doc);
            }
            else if (cssClasses.find("btn-hint") != std::string::npos) 
            { 
                std::lock_guard<std::mutex> lock(m_gameMutex);
                m_game.giveHint();

                if (doc) m_game.syncDocument(doc);
            }
            else if (cssClasses.find("btn-erase") != std::string::npos) 
            { 
                std::lock_guard<std::mutex> lock(m_gameMutex);
                m_game.eraseCell();

                if (doc) m_game.syncDocument(doc);
            }
            else if (cssClasses.find("btn-close") != std::string::npos) 
            { 
                std::lock_guard<std::mutex> lock(m_gameMutex);
                m_game.closeNumpad();

                if (doc) m_game.syncNumpadState(doc);
            }
            else if (cssClasses.find("hide-btn") != std::string::npos) 
            { 
                std::lock_guard<std::mutex> lock(m_gameMutex); 
                m_game.toggleWinOverlay(); 

                if (doc) m_game.syncWinState(doc);
            }
            else if (cssClasses.find("btn-new") != std::string::npos) 
            { 
                m_isSolving = false;
                
                if (m_solveThread && m_solveThread->joinable()) m_solveThread->join();
                {
                    std::lock_guard<std::mutex> lock(m_gameMutex); 
                    m_game.newGame(m_game.getDifficulty()); 
                }

                updatePage();
            }
        });
        
        // 5. Update
        m_orchestrator->onUpdate([this](float dt) 
        {
            auto doc = m_orchestrator->getDocument();
            
            // ── Flush solver step mutations ──────────────────────────────────
            if (m_solverDirty.exchange(false) && doc) 
            {
                std::lock_guard<std::mutex> lock(m_gameMutex);                
                
                auto board = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));
                if (board) for (auto& item : m_solveQueue) m_game.syncCellAt(doc, board, item.first, item.second);
                
                m_solveQueue.clear();

                // Seed flash entries from the queue (deduped by cell index)
                for (auto& f : m_flashQueue) m_activeFlashes.push_back({ f.first, f.second, 0.0f });

                m_flashQueue.clear();

                m_game.checkWin();
                m_game.syncWinState(doc);
                m_game.syncExhaustedState(doc);
            }

            // ── Animate active cheat-flash cells via inline style ────────────
            if (!m_activeFlashes.empty() && doc)
            {
                auto board = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));

                std::vector<FlashEntry> stillActive;

                for (auto& fe : m_activeFlashes)
                {
                    fe.elapsed += dt;

                    size_t idx = fe.row * 9 + fe.col;
                    if (board && idx < board->children.size())
                    {
                        auto cell = std::dynamic_pointer_cast<mUI::Parser::DOM::Element>(board->children[idx]);
                        if (cell)
                        {
                            if (fe.elapsed < FLASH_DURATION)
                            {
                                // Fade: full red at start, transparent at end
                                float t = fe.elapsed / FLASH_DURATION;          // 0→1
                                float alpha = 0.55f * (1.0f - t) * (1.0f - t); // quadratic fade

                                // Pulse on the red channel too: bright→dark red
                                int r = 192 + (int)(40.0f * (1.0f - t));
                                r = r > 255 ? 255 : r;

                                char buf[64];
                                std::snprintf(buf, sizeof(buf), "background-color: rgba(%d,57,43,%.2f)", r, alpha);
                                cell->setAttribute("style", buf);

                                stillActive.push_back(fe);
                            }
                            else
                            {
                                // Flash done — remove the inline style override
                                cell->removeAttribute("style");
                            }
                        }
                    }
                }

                m_activeFlashes = std::move(stillActive);
            }
        });

        m_game.renderHtml();

        return true;
    }

    void SudokuApp::run()
    {
        if (mUI::artist) mUI::artist->run();        
    }

    void SudokuApp::updatePage()
    {        
        if (!m_orchestrator) return;
        
        auto doc = m_orchestrator->getDocument();
        
        if (doc)
        {
            std::lock_guard<std::mutex> lock(m_gameMutex);
            m_game.syncDocument(doc);
        }
    }

    void SudokuApp::onEnterNumber(int num)
    {
        auto doc = m_orchestrator ? m_orchestrator->getDocument() : nullptr;
        
        std::lock_guard<std::mutex> lock(m_gameMutex);
        int r = m_game.getSelectedRow();
        int c = m_game.getSelectedCol();

        m_game.enterNumber(num);

        if (doc) m_game.syncDocument(doc);        
    }

    void SudokuApp::startAsyncSolve()
    {
        if (m_isSolving) return;

        if (m_solveThread && m_solveThread->joinable()) m_solveThread->join();

        m_isSolving = true;

        m_solveThread = std::make_unique<std::thread>([this]() 
        {
            {
                std::lock_guard<std::mutex> lock(m_gameMutex);
                m_game.clearUserGrid();
            }
            
            while (m_isSolving)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                
                bool moved = false;

                {
                    std::lock_guard<std::mutex> lock(m_gameMutex);
                    
                    std::vector<std::pair<int, int>> flashes;
                    moved = m_game.solveStep(flashes);
                    
                    if (moved) 
                    {
                        m_solveQueue.push_back({m_game.getSelectedRow(), m_game.getSelectedCol()});
                        for (auto& f : flashes) m_flashQueue.push_back(f);

                        m_solverDirty = true;
                        
                        // Wake up the layout engine from its sleep state to process the animation
                        if (m_orchestrator) m_orchestrator->invalidateLayout();
                    }
                }

                if (!moved) 
                {
                    m_isSolving = false;

                    std::lock_guard<std::mutex> lock(m_gameMutex);

                    m_flashQueue.clear();
                    m_solverDirty = true;
                    if (m_orchestrator) m_orchestrator->invalidateLayout();

                    break;
                }
            }

            m_isSolving = false;
        });
    }

    void SudokuApp::onKeyEvent(const mUI::Events::eventData& event)
    {        
        auto keyEventPtr = event.get<mUI::Inputs::KeyEvent>();
        
        if (!keyEventPtr) return;

        mUI::Inputs::Key key = keyEventPtr->key;
        
        if (key == mUI::Inputs::Key::F1)
        {
            startAsyncSolve();
        }
        else if (key == mUI::Inputs::Key::F2)
        {
            m_orchestrator->getLayoutEngine()->debugDOM();            
        }
        else if (key >= mUI::Inputs::Key::NUM1 && key <= mUI::Inputs::Key::NUM9) 
        {
            onEnterNumber((int)key - (int)mUI::Inputs::Key::NUM1 + 1);
        }
        else if (key >= mUI::Inputs::Key::NUMPAD1 && key <= mUI::Inputs::Key::NUMPAD9)
        {
            onEnterNumber((int)key - (int)mUI::Inputs::Key::NUMPAD1 + 1);
        }
        else if (key == mUI::Inputs::Key::NUMPAD0 || key == mUI::Inputs::Key::NUM0)
        {
            auto doc = m_orchestrator ? m_orchestrator->getDocument() : nullptr;

            std::lock_guard<std::mutex> lock(m_gameMutex);
            int r = m_game.getSelectedRow(), c = m_game.getSelectedCol();

            m_game.eraseCell();

            if (doc && r != -1 && c != -1)
            {
                m_game.syncCellAt(doc, r, c);
                m_game.syncAllCellClasses(doc);
                m_game.syncNumpadState(doc);
                m_game.syncExhaustedState(doc);
            }
        }
    }
}