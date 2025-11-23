#include "ChuBeasleyRO1.h"


ChuBeasleyRO1::ChuBeasleyRO1(const MdKPInstance& instance)
    : instance_(instance)
{
    calculateDualVariables();
    calculatePseudoUtilities();
    prepareSortedIndices();
}


void ChuBeasleyRO1::calculateDualVariables() {
    const std::unique_ptr<operations_research::MPSolver> solver(operations_research::MPSolver::CreateSolver("GLOP"));
    if (!solver) {
        std::cerr << "GLOP solver not available." << std::endl;
        return;
    }

    const double infinity {operations_research::MPSolver::infinity()};

    // 2. Create the decision variables for the LP relaxation.
    // In the relaxation, variables are continuous in the range [0, 1],
    // representing the fractional selection level of each item.
    std::vector<operations_research::MPVariable*> xVars (instance_.numItems);
    for (size_t j = 0; j < instance_.numItems; ++j)
        xVars[j] = solver->MakeNumVar(0.0, 1.0, "x_" + std::to_string(j));

    // 3. Define the constraints.
    // Each row in the weights matrix corresponds to one knapsack constraint.
    std::vector<operations_research::MPConstraint*> constraints;
    for (size_t i = 0; i < instance_.numConstraints; ++i) {
        operations_research::MPConstraint* const constraint {
            solver->MakeRowConstraint(-infinity, instance_.capacities[i], "c_" + std::to_string(i))
        };

        for (size_t j = 0; j < instance_.numItems; ++j)
            constraint->SetCoefficient(xVars[j], instance_.weights[i][j]);

        constraints.push_back(constraint);
    }

    // 4. Define the objective function.
    operations_research::MPObjective* const objective {solver->MutableObjective()};
    for (size_t j = 0; j < instance_.numItems; ++j)
        objective->SetCoefficient(xVars[j], instance_.profits[j]);
    objective->SetMaximization();

    // 5. Solve the LP, extract and return the dual variables.
    const operations_research::MPSolver::ResultStatus status {solver->Solve()};
    if (status == operations_research::MPSolver::OPTIMAL) {
        for (size_t i = 0; i < instance_.numConstraints; ++i)
            duals_.push_back(constraints[i]->dual_value());
    } else {
        std::cerr << "The LP relaxation could not be solved to optimality for Problem " <<
            std::to_string(instance_.instanceNumber) << " - " << instance_.groupName << std::endl;
    }
}


void ChuBeasleyRO1::calculatePseudoUtilities() {
    pseudoUtilities_.resize(instance_.numItems);

    for (size_t j = 0; j < instance_.numItems; ++j) {
        double weightedConsumption = 0.0;
        for (size_t i = 0; i < instance_.numConstraints; ++i)
            weightedConsumption += duals_[i] * instance_.weights[i][j];

        // To avoid division by zero if an item has no weight and all duals are zero.
        // In a well-formed problem, this is highly unlikely.
        if (weightedConsumption > 1e-9)
            pseudoUtilities_[j] = static_cast<double>(instance_.profits[j]) / weightedConsumption;
        else
            pseudoUtilities_[j] = 1e12; // Assign a very high utility to items with profit but zero "cost".
    }
}


void ChuBeasleyRO1::prepareSortedIndices() {
    itemIndicesSortedByUtility_.resize(pseudoUtilities_.size());
    std::iota(itemIndicesSortedByUtility_.begin(), itemIndicesSortedByUtility_.end(), 0);

    // Sort the indices based on the values in pseudoUtilities (descending)
    std::ranges::sort(itemIndicesSortedByUtility_,
          [this](const size_t a, const size_t b) {
              return pseudoUtilities_[a] > pseudoUtilities_[b];
          }
    );
}


void ChuBeasleyRO1::dropPhase(MdKPSolution& solution) const {
    // First, calculate current weights, profit and check feasibility.
    solution.totalWeights.assign(instance_.numConstraints, 0);
    solution.totalProfit = 0;
    for (size_t j = 0; j < instance_.numItems; ++j) {
        if (solution.solution.test(j)) {
            solution.totalProfit += instance_.profits[j];
            for (size_t i = 0; i < instance_.numConstraints; ++i)
                solution.totalWeights[i] += instance_.weights[i][j];
        }
    }

    bool needsRepair {false};
    for (size_t i = 0; i < instance_.numConstraints; ++i) {
        if (solution.totalWeights[i] > instance_.capacities[i]) {
            needsRepair = true;
            break;
        }
    }

    if (!needsRepair) {
        solution.isFeasible = true;
        return;
    }

    // Iterate through items from the lowest utility to highest.
    for (size_t j = instance_.numItems; j-- > 0; ) {
        size_t itemIdx {itemIndicesSortedByUtility_[j]};

        if (solution.solution.test(itemIdx)) {
            solution.solution.reset(itemIdx); // Remove the item.
            solution.totalProfit -= instance_.profits[itemIdx];

            for (size_t i = 0; i < instance_.numConstraints; ++i)
                solution.totalWeights[i] -= instance_.weights[i][itemIdx];

            // Check if feasibility is restored.
            bool isNowFeasible {true};
            for (size_t i = 0; i < instance_.numConstraints; ++i) {
                if (solution.totalWeights[i] > instance_.capacities[i]) {
                    isNowFeasible = false;
                    break;
                }
            }
            if (isNowFeasible) {
                solution.isFeasible = true;
                return;
            }
        }
    }

    solution.isFeasible = true;
}


void ChuBeasleyRO1::addPhase(MdKPSolution& solution) const {
    // Iterate through items from the highest utility to lowest.
    for (size_t j = 0; j < instance_.numItems; ++j) {
        const size_t itemIdx {itemIndicesSortedByUtility_[j]};

        if (!solution.solution.test(itemIdx)) {
            bool canAdd {true};
            for (size_t i = 0; i < instance_.numConstraints; ++i) {
                if (solution.totalWeights[i] + instance_.weights[i][itemIdx] > instance_.capacities[i]) {
                    canAdd = false;
                    break;
                }
            }

            if (canAdd) {
                solution.solution.set(itemIdx);
                solution.totalProfit += instance_.profits[itemIdx];
                for (size_t i = 0; i < instance_.numConstraints; ++i)
                    solution.totalWeights[i] += instance_.weights[i][itemIdx];
            }
        }
    }

    solution.isFeasible = true;
}


void ChuBeasleyRO1::repair(MdKPSolution& solution) const {
    dropPhase(solution);
    addPhase(solution);
}