#include "AnimController.h"

AnimController::AnimController()
    : snapshotList(nullptr), currentIndex(0), mode(MODE_STEP) {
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
}

void AnimController::setSnapshotList(StateSnapshotList* list) {
    freeList();
    snapshotList = list;
    currentIndex = 0;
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

void AnimController::restart() {
    currentIndex = 0;
    mode = MODE_STEP;
}

void AnimController::setMode(int newMode) {
    mode = newMode;
}

int AnimController::getMode() const {
    return mode;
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
