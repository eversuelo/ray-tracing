// shape.h - Interfaz abstracta de geometria.
//
// Toda primitiva (Sphere hoy; Triangle / Mesh en v2) hereda de Shape e
// implementa:
//   - intersect / normalAt          : trazado de rayos
//   - muestreo como fuente de luz    : area y angulo solido (importancia)
//
// Los integradores y el BRDF NUNCA referencian Sphere directamente: trabajan
// con Shape* y Material&. Para soportar mallas de triangulos en v2 basta con
// crear Triangle : Shape implementando estos metodos virtuales; el resto del
// renderer no cambia.
#pragma once
#include "vec.h"
#include "ray.h"
#include "material.h"

// Muestra de un punto sobre la superficie de una fuente de area.
struct SurfaceSample
{
	Point p;	  // punto muestreado sobre la superficie
	Vector n;	  // normal en ese punto
	double pdfArea; // densidad de probabilidad en medida de area (1/A)
};

// Muestra de una direccion hacia una fuente, en medida de angulo solido.
struct SolidAngleSample
{
	Vector wWorld;	// direccion global desde el punto de sombreado hacia la luz
	double pdf;		// densidad en medida de angulo solido
	bool valid;		// false si el punto esta dentro de la fuente, etc.
};

class Shape
{
public:
	Material mat;

	Shape(const Material &m) : mat(m) {}
	virtual ~Shape() {}

	// Distancia positiva mas cercana, o 0 si no intersecta.
	virtual double intersect(const Ray &r) const = 0;

	// Normal unitaria (hacia afuera) en un punto de la superficie.
	virtual Vector normalAt(const Point &x) const = 0;

	// --- Soporte como fuente de luz ---

	// Verdadero para emisores delta (luz puntual): no tienen area.
	virtual bool isDelta() const = 0;

	// Posicion representativa (centro de la esfera, posicion de la luz puntual).
	virtual Point position() const = 0;

	// Muestreo uniforme de un punto sobre la superficie (medida de area).
	virtual SurfaceSample sampleArea() const = 0;

	// Muestreo de una direccion hacia la fuente (medida de angulo solido).
	virtual SolidAngleSample sampleSolidAngle(const Point &x) const = 0;

	// PDF en angulo solido de muestrear esta fuente desde x.
	virtual double pdfSolidAngle(const Point &x) const = 0;
};
