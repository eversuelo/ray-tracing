// sampling.h - Muestreo de direcciones y sus densidades (pdf).
//
// Todas las funciones devuelven direcciones en coordenadas LOCALES (eje z = n)
// salvo que se indique lo contrario, y usan el RNG thread-safe rnd().
#pragma once
#include "vec.h"
#include "rng.h"

// -------- Muestreo uniforme sobre la esfera completa (4pi sr) --------
inline Vector MEsfera()
{
	double xiphi = rnd();
	double xiteta = rnd();
	double theta = acos(1 - 2 * xiteta);
	double phi = 2 * M_PI * xiphi;
	return MakeVector(theta, phi);
}
inline double PEsfera() { return 1.0 / (4.0 * M_PI); }

// -------- Muestreo uniforme sobre el hemisferio superior (2pi sr) --------
inline Vector MHemisferio()
{
	double xiphi = rnd();
	double xiteta = rnd();
	double theta = acos(1 - xiteta); // cos(theta) = 1 - xi  en [0,1]
	double phi = 2 * M_PI * xiphi;
	return MakeVector(theta, phi);
}
inline double PHemisferio() { return 1.0 / (2.0 * M_PI); }

// -------- Muestreo coseno-hemisferico --------
inline Vector MCosHemisferico()
{
	double xiphi = rnd();
	double xiteta = rnd();
	double theta = acos(sqrt(1 - xiteta));
	double phi = 2 * M_PI * xiphi;
	return MakeVector(theta, phi);
}
inline double PCosHemisferico(double costheta) { return (1.0 / M_PI) * costheta; }

// -------- Muestreo dentro de un cono (para angulo solido de esferas) --------
inline Vector MCono(double maxtheta)
{
	double xiphi = rnd();
	double xiteta = rnd();
	double theta = acos((1 - xiteta) + (xiteta * cos(maxtheta)));
	double phi = 2 * M_PI * xiphi;
	return MakeVector(theta, phi);
}
inline double PAnguloSolido(double maxtheta)
{
	return 1.0 / (2 * M_PI * (1 - cos(maxtheta)));
}

// -------- Muestreo de la normal de microfacet Wh (distribucion de Beckmann) --------
inline Vector MWh(double alfa)
{
	double xiphi = rnd();
	double xitheta = rnd();
	double theta = atan(sqrt(alfa * alfa * -1 * log(1 - xitheta)));
	double phi = 2 * M_PI * xiphi;
	return MakeVector(theta, phi);
}

// Reflexion de Wo respecto a la normal n (ambos en el mismo espacio).
inline Vector MakeWr(const Vector &n, const Vector &Wo)
{
	return Wo * -1 + n * 2 * (n.dot(Wo));
}
