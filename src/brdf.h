// brdf.h - Modelos de reflectancia (difuso y conductor aspero microfacet).
//
// Todo opera en coordenadas LOCALES con la normal en (0,0,1) y recibe el
// Material por referencia (no spheres[id]). Distribucion de microfacet:
// Beckmann con termino de sombreado-enmascaramiento de Smith (aprox. de
// Schlick-Beckmann) y Fresnel para conductores.
#pragma once
#include "vec.h"
#include "material.h"

// Indice de refraccion del medio incidente (vacio/aire).
static const double indiceMedio = 1.0;

// --- Geometria local respecto a la normal (0,0,1) ---
inline double LocalCostheta(const Vector &Wh) { return Wh.z; }
inline double LocalSintheta(const Vector &Wh)
{
	double c = LocalCostheta(Wh);
	return sqrt(fmax(0.0, 1 - c * c));
}
inline double LocalTangente(const Vector &Wh) { return LocalSintheta(Wh) / LocalCostheta(Wh); }

// Termino de enmascaramiento de Smith para una direccion (aprox. de Beckmann).
inline double G1(const Vector &V, const Vector &Wh, double alfa)
{
	Vector n = Vector(0, 0, 1);
	double xPositiv = xPositiva(V.dot(Wh) / V.dot(n));
	double a = 1.0 / (alfa * LocalTangente(V));
	if (a < 1.6)
		return ((3.535 * a + 2.181 * n2(a)) / (1 + 2.276 * a + 2.577 * n2(a))) * xPositiv;
	return 1.0 * xPositiv;
}

inline double G(const Vector &Wi, const Vector &Wo, const Vector &Wh, double alfa)
{
	return G1(Wi, Wh, alfa) * G1(Wo, Wh, alfa);
}

// Distribucion de normales de microfacet (Beckmann).
inline double D(const Vector &Wh, double alfa)
{
	return (xPositiva(Wh.z) / (M_PI * n2(alfa) * n4(LocalCostheta(Wh)))) *
		   exp(-1 * (n2(LocalTangente(Wh))) / n2(alfa));
}

// --- Fresnel para conductores (por componente RGB) ---
inline Vector Fresnel(const Vector &etan, const Vector &kappan, double theta)
{
	Vector eta = etan * (1.0 / indiceMedio);
	Vector kappa = kappan * (1.0 / indiceMedio);
	Vector sintheta = Vector(sin(theta), sin(theta), sin(theta));
	Vector A2B2 = ((eta.mult(eta) - kappa.mult(kappa) - sintheta).mult(eta.mult(eta) - kappa.mult(kappa) - sintheta) +
				   eta.mult(eta).mult(kappa).mult(kappa) * 4)
					  .root();
	Vector A = ((A2B2 + (eta.mult(eta)) - kappa.mult(kappa) - sintheta) * 0.5).root();
	Vector costheta = Vector(cos(theta), cos(theta), cos(theta));
	Vector numUpDown = A2B2 + costheta.mult(costheta) - (costheta.mult(A)) * 2;
	Vector denUpDown = A2B2 + costheta.mult(costheta) + (costheta.mult(A)) * 2;
	Vector rUpDown = numUpDown.division(denUpDown);
	Vector numP = A2B2.mult(costheta).mult(costheta) + sintheta.mult(sintheta).mult(sintheta).mult(sintheta) -
				  (costheta.mult(A)).mult(sintheta).mult(sintheta) * 2;
	Vector denP = A2B2.mult(costheta).mult(costheta) + sintheta.mult(sintheta).mult(sintheta).mult(sintheta) +
				  (costheta.mult(A)).mult(sintheta).mult(sintheta) * 2;
	Vector rParallel = rUpDown.mult(numP.division(denP));
	return (rUpDown + rParallel) * 0.5;
}

// Evaluacion de la BRDF f_r(Wo, Wi). Wh es la normal de microfacet (semivector).
// Para difuso, Wh se ignora.
inline Color BRDF(const Vector &Wo, const Vector &Wh, const Vector &Wi, const Material &m)
{
	if (m.isConductor())
	{
		Vector normal = Vector(0, 0, 1);
		if (normal.dot(Wo) < 0 || normal.dot(Wi) < 0)
			return Color(); // direccion bajo el hemisferio
		Vector F = Fresnel(m.eta, m.kappa, acos(Wi.dot(Wh)));
		double Gval = G(Wi, Wo, Wh, m.alfa);
		double Dval = D(Wh, m.alfa);
		double denominador = 4 * fabs(normal.dot(Wi)) * fabs(normal.dot(Wo));
		return F * (Gval * Dval) * (1.0 / denominador);
	}
	// difuso lambertiano
	return m.c * (1.0 / M_PI);
}

// PDF del muestreo de microfacet (en angulo solido sobre Wi).
inline double PBRDF(const Vector &Wh, const Vector &Wo, double alfa)
{
	Vector normal = Vector(0, 0, 1);
	return (D(Wh, alfa) * Wh.dot(normal)) / (4 * fabs(Wo.dot(Wh)));
}
