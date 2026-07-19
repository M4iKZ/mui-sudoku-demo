#include <regex>
#include <iostream>

#include <Logger.hpp>

#include <IInputs.hpp>
#include <IEvents.hpp>

#include <IWindowManager.hpp>

#include <ILayoutOrchestrator.hpp>

#include <IVFS.hpp>

#include "assets/register.hpp"

#include "SudokuApp.hpp"
    
namespace M4::UI::Demo
{
    SudokuApp::SudokuApp() {}

    SudokuApp::~SudokuApp()
    {
        m_isSolving = false;

        if (m_solveThread && m_solveThread->joinable()) m_solveThread->join();

        if (m_keyCallbackId != 0 && M4::UI::Events::events) M4::UI::Events::events->UnregisterCallback(m_keyCallbackId);
       
        M4::UI::shutdownUI();
    }

    bool SudokuApp::initialize(const std::string& backend)
    {
        // 1. Initialize UI artist and window
        M4::UI::UIConfig config;
        config.windowConfig.title  = L"M4UI Sudoku Demo";
        config.windowConfig.width  = 650;
        config.windowConfig.height = 950;

        config.windowConfig.style = M4::UI::WindowStyle::BORDERED | M4::UI::WindowStyle::MINIMIZABLE;

        if (!backend.empty() && backend != "D2D")
        {
            config.rendererSettings.preferredCanvasBackend = M4::UI::Perkele::CanvasBackend::Internal;

            if (backend == "Vk") config.rendererSettings.preferredRenderBackend = M4::UI::Perkele::RenderBackend::Vulkan;
            else if (backend == "DX12") config.rendererSettings.preferredRenderBackend = M4::UI::Perkele::RenderBackend::DirectX12;
        }

        PulseLOG("SudokuApp") << "Initializing UI with backend " << (backend == "Vk" ? "Vulkan" : backend == "DX12" ? "DirectX12" : "Unknown");

        if (!M4::UI::initializeUI(config))
        {
            PulseERROR("SudokuApp") << "Failed to initialize UI"; 
            return false;
        }

        // 2. Initialize VFS and register embedded assets
        m_assetRegistry = M4::UI::VFS::createAssetRegistry();
        if (m_assetRegistry)
        {
            M4::UI::VFS::Embedded::registerAll(*m_assetRegistry);
            M4::UI::VFS::initializeVFS(*m_assetRegistry);
        }

        // 3. Bootstrap fonts — layout engine auto-resolves CSS font-family on first use.
        // preloadSystemFontStack() warms commonly available system fonts;
        // anything missing is loaded transparently from OS font directories.
        auto canvas   = M4::UI::artist->getCanvas();
        auto typerino = M4::UI::artist->getTyperino();
        if (typerino && canvas)
        {
            // ── Load embedded VFS fonts first (bundled with the app) ──────
            // These are registered with exact weight/italic from the font metadata.
            // The VFS stores them under "assets/fonts/" with the family+style as the path.
            auto loadVfsFont = [&](const std::string& path)
            {
                if (!M4::UI::VFS::vfs || !canvas) return;

                auto asset = M4::UI::VFS::vfs->getFontAsset(path);
                if (asset.data && asset.size > 0)
                {
                    std::string family = asset.familyName.empty() ? path : asset.familyName.c_str();

                    // Canvas internally registers the font with both Typerino
                    // (for CSS layout / atlas generation) and the native text
                    // backend (DirectWrite, etc.) depending on the active renderer.
                    canvas->addFontFromMemory(family, asset.data, static_cast<uint32_t>(asset.size), asset.weight, asset.italic);
                }
            };

            loadVfsFont("DMMono/DMMono-Italic.ttf");
            loadVfsFont("DMMono/DMMono-Light.ttf");
            loadVfsFont("DMMono/DMMono-LightItalic.ttf");
            loadVfsFont("DMMono/DMMono-Medium.ttf");
            loadVfsFont("DMMono/DMMono-MediumItalic.ttf");
            loadVfsFont("DMMono/DMMono-Regular.ttf");

            loadVfsFont("playfairdisplay/playfairdisplay-italic-variablefont_wght.ttf");
            loadVfsFont("playfairdisplay/playfairdisplay-variablefont_wght.ttf");

            if (config.rendererSettings.preferredCanvasBackend == M4::UI::Perkele::CanvasBackend::Internal)
            {
                // ── Emoji pipeline ──────────────────────────────────────────────
                // Force the internal canvas to resolve emoji glyphs through the
                // designated font rather than searching all loaded fonts.
                typerino->setEmojiFont("Segoe UI Emoji");
            }
        }

        // 3. Register key event callback
        M4::UI::Events::eventConfiguration keyCfg;
        keyCfg.type = M4::UI::Events::eventType::SIGNAL_KEY_DOWN;
        keyCfg.callback = [this](const M4::UI::Events::eventData& event) 
        { 
            onKeyEvent(event); 
        };
        
        if (M4::UI::Events::events) m_keyCallbackId = M4::UI::Events::events->RegisterCallback(keyCfg);

        // Get layout orchestrator
        m_orchestrator = M4::UI::artist->getOrchestrator();

        if (!m_orchestrator) return false;

        // 4. Register callbacks
        m_orchestrator->onClickEvent([this](std::shared_ptr<M4::UI::Parser::DOM::Element> element)
        {
            auto doc = m_orchestrator->getDocument();

			const auto& cssClasses = element->getClassName();
			std::cout << "Clicked element classes: " << cssClasses << std::endl;

            // ── Cell selection ──────────────────────────────────────────────
            if (cssClasses.find("cell-") != std::string::npos) 
            {
                std::regex re("cell-(\\d)-(\\d)");
                std::smatch match;
                if (std::regex_search(cssClasses, match, re)) 
                {
                    std::lock_guard<std::mutex> lock(m_gameMutex);

                    try
                    {
                        int r = std::stoi(match[1]);
                        int c = std::stoi(match[2]);

                        m_game.selectCell(r, c);

                        if (doc)
                        {
                            m_game.syncAllCellClasses(doc);
                            m_game.syncNumpadState(doc);
                        }
                    }
                    catch (...) {}
                }
            }

            // ── Numpad number entry ──────────────────────────────────────────
            else if (cssClasses.find("num-btn") != std::string::npos && cssClasses.find("exhausted") == std::string::npos) 
            {
				const auto& text = element->getText();
                try { onEnterNumber(std::stoi(text)); } catch (...) {}
            }

            // ── Start overlay difficulty buttons (visual selection only) ─────
            else if (cssClasses.find("start-diff") != std::string::npos)
            {
                Difficulty diff = Difficulty::EASY;
                if      (cssClasses.find("diff-medium") != std::string::npos) diff = Difficulty::MEDIUM;
                else if (cssClasses.find("diff-hard")   != std::string::npos) diff = Difficulty::HARD;
                else if (cssClasses.find("diff-expert") != std::string::npos) diff = Difficulty::EXPERT;
                {
                    std::lock_guard<std::mutex> lock(m_gameMutex);
                    m_game.setDifficulty(diff);
                }
                updatePage();
            }

            // ── Start Game button ────────────────────────────────────────────
            else if (cssClasses.find("btn-start") != std::string::npos)
            {
                Difficulty diff = Difficulty::EASY;
                {
                    std::lock_guard<std::mutex> lock(m_gameMutex);
                    diff = m_game.getDifficulty();
                    m_game.startGame(diff);
                }
                updatePage();
            }

            // ── Difficulty buttons (in-game bar) ─────────────────────────────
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
                    m_game.startGame(diff); // Restart timer with new difficulty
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
                    // Show start overlay again instead of auto-starting
                    m_game.resetToStart();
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
                
                auto board = std::dynamic_pointer_cast<M4::UI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));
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
                auto board = std::dynamic_pointer_cast<M4::UI::Parser::DOM::Element>(doc->querySelector(".sudoku-board"));

                std::vector<FlashEntry> stillActive;

                for (auto& fe : m_activeFlashes)
                {
                    fe.elapsed += dt;

                    size_t idx = fe.row * 9 + fe.col;
                    if (board && idx < board->children.size())
                    {
                        auto cell = std::dynamic_pointer_cast<M4::UI::Parser::DOM::Element>(board->children[idx]);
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

            // ── Update timer display during gameplay ─────────────────────────
            if (doc)
            {
                std::lock_guard<std::mutex> lock(m_gameMutex);
                if (m_game.isStarted() && !m_game.isWon())
                {
                    m_game.updateTimerDisplay(doc);
                }
            }
        });

        m_game.renderHtml();

        return true;
    }

