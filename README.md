# Renderer unificado — Graficación por Computadora

Integración modular de los 5 proyectos (ray tracing + path tracing) en un solo
binario con menú interactivo. Una sola base de código renderiza desde el
sombreado por distancia (Proyecto 1) hasta MIS / Path Tracing explícito
(Proyecto Final).

## Compilar y ejecutar

```sh
make            # g++ -O3 -fopenmp -Isrc src/main.cpp -o rt
./rt            # menú interactivo
./rt 32         # preselecciona 32 muestras por pixel (spp)
```

Salida: `image.ppm` (1024×768). En Windows el binario es `rt.exe`.

## Proyectos disponibles (menú)

| # | Proyecto | Métodos seleccionables |
|---|----------|------------------------|
| 1 | Sombreado por distancia | — |
| 2 | Iluminación directa | muestreo de direcciones: uniforme esférico / hemisférico / coseno hemisférico; escena emisor de área o luz puntual |
| 3 | Importancia de fuentes | muestreo de **área** o **ángulo sólido**; multi-emisor o luz puntual (4000) |
| 4 | Microfacet (conductores ásperos) | parte 1: muestreo de luz (ángulo sólido); parte 2: muestreo de BRDF. Esferas de oro y aluminio, α=0.3 |
| 5 | Proyecto Final | **MIS** luz+BRDF (heurística de potencia, β=2) o **Path Tracing explícito** sesgado |

## Arquitectura (headers en `src/`)

El diseño desacopla geometría, material y sombreado para poder crecer (p. ej.
**mallas de triángulos en la v2**) sin tocar los integradores.

```
vec.h         Vector/Point/Color, bases ortonormales, transformaciones local<->global
rng.h         RNG thread-safe por hilo (reemplaza rand(), que no es thread-safe en OpenMP)
ray.h         Rayo o + t·d
material.h    Material (difuso / conductor microfacet / emisor), independiente de la forma
shape.h       Interfaz abstracta Shape: intersect, normalAt y muestreo como fuente de luz
sphere.h      Sphere : Shape  (única primitiva por ahora)
sampling.h    Muestreo de direcciones + pdfs (esférico, hemisférico, coseno, cono, microfacet)
brdf.h        Beckmann D, Smith G, Fresnel de conductor, evaluación de la BRDF
bsdf.h        Muestreo de la BRDF (dir + pdf + f_r) y heurística de potencia
scene.h       Scene (vector<Shape*> + lista de luces) + builders por proyecto
integrators.h Integradores de los 5 proyectos (operan sobre Scene& y Material&)
main.cpp      Menú interactivo, cámara, loop OpenMP, salida PPM
```

### Cómo se añaden mallas de triángulos (v2)

Nada en `brdf.h`, `integrators.h` ni `scene.h` referencia `Sphere` directamente:
todo trabaja con `Shape*` + `Material&`. Para soportar triángulos basta con:

1. Crear `triangle.h` con `class Triangle : public Shape` implementando
   `intersect`, `normalAt` y (si emite) el muestreo de área/ángulo sólido.
2. Añadir un builder de escena en `scene.h` que inserte `Triangle`/mallas.

Los integradores y el BRDF funcionan sin cambios.

## Notas de mejora respecto al código original

- **Bug corregido:** el código previo llamaba a `rand()` dentro del bucle
  paralelo de OpenMP (estado global compartido, no thread-safe). Ahora cada hilo
  usa su propio estado (`rng.h`).
- Eliminada la duplicación masiva entre los 3 `rt.cpp` previos.
- BRDF e integradores desacoplados de `spheres[id]` → extensibles a otras formas.
- MIS verificado: a igual spp iguala robustamente a la mejor técnica individual y
  reproduce la imagen de iluminación directa del Proyecto 4 con menor variancia.

Las versiones originales por proyecto se conservan en `Proyecto 4/` y
`Proyecto 5 Path With MIS/` como referencia.
