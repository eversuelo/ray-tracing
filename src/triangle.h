// triangle.h - Triangulo concreto (Shape).
//   Primitiva basica para mallas de triangulos (v2).
//   Implementa la interfaz Shape con:
//     - intersect() usando Möller–Trumbore
//     - normalAt() con normal por cara o interpolada (sombreado suave)
//     - sampleArea() con muestreo baricentrico uniforme
//     - sampleSolidAngle() / pdfSolidAngle() por conversion area->angulo solido
#pragma once
#include "shape.h"
#include "sampling.h"

class Triangle : public Shape
{
public:
	// Vertices
	Point v0, v1, v2;

	// Normales por vertice (para sombreado suave).
	// Si no se proporcionan, se usa la normal geometrica del plano.
	Vector n0, n1, n2;
	bool smoothShading;

	// Aristas y normal geometrica precalculadas.
	Vector edge1, edge2;
	Vector faceNormal;
	double area;

	// Constructor con normal por cara (facetado).
	Triangle(const Point &a, const Point &b, const Point &c, const Material &m)
		: Shape(m), v0(a), v1(b), v2(c), smoothShading(false)
	{
		precompute();
		n0 = n1 = n2 = faceNormal;
	}

	// Constructor con normales por vertice (sombreado suave).
	Triangle(const Point &a, const Point &b, const Point &c,
			 const Vector &na, const Vector &nb, const Vector &nc,
			 const Material &m)
		: Shape(m), v0(a), v1(b), v2(c), n0(na), n1(nb), n2(nc), smoothShading(true)
	{
		precompute();
	}

	// Interseccion rayo-triangulo con Möller–Trumbore.
	// Devuelve la t positiva mas cercana, o 0 si no intersecta.
	double intersect(const Ray &ray) const override
	{
		Vector pvec = ray.d % edge2; // cross(d, edge2)
		double det = edge1.dot(pvec);

		// Si el determinante es ~0 el rayo es paralelo al triangulo.
		if (det > -MARGENDEERROR && det < MARGENDEERROR)
			return 0.0;

		double invDet = 1.0 / det;

		Vector tvec = ray.o - v0;
		double u = tvec.dot(pvec) * invDet;
		if (u < 0.0 || u > 1.0)
			return 0.0;

		Vector qvec = tvec % edge1; // cross(tvec, edge1)
		double v = ray.d.dot(qvec) * invDet;
		if (v < 0.0 || u + v > 1.0)
			return 0.0;

		double t = edge2.dot(qvec) * invDet;
		if (t > MARGENDEERROR)
			return t;

		return 0.0;
	}

	// Normal en un punto de la superficie.
	// Con sombreado suave: interpola las normales por vertice usando
	// coordenadas baricentricas. Sin sombreado suave: devuelve la normal
	// geometrica del plano.
	Vector normalAt(const Point &x) const override
	{
		if (!smoothShading)
			return faceNormal;

		// Calcular coordenadas baricentricas del punto x en el triangulo.
		Vector v0x = x - v0;
		double d00 = edge1.dot(edge1);
		double d01 = edge1.dot(edge2);
		double d11 = edge2.dot(edge2);
		double d20 = v0x.dot(edge1);
		double d21 = v0x.dot(edge2);
		double denom = d00 * d11 - d01 * d01;
		if (denom == 0.0)
			return faceNormal;
		double invDenom = 1.0 / denom;
		double u = (d11 * d20 - d01 * d21) * invDenom;
		double v = (d00 * d21 - d01 * d20) * invDenom;
		double w = 1.0 - u - v;

		// Interpolar normales por vertice.
		Vector nInterp = n0 * w + n1 * u + n2 * v;
		return nInterp.normalize();
	}

	// Un triangulo nunca es una fuente delta.
	bool isDelta() const override { return false; }

	// Posicion representativa: centroide del triangulo.
	Point position() const override
	{
		return Point((v0.x + v1.x + v2.x) / 3.0,
					 (v0.y + v1.y + v2.y) / 3.0,
					 (v0.z + v1.z + v2.z) / 3.0);
	}

	// Muestreo uniforme de un punto sobre la superficie del triangulo.
	// Usa muestreo baricentrico: si xi1, xi2 ~ U(0,1):
	//   u = 1 - sqrt(xi1),  v = xi2 * sqrt(xi1)
	// produce distribucion uniforme sobre el triangulo.
	SurfaceSample sampleArea() const override
	{
		double xi1 = rnd(), xi2 = rnd();
		double su = sqrt(xi1);
		double u = 1.0 - su;
		double v = xi2 * su;
		double w = 1.0 - u - v;

		SurfaceSample s;
		s.p = v0 * w + v1 * u + v2 * v;

		// Normal en el punto muestreado.
		if (smoothShading)
		{
			Vector nInterp = n0 * w + n1 * u + n2 * v;
			s.n = nInterp.normalize();
		}
		else
		{
			s.n = faceNormal;
		}

		s.pdfArea = (area > 0) ? 1.0 / area : 0.0;
		return s;
	}

	// Muestreo por angulo solido: conversion area -> angulo solido.
	// Muestrea un punto sobre la superficie y convierte la pdf de area
	// a pdf de angulo solido usando el jacobiano |cos(theta')| / dist^2.
	SolidAngleSample sampleSolidAngle(const Point &x) const override
	{
		SolidAngleSample out;

		SurfaceSample ss = sampleArea();
		Vector wi = ss.p - x;
		double dist2 = wi.dot(wi);
		double dist = sqrt(dist2);

		if (dist < MARGENDEERROR)
		{
			out.valid = false;
			out.pdf = 0;
			out.wWorld = Vector();
			return out;
		}

		wi = wi * (1.0 / dist); // normalizar

		// Coseno entre la normal de la superficie y la direccion incidente.
		double cosTheta = fabs(ss.n.dot(wi * -1.0));

		if (cosTheta < MARGENDEERROR)
		{
			out.valid = false;
			out.pdf = 0;
			out.wWorld = Vector();
			return out;
		}

		out.wWorld = wi;
		// Conversion area -> angulo solido: pdf_sa = pdf_area * dist^2 / |cos(theta')|
		out.pdf = ss.pdfArea * dist2 / cosTheta;
		out.valid = true;
		return out;
	}

	// PDF en angulo solido de muestrear esta fuente desde x.
	double pdfSolidAngle(const Point &x) const override
	{
		if (area <= 0)
			return 0.0;

		// Calculamos la pdf de area (1/area) y convertimos a angulo solido.
		// Necesitamos el punto mas cercano en el triangulo al rayo,
		// pero como es para la pdf evaluada en una direccion ya muestreada,
		// usamos el centroide como aproximacion.
		Point centroid = position();
		Vector wi = centroid - x;
		double dist2 = wi.dot(wi);
		double dist = sqrt(dist2);
		if (dist < MARGENDEERROR)
			return 0.0;
		wi = wi * (1.0 / dist);
		double cosTheta = fabs(faceNormal.dot(wi * -1.0));
		if (cosTheta < MARGENDEERROR)
			return 0.0;
		return (1.0 / area) * dist2 / cosTheta;
	}

private:
	void precompute()
	{
		edge1 = v1 - v0;
		edge2 = v2 - v0;
		Vector cross = edge1 % edge2; // cross product
		double len = cross.magnitude();
		area = 0.5 * len;
		if (len > 0)
			faceNormal = cross * (1.0 / len);
		else
			faceNormal = Vector(0, 1, 0); // degenerado
	}
};
