// sphere.h - Esfera concreta (Shape). Unica primitiva por ahora.
//   En v2, Triangle / Mesh heredaran de Shape de la misma forma.
#pragma once
#include "shape.h"
#include "sampling.h"

class Sphere : public Shape
{
public:
	double r; // radio (0 => fuente puntual / delta)
	Point p;  // centro

	Sphere(double r_, const Point &p_, const Material &m) : Shape(m), r(r_), p(p_) {}

	// Interseccion rayo-esfera; devuelve la t positiva mas cercana, o 0.
	double intersect(const Ray &ray) const override
	{
		Vector op = ray.o - p;
		double opd = op.dot(ray.d);
		double discriminant = opd * opd - op.dot(op) + r * r;
		if (discriminant > 0)
		{
			double t0 = (opd * -1) - sqrt(discriminant);
			double t1 = (opd * -1) + sqrt(discriminant);
			if (t0 > MARGENDEERROR)
				return t0;
			if (t1 > MARGENDEERROR)
				return t1;
		}
		else if (discriminant == 0)
		{
			double t = opd * -1;
			if (t > MARGENDEERROR)
				return t;
		}
		return 0.0;
	}

	Vector normalAt(const Point &x) const override
	{
		Vector n = x - p;
		return n.normalize();
	}

	bool isDelta() const override { return r == 0.0; }
	Point position() const override { return p; }

	// Punto uniforme sobre la superficie (medida de area, pdf = 1/4*pi*r^2).
	SurfaceSample sampleArea() const override
	{
		Vector dir = MEsfera();
		SurfaceSample s;
		s.p = p + dir * r;
		s.n = dir; // normal hacia afuera = direccion desde el centro
		double area = 4.0 * M_PI * r * r;
		s.pdfArea = (area > 0) ? 1.0 / area : 0.0;
		return s;
	}

	// Muestreo por angulo solido: cono de semiangulo asin(r/dist) hacia el centro.
	SolidAngleSample sampleSolidAngle(const Point &x) const override
	{
		SolidAngleSample out;
		Vector W = p - x;
		double dist = W.magnitude();
		if (dist <= r) // el punto esta dentro de la esfera
		{
			out.valid = false;
			out.pdf = 0;
			out.wWorld = Vector();
			return out;
		}
		double maxtheta = asin(r / dist);
		Vector wLocal = MCono(maxtheta);
		W.normalize();
		Vector s, t;
		coordinateSystem(W, s, t);
		out.wWorld = LocalToGlobal(W, s, t, wLocal);
		out.pdf = PAnguloSolido(maxtheta);
		out.valid = true;
		return out;
	}

	double pdfSolidAngle(const Point &x) const override
	{
		double dist = (p - x).magnitude();
		if (dist <= r)
			return 0.0;
		double maxtheta = asin(r / dist);
		return PAnguloSolido(maxtheta);
	}
};
