#include "DynamicRO4.h"

#include <vector>
#include <numeric>
#include <ranges>
#include <algorithm>
#include <limits>


DynamicRO4::DynamicRO4(const MdKPInstance& instance)
    : instance_(instance)
{
    // prepareAddPhaseData();
}


void DynamicRO4::prepareAddPhaseData() {
    const size_t m {instance_.numConstraints};
    const size_t n {instance_.numItems};

    addPhaseItemSortedIndices_.resize(n);
    std::iota(addPhaseItemSortedIndices_.begin(), addPhaseItemSortedIndices_.end(), 0);

    // Calculate efficiencies
    // EF_j = p_j / (Sum(r_jd / C_d))
    std::vector<double> utilities(n);
    for (size_t j = 0; j < n; ++j) {
        const double profit {static_cast<double>(instance_.profits[j])};
        double costDenominator {0.0};

        for (size_t i = 0; i < m; ++i) {
            if (instance_.capacities[i] > 0)
                costDenominator += static_cast<double>(instance_.weights[i][j]) / instance_.capacities[i];
        }

        if (costDenominator > 1e-9)
            utilities[j] = profit / costDenominator;
        else
            utilities[j] = (profit > 1e-9) ? 1e18 : 0.0; // High profit and zero "cost" -> infinitely desirable
    }

    // Sort indices based on descending utility
    std::ranges::sort(addPhaseItemSortedIndices_,
        [&utilities](const size_t a, const size_t b) {
            return utilities[a] > utilities[b];
        }
    );
}


void DynamicRO4::dropPhase(MdKPSolution& solution) const {
    const size_t m {instance_.numConstraints};
    const size_t n {instance_.numItems};

    // 1. Recalculate current weights and profit from the bitset
    solution.totalWeights.assign(m, 0);
    solution.totalProfit = 0;
    for (size_t j = 0; j < n; ++j) {
        if (solution.solution.test(j)) {
            solution.totalProfit += instance_.profits[j];
            for (size_t i = 0; i < m; ++i) {
                solution.totalWeights[i] += instance_.weights[i][j];
            }
        }
    }

    // This is the main "holistic-dynamic" loop
    while (true) {
        // 2. Calculate excess EX_d and check feasibility
        std::vector<int> excess(m);
        bool isFeasible {true};
        for (size_t i = 0; i < m; ++i) {
            excess[i] = std::max(0, solution.totalWeights[i] - instance_.capacities[i]);
            if (excess[i] > 0)
                isFeasible = false;
        }

        if (isFeasible)
            break;

        // 3. Find the item with the minimum efficiency (worst item)
        double minEfficiency {std::numeric_limits<double>::max()};
        size_t itemToRemove {n};

        for (size_t j = 0; j < n; ++j) {
            if (solution.solution.test(j)) {

                // 3a. Calculate Penalty P_j
                double penalty {0.0};
                for (size_t i = 0; i < m; ++i)
                    penalty += static_cast<double>(instance_.weights[i][j]) * excess[i];

                // 3b. Calculate Efficiency EF_j
                double efficiency;
                if (penalty <= 1e-9)
                    efficiency = std::numeric_limits<double>::max();
                else
                    efficiency = static_cast<double>(instance_.profits[j]) / penalty;

                // 3c. Check if it's the new worst item
                if (efficiency < minEfficiency) {
                    minEfficiency = efficiency;
                    itemToRemove = j;
                }
            }
        }

        // 4. Remove the worst item found
        if (itemToRemove < n) {
            solution.solution.reset(itemToRemove);
            solution.totalProfit -= instance_.profits[itemToRemove];
            for (size_t d = 0; d < m; ++d)
                solution.totalWeights[d] -= instance_.weights[d][itemToRemove];
        } else {
            break;
        }
    }
}


void DynamicRO4::addPhaseSimple(MdKPSolution& solution) const {
    const size_t m {instance_.numConstraints};

    // Iterate through the pre-sorted list (best to worst)
    for (const size_t itemIdx : addPhaseItemSortedIndices_) {
        if (!solution.solution.test(itemIdx)) {
            bool canAdd {true};

            // Check if adding it violates *any* constraint
            for (size_t i = 0; i < m; ++i) {
                if (solution.totalWeights[i] + instance_.weights[i][itemIdx] > instance_.capacities[i]) {
                    canAdd = false;
                    break;
                }
            }

            if (canAdd) {
                solution.solution.set(itemIdx);
                solution.totalProfit += instance_.profits[itemIdx];
                for (size_t i = 0; i < m; ++i) {
                    solution.totalWeights[i] += instance_.weights[i][itemIdx];
                }
            }
        }
    }
}


void DynamicRO4::addPhaseDynamic(MdKPSolution& solution) const {
    const size_t m {instance_.numConstraints};
    const size_t n {instance_.numItems};

    std::vector<int> remainingCapacities(m);
    for (size_t i = 0; i < m; ++i)
        remainingCapacities[i] = instance_.capacities[i] - solution.totalWeights[i];

    std::vector<bool> permanentlyUnfit(n, false);

    while (true) {
        double maxEfficiency {-1.0};
        size_t itemToAdd {n};

        for (size_t j = 0; j < n; ++j) {
            if (solution.solution.test(j) || permanentlyUnfit[j])
                continue;

            bool fits {true};
            for (size_t i = 0; i < m; ++i) {
                if (instance_.weights[i][j] > remainingCapacities[i]) {
                    fits = false;
                    break;
                }
            }

            if (fits) {
                const double profit {static_cast<double>(instance_.profits[j])};
                double costDenominator {0.0};

                // Calculate EFj = pj / (Sum(rjd / Cd_remaining))
                for (size_t i = 0; i < m; ++i)
                    costDenominator += static_cast<double>(instance_.weights[i][j]) / remainingCapacities[i];

                double efficiency;
                if (costDenominator > 1e-9)
                    efficiency = profit / costDenominator;
                else
                    efficiency = (profit > 1e-9) ? 1e18 : 0.0;

                if (efficiency > maxEfficiency) {
                    maxEfficiency = efficiency;
                    itemToAdd = j;
                }
            } else {
                permanentlyUnfit[j] = true;
            }
        }

        if (itemToAdd < n) {
            solution.solution.set(itemToAdd);
            solution.totalProfit += instance_.profits[itemToAdd];
            for (size_t i = 0; i < m; ++i) {
                solution.totalWeights[i] += instance_.weights[i][itemToAdd];
                remainingCapacities[i] -= instance_.weights[i][itemToAdd];
            }
        } else {
            break;
        }
    }
}


void DynamicRO4::repair(MdKPSolution& solution) const {
    dropPhase(solution);
    // addPhaseSimple(solution);
    addPhaseDynamic(solution);
    solution.isFeasible = true;
}