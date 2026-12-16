#ifndef GEOMETRY_TYPES_H_
#define GEOMETRY_TYPES_H_

#include <boost/geometry/geometries/box.hpp>
#include <boost/geometry/geometries/ring.hpp>
#include <boost/geometry/geometries/polygon.hpp>
#include <boost/geometry/geometries/linestring.hpp>
#include <boost/geometry/geometries/segment.hpp>

#include "App/Model/IBM/Landscape/Map/Points/PointContinuous.h"

using BoxModel = boost::geometry::model::box<PointContinuous>;
using RingModel = boost::geometry::model::ring<PointContinuous>;
using PolygonModel = boost::geometry::model::polygon<PointContinuous>;
using LineStringModel = boost::geometry::model::linestring<PointContinuous>;
using SegmentModel = boost::geometry::model::segment<PointContinuous>;

#endif
