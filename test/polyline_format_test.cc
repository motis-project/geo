#include "doctest/doctest.h"

#include <iostream>

#include "geo/latlng.h"
#include "geo/polyline.h"
#include "geo/polyline_format.h"

// the official example from :
// https://developers.google.com/maps/documentation/utilities/polylinealgorithm
TEST_CASE("polyline_encoder_google_coord") {
  geo::polyline_encoder<> enc;
  enc.push_difference(-179.9832104 * geo::polyline_encoder<>::kPrecision);
  CHECK("`~oia@" == enc.buf_);

  auto const line = geo::decode_polyline<geo::polyline2d>("`~oia@");
  REQUIRE(1 == line.size());
  CHECK(-179.98321 == line[0].lat_);
  CHECK(0 == line[0].lng_);
}

TEST_CASE("path_polyline2d_format_test_google_polyline") {
  geo::polyline2d original{{38.5, -120.2}, {40.7, -120.95}, {43.252, -126.453}};

  auto const encoded = geo::encode_polyline<geo::polyline2d>(original);
  CHECK("_p~iF~ps|U_ulLnnqC_mqNvxq`@" == encoded);

  auto const decoded = geo::decode_polyline<geo::polyline2d>(encoded);
  CHECK(original == decoded);
}

TEST_CASE("path_polyline3d_format_test_heremaps_polyline") {
  geo::polyline3d original{{{50.10228, 8.69821}, 50.1022},
                           {{50.10201, 8.69567}, 50.1020},
                           {{50.10063, 8.69150}, 50.1006},
                           {{50.09878, 8.68752}, 50.0987}};

  auto enc = geo::polyline_encoder<5>{};
  auto enc2 = geo::polyline_encoder<4>{};

  enc.push(geo::latlng{50.10228, 8.69821});
  std::cout << enc.buf_ << std::endl;
  enc.reset();

  enc.push(geo::latlng{50.10201, 8.69567});
  std::cout << enc.buf_ << std::endl;
  enc.reset();

  enc.push(geo::latlng{50.10063, 8.69150});
  std::cout << enc.buf_ << std::endl;
  enc.reset();

  enc.push(geo::latlng{50.09878, 8.68752});
  std::cout << enc.buf_ << std::endl;
  enc.reset();

  auto const encoded = geo::encode_polyline<geo::polyline3d, 5, 4>(original);
  CHECK("grxpHyzat@{pq]t@zNBrG`YZpJzWd@" == encoded);

  auto const decoded = geo::decode_polyline<geo::polyline3d, 5, 4>(encoded);
  REQUIRE(original.size() == decoded.size());
  for (auto i = 0U; i < decoded.size(); ++i) {
    CHECK(original[i].latlng_ == decoded[i].latlng_);
    CHECK(original[i].z_ == decoded[i].z_);
  }
}

TEST_CASE("polyline2d_format_precision_6") {
  geo::polyline2d original{
      {49.4859, -119.588}, {49.4858, -119.588}, {49.4859, -119.591}};

  auto const encoded = geo::encode_polyline<geo::polyline2d, 6>(original);
  CHECK("wckk}A~habcFfE?gEnzD" == encoded);

  auto const decoded = geo::decode_polyline<geo::polyline2d, 6>(encoded);
  CHECK(original == decoded);
}

TEST_CASE("polyline2d_format_precision_7_overflow") {
  geo::polyline2d original{
      {49.4859, -119.588}, {49.4858, -119.588}, {49.4859, -119.591}};

  auto const encoded = geo::encode_polyline<geo::polyline2d, 7>(original);
  auto const decoded = geo::decode_polyline<geo::polyline2d, 7>(encoded);
  CHECK(original == decoded);
}