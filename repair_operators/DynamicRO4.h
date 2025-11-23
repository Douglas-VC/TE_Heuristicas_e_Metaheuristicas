#ifndef HME_TE_DYNAMICRO4_H
#define HME_TE_DYNAMICRO4_H

#include "IRepairStrategy.h"

class DynamicRO4 final : public IRepairStrategy {
public:
    explicit DynamicRO4(const MdKPInstance& instance);

    void repair(MdKPSolution& solution) const override;

private:
    void prepareAddPhaseData(); // Pre-computes order of items by efficiency for add phase
    void dropPhase(MdKPSolution& solution) const;
    void addPhaseSimple(MdKPSolution& solution) const;
    void addPhaseDynamic(MdKPSolution& solution) const;

    const MdKPInstance& instance_;
    std::vector<size_t> addPhaseItemSortedIndices_; // Size: n
};

#endif //HME_TE_DYNAMICRO4_H