    void SudokuApp::run()
    {
        while (M4::UI::artist && M4::UI::artist->run());            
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

    void SudokuApp::onKeyEvent(const M4::UI::Events::eventData& event)
    {        
        auto keyEventPtr = event.get<M4::UI::Inputs::KeyEvent>();
        
        if (!keyEventPtr) return;

        M4::UI::Inputs::Key key = keyEventPtr->key;
        
        if (key == M4::UI::Inputs::Key::F1)
        {
            std::lock_guard<std::mutex> lock(m_gameMutex);
            if (m_game.isStarted()) startAsyncSolve();
        }
        else if (key == M4::UI::Inputs::Key::F2)
        {
            m_orchestrator->getLayoutEngine()->debugDOM();            
        }
        else if (key >= M4::UI::Inputs::Key::NUM1 && key <= M4::UI::Inputs::Key::NUM9) 
        {
            onEnterNumber((int)key - (int)M4::UI::Inputs::Key::NUM1 + 1);
        }
        else if (key >= M4::UI::Inputs::Key::NUMPAD1 && key <= M4::UI::Inputs::Key::NUMPAD9)
        {
            onEnterNumber((int)key - (int)M4::UI::Inputs::Key::NUMPAD1 + 1);
        }
        else if (key == M4::UI::Inputs::Key::NUMPAD0 || key == M4::UI::Inputs::Key::NUM0)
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