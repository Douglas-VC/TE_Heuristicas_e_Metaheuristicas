#ifndef HME_TE_MDKP_INSTANCE_H
#define HME_TE_MDKP_INSTANCE_H

#include <vector>
#include <string>
#include <bitset>


constexpr size_t MAX_ITEMS = 512;
using SolutionBits = std::bitset<MAX_ITEMS>;


struct MdKPInstance {
    std::string groupName;
    int instanceNumber;

    size_t numItems;    // Number of items (n)
    size_t numConstraints;   // Number of constraints (m)
    int optimalValue;
    int populationSize {100}; // Chu and Beasley, 1998

    std::vector<int> profits; // Size: n
    std::vector<int> capacities; // Size: m
    std::vector<std::vector<int>> weights; // Size: m x n
};


struct MdKPSolution {
    int totalProfit {0};
    bool isFeasible {false};

    SolutionBits solution; // Size: n
    std::vector<int> totalWeights; // Size: m

    bool operator<(const MdKPSolution& other) const {
        return totalProfit < other.totalProfit;
    }
};


class Population {
public:
    explicit Population(int size) : individuals_(size) {}

    MdKPSolution& operator[](const size_t index) {
        return individuals_[index];
    }

    const MdKPSolution& operator[](const size_t index) const {
        return individuals_[index];
    }

    [[nodiscard]] size_t size() const noexcept {
        return static_cast<int>(individuals_.size());
    }

    [[nodiscard]] size_t findWorstIndividualIndex() const {
        if (individuals_.empty())
            return 0;

        size_t worst_idx {0};
        for (size_t i = 1; i < individuals_.size(); ++i) {
            if (individuals_[i].totalProfit < individuals_[worst_idx].totalProfit)
                worst_idx = i;
        }
        return static_cast<int>(worst_idx);
    }

    [[nodiscard]] MdKPSolution getBestSolution() const {
        if (individuals_.empty())
            return {};

        const MdKPSolution *best_ind {&individuals_[0]};
        for (size_t i = 1; i < individuals_.size(); ++i) {
            if (individuals_[i].totalProfit > best_ind->totalProfit)
                best_ind = &individuals_[i];
        }
        return *best_ind;
    }

private:
    std::vector<MdKPSolution> individuals_;
};

#endif //HME_TE_MDKP_INSTANCE_H