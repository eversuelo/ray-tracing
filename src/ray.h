// ray.h - Rayo parametrico o + t*d.
#pragma once
#include "vec.h"

class Ray
{
public:
	Point o;
	Vector d;
	Ray() : o(Point()), d(Vector()) {}
	Ray(const Point &o_, const Vector &d_) : o(o_), d(d_) {}
};
