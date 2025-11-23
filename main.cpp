#include <string>
#include <future>
#include <format>
#include <cmath>
#include <functional>
#include <memory>
#include <fstream>

#include "mdkp.h"
#include "parser/parser.h"

#include "ChuBeasleyMKPSolver.h"
#include "HBDESolver.h"

#include "repair_operators/ChuBeasleyRO1.h"
#include "repair_operators/HBDERO3.h"
#include "repair_operators/DynamicRO4.h"


constexpr int gaIterations {1000000};
constexpr int hbdeIterations {10000};


struct RunResult {
    double avgTime;
    double avgProfit;
    double stdDevProfit;
    double ratio;
};


struct InstanceResult {
    std::string instanceNumber;
    std::string groupName;
    int optimalValue;

    RunResult resultGA_RO1;
    RunResult resultGA_RO3;
    RunResult resultGA_RO4;
    RunResult resultHBDE_RO1;
    RunResult resultHBDE_RO3;
    RunResult resultHBDE_RO4;
};


bool checkFeasibility(const MdKPInstance& instance, const MdKPSolution& solution) {
    const auto& x {solution.solution};

    for (int i = 0; i < instance.numConstraints; i++) {
        long long weightSum {0};
        for (int j = 0; j < instance.numItems; j++) {
            if (x[j])
                weightSum += instance.weights[i][j];
        }

        if (weightSum > instance.capacities[i]) {
            std::cerr << "\n[FEASIBILITY ERROR] Constraint " << i
                      << " violated: sum = " << weightSum
                      << ", cap = " << instance.capacities[i] << "\n";
            return false;
        }
    }

    long long recomputedProfit {0};
    for (int j = 0; j < instance.numItems; j++) {
        if (x[j])
            recomputedProfit += instance.profits[j];
    }

    if (recomputedProfit != solution.totalProfit) {
        std::cerr << "\n[WARNING] Profit mismatch! Solver: "
                  << solution.totalProfit << " Recomputed: " << recomputedProfit << "\n";
    }

    return true;
}



template <typename SolverType>
RunResult solveInstance(
    const MdKPInstance& instance,
    const std::function<std::unique_ptr<IRepairStrategy>(const MdKPInstance&)> &makeStrategy)

{
    constexpr int numRuns {5};
    double totalProfit {0.0};
    double totalSquaredProfit {0.0};
    double totalDuration {0.0};

    for (size_t i = 0; i < numRuns; ++i) {
        auto start {std::chrono::high_resolution_clock::now()};

        const int numIterationsWithNoImprovement {
            std::is_same_v<SolverType, ChuBeasleyMKPSolver> ? gaIterations : hbdeIterations
        };
        SolverType solver(instance, makeStrategy(instance), numIterationsWithNoImprovement);
        const MdKPSolution finalSolution {solver.solve()};

        if (!checkFeasibility(instance, finalSolution)) {
            std::cerr << "[ERROR] Infeasible solution detected in run " << i << "!\n";
        }

        auto end {std::chrono::high_resolution_clock::now()};
        std::chrono::duration<double, std::milli> elapsed {end - start};

        const auto currentProfit {static_cast<double>(finalSolution.totalProfit)};
        totalProfit += currentProfit;
        totalSquaredProfit += currentProfit * currentProfit;
        totalDuration += elapsed.count();
    }

    const double avgProfit {totalProfit / numRuns};
    const double avgTime {totalDuration / numRuns};
    const double varianceProfit = (numRuns > 1)
        ? (totalSquaredProfit - (totalProfit * totalProfit) / numRuns) / (numRuns - 1)
        : 0.0;
    const double stdDevProfit {std::sqrt(varianceProfit)};
    const double ratio {(avgProfit / instance.optimalValue) * 100.0};

    return RunResult{ avgTime, avgProfit, stdDevProfit, ratio };
}


InstanceResult solveInstanceMultiple(const MdKPInstance& instance) {
    auto makeRO1 {[](const MdKPInstance& inst) { return std::make_unique<ChuBeasleyRO1>(inst); }};
    auto makeRO3 {[](const MdKPInstance& inst) { return std::make_unique<HBDERO3>(inst); }};
    auto makeRO4 {[](const MdKPInstance& inst) { return std::make_unique<DynamicRO4>(inst); }};

    const RunResult resultGA_RO1 {solveInstance<ChuBeasleyMKPSolver>(instance, makeRO1)};
    const RunResult resultGA_RO3 {solveInstance<ChuBeasleyMKPSolver>(instance, makeRO3)};
    const RunResult resultGA_RO4 {solveInstance<ChuBeasleyMKPSolver>(instance, makeRO4)};

    const RunResult resultHBDE_RO1 {solveInstance<HBDESolver>(instance, makeRO1)};
    const RunResult resultHBDE_RO3 {solveInstance<HBDESolver>(instance, makeRO3)};
    const RunResult resultHBDE_RO4 {solveInstance<HBDESolver>(instance, makeRO4)};

    return InstanceResult{
        std::to_string(instance.instanceNumber),
        instance.groupName,
        instance.optimalValue,
        resultGA_RO1,
        resultGA_RO3,
        resultGA_RO4,
        resultHBDE_RO1,
        resultHBDE_RO3,
        resultHBDE_RO4
    };
}


