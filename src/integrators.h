// integrators.h - Integradores (metodos de sombreado) de los 5 proyectos.
//
//   P1: sombreado por distancia.
//   P2: iluminacion directa por muestreo de direcciones (esf/hemi/coseno).
//   P3: muestreo de importancia de fuentes (area / angulo solido), multi-emisor.
//   P4: microfacet con muestreo de luz (P1) y muestreo de BRDF (P2).
//   P5 (final): MIS luz+BRDF (heuristica de potencia) y PT explicito sesgado.
//
// Todo opera sobre Scene& y Material&; nada referencia Sphere directamente.
#pragma once
#include "scene.h"
#include "brdf.h"
#include "bsdf.h"
#include "sampling.h"

// ===================== utilidades de radiancia / visibilidad =====================

// Emision de la primera superficie que intersecta r (0 si no hay impacto).
inline Color computeLe(const Scene &s, const Ray &r)
{
	Hit h;
	if (s.intersect(r, h))
		return s.shapes[h.id]->mat.ke;
	return Color();
}

// Emision de la luz 'L' SOLO si es la primera superficie intersectada por r.
inline Color visibilidadLuz(const Scene &s, const Ray &r, int L)
{
	Hit h;
	if (s.intersect(r, h) && h.id == L)
		return s.shapes[L]->mat.ke;
	return Color();
}

// Visibilidad punto-a-punto para fuentes puntuales (r = 0, nunca se intersectan).
inline bool visiblePuntual(const Scene &s, const Point &x, const Point &lp)
{
	Vector d = lp - x;
	double dist = d.magnitude();
	d.normalize();
	double t;
	int id;
	if (s.intersect(Ray(x, d), t, id) && t < dist - 1e-4)
		return false; // hay un ocluyente entre x y la luz
	return true;
}

// Semivector normalizado Wh a partir de Wo y Wi (en coordenadas locales).
inline Vector halfVector(const Vector &Wo, const Vector &Wi)
{
	Vector Wh = Wo + Wi;
	double mg = Wh.magnitude();
	return mg > 0 ? Wh * (1.0 / mg) : Vector(0, 0, 1);
}

// PDF de BRDF (angulo solido) para una direccion Wi local dada.
inline double pdfBRDFdir(const Material &m, const Vector &Wo, const Vector &Wi)
{
	if (m.isConductor())
		return PBRDF(halfVector(Wo, Wi), Wo, m.alfa);
	return PCosHemisferico(Wi.z); // difuso: coseno-hemisferico
}

// ===================== estimadores por fuente =====================

// Contribucion de una luz puntual.
inline Color fuentePuntual(const Scene &s, const Point &x, const Vector &n,
						   const Vector &WoL, int L, const Material &m)
{
	Point lp = s.shapes[L]->position();
	Vector W = lp - x;
	double dist = W.magnitude();
	W.normalize();
	double costheta = n.dot(W);
	if (costheta <= 0)
		return Color();
	if (!visiblePuntual(s, x, lp))
		return Color();
	Color Le = s.shapes[L]->mat.ke * (1.0 / (dist * dist));
	Vector su, t;
	coordinateSystem(n, su, t);
	Vector Wi = GlobalToLocal(n, su, t, W);
	Color fr = BRDF(WoL, halfVector(WoL, Wi), Wi, m);
	return fr.mult(Le) * costheta;
}

// Muestreo por angulo solido de una fuente esferica.
inline Color anguloSolido(const Scene &s, const Point &x, const Vector &n,
						  const Vector &WoL, int L, const Material &m)
{
	if (WoL.z < 0)
		return Color();
	SolidAngleSample sa = s.shapes[L]->sampleSolidAngle(x);
	if (!sa.valid)
		return Color();
	double costheta = n.dot(sa.wWorld);
	if (costheta < 0)
		return Color();
	Color Le = visibilidadLuz(s, Ray(x, sa.wWorld), L);
	Vector su, t;
	coordinateSystem(n, su, t);
	Vector Wi = GlobalToLocal(n, su, t, sa.wWorld);
	Color fr = BRDF(WoL, halfVector(WoL, Wi), Wi, m);
	Color c = fr.mult(Le) * costheta * (1.0 / sa.pdf);
	if (c.isNegative())
		return Color();
	return c;
}

// Muestreo por area de una fuente esferica.
inline Color fuenteDeArea(const Scene &s, const Point &x, const Vector &n,
						  const Vector &WoL, int L, const Material &m)
{
	if (WoL.z < 0)
		return Color();
	SurfaceSample ss = s.shapes[L]->sampleArea();
	Vector dir = ss.p - x;
	double dist = dir.magnitude();
	dir.normalize();
	double costhetaI = n.dot(dir);
	double costhetaO = ss.n.dot(dir * -1);
	if (costhetaI <= 0 || costhetaO <= 0)
		return Color();
	Color Le = visibilidadLuz(s, Ray(x, dir), L);
	if (Le.isZero())
		return Color();
	double area = (ss.pdfArea > 0) ? 1.0 / ss.pdfArea : 0.0;
	double pdfSA = (dist * dist) / (area * costhetaO); // area -> angulo solido
	Vector su, t;
	coordinateSystem(n, su, t);
	Vector Wi = GlobalToLocal(n, su, t, dir);
	Color fr = BRDF(WoL, halfVector(WoL, Wi), Wi, m);
	return Le.mult(fr) * costhetaI * (1.0 / pdfSA);
}

