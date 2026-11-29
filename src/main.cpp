#include "presentation/Renderer.h"
#include "presentation/UIController.h"
#include "application/ScoreManager.h"

int main() {
    Renderer* renderer = new Renderer();
    ScoreManager* scoreManager = new ScoreManager();
    UIController* ui = new UIController(renderer, scoreManager);

    if (!renderer->init()) {
        delete ui;
        delete scoreManager;
        delete renderer;
        return 1;
    }

    ui->run();

    delete ui;
    delete scoreManager;
    delete renderer;
    return 0;
}
