#pragma once

#include <mutex>
#include <thread>
#include <atomic>
#include <memory>

#include <IUI.hpp>
#include <IEvents.hpp>
#include <IAssetRegistry.hpp>

#include "game/SudokuGame.hpp"

namespace M4::UI::Demo
{
    class SudokuApp
    {
    public:
    
        SudokuApp();
        ~SudokuApp();

        bool initialize(const std::string& backend = "");
        void run();

    private:

        size_t m_keyCallbackId = 0;
        
        SudokuGame m_game;
        std::mutex m_gameMutex;
        std::atomic<bool> m_isSolving{false};
        std::atomic<bool> m_solverDirty{false};
        std::unique_ptr<std::thread> m_solveThread;
        std::vector<std::pair<int, int>> m_solveQueue;
        std::vector<std::pair<int, int>> m_flashQueue;

        // Active cheat-flash cells: {row, col, elapsed_seconds}
        struct FlashEntry { int row, col; float elapsed; };
        std::vector<FlashEntry> m_activeFlashes;
        static constexpr float FLASH_DURATION = 0.5f;  // seconds per flash cycle

        std::atomic<bool> m_needsInitialLoad{ true };

        std::unique_ptr<M4::UI::VFS::IAssetRegistry>        m_assetRegistry;
        std::shared_ptr<Scene::ILayoutOrchestrator>      m_orchestrator;

        void updatePage();
        void startAsyncSolve();
        void onEnterNumber(int num);
        void onKeyEvent(const M4::UI::Events::eventData& event);

    };
}