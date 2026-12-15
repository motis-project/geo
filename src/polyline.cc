#include "geo/polyline.h"

#include "boost/geometry.hpp"

#include "geo/constants.h"
#include "geo/detail/register_latlng.h"
#include "geo/detail/register_polyline.h"

namespace geo {

template <is_polyline polyline>
double length(polyline const& p) {
  return boost::geometry::length(p) * kEarthRadiusMeters;
}

template <is_polyline polyline>
polyline simplify(polyline const& p, double const max_distance) {
  polyline result;
  boost::geometry::simplify(p, result, max_distance);
  return result;
}

template <is_polyline polyline>
polyline extract(polyline const& p, size_t const from, size_t const to) {
  polyline result;
  result.reserve(std::abs(static_cast<int>(from) - static_cast<int>(to)) + 1);
  int const inc = (from < to) ? 1 : -1;
  for (int i = from; i != (static_cast<int>(to) + inc); i += inc) {
    result.push_back(p[i]);
  }
  return result;
}

}  // namespace geo
