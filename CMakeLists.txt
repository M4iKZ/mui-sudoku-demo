# ---------------------------------------------------------------------------------------
# SudokuDemo
# ---------------------------------------------------------------------------------------
project(SudokuDemo)

file(GLOB_RECURSE SOURCES "*.cpp" "*.hpp")

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${NUMERABLE_PATH})

target_link_libraries(${PROJECT_NAME} PRIVATE Pulse::Pulse M4::parser Imp
                                              M4::UI::InputsManager M4::UI::EventsManager M4::UI::WindowManager
                                              M4::UI::SceneManager M4::UI::Renderer M4::UI::Parser
                                              M4::UI::Typerino M4::UI::Widgets M4::UI::Storage M4::UI::Core)

# MSVC folder structure
if(MSVC)
    set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "Demo/M4UI")
endif()

# Install
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin/$<CONFIG>)