// ===================== integradores de iluminacion directa =====================

enum DirectMode
{
	DIR_AREA,		 // muestreo de area (P3)
	DIR_SOLID_ANGLE	 // muestreo de angulo solido (P3, P4-1)
};

// P3 / P4-parte1: recorre TODAS las fuentes y acumula su contribucion.
inline Color directaPorLuz(const Scene &s, const Hit &h, const Vector &WoL, DirectMode mode)
{
	const Material &m = s.shapes[h.id]->mat;
	Color temp;
	for (size_t k = 0; k < s.lights.size(); k++)
	{
		int L = s.lights[k];
		if (L == h.id)
			continue; // no se ilumina a si misma
		if (s.shapes[L]->isDelta())
			temp = temp + fuentePuntual(s, h.x, h.n, WoL, L, m);
		else if (mode == DIR_AREA)
			temp = temp + fuenteDeArea(s, h.x, h.n, WoL, L, m);
		else
			temp = temp + anguloSolido(s, h.x, h.n, WoL, L, m);
	}
	return temp;
}

// P2: iluminacion directa por muestreo de direcciones.
enum DirMetodo
{
	DM_ESFERICO,	 // uniforme esferico
	DM_HEMISFERICO,	 // uniforme hemisferico
	DM_COSENO		 // coseno hemisferico
};

inline Color directaPorDireccion(const Scene &s, const Hit &h, const Vector &WoL, DirMetodo metodo)
{
	const Material &m = s.shapes[h.id]->mat;
	Vector su, t;
	coordinateSystem(h.n, su, t);
	Vector WiLocal;
	double pdf;
	if (metodo == DM_ESFERICO)
	{
		WiLocal = MEsfera();
		pdf = PEsfera();
	}
	else if (metodo == DM_HEMISFERICO)
	{
		WiLocal = MHemisferio();
		pdf = PHemisferio();
	}
	else
	{
		WiLocal = MCosHemisferico();
		pdf = 0; // se fija con costheta abajo
	}
	Vector WiGlobal = LocalToGlobal(h.n, su, t, WiLocal);
	double costheta = h.n.dot(WiGlobal);
	if (costheta <= 0)
		return Color();
	if (metodo == DM_COSENO)
		pdf = PCosHemisferico(costheta);
	if (pdf <= 0)
		return Color();
	Color Le = computeLe(s, Ray(h.x, WiGlobal));
	Color fr = BRDF(WoL, halfVector(WoL, WiLocal), WiLocal, m);
	return fr.mult(Le) * costheta * (1.0 / pdf);
}

// P4-parte2: iluminacion directa por muestreo de BRDF.
// (Las luces puntuales no pueden muestrearse por BRDF: se suman directamente.)
inline Color directaPorBRDF(const Scene &s, const Hit &h, const Vector &WoL)
{
	const Material &m = s.shapes[h.id]->mat;
	double pr;
	Color fr;
	Vector WiGlobal = muestreoBRDF(m, WoL, h.n, pr, fr);
	double costheta = h.n.dot(WiGlobal);
	Color temp;
	if (costheta > 0 && pr > 0)
	{
		Color Le = computeLe(s, Ray(h.x, WiGlobal));
		temp = fr.mult(Le) * costheta * (1.0 / pr);
	}
	// fuentes puntuales (no capturables por muestreo de BRDF)
	for (size_t k = 0; k < s.lights.size(); k++)
	{
		int L = s.lights[k];
		if (s.shapes[L]->isDelta())
			temp = temp + fuentePuntual(s, h.x, h.n, WoL, L, m);
	}
	return temp;
}

