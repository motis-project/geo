#include "doctest/doctest.h"

#include <cstdint>

#include "geo/webmercator.h"

TEST_CASE("latlng to pixel project pixel") {
  using merc256 = geo::webmercator<256>;

  SUBCASE("projects a center point") {
    auto const merc = geo::latlng_to_merc({0, 0});

    CHECK(merc256::merc_to_pixel_x(merc.x_, 0) == 128);
    CHECK(merc256::merc_to_pixel_y(merc.y_, 0) == 128);
  }

  SUBCASE("projects the northeast corner of the world") {
    auto const merc = geo::latlng_to_merc({geo::kMercMaxLatitude, 180});
    CHECK(merc256::merc_to_pixel_x(merc.x_, 0) == 256);
    CHECK(merc256::merc_to_pixel_y(merc.y_, 0) == 0);
  }

  SUBCASE("projects the southwest corner of the world") {
    auto const merc = geo::latlng_to_merc({-geo::kMercMaxLatitude, -180});
    CHECK(merc256::merc_to_pixel_x(merc.x_, 0) == 0);
    CHECK(merc256::merc_to_pixel_y(merc.y_, 0) == 256);
  }
}

TEST_CASE("pixel to latlng unproject pixel") {
  using merc256 = geo::webmercator<256>;

  SUBCASE("reprojects a center point") {
    auto const pos = geo::merc_to_latlng({merc256::pixel_to_merc_x(128, 0),  //
                                          merc256::pixel_to_merc_y(128, 0)});
    CHECK(pos.lat_ == doctest::Approx(0.));
    CHECK(pos.lng_ == doctest::Approx(0.));
  }

  SUBCASE("reprojects the northeast corner of the world") {
    auto const pos = geo::merc_to_latlng({merc256::pixel_to_merc_x(256, 0),  //
                                          merc256::pixel_to_merc_y(0, 0)});
    CHECK(pos.lat_ == doctest::Approx(geo::kMercMaxLatitude));
    CHECK(pos.lng_ == doctest::Approx(180.));
  }

  SUBCASE("reprojects the southwest corner of the world") {
    auto const pos = geo::merc_to_latlng({merc256::pixel_to_merc_x(0, 0),  //
                                          merc256::pixel_to_merc_y(256, 0)});
    CHECK(pos.lat_ == doctest::Approx(-geo::kMercMaxLatitude));
    CHECK(pos.lng_ == doctest::Approx(-180.));
  }
}

TEST_CASE("latlng to merc project merc") {
  constexpr auto kMercWorldLimit = geo::kMercOriginShift;
  {
    auto const merc = geo::latlng_to_merc({50., 30.});
    CHECK(merc.x_ == doctest::Approx(3339584.7238));
    CHECK(merc.y_ == doctest::Approx(6446275.84102));
  }
  {
    auto const merc = geo::latlng_to_merc({geo::kMercMaxLatitude, 180.});
    CHECK(merc.x_ == doctest::Approx(kMercWorldLimit));
    CHECK(merc.y_ == doctest::Approx(kMercWorldLimit));
  }
  {
    auto const merc = geo::latlng_to_merc({-geo::kMercMaxLatitude, -180.});
    CHECK(merc.x_ == doctest::Approx(-kMercWorldLimit));
    CHECK(merc.y_ == doctest::Approx(-kMercWorldLimit));
  }
}

TEST_CASE("merc to latlng unproject merc") {
  constexpr auto kMercWorldLimit = geo::kMercOriginShift;
  {
    auto const pos = geo::merc_to_latlng({3339584.7238, 6446275.84102});
    CHECK(pos.lat_ == doctest::Approx(50.));
    CHECK(pos.lng_ == doctest::Approx(30.));
  }
  {
    auto const pos = geo::merc_to_latlng({kMercWorldLimit, kMercWorldLimit});
    CHECK(pos.lat_ == doctest::Approx(geo::kMercMaxLatitude));
    CHECK(pos.lng_ == doctest::Approx(180.));
  }
  {
    auto const pos = geo::merc_to_latlng({-kMercWorldLimit, -kMercWorldLimit});
    CHECK(pos.lat_ == doctest::Approx(-geo::kMercMaxLatitude));
    CHECK(pos.lng_ == doctest::Approx(-180.));
  }
}

