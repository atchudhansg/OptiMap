#include "CostEstimator.hpp"
#include "StrategyGenerator.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr std::array<int, 3> matrixSizes = {8, 16, 32};
constexpr std::array<int, 4> tileSizes = {0, 4, 8, 16};
constexpr char readmeStart[] = "<!-- OPTIMAP_BENCHMARK_START -->";
constexpr char readmeEnd[] = "<!-- OPTIMAP_BENCHMARK_END -->";

struct BenchmarkResult {
    int size;
    int baselineCost;
    std::string selectedOrder;
    int selectedTileSize;
    int selectedCost;
};

std::string orderName(const std::vector<int>& order) {
    std::string name;
    for (int dimension : order) {
        name.push_back("ijk"[dimension]);
    }
    return name;
}

std::vector<BenchmarkResult> runBenchmarks() {
    CostEstimator estimator;
    std::vector<BenchmarkResult> results;

    for (int size : matrixSizes) {
        const std::vector<int> dimensions = {size, size, size};
        const std::vector<int> baselineOrder = {0, 1, 2};
        StrategyGenerator baselineGenerator(
            "ijk_no_tiling", dimensions, baselineOrder, 0);
        const int baselineCost =
            estimator.estimateCost(baselineGenerator.generateMatrixMultiply());

        BenchmarkResult best = {
            size, baselineCost, "ijk", 0, baselineCost};
        std::vector<int> order = {0, 1, 2};

        do {
            for (int tileSize : tileSizes) {
                if (tileSize >= size) {
                    continue;
                }

                StrategyGenerator generator(
                    orderName(order), dimensions, order, tileSize);
                const int cost =
                    estimator.estimateCost(generator.generateMatrixMultiply());
                if (cost < best.selectedCost) {
                    best.selectedOrder = orderName(order);
                    best.selectedTileSize = tileSize;
                    best.selectedCost = cost;
                }
            }
        } while (std::next_permutation(order.begin(), order.end()));

        results.push_back(best);
    }

    return results;
}

std::string renderTable(const std::vector<BenchmarkResult>& results) {
    std::ostringstream table;
    table << std::fixed << std::setprecision(1);
    table << "| Matrix size (N) | Baseline (`ijk`, no tile) estimated cost "
             "| Best loop order | Tile size | Best estimated cost "
             "| Estimated-cost reduction |\n";
    table << "|---:|---:|---|---:|---:|---:|\n";

    for (const auto& result : results) {
        const double reduction =
            100.0 * (result.baselineCost - result.selectedCost) /
            result.baselineCost;
        table << "| " << result.size << " | " << result.baselineCost << " | `"
              << result.selectedOrder << "` | ";
        if (result.selectedTileSize == 0) {
            table << "none";
        } else {
            table << result.selectedTileSize;
        }
        table << " | " << result.selectedCost << " | " << reduction << "% |\n";
    }

    return table.str();
}

bool updateReadme(const std::string& table) {
    std::ifstream input("README.md");
    if (!input) {
        std::cerr << "Could not open README.md; run this command from the repository root.\n";
        return false;
    }

    std::ostringstream contentsStream;
    contentsStream << input.rdbuf();
    const std::string contents = contentsStream.str();
    const size_t start = contents.find(readmeStart);
    const size_t end = contents.find(readmeEnd);
    if (start == std::string::npos || end == std::string::npos || end < start) {
        std::cerr << "Benchmark table markers were not found in README.md.\n";
        return false;
    }

    const size_t tableStart = start + sizeof(readmeStart) - 1;
    const std::string updated =
        contents.substr(0, tableStart) + "\n" + table +
        contents.substr(end);

    std::ofstream output("README.md", std::ios::trunc);
    if (!output) {
        std::cerr << "Could not write README.md.\n";
        return false;
    }
    output << updated;
    return static_cast<bool>(output);
}

}  // namespace

int main(int argc, char* argv[]) {
    const bool writeReadme = argc == 2 &&
        std::string(argv[1]) == "--update-readme";
    if (argc > 2 || (argc == 2 && !writeReadme)) {
        std::cerr << "Usage: optimap_benchmark [--update-readme]\n";
        return 2;
    }

    const std::string table = renderTable(runBenchmarks());
    if (writeReadme) {
        if (!updateReadme(table)) {
            return 1;
        }
        std::cout << "Updated the benchmark table in README.md.\n";
    } else {
        std::cout << table;
    }
    return 0;
}
