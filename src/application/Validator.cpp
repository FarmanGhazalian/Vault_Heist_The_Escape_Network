#include "Validator.h"

ValidationResult Validator::validateRepresentation(const int* playerAnswers, const ReferenceAnswer* ref) {
    ValidationResult res;
    res.valid = false;
    res.optimal = false;
    res.costRatio = 1.0f;

    if (playerAnswers == nullptr || ref == nullptr) {
        return res;
    }

    for (int i = 0; i < 3; ++i) {
        if (playerAnswers[i] != ref->questionAnswers[i]) {
            return res;
        }
    }

    res.valid = true;
    res.optimal = true;
    res.costRatio = 1.0f;
    return res;
}
