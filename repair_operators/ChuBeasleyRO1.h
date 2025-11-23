#ifndef HME_TE_CHUBEASLEYRO1_H
#define HME_TE_CHUBEASLEYRO1_H

#include "IRepairStrategy.h"
#include <vector>
#include "ortools/linear_solver/linear_solver.h"


class ChuBeasleyRO1 final : public IRepairStrategy {
public:
    explicit ChuBeasleyRO1(const MdKPInstance& instance);

    void repair(MdKPSolution& solution) const override;

private:
    void calculateDualVariables();
    void calculatePseudoUtilities();
    void prepareSortedIndices();
    void dropPhase(MdKPSolution& solution) const;
    void addPhase(MdKPSolution& solution) const;

    const MdKPInstance& instance_;
    std::vector<double> duals_; // Size: m
    std::vector<double> pseudoUtilities_; // Size: n
    std::vector<size_t> itemIndicesSortedByUtility_; // Size: n
};


#endif //HME_TE_CHUBEASLEYRO1_H