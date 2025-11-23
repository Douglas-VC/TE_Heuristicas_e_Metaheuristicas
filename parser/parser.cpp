#include "parser.h"

#include <sstream>
#include <iostream>
#include <filesystem>
#include <fstream>

MdKPInstance parseSingleMdKPInstance(
    std::ifstream& infile, const std::string& filename, const int problemIndex)
{
    if (!infile.good()) {
        throw std::runtime_error(
            "Error: Input file stream is not valid before reading problem " +
            std::to_string(problemIndex) + " in " + filename
        );
    }

    MdKPInstance instance;
    instance.instanceNumber = problemIndex;
    std::string line;
    std::stringstream ss;

    // --- 1. Read n, m, and optimal value for this specific problem ---
    if (!(infile >> instance.numItems >> instance.numConstraints >> instance.optimalValue)) {
        throw std::runtime_error(
            "Error: Could not read n, m, optimal_value for problem " +
            std::to_string(problemIndex) + " in " + filename
        );
    }

    if (instance.numItems <= 0 || instance.numConstraints <= 0) {
        throw std::runtime_error(
            "Error: Invalid dimensions (n = " +  std::to_string(instance.numItems) +
            ", m = " + std::to_string(instance.numConstraints) +
            ") for problem " + std::to_string(problemIndex) + " in " + filename
        );
    }

    try {
        instance.profits.resize(instance.numItems);
        instance.capacities.resize(instance.numConstraints);
        instance.weights.resize(instance.numConstraints, std::vector<int>(instance.numItems));
    } catch (const std::bad_alloc& e) {
        throw std::runtime_error(
            std::string("Memory allocation failed (") + e.what() +
            ") for problem " + std::to_string(problemIndex) +
            ". n = " + std::to_string(instance.numItems) +
            ", m = " + std::to_string(instance.numConstraints)
        );
    }

    // --- 2. Read profits (n values) ---
    int count {0};
    while (count < instance.numItems && infile >> instance.profits[count])
        count++;

    if (count != instance.numItems) {
        throw std::runtime_error(
             "Error: Expected " + std::to_string(instance.numItems) +
             " profit values for problem " + std::to_string(problemIndex) +
             ", but read " + std::to_string(count) + " in " + filename
        );
    }

    // --- 3. Read restrictions (m blocks of n values) ---
    for (int i = 0; i < instance.numConstraints; ++i) {
        count = 0;
        while (count < instance.numItems && infile >> instance.weights[i][count])
            count++;

        if (count != instance.numItems) {
            throw std::runtime_error(
                "Error: Expected " + std::to_string(instance.numItems) +
                " restriction values for constraint " + std::to_string(i + 1) +
                " of problem " + std::to_string(problemIndex) +
                ", but read " + std::to_string(count) + " in " + filename
            );
        }
    }

    // --- 4. Read capacities (m values) ---
    count = 0;
     while (count < instance.numConstraints && infile >> instance.capacities[count])
        count++;

    if (count != instance.numConstraints) {
        throw std::runtime_error(
             "Error: Expected " + std::to_string(instance.numConstraints) +
             " capacity values for problem " + std::to_string(problemIndex) +
             ", but read " + std::to_string(count) + " in " + filename
        );
    }

    // Check stream state after reading everything for this instance
    if (infile.fail() && !infile.eof()) { // Allow eof, but not other errors
        throw std::runtime_error(
             "Error: File stream read failure after parsing problem " +
             std::to_string(problemIndex) + " in " + filename
        );
    }

    return instance;
}


std::vector<MdKPInstance> parseMdKPInstancesFromFiles(
    const std::vector<std::string>& baseFilenames, const std::string& instanceDir
) {
    std::vector<MdKPInstance> instances;
    instances.reserve(100);

    std::cout << "Starting instance parsing..." << std::endl;

    for (const std::string& baseFilename : baseFilenames) {
        std::filesystem::path filePath {std::filesystem::path(instanceDir) / (baseFilename + ".txt")};
        std::string fullFilename {filePath.string()};

        std::cout << "\nProcessing file: " << fullFilename << std::endl;

        std::ifstream infile {fullFilename};
        if (!infile.is_open()) {
            std::cerr << "Warning: Could not open file " << fullFilename << ". Skipping." << std::endl;
            continue;
        }

        int numProblemsInFile {0};
        if (!(infile >> numProblemsInFile)) {
            std::cerr << "Error: Could not read the number of problems from " << fullFilename << ". Skipping." << std::endl;
            infile.close();
            continue;
        }

        if (numProblemsInFile <= 0) {
             std::cerr << "Warning: Number of problems reported as " << numProblemsInFile << " in " << fullFilename << ". Skipping." << std::endl;
             infile.close();
             continue;
        }

        std::cout << "  Found " << numProblemsInFile << " problems in this file." << std::endl;

        for (int i = 0; i < numProblemsInFile; ++i) {
            try {
                MdKPInstance currentInstance {parseSingleMdKPInstance(infile, fullFilename, i)};
                currentInstance.groupName = baseFilename;
                instances.push_back(currentInstance);
                std::cout << "    Parsed problem " << i << " (n=" << currentInstance.numItems << ", m=" << currentInstance.numConstraints << ")" << std::endl;
            } catch (const std::runtime_error& e) {
                std::cerr << "Parsing Error in " << fullFilename << ", problem " << i << ": " << e.what() << ". Stopping processing for this file." << std::endl;
                break;
            } catch (const std::exception& e) {
                 std::cerr << "Unexpected Error in " << fullFilename << ", problem " << i << ": " << e.what() << ". Stopping processing for this file." << std::endl;
                 break;
            }
        }

        infile.close();
    }

    std::cout << "\n-----------------------------------------" << std::endl;
    std::cout << "Total instances parsed: " << instances.size() << std::endl;
    std::cout << "-----------------------------------------" << std::endl;

    return instances;
}