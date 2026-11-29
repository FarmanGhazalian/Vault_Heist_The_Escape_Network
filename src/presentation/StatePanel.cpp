#include "StatePanel.h"

StatePanel::StatePanel() {
}

void StatePanel::draw(Renderer* renderer, float x, float y, float w, float h, const char* title, const char* const* lines, int lineCount) const {
    if (renderer == nullptr) {
        return;
    }
    renderer->drawPanel(x, y, w, h, title);
    if (lines == nullptr) {
        return;
    }
    float textY = y + 48.0f;
    for (int i = 0; i < lineCount; ++i) {
        if (lines[i] != nullptr && lines[i][0] != '\0') {
            renderer->drawText(lines[i], x + 16.0f, textY, 17, sf::Color(220, 228, 240));
            textY += 24.0f;
        }
    }
}
