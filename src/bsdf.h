// bsdf.h - Muestreo de la BRDF: dada Wo, genera una direccion Wi.
//   Une la evaluacion (brdf.h) con el muestreo de direcciones (sampling.h).
//   Devuelve la direccion GLOBAL muestreada y reporta pdf (pr) y f_r (fr).
#pragma once
#include "vec.h"
#include "material.h"
#include "brdf.h"
#include "sampling.h"

// WoL: direccion de salida en coordenadas locales (eje z = n).
// n: normal global. Devuelve Wi en coordenadas globales.
inline Vector muestreoBRDF(const Material &m, const Vector &WoL, const Vector &n,
						   double &pr, Color &fr)
{
	Vector s, t;
	coordinateSystem(n, s, t);
	if (m.isConductor())
	{
		Vector Wh = MWh(m.alfa);
		Vector Wi = MakeWr(Wh, WoL);
		Vector WiGlobal = LocalToGlobal(n, s, t, Wi);
		pr = PBRDF(Wh, WoL, m.alfa);
		fr = BRDF(WoL, Wh, Wi, m);
		return WiGlobal;
	}
	Vector WiLocal = MCosHemisferico();
	Vector WiGlobal = LocalToGlobal(n, s, t, WiLocal);
	pr = PCosHemisferico(WiGlobal.dot(n));
	fr = m.c * (1.0 / M_PI);
	return WiGlobal;
}

// Heuristica de potencia (beta = 2) para MIS.
inline double PowerHeuristic(double fPdf, double gPdf)
{
	double f2 = fPdf * fPdf, g2 = gPdf * gPdf;
	double d = f2 + g2;
	return d > 0 ? f2 / d : 0.0;
}
