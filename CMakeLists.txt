# ---------------------------------------------------------------------------------------
# SudokuDemo
# ---------------------------------------------------------------------------------------
project(SudokuDemo)

file(GLOB_RECURSE SOURCES "*.cpp" "*.hpp")

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(${PROJECT_NAME} PRIVATE Pulse::Pulse parser Imp
                                              mUI::InputsManager mUI::EventsManager mUI::WindowManager
                                              mUI::SceneManager mUI::Renderer mUI::Parser
                                              mUI::Typerino mUI::Widgets mUI::mUI)

# MSVC folder structure
if(MSVC)
    set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "Demo/mUI")
endif()

# Install
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin/$<CONFIG>)
