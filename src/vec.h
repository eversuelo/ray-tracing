// vec.h - Tipos matematicos basicos: Vector / Point / Color y utilidades.
// Compartido por todos los modulos del renderer unificado.
#pragma once
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Margen de error para intersecciones y comparaciones de distancia.
static const double MARGENDEERROR = 1e-10;

class Vector
{
public:
	double x, y, z;

	Vector(double x_ = 0, double y_ = 0, double z_ = 0) : x(x_), y(y_), z(z_) {}

	Vector operator+(const Vector &b) const { return Vector(x + b.x, y + b.y, z + b.z); }
	Vector operator-(const Vector &b) const { return Vector(x - b.x, y - b.y, z - b.z); }
	Vector operator*(double b) const { return Vector(x * b, y * b, z * b); }

	// producto cruz
	Vector operator%(const Vector &b) const { return Vector(y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x); }
	Vector cruz(const Vector &b) const { return Vector((y * b.z) - (z * b.y), (z * b.x) - (x * b.z), (x * b.y) - (y * b.x)); }

	double dot(const Vector &b) const { return x * b.x + y * b.y + z * b.z; }

	// producto componente a componente (Hadamard)
	Vector mult(const Vector &b) const { return Vector(x * b.x, y * b.y, z * b.z); }
	Vector division(const Vector &b) const { return Vector(x / b.x, y / b.y, z / b.z); }

	Vector &normalize() { return *this = *this * (1.0 / sqrt(x * x + y * y + z * z)); }
	Vector &root() { return *this = Vector(sqrt(x), sqrt(y), sqrt(z)); }
	double magnitude() const { return sqrt(x * x + y * y + z * z); }

	bool isNegative() const { return (x < 0 || y < 0 || z < 0); }
	bool isZero() const { return (x == 0 && y == 0 && z == 0); }
};

typedef Vector Point;
typedef Vector Color;

// Construye un vector unitario a partir de angulos esfericos (eje z = polo).
inline Vector MakeVector(double theta, double phi)
{
	double x_ = sin(theta) * cos(phi);
	double y_ = sin(theta) * sin(phi);
	double z_ = cos(theta);
	return Vector(x_, y_, z_);
}

// Base ortonormal {s, t, n} a partir de la normal n.
inline void coordinateSystem(const Vector &n, Vector &s, Vector &t)
{
	if (std::abs(n.x) > std::abs(n.y))
	{
		double invLen = 1.0 / std::sqrt(n.x * n.x + n.z * n.z);
		t = Vector(n.z * invLen, 0.0, -n.x * invLen);
	}
	else
	{
		double invLen = 1.0 / std::sqrt(n.y * n.y + n.z * n.z);
		t = Vector(0.0, n.z * invLen, -n.y * invLen);
	}
	s = t.cruz(n);
}

// Transforma un vector de coordenadas locales (base s,t,n) a globales.
inline Vector LocalToGlobal(const Vector &n, const Vector &s, const Vector &t, const Vector &v)
{
	Vector g;
	g.x = v.x * s.x + t.x * v.y + n.x * v.z;
	g.y = v.x * s.y + t.y * v.y + n.y * v.z;
	g.z = v.x * s.z + t.z * v.y + n.z * v.z;
	return g;
}

// Transforma un vector de coordenadas globales a locales (base s,t,n).
inline Vector GlobalToLocal(const Vector &n, const Vector &s, const Vector &t, const Vector &v)
{
	Vector l;
	l.x = s.x * v.x + s.y * v.y + s.z * v.z;
	l.y = t.x * v.x + t.y * v.y + t.z * v.z;
	l.z = n.x * v.x + n.y * v.y + n.z * v.z;
	return l;
}

// --- utilidades escalares ---
inline double n2(double v) { return v * v; }
inline double n4(double v) { return v * v * v * v; }
inline double xPositiva(double v) { return v > 0 ? 1.0 : 0.0; }

// Limita x a [0,1].
inline double clamp(double x)
{
	if (x < 0.0)
		return 0.0;
	if (x > 1.0)
		return 1.0;
	return x;
}

// Convierte un valor lineal en [0,1] a entero [0,255] con correccion gamma 2.2.
inline int toDisplayValue(double x)
{
	return int(pow(clamp(x), 1.0 / 2.2) * 255 + .5);
}
