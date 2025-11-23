#include "HBDESolver.h"
#include <numeric>   
#include <algorithm> 
#include <limits>    

HBDESolver::HBDESolver(
    const MdKPInstance& instance,
    std::unique_ptr<IRepairStrategy> strategy,
    const int maxIterationsWithNoImprovement
)
    : instance_(instance),
      repairStrategy_(std::move(strategy)),
      population_(instance.populationSize),
      rng_(std::random_device{}()),
      maxIterationsWithNoImprovement_(maxIterationsWithNoImprovement)

{
}

void HBDESolver::mapRepairAndEvaluate(MdKPSolution& solution, const std::vector<double>& continuousVector) {
    solution.solution.reset(); 

    for (size_t j = 0; j < instance_.numItems; ++j) {
        if (continuousVector[j] >= 0.0) {
            solution.solution.set(j);
        }
    }

    repairStrategy_->repair(solution);
}

void HBDESolver::initializePopulation() {
    std::uniform_real_distribution<double> dist(-A_, A_);

    for (size_t i = 0; i < population_.size(); ++i) {
        auto& individual = population_[i];
        individual.Y_continuous.resize(instance_.numItems);

        for (size_t j = 0; j < instance_.numItems; ++j) {
            individual.Y_continuous[j] = dist(rng_);
        }

        mapRepairAndEvaluate(individual.X_binary, individual.Y_continuous);
    }
}

void HBDESolver::selectThreeDistinctIndices(int currentIndex, int& p1, int& p2, int& p3) {
    std::uniform_int_distribution<int> dist(0, static_cast<int>(population_.size()) - 1);
    
    do { p1 = dist(rng_); } while (p1 == currentIndex);
    do { p2 = dist(rng_); } while (p2 == currentIndex || p2 == p1);
    do { p3 = dist(rng_); } while (p3 == currentIndex || p3 == p2 || p3 == p1);
}

MdKPSolution HBDESolver::solve() {

    initializePopulation();

    MdKPSolution bestSolutionSoFar;
    bestSolutionSoFar.totalProfit = -1;
    for (const auto& individual : population_) {
        if (individual.X_binary.totalProfit > bestSolutionSoFar.totalProfit) {
            bestSolutionSoFar = individual.X_binary;
        }
    }

    std::uniform_real_distribution<double> dist_01(0.0, 1.0);
    std::uniform_int_distribution<int> dist_j(0, static_cast<int>(instance_.numItems) - 1);

    int childrenWithoutImprovement {0};
    
    while (childrenWithoutImprovement < maxIterationsWithNoImprovement_) {
        bool generationImproved = false;

        for (size_t i = 0; i < population_.size(); ++i) {
            auto& currentIndividual = population_[i];

            int p1, p2, p3;
            selectThreeDistinctIndices(i, p1, p2, p3);

            const auto& Y_p1 = population_[p1].Y_continuous;
            const auto& Y_p2 = population_[p2].Y_continuous;
            const auto& Y_p3 = population_[p3].Y_continuous;

            std::vector<double> Z_i_continuous(instance_.numItems);
            MdKPSolution U_i_solution;
            
            const int j_rand {dist_j(rng_)}; 

            for (size_t j = 0; j < instance_.numItems; ++j) {
                if (dist_01(rng_) < CR_ || j == j_rand) {
                    double mutant_val = Y_p1[j] + FS_ * (Y_p2[j] - Y_p3[j]);
                    Z_i_continuous[j] = std::clamp(mutant_val, -A_, A_);
                } else {
                    Z_i_continuous[j] = currentIndividual.Y_continuous[j];
                }
            }

            mapRepairAndEvaluate(U_i_solution, Z_i_continuous);
            
            if (U_i_solution.totalProfit > currentIndividual.X_binary.totalProfit) {
                currentIndividual.Y_continuous = Z_i_continuous;
                currentIndividual.X_binary = U_i_solution;

                if (U_i_solution.totalProfit > bestSolutionSoFar.totalProfit) {
                    bestSolutionSoFar = U_i_solution;
                    generationImproved = true;
                }
            }
        } 

        if (generationImproved) {
            childrenWithoutImprovement = 0;
        } else {
            ++childrenWithoutImprovement;
        }
    } 
    
    return bestSolutionSoFar;
}