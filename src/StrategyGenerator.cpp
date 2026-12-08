#include "StrategyGenerator.hpp"
#include "MemoryMapper.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace {

template <typename Emit>
void enumerateIndices(const std::vector<int>& shape,
                      const std::vector<int>& loopOrder,
                      int tileSize,
                      Emit emit) {
    std::vector<int> indices(shape.size(), 0);
    std::vector<int> tileStarts(shape.size(), 0);

    std::function<void(size_t)> emitInner =
        [&](size_t depth) {
            if (depth == loopOrder.size()) {
                emit(indices);
                return;
            }

            const int dimension = loopOrder[depth];
            const int end = tileSize == 0
                ? shape[dimension]
                : std::min(tileStarts[dimension] + tileSize, shape[dimension]);
            const int begin = tileSize == 0 ? 0 : tileStarts[dimension];

            for (int value = begin; value < end; ++value) {
                indices[dimension] = value;
                emitInner(depth + 1);
            }
        };

    if (tileSize == 0) {
        emitInner(0);
        return;
    }

    std::function<void(size_t)> emitTiles =
        [&](size_t depth) {
            if (depth == loopOrder.size()) {
                emitInner(0);
                return;
            }

            const int dimension = loopOrder[depth];
            for (int start = 0; start < shape[dimension]; start += tileSize) {
                tileStarts[dimension] = start;
                emitTiles(depth + 1);
            }
        };

    emitTiles(0);
}

}  // namespace

StrategyGenerator::StrategyGenerator(const std::string& strategyName,
                                     const std::vector<int>& dims,
                                     const std::vector<int>& order,
                                     int tileSize)
    : name(strategyName), shape(dims), loopOrder(order), tileSize(tileSize) {
    if (tileSize < 0) {
        throw std::invalid_argument("tile size cannot be negative");
    }

    if (loopOrder.empty()) {
        loopOrder.resize(shape.size());
        std::iota(loopOrder.begin(), loopOrder.end(), 0);
    }

    if (loopOrder.size() != shape.size()) {
        throw std::invalid_argument("loop order must contain each dimension exactly once");
    }

    std::vector<bool> seen(shape.size(), false);
    for (int dimension : loopOrder) {
        if (dimension < 0 || static_cast<size_t>(dimension) >= shape.size() ||
            seen[dimension]) {
            throw std::invalid_argument("loop order must be a permutation of the dimensions");
        }
        seen[dimension] = true;
    }
}

std::string StrategyGenerator::getName() const {
    return name;
}

std::vector<IRInstruction> StrategyGenerator::generate() const {
    std::vector<IRInstruction> irList;
    enumerateIndices(shape, loopOrder, tileSize, [&](const std::vector<int>& indices) {
        int offset = 0;
        for (int value : indices) {
            offset += value;
        }

        irList.emplace_back(OpType::PROG, shape.size(), false, false, 0);
        irList.emplace_back(OpType::EXE, shape.size(), true, false, offset);
    });

    return irList;
}

std::vector<IRInstruction> StrategyGenerator::generateMatrixMultiply() const {
    if (shape.size() != 3 ||
        std::any_of(shape.begin(), shape.end(), [](int dimension) { return dimension <= 0; })) {
        throw std::invalid_argument(
            "matrix multiplication requires three positive loop bounds (i, j, k)");
    }

    std::vector<IRInstruction> irList;
    MemoryMapper mapper;
    irList.emplace_back(OpType::PROG, 0, false, false, 0);

    enumerateIndices(shape, loopOrder, tileSize, [&](const std::vector<int>& indices) {
        const int i = indices[0];
        const int j = indices[1];
        const int k = indices[2];

        const auto aAddress = mapper.map(0, i, k);
        const auto bAddress = mapper.map(1, k, j);
        irList.emplace_back(
            OpType::EXE, std::get<0>(aAddress), true, false, std::get<1>(aAddress));
        irList.emplace_back(
            OpType::EXE, std::get<0>(bAddress), true, false, std::get<1>(bAddress));

        if (k == shape[2] - 1) {
            const auto cAddress = mapper.map(2, i, j);
            irList.emplace_back(
                OpType::EXE, std::get<0>(cAddress), false, true, std::get<1>(cAddress));
        }
    });

    return irList;
}
