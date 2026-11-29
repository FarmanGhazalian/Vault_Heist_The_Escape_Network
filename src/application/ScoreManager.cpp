#include "ScoreManager.h"

ScoreManager::ScoreManager() : mistakes(0) {
    resetCampaign();
}

void ScoreManager::resetCampaign() {
    for (int a = 0; a < 6; ++a) {
        for (int m = 0; m < 3; ++m) {
            stars[a][m] = STARS_LOCKED;
        }
    }
    stars[1][1] = STARS_UNLOCKED;
    mistakes = 0;
}

int ScoreManager::getStars(int act, int mission) const {
    if (act < 1 || act > 5 || mission < 1 || mission > 2) {
        return STARS_LOCKED;
    }
    return stars[act][mission];
}

bool ScoreManager::isUnlocked(int act, int mission) const {
    return getStars(act, mission) >= STARS_UNLOCKED;
}

void ScoreManager::setStars(int act, int mission, int starCount) {
    if (act < 1 || act > 5 || mission < 1 || mission > 2) {
        return;
    }
    if (starCount < 0) {
        starCount = 0;
    }
    if (starCount > 3) {
        starCount = 3;
    }
    if (starCount > stars[act][mission]) {
        stars[act][mission] = starCount;
    }
    if (starCount >= 1) {
        if (mission == 1 && stars[act][2] == STARS_LOCKED) {
            stars[act][2] = STARS_UNLOCKED;
        } else if (mission == 2 && act < 5 && stars[act + 1][1] == STARS_LOCKED) {
            stars[act + 1][1] = STARS_UNLOCKED;
        }
    }
}

void ScoreManager::addMistake() {
    ++mistakes;
}

void ScoreManager::resetMistakes() {
    mistakes = 0;
}

int ScoreManager::getMistakes() const {
    return mistakes;
}

int ScoreManager::computeStars(bool valid, int mistakeCount) const {
    if (!valid) {
        return 0;
    }
    if (mistakeCount <= 0) {
        return 3;
    }
    if (mistakeCount == 1) {
        return 2;
    }
    return 1;
}
