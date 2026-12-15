#pragma once

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "geo/latlng.h"
#include "geo/polyline.h"

namespace geo {

constexpr int64_t kPolylineMaskBits = 5;
constexpr int64_t kPolylineCurrMask = 0b11111;
constexpr int64_t kPolylineRestMask = ~kPolylineCurrMask;

template <int64_t base, int64_t exp>
constexpr int64_t pow() {
  if constexpr (exp == 0) {
    return 1;
  } else {
    return base * pow<base, exp - 1>();
  }
}

template <int64_t Precision = 5, int64_t PrecisionZ = 0>
struct polyline_encoder {
  static constexpr auto const kPrecision = pow<10, Precision>();
  static constexpr auto const kPrecisionZ = pow<10, PrecisionZ>();

  void reset() {
    last_lat_ = 0;
    last_lng_ = 0;
    last_z_ = 0;
    buf_.clear();
  }

  void push(latlng const& ll) {
    int64_t const lat = std::llrint(ll.lat_ * kPrecision);
    int64_t const lng = std::llrint(ll.lng_ * kPrecision);

    push_difference(lat - last_lat_);
    push_difference(lng - last_lng_);

    last_lat_ = lat;
    last_lng_ = lng;
  }

  void push(latlngZ const& ll) {
    push({ll.lat_, ll.lng_});

    auto const z = std::llrint(ll.z_ * kPrecisionZ);
    push_difference(z - last_z_);
    last_z_ = z;
  }

  bool push_nonzero_diff(latlng const ll, int64_t const simplification = 0) {
    int64_t const lat = std::llrint(ll.lat_ * kPrecision);
    int64_t const lng = std::llrint(ll.lng_ * kPrecision);

    auto const lat_diff = lat - last_lat_;
    auto const lng_diff = lng - last_lng_;
    if (std::abs(lat_diff) > simplification ||
        std::abs(lng_diff) > simplification) {
      push_difference(lat_diff);
      push_difference(lng_diff);
      last_lat_ = lat;
      last_lng_ = lng;
      return true;
    } else {
      return false;
    }
  }

  bool push_nonzero_diff(latlngZ const& ll, int64_t const simplification = 0) {
    if (push_nonzero_diff({ll.lat_, ll.lng_}, simplification)) {
      int64_t const z = std::llrint(ll.z_ * kPrecisionZ);
      push_difference(z - last_z_);
      last_z_ = z;
      return true;
    }
  }

  void push_difference(int64_t diff) {
    auto tmp = static_cast<int64_t>(static_cast<uint64_t>(diff) << 1);
    if (diff < 0) {
      tmp = ~tmp;
    }

    for (auto i = 0ULL; i < sizeof(int64_t) * 8; i += kPolylineMaskBits) {
      auto curr = tmp & kPolylineCurrMask;
      auto rest = tmp & kPolylineRestMask;

      if (rest != 0) {
        curr |= 0x20;
      }

      buf_.push_back(static_cast<char>(curr + 63));
      tmp = tmp >> kPolylineMaskBits;

      if (rest == 0) {
        break;
      }
    }
  }

  int64_t last_lat_{0};
  int64_t last_lng_{0};
  int64_t last_z_{0};
  std::string buf_;
};

template <typename Fn>
auto with_polyline_encoder(int8_t const precision, Fn&& fn) {
  switch (precision) {
    case 0: return fn(polyline_encoder<0>{});
    case 1: return fn(polyline_encoder<1>{});
    case 2: return fn(polyline_encoder<2>{});
    case 3: return fn(polyline_encoder<3>{});
    case 4: return fn(polyline_encoder<4>{});
    case 5: return fn(polyline_encoder<5>{});
    case 6: return fn(polyline_encoder<6>{});
    case 7: return fn(polyline_encoder<7>{});
    default:
      throw std::runtime_error(
          "unsupported precision for polyline encoder. supported are [0, 7]");
  }
}

template <typename Fn>
auto with_polyline_encoder(int8_t const precision, int8_t const precision_z,
                           Fn&& fn) {
  auto const tmp = [&]<int8_t p>(polyline_encoder<p, 0>) {
    switch (precision_z) {
      case 0: return fn(polyline_encoder<p, 0>{});
      case 1: return fn(polyline_encoder<p, 1>{});
      case 2: return fn(polyline_encoder<p, 2>{});
      case 3: return fn(polyline_encoder<p, 3>{});
      case 4: return fn(polyline_encoder<p, 4>{});
      case 5: return fn(polyline_encoder<p, 5>{});
      case 6: return fn(polyline_encoder<p, 6>{});
      case 7: return fn(polyline_encoder<p, 7>{});
      default:
        throw std::runtime_error(
            "unsupported precision (Z-value) for polyline encoder. supported "
            "are [0, 7]");
    }
  };

  return with_polyline_encoder(precision, tmp);
}

template <is_polyline polyline, int64_t Precision = 5, int64_t PrecisionZ = 0>
std::string encode_polyline(polyline const& poly) {
  polyline_encoder<Precision, PrecisionZ> enc;
  for (auto const ll : poly) {
    enc.push(ll);
  }
  return std::move(enc.buf_);
}

template <is_polyline Polyline, int64_t Precision = 5, int64_t PrecisionZ = 0>
Polyline decode_polyline(std::string_view const str) {
  constexpr auto const kPrecision = pow<10, Precision>();
  constexpr auto const kPrecisionZ = pow<10, PrecisionZ>();

  auto const read = [](char const** first, char const* last) {
    int64_t buf{0};
    size_t shift = 0;
    while (*first != last) {
      int64_t curr = (**first) - 63;
      buf |= ((curr & kPolylineCurrMask) << shift);
      ++(*first);
      shift += kPolylineMaskBits;
      if ((curr & 0x20) == 0) {
        break;
      }
    }
    return (buf & 1) ? ~(buf >> 1) : (buf >> 1);
  };

  char const* first = str.data();
  char const* last = str.data() + str.size();
  Polyline polyline;

  auto const decode2d = [&]() {
    int64_t lat{0};
    int64_t lng{0};
    while (first != last) {
      lat += read(&first, last);
      lng += read(&first, last);
      polyline.emplace_back(geo::latlng{static_cast<double>(lat) / kPrecision,
                                        static_cast<double>(lng) / kPrecision});
    }
  };
  auto const decode3d = [&]() {
    int64_t lat{0};
    int64_t lng{0};
    int64_t z{0};
    while (first != last) {
      lat += read(&first, last);
      lng += read(&first, last);
      z += read(&first, last);
      polyline.emplace_back(
          latlngZ{latlng{static_cast<double>(lat) / kPrecision,
                         static_cast<double>(lng) / kPrecision},
                  static_cast<double>(z) / kPrecisionZ});
    }
  };

  if constexpr (is_polyline_helper<Polyline, polyline3d>) {
    decode3d();
  } else {
    decode2d();
  }
  return polyline;
}

}  // namespace geo
