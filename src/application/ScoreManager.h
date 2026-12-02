#ifndef SCORE_MANAGER_H
#define SCORE_MANAGER_H

const int STARS_LOCKED = -1;
const int STARS_UNLOCKED = 0;
const int MISTAKE_PENALTY = 2;

class ScoreManager {
public:
    ScoreManager();

    int getStars(int act, int mission) const;
    bool isUnlocked(int act, int mission) const;
    void setStars(int act, int mission, int starCount);
    int getTotalStars() const;
    int getCompletedCount() const;
    void toggleUnlockAll();
    bool isAllUnlocked() const;
    void resetCampaign();

    void startRouteMission(int refCost);
    void startNonRouteMission();
    void addHeat(int amount);
    int getHeat() const;
    int getHeatCapacity() const;
    bool isOver() const;
    bool isRoute() const;
    void markAssisted();
    bool isAssisted() const;

    void addMistake();
    void resetMistakes();
    int getMistakes() const;
    int computeStars(bool valid, int mistakeCount) const;
    int computeStars(bool valid, bool optimal, int playerCost, int refCost, int mistakeCount) const;

private:
    int stars[6][3];
    int mistakes;
    int heat;
    int heatCapacity;
    bool isRouteMission;
    bool assisted;
    bool allUnlockedMode;
};

#endif