TEST_CASE("webmercator reversible") {
  using proj = geo::webmercator<4096>;

  auto const test = [](auto const& input, auto const z) {
    auto const merc_a = proj::pixel_to_merc(input, z);
    auto const latlng = geo::merc_to_latlng(merc_a);
    auto const merc_b = geo::latlng_to_merc(latlng);
    std::cout << latlng.lat_ << " " << latlng.lng_ << std::endl;

    auto const output_a = proj::merc_to_pixel(merc_a, z);
    auto const output_b = proj::merc_to_pixel(merc_b, z);

    CHECK(merc_a.x_ == doctest::Approx(merc_b.x_));
    CHECK(merc_a.y_ == doctest::Approx(merc_b.y_));
    CHECK(input.x_ == doctest::Approx(output_a.x_).epsilon(1));
    CHECK(input.y_ == doctest::Approx(output_a.y_).epsilon(1));
    CHECK(input.x_ == doctest::Approx(output_b.x_).epsilon(1));
    CHECK(input.y_ == doctest::Approx(output_b.y_).epsilon(1));
  };

  test(geo::pixel_xy{0, 0}, 0);
  test(geo::pixel_xy{50, 0}, 0);
  test(geo::pixel_xy{50, 1}, 0);
  test(geo::pixel_xy{50, 2}, 0);
  test(geo::pixel_xy{100, 0}, 0);
  test(geo::pixel_xy{1000, 0}, 0);
}

TEST_CASE("pixel map size") {
  SUBCASE("tile pyramid") {
    using proj = geo::webmercator<4096>;

    for (auto z = 0U; z <= proj::kMaxZoomLevel; ++z) {
      INFO("zoom level " << z);
      CHECK(proj::map_size(z) == std::pow(2, z) * proj::kTileSize);
    }
  }

  SUBCASE("32bit limit") {
    using proj = geo::webmercator<4096, 21>;

    CHECK(proj::map_size(19) < std::numeric_limits<uint32_t>::max());
    CHECK(proj::map_size(20) - 1 == std::numeric_limits<uint32_t>::max());
    CHECK(proj::map_size(21) > std::numeric_limits<uint32_t>::max());
  }
}

TEST_CASE("zoom levels") {
  using proj = geo::webmercator<4096>;

  auto const northwest = geo::latlng{geo::kMercMaxLatitude, -180.};
  for (auto z = 0U; z <= proj::kMaxZoomLevel; ++z) {
    INFO("northwest @ zoom level " << z);
    auto const px = proj::merc_to_pixel(geo::latlng_to_merc(northwest), z);
    CHECK(px.x_ == 0);
    CHECK(px.y_ == 0);
  }

  auto const southeast = geo::latlng{-geo::kMercMaxLatitude, 180};
  for (auto z = 0U; z <= proj::kMaxZoomLevel; ++z) {
    INFO("southeast @ zoom level " << z);
    auto const px = proj::merc_to_pixel(geo::latlng_to_merc(southeast), z);
    CHECK(px.x_ == proj::map_size(z));
    CHECK(px.y_ == proj::map_size(z));
  }
}

TEST_CASE("xy<int64_t> exact dot / cross") {
  using ixy = geo::xy<std::int64_t>;
  constexpr auto k30 = std::int64_t{1} << 30;

  // Products near 2^60: not representable exactly in double.
  auto const a = ixy{k30 + 1, k30 + 3};
  auto const b = ixy{k30 + 7, k30 - 5};

  auto const dot = a.dot(b);
  static_assert(std::is_same_v<decltype(dot), std::int64_t const>);
  CHECK(dot == (k30 + 1) * (k30 + 7) + (k30 + 3) * (k30 - 5));
  CHECK(dot == 2 * k30 * k30 + 6 * k30 - 8);

  auto const cross = a.cross(b);
  static_assert(std::is_same_v<decltype(cross), std::int64_t const>);
  CHECK(cross == (k30 + 1) * (k30 - 5) - (k30 + 7) * (k30 + 3));
  CHECK(cross == -14 * k30 - 26);

  // Going through double loses the low bits.
  CHECK(static_cast<std::int64_t>(static_cast<double>(dot)) != dot);

  static_assert(ixy{3, 4}.dot(ixy{5, 6}) == 39);
  static_assert(ixy{3, 4}.cross(ixy{5, 6}) == -2);
}

