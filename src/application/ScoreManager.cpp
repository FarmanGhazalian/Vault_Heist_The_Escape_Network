#include "ScoreManager.h"

ScoreManager::ScoreManager()
    : mistakes(0), heat(0), heatCapacity(0), isRouteMission(false), assisted(false), allUnlockedMode(false) {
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
    heat = 0;
    heatCapacity = 0;
    isRouteMission = false;
    assisted = false;
    allUnlockedMode = false;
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

int ScoreManager::getTotalStars() const {
    int total = 0;
    for (int a = 1; a <= 5; ++a) {
        for (int m = 1; m <= 2; ++m) {
            if (stars[a][m] > 0) {
                total += stars[a][m];
            }
        }
    }
    return total;
}

int ScoreManager::getCompletedCount() const {
    int count = 0;
    for (int a = 1; a <= 5; ++a) {
        for (int m = 1; m <= 2; ++m) {
            if (stars[a][m] >= 1) {
                ++count;
            }
        }
    }
    return count;
}

void ScoreManager::toggleUnlockAll() {
    if (!allUnlockedMode) {
        allUnlockedMode = true;
        for (int a = 1; a <= 5; ++a) {
            for (int m = 1; m <= 2; ++m) {
                if (stars[a][m] == STARS_LOCKED) {
                    stars[a][m] = STARS_UNLOCKED;
                }
            }
        }
    } else {
        allUnlockedMode = false;
        for (int a = 1; a <= 5; ++a) {
            for (int m = 1; m <= 2; ++m) {
                if (a == 1 && m == 1) {
                    continue;
                }
                if (stars[a][m] == STARS_UNLOCKED) {
                    bool prevCleared = false;
                    if (m == 2) {
                        prevCleared = (stars[a][1] >= 1);
                    } else if (a > 1) {
                        prevCleared = (stars[a - 1][2] >= 1);
                    }
                    if (!prevCleared) {
                        stars[a][m] = STARS_LOCKED;
                    }
                }
            }
        }
    }
}

bool ScoreManager::isAllUnlocked() const {
    return allUnlockedMode;
}

void ScoreManager::startRouteMission(int refCost) {
    isRouteMission = true;
    heat = 0;
    heatCapacity = (3 * refCost + 1) / 2 + 2;
    mistakes = 0;
    assisted = false;
}

void ScoreManager::startNonRouteMission() {
    isRouteMission = false;
    heat = 0;
    heatCapacity = 0;
    mistakes = 0;
    assisted = false;
}

void ScoreManager::addHeat(int amount) {
    if (amount > 0) {
        heat += amount;
    }
}

int ScoreManager::getHeat() const {
    return heat;
}

int ScoreManager::getHeatCapacity() const {
    return heatCapacity;
}

bool ScoreManager::isOver() const {
    return isRouteMission && heat > heatCapacity;
}

bool ScoreManager::isRoute() const {
    return isRouteMission;
}

void ScoreManager::markAssisted() {
    assisted = true;
}

bool ScoreManager::isAssisted() const {
    return assisted;
}

void ScoreManager::addMistake() {
    ++mistakes;
    if (isRouteMission) {
        heat += MISTAKE_PENALTY;
    }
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
    if (assisted) {
        return 1;
    }
    if (mistakeCount <= 0) {
        return 3;
    }
    if (mistakeCount == 1) {
        return 2;
    }
    return 1;
}

int ScoreManager::computeStars(bool valid, bool optimal, int playerCost, int refCost, int mistakeCount) const {
    if (!valid || isOver()) {
        return 0;
    }
    if (assisted) {
        return 1;
    }
    if (optimal && mistakeCount <= 0) {
        return 3;
    }
    if (refCost > 0 && playerCost * 4 <= refCost * 5 && mistakeCount <= 1) {
        return 2;
    }
    return 1;
}
