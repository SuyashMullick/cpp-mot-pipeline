#define CATCH_CONFIG_MAIN
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "mot/hungarian.hpp"
#include "mot/tracker.hpp"
#include "mot/utils.hpp"

TEST_CASE("IoU Computation", "[utils]") {
    mot::BBox a{0, 0, 10, 10};
    mot::BBox b{5, 0, 10, 10};  // Overlap 5x10 = 50. Union = 100+100-50 = 150. IoU = 1/3

    float iou = mot::compute_iou(a, b);
    REQUIRE_THAT(iou, Catch::Matchers::WithinRel(0.333333f, 0.001f));

    mot::BBox c{20, 20, 10, 10};  // No overlap
    REQUIRE(mot::compute_iou(a, c) == 0.0f);
}

TEST_CASE("Hungarian Algorithm", "[core]") {
    mot::Hungarian h;

    // 2x2 matrix
    // 0.8 0.1
    // 0.2 0.9
    // Should match (0,0) and (1,1) if MAX weight.
    std::vector<std::vector<float>> cost = {{0.8f, 0.1f}, {0.2f, 0.9f}};

    auto assignment = h.solve(cost);
    REQUIRE(assignment.size() == 2);
    REQUIRE(assignment[0] == 0);
    REQUIRE(assignment[1] == 1);
}

// Additional tests can be added for Tracker state logic without DNN