#if defined(__SIZEOF_INT128__)
TEST_CASE("xy<int64_t> cross<__int128>") {
  using ixy = geo::xy<std::int64_t>;
  constexpr auto k40 = std::int64_t{1} << 40;

  // Products near 2^80 overflow int64_t.
  auto const a = ixy{k40 + 1, k40 + 3};
  auto const b = ixy{k40 + 7, k40 - 5};

  auto const big = __int128{k40};
  auto const cross = a.cross<__int128>(b);
  CHECK(cross == (big + 1) * (big - 5) - (big + 7) * (big + 3));
  CHECK(cross == -14 * big - 26);

  auto const dot = a.dot<__int128>(b);
  CHECK(dot == 2 * big * big + 6 * big - 8);

  // Collinear only in exact 128 bit arithmetic.
  CHECK(geo::orientation<__int128>(ixy{0, 0}, ixy{k40, k40 + 1},
                                   ixy{2 * k40, 2 * k40 + 2}) == 0);
  CHECK(geo::orientation<__int128>(ixy{0, 0}, ixy{k40, k40 + 1},
                                   ixy{2 * k40, 2 * k40 + 3}) > 0);
  CHECK(geo::orientation<__int128>(ixy{0, 0}, ixy{k40, k40 + 1},
                                   ixy{2 * k40, 2 * k40 + 1}) < 0);
}
#endif

TEST_CASE("xy<int64_t> orientation") {
  using ixy = geo::xy<std::int64_t>;
  constexpr auto k30 = std::int64_t{1} << 30;

  auto const a = ixy{0, 0};
  auto const b = ixy{10, 0};
  CHECK(geo::orientation(a, b, ixy{5, 1}) > 0);  // left
  CHECK(geo::orientation(a, b, ixy{5, -1}) < 0);  // right
  CHECK(geo::orientation(a, b, ixy{20, 0}) == 0);  // collinear
  CHECK(geo::orientation(a, b, ixy{-3, 0}) == 0);  // collinear

  // Large coordinates, off by one from collinear.
  auto const c = ixy{k30, k30 + 1};
  auto const d = ixy{2 * k30, 2 * k30 + 2};
  CHECK(geo::orientation(a, c, d) == 0);
  CHECK(geo::orientation(a, c, ixy{2 * k30, 2 * k30 + 3}) > 0);
  CHECK(geo::orientation(a, c, ixy{2 * k30, 2 * k30 + 1}) < 0);

  static_assert(geo::orientation(ixy{0, 0}, ixy{1, 0}, ixy{0, 1}) == 1);
  static_assert(geo::orientation(ixy{0, 0}, ixy{1, 0}, ixy{0, -1}) == -1);
  static_assert(geo::orientation(ixy{0, 0}, ixy{1, 0}, ixy{2, 0}) == 0);
}

TEST_CASE("xy<int64_t> operator==") {
  using ixy = geo::xy<std::int64_t>;
  constexpr auto k62 = std::int64_t{1} << 62;

  CHECK(ixy{1, 2} == ixy{1, 2});
  CHECK(ixy{1, 2} != ixy{2, 1});
  CHECK(ixy{k62, -k62} == ixy{k62, -k62});
  CHECK(ixy{k62, -k62} != ixy{k62 + 1, -k62});
  static_assert(ixy{3} == ixy{3, 3});
  static_assert(ixy{3, 4} != ixy{3, 5});
}

TEST_CASE("xy<double> dot / cross unchanged") {
  using dxy = geo::xy<double>;

  auto const check = [](dxy const& a, dxy const& b) {
    auto const dot = a.dot(b);
    auto const cross = a.cross(b);
    static_assert(std::is_same_v<decltype(dot), double const>);
    static_assert(std::is_same_v<decltype(cross), double const>);
    CHECK(dot == a.x_ * b.x_ + a.y_ * b.y_);
    CHECK(cross == a.x_ * b.y_ - b.x_ * a.y_);
  };

  check(dxy{1.5, -2.25}, dxy{3.125, 4.0});
  check(dxy{0.1, 0.2}, dxy{0.3, 0.7});
  check(dxy{3339584.7238, 6446275.84102}, dxy{-1234567.891, 9876543.21});

  CHECK(dxy{1.5, -2.25}.dot(dxy{3.125, 4.0}) == 1.5 * 3.125 + -2.25 * 4.0);
  CHECK(dxy{1.5, -2.25}.cross(dxy{3.125, 4.0}) == 1.5 * 4.0 - 3.125 * -2.25);

  // operator== keeps its epsilon semantics for floating point.
  CHECK(dxy{1.0, 2.0} == dxy{1.0 + 1e-12, 2.0});
  CHECK(dxy{1.0, 2.0} != dxy{1.0 + 1e-6, 2.0});
}
