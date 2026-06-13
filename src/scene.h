// scene.h - Coleccion de formas + lista de luces, e intersector general.
//
// Scene guarda Shape* (polimorficos), de modo que anadir triangulos/mallas en
// v2 no requiere tocar este archivo mas alla de un nuevo builder.
#pragma once
#include <vector>
#include "shape.h"
#include "sphere.h"
#include "triangle.h"
#include "material.h"

// Identificadores de escena segun el proyecto a renderizar.
enum SceneId
{
	SCENE_DIFUSO_AREA,		// P1/P2: caja + esfera emisora difusa
	SCENE_DIFUSO_PUNTUAL,	// P2 etapa 2: caja + luz puntual
	SCENE_P3_MULTI,			// P3: caja difusa + 3 emisores (puntual + 2 de area)
	SCENE_P3_PUNTUAL,		// P3: caja difusa + 1 luz puntual (4000)
	SCENE_MICROFACET_MULTI,		// P4/P5: oro+aluminio + 3 emisores
	SCENE_MICROFACET_PUNTUAL,	// variante: oro+aluminio + luz puntual (2000)
	SCENE_TRIANGULOS_CORNELL	// prueba: cubo de triangulos en caja de Cornell
};

struct Hit
{
	double t;	  // distancia sobre el rayo
	int id;		  // indice de la forma intersectada
	Point x;	  // punto de interseccion
	Vector n;	  // normal en el punto (hacia afuera)
};

class Scene
{
public:
	std::vector<Shape *> shapes;
	std::vector<int> lights; // indices de formas emisoras

	~Scene()
	{
		for (size_t i = 0; i < shapes.size(); i++)
			delete shapes[i];
	}

	void add(Shape *s)
	{
		if (s->mat.isEmissive())
			lights.push_back((int)shapes.size());
		shapes.push_back(s);
	}

	// Interseccion mas cercana. Devuelve true y llena 'h' si hubo impacto.
	bool intersect(const Ray &r, Hit &h) const
	{
		double tNear = INFINITY;
		int id = -1;
		for (size_t i = 0; i < shapes.size(); i++)
		{
			double t = shapes[i]->intersect(r);
			if (t > 0 && t < tNear)
			{
				tNear = t;
				id = (int)i;
			}
		}
		if (id < 0)
			return false;
		h.t = tNear;
		h.id = id;
		h.x = r.o + r.d * tNear;
		h.n = shapes[id]->normalAt(h.x);
		return true;
	}

	// Version compacta usada por chequeos de visibilidad.
	bool intersect(const Ray &r, double &t, int &id) const
	{
		double tNear = INFINITY;
		id = -1;
		for (size_t i = 0; i < shapes.size(); i++)
		{
			double ti = shapes[i]->intersect(r);
			if (ti > 0 && ti < tNear)
			{
				tNear = ti;
				id = (int)i;
			}
		}
		if (id < 0)
			return false;
		t = tNear;
		return true;
	}
};

// --- Paredes comunes de la caja de Cornell ---
inline void agregarParedes(Scene &s)
{
	s.add(new Sphere(1e5, Point(-1e5 - 49, 0, 0), Difuso(Color(.75, .25, .25))));	// izq
	s.add(new Sphere(1e5, Point(1e5 + 49, 0, 0), Difuso(Color(.25, .25, .75))));		// der
	s.add(new Sphere(1e5, Point(0, 0, -1e5 - 81.6), Difuso(Color(.25, .75, .25))));	// detras
	s.add(new Sphere(1e5, Point(0, -1e5 - 40.8, 0), Difuso(Color(.25, .75, .75))));	// suelo
	s.add(new Sphere(1e5, Point(0, 1e5 + 40.8, 0), Difuso(Color(.75, .75, .25))));	// techo
}

inline void agregarEsferasDifusas(Scene &s)
{
	s.add(new Sphere(16.5, Point(-23, -24.3, -34.6), Difuso(Color(.2, .3, .4)))); // abajo-izq
	s.add(new Sphere(16.5, Point(23, -24.3, -3.6), Difuso(Color(.4, .3, .2))));	 // abajo-der
}

inline void agregarEsferasMicrofacet(Scene &s)
{
	s.add(new Sphere(16.5, Point(-23, -24.3, -34.6), Oro(0.3)));		// oro
	s.add(new Sphere(16.5, Point(23, -24.3, -3.6), Aluminio(0.3)));	// aluminio
}

