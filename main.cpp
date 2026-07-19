
#include <iostream>
#include <arguments/arguments.hpp>

#include "app/SudokuApp.hpp"

int main(int argc, char* argv[])
{
    // Setup Logger
    Pulse::setLogger(true);

    M4::parser::arguments args;
    args.set_program_name("sudoku");
    args.set_version("1.0.0");
    args.define_flag("help", 'h', "Show this help message");
    args.define_flag("version", 'v', "Show version");
    args.define_option("backend", '\0', "Rendering backend to use (Vk, DX12, D2D)", false);

    args.parse(argc, argv);

    if (args.is_set("help"))
    {
        args.print_help();
        return 0;
    }

    if (args.is_set("version"))
    {
        std::cout << "sudoku version " << args.get_version() << "\n";
        return 0;
    }

    std::string backend = args.get_value<std::string>("backend", "D2D");

    M4::UI::Demo::SudokuApp app;

    if (!app.initialize(backend)) return -1;    
    app.run();

    Pulse::shutdownLogger();

    return 0;
}