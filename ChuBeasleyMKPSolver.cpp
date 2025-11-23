#include "ChuBeasleyMKPSolver.h"

#include "ortools/linear_solver/linear_solver.h"


ChuBeasleyMKPSolver::ChuBeasleyMKPSolver(
    const MdKPInstance& instance,
    std::unique_ptr<IRepairStrategy> repairStrategy,
    const int maxIterationsWithNoImprovement
)
    : instance_(instance),
      population_(instance.populationSize),
      rng_(std::random_device{}()),
      maxIterationsWithNoImprovement_(maxIterationsWithNoImprovement),
      repairStrategy_(std::move(repairStrategy))
{
}


void ChuBeasleyMKPSolver::initializePopulation() {
    for (size_t k = 0; k < population_.size(); ++k) {
        auto& [totalProfit, isFeasible, solution, totalWeights] {population_[k]};
        solution.reset();
        totalWeights.assign(instance_.numConstraints, 0);
        totalProfit = 0;

        // Create a shuffled list of item indices.
        std::vector<int> itemOrder (instance_.numItems);
        std::iota(itemOrder.begin(), itemOrder.end(), 0);
        std::ranges::shuffle(itemOrder, rng_);

        // Greedily add items in this random order.
        for (const int itemIdx : itemOrder) {
            bool canAdd {true};
            for (size_t i = 0; i < instance_.numConstraints; ++i) {
                if (totalWeights[i] + instance_.weights[i][itemIdx] > instance_.capacities[i]) {
                    canAdd = false;
                    break;
                }
            }

            if (canAdd) {
                solution.set(itemIdx);
                totalProfit += instance_.profits[itemIdx];
                for (size_t i = 0; i < instance_.numConstraints; ++i) {
                    totalWeights[i] += instance_.weights[i][itemIdx];
                }
            }
        }
        isFeasible = true;
    }
}


// Selects a parent index using binary tournament selection.
int ChuBeasleyMKPSolver::selectParent() {
    std::uniform_int_distribution<int> dist {0, static_cast<int>(population_.size()) - 1};

    const int idx1 {dist(rng_)};
    const int idx2 {dist(rng_)};

    const int profit1 {population_[idx1].totalProfit};
    const int profit2 {population_[idx2].totalProfit};

    return (profit1 > profit2) ? idx1 : idx2;
}


void ChuBeasleyMKPSolver::uniformCrossover(const MdKPSolution& parent1, const MdKPSolution& parent2, MdKPSolution& child) {
    for (size_t j = 0; j < instance_.numItems; ++j)
        child.solution[j] = (rng_() & 1) ? parent1.solution[j] : parent2.solution[j];
}


void ChuBeasleyMKPSolver::mutate(MdKPSolution& solution) {
    std::uniform_int_distribution<int> dist(0, static_cast<int>(instance_.numItems) - 1);

    const int idx1 {dist(rng_)};
    int idx2;
    do {
        idx2 = dist(rng_);
    } while (idx1 == idx2);

    solution.solution.flip(idx1);
    solution.solution.flip(idx2);
}


void ChuBeasleyMKPSolver::repairSolution(MdKPSolution& solution) const {
    repairStrategy_->repair(solution);
}


MdKPSolution ChuBeasleyMKPSolver::solve() {
    initializePopulation();

    MdKPSolution bestSolutionSoFar {population_.getBestSolution()};

    // Use unordered_set for efficient duplicate checking.
    std::unordered_set<SolutionBits> populationSolutions;
    for(size_t k = 0; k < population_.size(); ++k)
        populationSolutions.insert(population_[k].solution);

    MdKPSolution childSolution;

    int childrenWithoutImprovement {0};
    while (childrenWithoutImprovement < maxIterationsWithNoImprovement_) {
        const int parent1Idx {selectParent()};
        const int parent2Idx {selectParent()};

        uniformCrossover(population_[parent1Idx], population_[parent2Idx], childSolution);

        mutate(childSolution);
        repairSolution(childSolution);

        if (populationSolutions.insert(childSolution.solution).second) { // only if unique
            const size_t worstIdx {population_.findWorstIndividualIndex()};
            populationSolutions.erase(population_[worstIdx].solution);
            population_[worstIdx] = childSolution;

            if (childSolution.totalProfit > bestSolutionSoFar.totalProfit) {
                bestSolutionSoFar = childSolution;
                childrenWithoutImprovement = 0;
            } else {
                ++childrenWithoutImprovement;
            }
        }
    }

    return bestSolutionSoFar;
}