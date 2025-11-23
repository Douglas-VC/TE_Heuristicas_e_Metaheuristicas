#ifndef HME_TE_HBDERO3_H
#define HME_TE_HBDERO3_H

#include "IRepairStrategy.h"


class HBDERO3 final : public IRepairStrategy {
public:
    explicit HBDERO3(const MdKPInstance& instance);

    void repair(MdKPSolution& solution) const override;

private:
    void prepareSortedIndices(); // Computes F Matrix from the paper
    void dropPhase(MdKPSolution& solution) const;
    void addPhase(MdKPSolution& solution) const;

    const MdKPInstance& instance_;
    std::vector<std::vector<size_t>> sortedIndicesByConstraint_; // Size: m x n
};


#endif //HME_TE_HBDERO3_H