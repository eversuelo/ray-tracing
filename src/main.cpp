// main.cpp - Renderer unificado: menu interactivo que selecciona cual de los 5
// proyectos renderizar, parametros, y produce un PPM.
//
//   Compilar:  make            (usa el Makefile de la carpeta raiz)
//   Ejecutar:  ./rt            (menu interactivo)
//              ./rt 32         (preselecciona 32 muestras por pixel)
//
// g++ -O3 -fopenmp src/main.cpp -o rt
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _OPENMP
#include <omp.h>
#endif

#include "vec.h"
#include "ray.h"
#include "scene.h"
#include "integrators.h"

// ----------------------------- configuracion -----------------------------
enum Proyecto
{
	P1 = 1,
	P2,
	P3,
	P4,
	P5,
	P6
};

struct Config
{
	Proyecto proyecto;
	SceneId escena;
	// parametros segun el proyecto
	DirMetodo metodoDir; // P2
	DirectMode modoLuz;	 // P3 / P4-1
	int parteP4;		 // 1 = luz, 2 = brdf
	int tecnicaP5;		 // 1 = MIS, 2 = PT
	int maxBounce;		 // PT
	int spp;
	const char *salida;
};

// Lee un entero del usuario con un valor por defecto si la entrada es invalida.
static int leerOpcion(const char *prompt, int minv, int maxv, int defval)
{
	printf("%s [%d-%d] (def %d): ", prompt, minv, maxv, defval);
	fflush(stdout);
	int v;
	if (scanf("%d", &v) != 1 || v < minv || v > maxv)
		return defval;
	return v;
}

// Despacha al integrador correspondiente segun la configuracion.
static Color shade(const Scene &s, const Ray &r, const Config &cfg)
{
	switch (cfg.proyecto)
	{
	case P1:
		return shadeDistancia(s, r);
	case P2:
		return shadeDireccion(s, r, cfg.metodoDir);
	case P3:
		return shadeDirectaLuz(s, r, cfg.modoLuz);
	case P4:
		return (cfg.parteP4 == 1) ? shadeDirectaLuz(s, r, DIR_SOLID_ANGLE)
								  : shadeBRDF(s, r);
	case P5:
		return (cfg.tecnicaP5 == 1) ? shadeMIS(s, r)
									: shadePT(s, r, 1, cfg.maxBounce);
	case P6:
		return shadeMIS(s, r); // usa MIS para la escena de triangulos
	}
	return Color();
}

