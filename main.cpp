
#include <Logger.hpp>

#include "app/SudokuApp.hpp"

int main(int argc, char* argv[])
{
    // Setup Logger
    Pulse::setLogger(true);

    mUI::Demo::SudokuApp app;

    if (!app.initialize()) return -1;    
    app.run();

    Pulse::shutdownLogger();

    return 0;
}