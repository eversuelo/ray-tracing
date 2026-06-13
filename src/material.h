// material.h - Propiedades de superficie, independientes de la geometria.
//
// Al separar el Material de la forma (Sphere, y en v2 Triangle/Mesh) el BRDF y
// los integradores operan sobre Material& y no sobre spheres[id]. Esto es lo
// que permite anadir mallas de triangulos sin tocar el sombreado.
#pragma once
#include "vec.h"

enum MaterialType
{
	MAT_DIFFUSE,	// difuso lambertiano (usa albedo c)
	MAT_CONDUCTOR,	// conductor aspero microfacet (usa eta, kappa, alfa)
	MAT_EMISSIVE	// fuente de luz (usa ke)
};

struct Material
{
	Color c;	 // albedo difuso
	Color ke;	 // emision (radiancia para area, intensidad radiante para puntual)
	Color eta;	 // indice de refraccion (conductor)
	Color kappa; // coeficiente de extincion (conductor)
	double alfa; // rugosidad microfacet

	Material(Color c_ = Color(), Color ke_ = Color(), Color eta_ = Color(),
			 Color kappa_ = Color(), double alfa_ = 0.0)
		: c(c_), ke(ke_), eta(eta_), kappa(kappa_), alfa(alfa_) {}

	bool isConductor() const { return eta.x != 0.0; }
	bool isEmissive() const { return ke.x > 0 || ke.y > 0 || ke.z > 0; }

	MaterialType type() const
	{
		if (isEmissive())
			return MAT_EMISSIVE;
		if (isConductor())
			return MAT_CONDUCTOR;
		return MAT_DIFFUSE;
	}
};

// --- Constructores de materiales comunes ---
inline Material Difuso(const Color &albedo) { return Material(albedo); }
inline Material Emisor(const Color &radiancia) { return Material(Color(1, 1, 1), radiancia); }
inline Material Conductor(const Color &eta, const Color &kappa, double alfa)
{
	return Material(Color(), Color(), eta, kappa, alfa);
}

// Parametros opticos tabulados (mismos valores que las escenas de referencia).
inline Material Oro(double alfa = 0.3)
{
	return Conductor(Color(1.66058, 0.88143, 0.521467), Color(9.2282, 6.27077, 4.83803), alfa);
}
inline Material Aluminio(double alfa = 0.3)
{
	return Conductor(Color(0.143245, 0.377423, 1.43919), Color(3.98479, 2.3847, 1.60434), alfa);
}
