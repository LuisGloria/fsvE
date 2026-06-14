#pragma once
#include <string>

enum class AppMode {
    NORMAL,   // Normal mode
    EDIT,     // EEdit mode
    MENU,     // Menu
};

enum class MenuAction {
    NONE,
    RENAME,
    DELETE,
    PROPERTIES,
};

struct EditState {
    AppMode mode = AppMode::NORMAL;

    // Drag
    int dragIdx = -1;
    bool dragging = false;

    // Menu
    MenuAction menuAction = MenuAction::NONE;
    char renameBuffer[256] = {};
    bool renameActive = false;
    std::string lastError;
    std::string statusMsg;
    float statusTimer = 0.0f;
};