// ----------------------------- menu interactivo -----------------------------
static Config menu(int sppArg)
{
	Config cfg;
	cfg.metodoDir = DM_COSENO;
	cfg.modoLuz = DIR_SOLID_ANGLE;
	cfg.parteP4 = 1;
	cfg.tecnicaP5 = 1;
	cfg.maxBounce = 10;
	cfg.salida = "image.ppm";

	printf("\n=== Renderer Unificado de Graficacion por Computadora ===\n");
	printf("Proyectos disponibles:\n");
	printf("  1) Proyecto 1 - Sombreado por distancia\n");
	printf("  2) Proyecto 2 - Iluminacion directa (muestreo de direcciones)\n");
	printf("  3) Proyecto 3 - Muestreo de importancia de fuentes\n");
	printf("  4) Proyecto 4 - Microfacet (conductores asperos)\n");
	printf("  5) Proyecto 5 - Proyecto Final (MIS / Path Tracing)\n");
	printf("  6) Proyecto 6 - Prueba de triangulos (cubo en Cornell)\n");
	cfg.proyecto = (Proyecto)leerOpcion("Seleccione proyecto", 1, 6, 5);

	switch (cfg.proyecto)
	{
	case P1:
		cfg.escena = SCENE_DIFUSO_AREA;
		break;

	case P2:
	{
		printf("\nMetodo de muestreo de direcciones:\n");
		printf("  1) Uniforme esferico\n  2) Uniforme hemisferico\n  3) Coseno hemisferico\n");
		int mm = leerOpcion("Metodo", 1, 3, 3);
		cfg.metodoDir = (mm == 1) ? DM_ESFERICO : (mm == 2) ? DM_HEMISFERICO : DM_COSENO;
		printf("\nEscena:\n  1) Emisor de area\n  2) Luz puntual\n");
		int e = leerOpcion("Escena", 1, 2, 1);
		cfg.escena = (e == 1) ? SCENE_DIFUSO_AREA : SCENE_DIFUSO_PUNTUAL;
		break;
	}

	case P3:
	{
		printf("\nMetodo de muestreo de importancia:\n");
		printf("  1) Muestreo de area\n  2) Muestreo de angulo solido\n");
		int mm = leerOpcion("Metodo", 1, 2, 2);
		cfg.modoLuz = (mm == 1) ? DIR_AREA : DIR_SOLID_ANGLE;
		printf("\nEscena:\n  1) Multiples emisores (puntual + 2 de area)\n  2) Luz puntual (4000)\n");
		int e = leerOpcion("Escena", 1, 2, 1);
		cfg.escena = (e == 1) ? SCENE_P3_MULTI : SCENE_P3_PUNTUAL;
		break;
	}

	case P4:
	{
		printf("\nParte del Proyecto 4:\n");
		printf("  1) Muestreo de fuente de luz (angulo solido)\n  2) Muestreo de BRDF\n");
		cfg.parteP4 = leerOpcion("Parte", 1, 2, 1);
		printf("\nEscena:\n  1) Multiples emisores\n  2) Luz puntual (2000)\n");
		int e = leerOpcion("Escena", 1, 2, 1);
		cfg.escena = (e == 1) ? SCENE_MICROFACET_MULTI : SCENE_MICROFACET_PUNTUAL;
		break;
	}

	case P5:
	{
		printf("\nTecnica del Proyecto Final:\n");
		printf("  1) MIS luz+BRDF (heuristica de potencia, beta=2)\n");
		printf("  2) Path Tracing explicito sesgado\n");
		cfg.tecnicaP5 = leerOpcion("Tecnica", 1, 2, 1);
		if (cfg.tecnicaP5 == 2)
			cfg.maxBounce = leerOpcion("Rebotes maximos", 1, 50, 10);
		printf("\nEscena:\n  1) Multiples emisores\n  2) Luz puntual (2000)\n");
		int e = leerOpcion("Escena", 1, 2, 1);
		cfg.escena = (e == 1) ? SCENE_MICROFACET_MULTI : SCENE_MICROFACET_PUNTUAL;
		break;
	}

	case P6:
		cfg.escena = SCENE_TRIANGULOS_CORNELL;
		break;
	}

	cfg.spp = (sppArg > 0) ? sppArg : leerOpcion("\nMuestras por pixel (spp)", 1, 100000, 32);
	return cfg;
}

// ----------------------------------- main -----------------------------------
int main(int argc, char *argv[])
{
	srand(time(NULL));
	int sppArg = (argc > 1) ? atoi(argv[1]) : 0;

	Config cfg = menu(sppArg);

	Scene scene;
	construirEscena(scene, cfg.escena);

	int w = 1024, h = 768;
	Ray camera(Point(0, 11.2, 214), Vector(0, -0.042612, -1).normalize());
	Vector cx = Vector(w * 0.5095 / h, 0., 0.);
	Vector cy = (cx % camera.d).normalize() * 0.5095;

	Color *pixelColors = new Color[w * h];

	printf("\nRenderizando %dx%d, %d spp ...\n", w, h, cfg.spp);
#ifdef _OPENMP
	double t0 = omp_get_wtime();
#endif

#pragma omp parallel for schedule(dynamic, 1)
	for (int y = 0; y < h; y++)
	{
		fprintf(stderr, "\r%5.2f%%", 100. * y / (h - 1));
		for (int x = 0; x < w; x++)
		{
			int idx = (h - y - 1) * w + x;
			Color pixelValue = Color();
			for (int i = 0; i < cfg.spp; i++)
			{
				double dx = rnd() - 0.5, dy = rnd() - 0.5;
				Vector dir = cx * (double(x + dx) / w - .5) +
							 cy * (double(y + dy) / h - .5) + camera.d;
				pixelValue = pixelValue + shade(scene, Ray(camera.o, dir.normalize()), cfg);
			}
			pixelValue = pixelValue * (1.0 / cfg.spp);
			pixelColors[idx] = Color(clamp(pixelValue.x), clamp(pixelValue.y), clamp(pixelValue.z));
		}
	}
	fprintf(stderr, "\n");

#ifdef _OPENMP
	printf("Tiempo: %.2f s\n", omp_get_wtime() - t0);
#endif

	FILE *f = fopen(cfg.salida, "w");
	fprintf(f, "P3\n%d %d\n%d\n", w, h, 255);
	for (int p = 0; p < w * h; p++)
		fprintf(f, "%d %d %d ", toDisplayValue(pixelColors[p].x),
				toDisplayValue(pixelColors[p].y), toDisplayValue(pixelColors[p].z));
	fclose(f);
	printf("Imagen guardada en %s\n", cfg.salida);

	delete[] pixelColors;
	return 0;
}