// P5-Opcion1: MIS luz + BRDF con heuristica de potencia (beta = 2).
// Mismo resultado que P4 (iluminacion directa) con menor variancia.
inline Color directaMIS(const Scene &s, const Hit &h, const Vector &WoL)
{
	const Material &m = s.shapes[h.id]->mat;
	Vector su, t;
	coordinateSystem(h.n, su, t);
	Color temp;
	for (size_t k = 0; k < s.lights.size(); k++)
	{
		int L = s.lights[k];
		if (L == h.id)
			continue;
		if (s.shapes[L]->isDelta())
		{
			temp = temp + fuentePuntual(s, h.x, h.n, WoL, L, m); // sin MIS (delta)
			continue;
		}

		// --- muestreo de la fuente (angulo solido) ---
		Color Ll;
		double plWl = 0, pbWl = 0;
		SolidAngleSample sa = s.shapes[L]->sampleSolidAngle(h.x);
		if (sa.valid && WoL.z >= 0)
		{
			double costheta = h.n.dot(sa.wWorld);
			if (costheta > 0)
			{
				plWl = sa.pdf;
				Color Le = visibilidadLuz(s, Ray(h.x, sa.wWorld), L);
				Vector Wi = GlobalToLocal(h.n, su, t, sa.wWorld);
				Color fr = BRDF(WoL, halfVector(WoL, Wi), Wi, m);
				if (plWl > 0)
					Ll = fr.mult(Le) * costheta * (1.0 / plWl);
				pbWl = pdfBRDFdir(m, WoL, Wi);
			}
		}

		// --- muestreo de la BRDF ---
		Color Lb;
		double pbWb = 0, plWb = 0;
		Color frB;
		Vector WiGB = muestreoBRDF(m, WoL, h.n, pbWb, frB);
		double costhetaB = h.n.dot(WiGB);
		if (costhetaB > 0 && pbWb > 0)
		{
			Color Le = visibilidadLuz(s, Ray(h.x, WiGB), L); // solo si pega ESTA luz
			if (!Le.isZero())
			{
				Lb = frB.mult(Le) * costhetaB * (1.0 / pbWb);
				plWb = s.shapes[L]->pdfSolidAngle(h.x); // pdf de luz para la dir de BRDF
			}
		}

		double wl = PowerHeuristic(plWl, pbWl);
		double wf = PowerHeuristic(pbWb, plWb);
		temp = temp + Ll * wl + Lb * wf;
	}
	return temp;
}

// ===================== entradas de alto nivel (shade) =====================

// P1: sombreado por distancia (blanco cerca -> negro lejos).
inline Color shadeDistancia(const Scene &s, const Ray &r)
{
	Hit h;
	if (!s.intersect(r, h))
		return Color();
	// Rango aproximado de profundidad de la escena (camara en z=214).
	const double cerca = 140.0, lejos = 260.0;
	double v = clamp((lejos - h.t) / (lejos - cerca));
	return Color(v, v, v);
}

// Devuelve Wo en coordenadas locales en el punto de impacto.
inline Vector woLocal(const Hit &h, const Ray &r)
{
	Vector su, t;
	coordinateSystem(h.n, su, t);
	return GlobalToLocal(h.n, su, t, r.d * -1);
}

// P2: iluminacion directa por muestreo de direcciones.
inline Color shadeDireccion(const Scene &s, const Ray &r, DirMetodo metodo)
{
	Hit h;
	if (!s.intersect(r, h))
		return Color();
	const Material &m = s.shapes[h.id]->mat;
	if (m.isEmissive())
		return m.ke; // el rayo que pega una fuente devuelve su emision
	return directaPorDireccion(s, h, woLocal(h, r), metodo);
}

// P3 / P4-parte1: iluminacion directa por muestreo de importancia de fuentes.
inline Color shadeDirectaLuz(const Scene &s, const Ray &r, DirectMode mode)
{
	Hit h;
	if (!s.intersect(r, h))
		return Color();
	const Material &m = s.shapes[h.id]->mat;
	if (m.isEmissive())
		return m.ke;
	return directaPorLuz(s, h, woLocal(h, r), mode);
}

// P4-parte2: iluminacion directa por muestreo de BRDF.
inline Color shadeBRDF(const Scene &s, const Ray &r)
{
	Hit h;
	if (!s.intersect(r, h))
		return Color();
	const Material &m = s.shapes[h.id]->mat;
	if (m.isEmissive())
		return m.ke;
	return directaPorBRDF(s, h, woLocal(h, r));
}

// P5-Opcion1: iluminacion directa con MIS.
inline Color shadeMIS(const Scene &s, const Ray &r)
{
	Hit h;
	if (!s.intersect(r, h))
		return Color();
	const Material &m = s.shapes[h.id]->mat;
	if (m.isEmissive())
		return m.ke;
	return directaMIS(s, h, woLocal(h, r));
}

// P5-Opcion2: Path Tracing explicito sesgado.
//   Termina al pegar una fuente o al escapar; corte de rebotes maxBounce.
inline Color shadePT(const Scene &s, const Ray &r, int bounce, int maxBounce)
{
	Hit h;
	if (!s.intersect(r, h)) // el rayo escapa
		return Color();
	const Material &m = s.shapes[h.id]->mat;
	if (m.isEmissive())
		return (bounce == 1) ? m.ke : Color(); // evita doble conteo (NEE)

	Vector WoL = woLocal(h, r);

	// Iluminacion directa (NEE) por muestreo de luz con angulo solido.
	Color Ld = directaPorLuz(s, h, WoL, DIR_SOLID_ANGLE);

	if (bounce >= maxBounce)
		return Ld;

	// Iluminacion indirecta: muestreo de BRDF + recursion.
	double pr;
	Color fr;
	Vector Wr = muestreoBRDF(m, WoL, h.n, pr, fr);
	double cosr = h.n.dot(Wr);
	if (pr <= 0 || cosr <= 0)
		return Ld;
	Color Lind = fr.mult(shadePT(s, Ray(h.x, Wr), bounce + 1, maxBounce)) * (cosr / pr);
	return Ld + Lind;
}
