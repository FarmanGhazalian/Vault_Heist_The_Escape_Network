#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "LevelManager.h"

struct ValidationResult {
    bool valid;
    bool optimal;
    float costRatio;
};

class Validator {
public:
    static ValidationResult validateRepresentation(const int* playerAnswers, const ReferenceAnswer* ref);
};

#endif
