#pragma once

#include <vector>

namespace mot {

/**
 * @brief Solves the assignment problem using the Hungarian Algorithm.
 *
 * @param cost_matrix normalized cost matrix (N x M).
 * @return std::vector<int> assignment where index is row, value is col. -1 if unassigned.
 */
class Hungarian {
public:
    std::vector<int> solve(const std::vector<std::vector<float>>& cost_matrix);
};

}  // namespace mot
