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
    void restart();
    void setMode(int newMode);
    int getMode() const;
    StateSnapshot* currentSnapshot() const;

private:
    StateSnapshotList* snapshotList;
    int currentIndex;
    int mode;

    void freeList();
};

#endif