void printResults(const std::vector<InstanceResult>& results) {
    std::cout << "\n--- Averaged Results (5 runs per instance) ---" << std::endl;
    std::cout << "Number of Max Iterations with no Improvement for GA: " << gaIterations << std::endl;
    std::cout << "Number of Max Iterations with no Improvement for HBDE: " << hbdeIterations << std::endl;
    std::cout << std::endl;

    std::cout << std::format(
        "{:^26}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}\n",
        "Instance Info",
        "GA RO1", "GA RO3", "GA RO4",
        "HBDE RO1", "HBDE RO3", "HBDE RO4"
    );

    std::cout << std::format(
        "{:^15} {:^10}  |  "
        "{:^12} {:^10} {:^10}  |  "
        "{:^12} {:^10} {:^10}  |  "
        "{:^12} {:^10} {:^10}  |  "
        "{:^12} {:^10} {:^10}  |  "
        "{:^12} {:^10} {:^10}  |  "
        "{:^12} {:^10} {:^10}\n",
        "Instance", "Optimal",
        "Best", "Std Dev", "Ratio (%)",
        "Best", "Std Dev", "Ratio (%)",
        "Best", "Std Dev", "Ratio (%)",
        "Best", "Std Dev", "Ratio (%)",
        "Best", "Std Dev", "Ratio (%)",
        "Best", "Std Dev", "Ratio (%)"
    );

    double totalGA_RO1AvgTime {0.0};
    double totalGA_RO3AvgTime {0.0};
    double totalGA_RO4AvgTime {0.0};
    double totalHBDE_RO1AvgTime {0.0};
    double totalHBDE_RO3AvgTime {0.0};
    double totalHBDE_RO4AvgTime {0.0};

    for (auto& result : results) {
        auto [instanceNumber, groupName, optimalValue,
              resultGA_RO1, resultGA_RO3, resultGA_RO4,
              resultHBDE_RO1, resultHBDE_RO3, resultHBDE_RO4] {result};

        totalGA_RO1AvgTime += resultGA_RO1.avgTime;
        totalGA_RO3AvgTime += resultGA_RO3.avgTime;
        totalGA_RO4AvgTime += resultGA_RO4.avgTime;

        totalHBDE_RO1AvgTime += resultHBDE_RO1.avgTime;
        totalHBDE_RO3AvgTime += resultHBDE_RO3.avgTime;
        totalHBDE_RO4AvgTime += resultHBDE_RO4.avgTime;

        std::string instanceLabel {std::format("{}_{}", groupName, instanceNumber)};
        std::cout << std::format(
        "{:^15} {:^10}  |  "
        "{:^12} {:^10.2f} {:^10.2f}  |  "
        "{:^12} {:^10.2f} {:^10.2f}  |  "
        "{:^12} {:^10.2f} {:^10.2f}  |  "
        "{:^12} {:^10.2f} {:^10.2f}  |  "
        "{:^12} {:^10.2f} {:^10.2f}  |  "
        "{:^12} {:^10.2f} {:^10.2f}\n",
            instanceLabel, optimalValue,
            resultGA_RO1.avgProfit, resultGA_RO1.stdDevProfit, resultGA_RO1.ratio,
            resultGA_RO3.avgProfit, resultGA_RO3.stdDevProfit, resultGA_RO3.ratio,
            resultGA_RO4.avgProfit, resultGA_RO4.stdDevProfit, resultGA_RO4.ratio,
            resultHBDE_RO1.avgProfit, resultHBDE_RO1.stdDevProfit, resultHBDE_RO1.ratio,
            resultHBDE_RO3.avgProfit, resultHBDE_RO3.stdDevProfit, resultHBDE_RO3.ratio,
            resultHBDE_RO4.avgProfit, resultHBDE_RO4.stdDevProfit, resultHBDE_RO4.ratio
        );
    }

    const double totalTime {totalGA_RO1AvgTime + totalGA_RO3AvgTime + totalGA_RO4AvgTime +
        totalHBDE_RO1AvgTime + totalHBDE_RO3AvgTime + totalHBDE_RO4AvgTime};
    std::cout << std::format(
        "{:^26}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}  |  "
        "{:^34}\n",
        "",
        std::format("GA RO1 Time Ratio: {:.2f} %", totalGA_RO1AvgTime / totalTime * 100.0),
        std::format("GA RO3 Time Ratio: {:.2f} %", totalGA_RO3AvgTime / totalTime * 100.0),
        std::format("GA RO4 Time Ratio: {:.2f} %", totalGA_RO4AvgTime / totalTime * 100.0),
        std::format("HBDE RO1 Time Ratio: {:.2f} %", totalHBDE_RO1AvgTime / totalTime * 100.0),
        std::format("HBDE RO3 Time Ratio: {:.2f} %", totalHBDE_RO3AvgTime / totalTime * 100.0),
        std::format("HBDE RO4 Time Ratio: {:.2f} %", totalHBDE_RO4AvgTime / totalTime * 100.0)
    );
}


