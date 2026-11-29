#include "AnimController.h"

AnimController::AnimController()
    : snapshotList(nullptr),
      currentIndex(0),
      mode(MODE_STEP),
      runTimer(0.0f),
      stepDelay(0.45f) {
}

AnimController::~AnimController() {
    freeList();
}

void AnimController::freeList() {
    if (snapshotList != nullptr) {
        delete[] snapshotList->snapshots;
        delete snapshotList;
        snapshotList = nullptr;
    }
    currentIndex = 0;
    runTimer = 0.0f;
}

void AnimController::setSnapshotList(StateSnapshotList* list) {
    freeList();
    snapshotList = list;
    currentIndex = 0;
    mode = MODE_STEP;
}

void AnimController::stepForward() {
    if (snapshotList == nullptr || snapshotList->count <= 0) {
        return;
    }
    if (currentIndex + 1 < snapshotList->count) {
        ++currentIndex;
    }
}

void AnimController::runAll() {
    if (snapshotList == nullptr || snapshotList->count <= 0) {
        return;
    }
    mode = MODE_RUN;
    currentIndex = snapshotList->count - 1;
}

void AnimController::startRun() {
    if (snapshotList == nullptr || snapshotList->count <= 0) {
        return;
    }
    mode = MODE_RUN;
    runTimer = 0.0f;
}

void AnimController::update(float dt) {
    if (mode != MODE_RUN || snapshotList == nullptr || snapshotList->count <= 0) {
        return;
    }
    if (currentIndex >= snapshotList->count - 1) {
        mode = MODE_STEP;
        return;
    }
    runTimer += dt;
    if (runTimer >= stepDelay) {
        runTimer -= stepDelay;
        ++currentIndex;
        if (currentIndex >= snapshotList->count - 1) {
            mode = MODE_STEP;
        }
    }
}

void AnimController::restart() {
    currentIndex = 0;
    mode = MODE_STEP;
    runTimer = 0.0f;
}

void AnimController::setMode(int newMode) {
    mode = newMode;
}

int AnimController::getMode() const {
    return mode;
}

bool AnimController::isFinished() const {
    if (snapshotList == nullptr || snapshotList->count <= 0) {
        return false;
    }
    return currentIndex >= snapshotList->count - 1;
}

int AnimController::getCurrentIndex() const {
    return currentIndex;
}

int AnimController::getTotalCount() const {
    if (snapshotList == nullptr) {
        return 0;
    }
    return snapshotList->count;
}

StateSnapshot* AnimController::currentSnapshot() const {
    if (snapshotList == nullptr || snapshotList->count <= 0) {
        return nullptr;
    }
    if (currentIndex < 0 || currentIndex >= snapshotList->count) {
        return nullptr;
    }
    return &snapshotList->snapshots[currentIndex];
}

const StateSnapshot* AnimController::getSnapshotAt(int index) const {
    if (snapshotList == nullptr || index < 0 || index >= snapshotList->count) {
        return nullptr;
    }
    return &snapshotList->snapshots[index];
}
