#ifndef STATE_PANEL_H
#define STATE_PANEL_H

#include "Renderer.h"

class StatePanel {
public:
    StatePanel();
    void draw(Renderer* renderer, float x, float y, float w, float h, const char* title, const char* const* lines, int lineCount) const;
};

#endif
