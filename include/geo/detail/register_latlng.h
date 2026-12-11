#pragma once

#include "boost/geometry/geometries/register/point.hpp"
#include <boost/geometry/core/cs.hpp>

#include "geo/latlng.h"
#include "geo/polyline.h"

BOOST_GEOMETRY_REGISTER_POINT_2D(
    geo::latlng, double,
    boost::geometry::cs::spherical_equatorial<boost::geometry::degree>, lng_,
    lat_);

BOOST_GEOMETRY_REGISTER_POINT_3D(
    geo::latlngZ, double,
    boost::geometry::cs::spherical_equatorial<boost::geometry::degree>,
    latlng_.lng_, latlng_.lat_, z_
);
