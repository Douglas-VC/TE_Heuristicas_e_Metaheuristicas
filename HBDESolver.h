#pragma once

#include <vector>
#include <memory>
#include <random>
#include <string>

#include "mdkp.h" 
#include "repair_operators/IRepairStrategy.h"

struct HBDEIndividual {
    std::vector<double> Y_continuous; 
    MdKPSolution X_binary;        
};

class HBDESolver {
public:
    HBDESolver(
        const MdKPInstance& instance,
        std::unique_ptr<IRepairStrategy> strategy,
        int maxIterationsWithNoImprovement
    );
    MdKPSolution solve();

private:
    void initializePopulation();
    void mapRepairAndEvaluate(MdKPSolution& solution, const std::vector<double>& continuousVector);
    void selectThreeDistinctIndices(int currentIndex, int& p1, int& p2, int& p3);

    const MdKPInstance& instance_;
    std::unique_ptr<IRepairStrategy> repairStrategy_;
    std::vector<HBDEIndividual> population_;
    std::mt19937 rng_;

    const double A_ {5.0};  
    const double FS_ {0.5}; 
    const double CR_ {0.3};

    const int maxIterationsWithNoImprovement_;
};