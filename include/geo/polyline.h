#pragma once

#include <cassert>
#include <concepts>
#include <vector>

#include "utl/pairwise.h"

#include "geo/latlng.h"

namespace geo {

struct latlngZ {
  latlng latlng_{};
  decltype(latlng::lat_) z_{0};
};
using polyline3d = std::vector<latlngZ>;
using polyline2d = std::vector<latlng>;

template <typename T, typename P>
concept is_polyline_helper = requires(std::remove_cvref_t<T> t, P p) {
  { t.begin() } -> std::convertible_to<decltype(p.begin())>;
  { t.end() } -> std::convertible_to<decltype(p.end())>;
};
template <typename T>
concept is_polyline =
    is_polyline_helper<T, polyline2d> || is_polyline_helper<T, polyline3d>;

template <is_polyline polyline>
double length(polyline const&);

template <is_polyline polyline>
polyline simplify(polyline const&, double);

template <int TileSize, int MaxZoomLevel = 20,
          is_polyline polyline = polyline2d>
polyline simplify(polyline const& line, uint32_t const z) {
  assert(z < MaxZoomLevel);

  struct look_up_table {
    constexpr look_up_table() : values_() {
      constexpr auto kMinPixel = 1;
      for (auto i = 0; i <= MaxZoomLevel; ++i) {
        double shift = (1U << i) * TileSize;
        double b = shift / 2.0;
        double pixel_to_deg = 180. / b;
        double min_deg = kMinPixel * pixel_to_deg;
        values_[i] = min_deg * min_deg;
      }
    }
    double values_[MaxZoomLevel + 1];
  };
  constexpr auto lut = look_up_table{};

  return simplify(line, lut.values[z]);
}

template <is_polyline polyline = polyline2d>
polyline extract(polyline const& p, std::size_t from, std::size_t to) {
  polyline result;
  result.reserve(std::abs(static_cast<int>(from) - static_cast<int>(to)) + 1);
  int const inc = (from < to) ? 1 : -1;
  for (int i = from; i != (static_cast<int>(to) + inc); i += inc) {
    result.push_back(p[i]);
  }
  return result;
}

inline std::vector<double> serialize(polyline2d const& p) {
  std::vector<double> result;
  result.reserve(p.size() * 2);

  for (auto const& ll : p) {
    result.push_back(ll.lat_);
    result.push_back(ll.lng_);
  }

  return result;
}

inline std::vector<double> serialize(polyline3d const& p) {
  std::vector<double> result;
  result.reserve(p.size() * 3);

  for (auto const& ll : p) {
    result.push_back(ll.latlng_.lat_);
    result.push_back(ll.latlng_.lng_);
    result.push_back(ll.z_);
  }

  return result;
}

template <typename polyline, typename Container>
inline polyline deserialize(Container const& container) {
  polyline result;
  if constexpr (is_polyline_helper<polyline, polyline3d>) {
    assert(container.size() % 3 == 0);
    result.reserve(container.size() / 3);
    for (auto i = 0U; i < container.size(); i += 3) {
      result.emplace_back(latlng{container[i], container[i + 1]},
                          container[i + 2]);
    }
  } else {
    assert(container.size() % 2 == 0);
    result.reserve(container.size() / 2);
    for (auto i = 0U; i < container.size(); i += 2) {
      result.emplace_back(container[i], container[i + 1]);
    }
  }

  return result;
}

struct polyline_candidate {
  friend bool operator<(polyline_candidate const& a,
                        polyline_candidate const& b) {
    return a.distance_to_polyline_ < b.distance_to_polyline_;
  }

  double distance_to_polyline_;
  latlng best_;
  std::size_t segment_idx_;
};

template <is_polyline Polyline, typename Candidate = polyline_candidate>
Candidate distance_to_polyline(latlng const& x, Polyline&& polyline) {
  auto min = std::numeric_limits<double>::max();
  auto best = latlng{};
  auto best_segment_idx = 0U;
  auto segment_idx = 0U;
  auto const get = [](auto const& x) {
    if constexpr (is_polyline_helper<Polyline, polyline3d>) {
      return x.latlng_;
    } else {
      return x;
    }
  };
  for (auto const [a, b] : utl::pairwise(polyline)) {
    auto const candidate = closest_on_segment(x, get(a), get(b));
    auto const dist = distance(x, candidate);
    if (dist < min) {
      min = dist;
      best = candidate;
      best_segment_idx = segment_idx;
    }
    ++segment_idx;
  }
  return {min, best, best_segment_idx};
}

template <typename Candidate = polyline_candidate, is_polyline Polyline>
Candidate approx_squared_distance_to_polyline(
    latlng const& x, Polyline&& polyline, double approx_distance_lng_degrees) {
  auto min = std::numeric_limits<double>::max();
  auto best = latlng{};
  auto best_segment_idx = 0U;
  auto segment_idx = 0U;
  auto const get = [](auto const&& x) consteval {
    if constexpr (is_polyline_helper<Polyline, polyline3d>) {
      return latlng{x.lat_, x.lng_};
    } else {
      return x;
    }
  };
  for (auto const [a, b] : utl::pairwise(polyline)) {
    auto const [candidate, squared_dist] = approx_closest_on_segment(
        x, get(a), get(b), approx_distance_lng_degrees);
    if (squared_dist < min) {
      min = squared_dist;
      best = candidate;
      best_segment_idx = segment_idx;
    }
    ++segment_idx;
  }
  return {min, best, best_segment_idx};
}

}  // namespace geo
