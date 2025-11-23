#ifndef HME_TE_CHUBEASLEYMKPSOLVER_H
#define HME_TE_CHUBEASLEYMKPSOLVER_H

#include <random>
#include <memory>

#include "mdkp.h"
#include "repair_operators/IRepairStrategy.h"


class ChuBeasleyMKPSolver {
public:
    explicit ChuBeasleyMKPSolver(
        const MdKPInstance& instance,
        std::unique_ptr<IRepairStrategy> repairStrategy,
        int maxIterationsWithNoImprovement
    );
    MdKPSolution solve();

private:
    void initializePopulation();
    int selectParent();
    void uniformCrossover(const MdKPSolution& parent1, const MdKPSolution& parent2, MdKPSolution& child);
    void mutate(MdKPSolution& solution);
    void repairSolution(MdKPSolution& solution) const;

    const MdKPInstance& instance_;
    Population population_;
    std::mt19937 rng_;
    const int maxIterationsWithNoImprovement_;
    std::unique_ptr<IRepairStrategy> repairStrategy_;
};


#endif //HME_TE_CHUBEASLEYMKPSOLVER_H