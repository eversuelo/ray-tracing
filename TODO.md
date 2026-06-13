# TODO — Soporte de mallas de triángulos (v2): renderizar un carro

Objetivo: poder cargar y renderizar una malla de triángulos (p. ej. un carro en
`.obj`) reutilizando los integradores, el BRDF y los materiales ya existentes.

La arquitectura actual ya está preparada: el BRDF y los integradores operan sobre
`Shape*` + `Material&` y **no** referencian `Sphere`. Añadir triángulos no obliga
a tocar `brdf.h`, `bsdf.h` ni `integrators.h`.

---

## Fase 1 — Primitiva `Triangle`
- [ ] Crear `src/triangle.h` con `class Triangle : public Shape`.
- [ ] Implementar `intersect()` con **Möller–Trumbore** (rayo-triángulo).
- [ ] Implementar `normalAt()`:
  - [ ] normal por cara (plano del triángulo), y
  - [ ] (opcional) normal interpolada por coordenadas baricéntricas para
        sombreado suave, usando normales por vértice `n0,n1,n2`.
- [ ] `isDelta()` → `false`; `position()` → centroide.
- [ ] Soporte como emisor (si el triángulo emite):
  - [ ] `sampleArea()` con muestreo baricéntrico uniforme del triángulo.
  - [ ] `sampleSolidAngle()` / `pdfSolidAngle()` (puede empezar como
        conversión área→ángulo sólido).
- [ ] **Prueba:** un solo triángulo y luego un cubo (12 triángulos) en la caja
      de Cornell; validar intersección, normales y materiales (difuso y
      conductor microfacet).

## Fase 2 — Cargador de OBJ (`Mesh`)
- [ ] Crear `src/mesh.h` que parsee `.obj`: vértices `v`, normales `vn`,
      caras `f` (triangular polígonos n-gon si aparecen).
- [ ] Generar un `Triangle` por cara, compartiendo un `Material`.
- [ ] Aplicar transformación de modelo (escala / rotación / traslación) para
      encajar la malla en la escena.
- [ ] Calcular normales por vértice si el `.obj` no las trae (promedio de caras).
- [ ] **Prueba:** cargar un modelo simple (cubo / `teapot`) y renderizarlo.

## Fase 3 — Aceleración espacial (BVH) — imprescindible
> El `Scene::intersect` actual es **O(n) lineal**. Con 2 esferas va bien, pero un
> carro tiene decenas/cientos de miles de triángulos → inviable sin aceleración.
- [ ] Crear `src/bvh.h`: construcción de BVH (SAH o partición por mediana) sobre
      cajas envolventes (AABB) de las formas.
- [ ] AABB por `Shape` (añadir `bounds()` a la interfaz o calcularlo en el BVH).
- [ ] Recorrido del BVH en intersección de rayos.
- [ ] Integrar como intersector interno de `Scene` **sin** cambiar los
      integradores.
- [ ] **Prueba:** comparar tiempos lineal vs BVH con la malla del cubo/teapot.

## Fase 4 — Escena del carro + menú
- [ ] Builder `construirEscenaCarro()` en `scene.h`: cargar el `.obj` del carro,
      posicionarlo y añadir las fuentes de luz.
- [ ] Asignar materiales por parte si el `.obj` define grupos/materiales
      (carrocería = conductor/pintura, vidrios, llantas, cromados).
- [ ] Nueva entrada en el menú de `main.cpp` para la escena del carro.
- [ ] **Render final** con MIS o Path Tracing explícito.

---

## Orden recomendado
1. Fase 1 (Triangle) + prueba con cubo.
2. Fase 2 (loader OBJ) con un modelo simple.
3. Fase 3 (BVH) — recién aquí cargar el carro completo con rendimiento aceptable.
4. Fase 4 (escena + menú).

## Notas / decisiones pendientes
- [ ] Conseguir un `.obj` de carro (definir ruta dentro del repo, p. ej.
      `assets/car.obj`).
- [ ] ¿Sombreado suave (normales interpoladas) o plano (facetado)?
- [ ] ¿Materiales desde `.mtl` o asignados a mano por grupo?