inline void agregarTresEmisores(Scene &s)
{
	s.add(new Sphere(0.0, Point(0, 24.3, 0), Emisor(Color(2000, 2000, 2000))));	 // puntual
	s.add(new Sphere(10.5, Point(-23, 24.3, 0), Emisor(Color(12, 5, 5))));		 // area roja
	s.add(new Sphere(5, Point(23, 24.3, -50), Emisor(Color(5, 5, 12))));			 // area azul
}

// Agrega un cubo hecho de 12 triangulos centrado en (cx,cy,cz) con semilado s.
inline void agregarCuboTriangulos(Scene &sc, double cx, double cy, double cz,
								   double s, const Material &m)
{
	// 8 vertices del cubo.
	Point v[8] = {
		Point(cx - s, cy - s, cz - s), // 0: ---
		Point(cx + s, cy - s, cz - s), // 1: +--
		Point(cx + s, cy + s, cz - s), // 2: ++-
		Point(cx - s, cy + s, cz - s), // 3: -+-
		Point(cx - s, cy - s, cz + s), // 4: --+
		Point(cx + s, cy - s, cz + s), // 5: +-+
		Point(cx + s, cy + s, cz + s), // 6: +++
		Point(cx - s, cy + s, cz + s), // 7: -++
	};
	// 6 caras x 2 triangulos = 12 triangulos.
	// Cada cara se define con normales hacia afuera.
	// Frente (z+)
	sc.add(new Triangle(v[4], v[5], v[6], m));
	sc.add(new Triangle(v[4], v[6], v[7], m));
	// Atras (z-)
	sc.add(new Triangle(v[1], v[0], v[3], m));
	sc.add(new Triangle(v[1], v[3], v[2], m));
	// Derecha (x+)
	sc.add(new Triangle(v[5], v[1], v[2], m));
	sc.add(new Triangle(v[5], v[2], v[6], m));
	// Izquierda (x-)
	sc.add(new Triangle(v[0], v[4], v[7], m));
	sc.add(new Triangle(v[0], v[7], v[3], m));
	// Arriba (y+)
	sc.add(new Triangle(v[7], v[6], v[2], m));
	sc.add(new Triangle(v[7], v[2], v[3], m));
	// Abajo (y-)
	sc.add(new Triangle(v[0], v[1], v[5], m));
	sc.add(new Triangle(v[0], v[5], v[4], m));
}

// Construye la escena solicitada.
inline void construirEscena(Scene &s, SceneId id)
{
	agregarParedes(s);
	switch (id)
	{
	case SCENE_DIFUSO_AREA:
		agregarEsferasDifusas(s);
		s.add(new Sphere(10.5, Point(0, 24.3, 0), Emisor(Color(10, 10, 10))));
		break;
	case SCENE_DIFUSO_PUNTUAL:
		agregarEsferasDifusas(s);
		s.add(new Sphere(0.0, Point(0, 24.3, 0), Emisor(Color(4000, 4000, 4000))));
		break;
	case SCENE_P3_MULTI:
		agregarEsferasDifusas(s);
		agregarTresEmisores(s);
		break;
	case SCENE_P3_PUNTUAL:
		agregarEsferasDifusas(s);
		s.add(new Sphere(0.0, Point(0, 24.3, 0), Emisor(Color(4000, 4000, 4000))));
		break;
	case SCENE_MICROFACET_MULTI:
		agregarEsferasMicrofacet(s);
		agregarTresEmisores(s);
		break;
	case SCENE_MICROFACET_PUNTUAL:
		agregarEsferasMicrofacet(s);
		s.add(new Sphere(0.0, Point(0, 24.3, 0), Emisor(Color(2000, 2000, 2000))));
		break;
	case SCENE_TRIANGULOS_CORNELL:
	{
		// Cubo difuso de triangulos en lugar de esferas.
		agregarCuboTriangulos(s, -15, -24.3, -20, 14.0, Difuso(Color(.75, .7, .55)));
		// Cubo conductor (oro).
		agregarCuboTriangulos(s, 20, -24.3, -5, 12.0, Oro(0.3));
		// Emisor de area.
		s.add(new Sphere(10.5, Point(0, 24.3, 0), Emisor(Color(10, 10, 10))));
		break;
	}
	}
}
