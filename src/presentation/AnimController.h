#ifndef ANIM_CONTROLLER_H
#define ANIM_CONTROLLER_H

#include "../domain/StateSnapshot.h"

const int MODE_STEP = 0;
const int MODE_RUN = 1;

class AnimController {
public:
    AnimController();
    ~AnimController();

    void setSnapshotList(StateSnapshotList* list);
    void stepForward();
    void runAll();
    void startRun();
    void update(float dt);
    void restart();
    void setMode(int newMode);
    int getMode() const;
    bool isFinished() const;
    int getCurrentIndex() const;
    int getTotalCount() const;
    StateSnapshot* currentSnapshot() const;
    const StateSnapshot* getSnapshotAt(int index) const;

private:
    StateSnapshotList* snapshotList;
    int currentIndex;
    int mode;
    float runTimer;
    float stepDelay;

    void freeList();
};

#endif
