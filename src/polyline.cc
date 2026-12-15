#include "geo/polyline.h"

#include "boost/geometry.hpp"

#include "geo/constants.h"
#include "geo/detail/register_latlng.h"
#include "geo/detail/register_polyline.h"

namespace geo {

template <>
double length<polyline2d>(polyline2d const& p) {
  return boost::geometry::length(p) * kEarthRadiusMeters;
}

template <>
double length<polyline3d>(polyline3d const& p) {
  return boost::geometry::length(p) * kEarthRadiusMeters;
}

template <>
polyline2d simplify<polyline2d>(polyline2d const& p,
                                double const max_distance) {
  polyline2d result;
  boost::geometry::simplify(p, result, max_distance);
  return result;
}

template <>
polyline3d simplify<polyline3d>(polyline3d const& p,
                                double const max_distance) {
  polyline3d result;
  boost::geometry::simplify(p, result, max_distance);
  return result;
}

}  // namespace geo
