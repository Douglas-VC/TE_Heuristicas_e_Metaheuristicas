#include "HBDERO3.h"
#include <vector>
#include <numeric>
#include <ranges>
#include <algorithm>

HBDERO3::HBDERO3(const MdKPInstance& instance)
    : instance_(instance)
{
    prepareSortedIndices();
}

void HBDERO3::prepareSortedIndices() {
    const size_t m {instance_.numConstraints};
    const size_t n {instance_.numItems};

    sortedIndicesByConstraint_.resize(m);

    for (size_t i = 0; i < m; ++i) {
        sortedIndicesByConstraint_[i].resize(n);
        std::iota(sortedIndicesByConstraint_[i].begin(), sortedIndicesByConstraint_[i].end(), 0);

        // Calculate utilities for constraint 'i' 
        std::vector<double> utilities(n);
        for (size_t j = 0; j < n; ++j) {
            const double weight {static_cast<double>(instance_.weights[i][j])};
            const int profit {instance_.profits[j]};
            utilities[j] = profit / weight;
        }

        // Sort indices based on descending utility
        std::ranges::sort(sortedIndicesByConstraint_[i],
            [&utilities](const size_t a, const size_t b) {
                return utilities[a] > utilities[b];
            }
        );
    }
}


void HBDERO3::dropPhase(MdKPSolution& solution) const {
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

    // 2. Calculate initial overdraft for all constraints
    std::vector<int> overdraft(m);
    bool isFeasible {true};
    for (size_t i = 0; i < m; ++i) {
        overdraft[i] = solution.totalWeights[i] - instance_.capacities[i];
        if (overdraft[i] > 0)
            isFeasible = false;
    }

    // 3. While unfeasible, remove items with the worst utility for the most violated constraint
    while (!isFeasible) {
        int maxOverdraft {-1};
        size_t k {0}; // Index of most violated constraint
        for(size_t i = 0; i < m; ++i) {
            if (overdraft[i] > maxOverdraft) {
                maxOverdraft = overdraft[i];
                k = i;
            }
        }

        // Find and remove the worst item for constraint 'k'
        bool removed {false};
        for (size_t j = n; j-- > 0; ) {
            const size_t itemIdx {sortedIndicesByConstraint_[k][j]};

            // If item is in the solution, remove it
            if (solution.solution.test(itemIdx)) {
                solution.solution.reset(itemIdx);
                solution.totalProfit -= instance_.profits[itemIdx];

                for (size_t i = 0; i < m; ++i) {
                    const int weight {instance_.weights[i][itemIdx]};
                    solution.totalWeights[i] -= weight;
                    overdraft[i] -= weight;
                }
                removed = true;
                break; // One item removed, re-check for feasibility
            }
        }

        if (!removed)
            break;

        // Re-check feasibility
        isFeasible = true;
        for (size_t i = 0; i < m; ++i) {
            if (overdraft[i] > 0) {
                isFeasible = false;
                break;
            }
        }
    }
}


void HBDERO3::addPhase(MdKPSolution& solution) const {
    const size_t m {instance_.numConstraints};
    const size_t n {instance_.numItems};

    for (size_t itemIdx = 0; itemIdx < n; ++itemIdx) {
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


void HBDERO3::repair(MdKPSolution& solution) const {
    dropPhase(solution);
    addPhase(solution);
    solution.isFeasible = true;
}