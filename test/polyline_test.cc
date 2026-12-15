#include "doctest/doctest.h"

#include <cmath>

#include "geo/constants.h"
#include "geo/latlng.h"

#include "geo/polyline.h"

using namespace geo;

TEST_CASE("polylineDistanceToPolyline_pointBeforeLine_getStartPoint") {
  auto const test_point = latlng{-1.0F, 0.0F};
  {
    auto const graph = polyline2d{{0.0F, 0.0F}, {1.0F, 0.0F}};

    auto const closest = distance_to_polyline(test_point, graph);

    auto const start_coordinate = graph.front();
    CHECK(closest.distance_to_polyline_ ==
          distance(test_point, start_coordinate));
    CHECK(closest.best_ == start_coordinate);
  }
  {
    auto const graph = polyline3d{{{0.0F, 0.0F}, 1.0F}, {{1.0F, 0.0F}, 0.0F}};
    auto const closest = distance_to_polyline(test_point, graph);

    auto const start_coordinate = graph.front().latlng_;
    CHECK(closest.distance_to_polyline_ ==
          distance(test_point, start_coordinate));
    CHECK(closest.best_ == start_coordinate);
  }
}

TEST_CASE("polylineDistanceToPolyline_pointAfterLine_getEndPoint") {
  auto const graph = polyline2d{{0.0F, 0.0F}, {1.0F, 0.0F}};
  auto const test_point = latlng{2.0F, 0.0F};

  auto const closest = distance_to_polyline(test_point, graph);

  auto const end_coordinate = graph.back();
  CHECK(closest.segment_idx_ == 0);
  CHECK(closest.distance_to_polyline_ == distance(test_point, end_coordinate));
  CHECK(closest.best_ == end_coordinate);
}

TEST_CASE("polylineDistanceToPolyline_pointOnLine_getPointOnLine") {
  auto const graph =
      polyline2d{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}};
  auto const test_point = latlng{0.5F, 0.0F};

  auto const closest = distance_to_polyline(test_point, graph);

  CHECK(closest.distance_to_polyline_ < kEpsilon);
  CHECK(closest.segment_idx_ == 0);
  CHECK(distance(closest.best_, test_point) < kEpsilon);
}

TEST_CASE("polylineDistanceToPolyline_pointNotOnLine_getClosestPoint") {
  auto const graph =
      polyline2d{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F}};
  auto const test_point = latlng{0.75F, 0.5F};

  auto const closest = distance_to_polyline(test_point, graph);

  auto const best = latlng{1.0F, 0.5F};
  CHECK(closest.segment_idx_ == 1);
  CHECK(std::abs(distance(test_point, best) -
                 distance(test_point, closest.best_)) < kEpsilon);
  CHECK(std::abs(closest.distance_to_polyline_ - distance(test_point, best)) <
        kEpsilon);
  CHECK(distance(closest.best_, best) < kEpsilon);
}

TEST_CASE(
    "polylineSplitPolyline_multipleCoordinates_getCorrectSegmentsForEach") {
  auto const graph =
      polyline2d{{0.0F, 0.0F}, {1.0F, 0.0F}, {1.0F, 1.0F}, {0.0F, 1.0F},
                 {0.4F, 1.4F}, {1.4F, 1.4F}, {1.4F, 0.4F}, {0.4F, 0.4F}};
  auto const test_entries =
      std::vector<std::tuple<geo::latlng, geo::latlng, std::size_t>>{
          {{0.99F, 0.95F}, {1.0F, 0.95F}, 1U},
          {{0.9F, 1.01F}, {0.9F, 1.0F}, 2U},
          {{0.6F, 0.9F}, {0.6F, 1.0F}, 2U},
          {{0.41F, 1.39F}, {0.41F, 1.40F}, 4U},
          {{1.0F, 1.5F}, {1.0F, 1.4F}, 4U},
          {{1.39F, 1.4F}, {1.39F, 1.4F}, 4U},
          {{1.41F, 0.6F}, {1.4F, 0.6F}, 5U},
  };

  for (auto const& test_entry : test_entries) {
    auto const& [test_point, expected_point, expected_segment] = test_entry;

    auto const closest = distance_to_polyline(test_point, graph);

    CHECK(closest.segment_idx_ == expected_segment);
    CHECK(distance(closest.best_, expected_point) < 2 * kEpsilon);
  }
}

TEST_CASE("polyline_serialize_deseralize") {
  {
    auto const original =
        polyline2d{{38.5, -120.2}, {40.7, -120.95}, {43.252, -126.453}};
    auto const serialized = serialize(original);

    REQUIRE(original.size() * 2 == serialized.size());
    for (auto i = 0U; i < original.size(); ++i) {
      CHECK(original[i].lat_ == serialized[2 * i]);
      CHECK(original[i].lng_ == serialized[2 * i + 1]);
    }

    auto const deserialized = deserialize<polyline2d>(serialized);
    REQUIRE(original.size() == deserialized.size());
    for (auto i = 0U; i < original.size(); ++i) {
      CHECK(original[i] == deserialized[i]);
    }
  }

  {
    auto const original = polyline3d{{{50.10228, 8.69821}, 50},
                                     {{50.10201, 8.69567}, 51},
                                     {{50.10063, 8.69150}, 52},
                                     {{50.09878, 8.68752}, 53}};
    auto const serialized = serialize(original);

    REQUIRE(original.size() * 3 == serialized.size());
    for (auto i = 0U; i < original.size(); ++i) {
      CHECK(original[i].latlng_ ==
            latlng{serialized[3 * i], serialized[3 * i + 1]});
      CHECK(original[i].z_ == serialized[3 * i + 2]);
    }

    auto const deserialized = deserialize<polyline3d>(serialized);
    REQUIRE(original.size() == deserialized.size());
    for (auto i = 0U; i < original.size(); ++i) {
      CHECK(original[i].latlng_ == deserialized[i].latlng_);
      CHECK(original[i].z_ == deserialized[i].z_);
    }
  }
}

TEST_CASE("polyline_simplify") {
  {
    auto const original = polyline2d{{50.1234, 8.1234},
                                     {49.0000, 7.0000},
                                     {51.1234, 8.1234},
                                     {51.1234, 9.1234},
                                     {50.1234, 9.1234}};

    auto const simplified = simplify(original, 0.01);

    auto const expected = polyline2d{{50.1234, 8.1234},
                                     {49.0000, 7.0000},
                                     {51.1234, 8.1234},
                                     {50.1234, 9.1234}};
    REQUIRE(expected.size() == simplified.size());
    for (auto i = 0U; i < expected.size(); ++i) {
      CHECK(expected[i] == simplified[i]);
    }
  }

  {
    auto const original = polyline3d{{{50.1234, 8.1234}, 0.0},
                                     {{49.0000, 7.0000}, 0.0},
                                     {{51.1234, 8.1234}, 2.0},
                                     {{51.1234, 9.1234}, 1.0},
                                     {{50.1234, 9.1234}, 0.0}};

    auto const simplified = simplify(original, 0.01);

    auto const expected = polyline3d{{{50.1234, 8.1234}, 0.0},
                                     {{49.0000, 7.0000}, 0.0},
                                     {{51.1234, 8.1234}, 2.0},
                                     {{50.1234, 9.1234}, 0.0}};

    REQUIRE(expected.size() == simplified.size());
    for (auto i = 0U; i < expected.size(); ++i) {
      CHECK(expected[i].latlng_ == simplified[i].latlng_);
      CHECK(expected[i].z_ == simplified[i].z_);
    }
  }
}