void writeResultsToCSV(const std::vector<InstanceResult>& results, const std::string& filename) {
    std::ofstream csv(filename, std::ios::trunc);
    if (!csv.is_open()) {
        std::cerr << "Error: Could not open file " << filename << " for writing." << std::endl;
        return;
    }

    // Helper lambda to write a header block for a specific (Solver, RO) combo
    auto writeHeaderBlock = [&](const std::string& prefix) {
        csv << "," << prefix << "_AvgProfit"
                << "," << prefix << "_StdDev"
                << "," << prefix << "_Ratio_Percent"
                << "," << prefix << "_AvgTime_ms";
    };

    // Write the full header row
    csv << "InstanceName,OptimalValue";
    writeHeaderBlock("GA_RO1");
    writeHeaderBlock("GA_RO3");
    writeHeaderBlock("GA_RO4");
    writeHeaderBlock("HBDE_RO1");
    writeHeaderBlock("HBDE_RO3");
    writeHeaderBlock("HBDE_RO4");
    csv << "\n";

    // Helper lambda to write a result block for a specific (Solver, RO) combo
    auto writeResultBlock = [&](const RunResult& res) {
        csv << "," << res.avgProfit
                << "," << res.stdDevProfit
                << "," << res.ratio
                << "," << res.avgTime;
    };

    // Write all data rows
    for (const auto& res : results) {
        std::string instanceLabel {std::format("{}_{}", res.groupName, res.instanceNumber)};
        csv << instanceLabel << "," << res.optimalValue;

        writeResultBlock(res.resultGA_RO1);
        writeResultBlock(res.resultGA_RO3);
        writeResultBlock(res.resultGA_RO4);
        writeResultBlock(res.resultHBDE_RO1);
        writeResultBlock(res.resultHBDE_RO3);
        writeResultBlock(res.resultHBDE_RO4);
        csv << "\n";
    }

    csv.close();
}


int main(int argc, char* argv[]) {
    const auto startTotal {std::chrono::high_resolution_clock::now()};

    const std::vector<std::string> baseFilenames {"mknapcb3", "mknapcb5", "mknapcb7"};
    const std::string instanceDir {"../instances"};

    const std::vector<MdKPInstance> instances {parseMdKPInstancesFromFiles(baseFilenames, instanceDir)};

    const unsigned int hc {std::thread::hardware_concurrency()};
    const std::ptrdiff_t numThreads {hc ? hc : 1};
    std::counting_semaphore sem {numThreads};

    std::vector<std::future<InstanceResult>> futureResults;
    futureResults.reserve(instances.size());

    for (const auto& instance : instances) {
        sem.acquire();
        futureResults.push_back(
            std::async(std::launch::async, [instance, &sem]() -> InstanceResult {
                struct SemGuard {
                    std::counting_semaphore<> & s;
                    ~SemGuard() { s.release(); }
                } guard{sem};
                return solveInstanceMultiple(instance);
            })
        );
    }

    std::vector<InstanceResult> allResults;
    allResults.reserve(futureResults.size());
    for (auto& fut : futureResults) {
        allResults.push_back(fut.get());
    }

    printResults(allResults);
    const auto outputPath {std::filesystem::path(SOURCE_DIR) / "results.csv"};
    writeResultsToCSV(allResults, outputPath.string());

    const auto endTotal {std::chrono::high_resolution_clock::now()};
    const std::chrono::duration<double, std::milli> elapsed {endTotal - startTotal};
    std::cout << "\nTotal execution time: " << elapsed.count() << " ms\n";

    return 0;
}