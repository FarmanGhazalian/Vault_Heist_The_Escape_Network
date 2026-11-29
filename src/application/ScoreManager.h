#ifndef SCORE_MANAGER_H
#define SCORE_MANAGER_H

const int STARS_LOCKED = -1;
const int STARS_UNLOCKED = 0;

class ScoreManager {
public:
    ScoreManager();

    int getStars(int act, int mission) const;
    bool isUnlocked(int act, int mission) const;
    void setStars(int act, int mission, int starCount);
    void resetCampaign();

private:
    int stars[6][3];
};

#endif
