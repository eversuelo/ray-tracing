// rng.h - Generador de numeros aleatorios thread-safe.
//
// El codigo original llamaba a rand() dentro del bucle paralelo de OpenMP.
// rand() comparte estado global y NO es thread-safe: con varios hilos produce
// contencion y correlaciones. Aqui usamos un generador con estado por-hilo
// (thread_local), de modo que cada hilo avanza su propia secuencia sin candados.
#pragma once
#include <stdint.h>

#ifdef _OPENMP
#include <omp.h>
#endif

// Estado por hilo. Se inicializa una sola vez por hilo a partir de su id.
struct RNGState
{
	uint64_t s;
};

inline uint64_t rng_splitmix(uint64_t &z)
{
	z += 0x9E3779B97F4A7C15ULL;
	uint64_t r = z;
	r = (r ^ (r >> 30)) * 0xBF58476D1CE4E5B9ULL;
	r = (r ^ (r >> 27)) * 0x94D049BB133111EBULL;
	return r ^ (r >> 31);
}

// Devuelve un double uniforme en [0, 1). Equivalente funcional a erand48()
// pero con estado independiente por hilo (xorshift64*).
inline double rnd()
{
	static thread_local RNGState state = {0};
	static thread_local bool init = false;
	if (!init)
	{
#ifdef _OPENMP
		uint64_t seed = 0x100000001B3ULL + (uint64_t)omp_get_thread_num();
#else
		uint64_t seed = 0x100000001B3ULL;
#endif
		// mezcla la semilla para evitar correlaciones entre hilos cercanos
		state.s = rng_splitmix(seed);
		if (state.s == 0)
			state.s = 0x2545F4914F6CDD1DULL;
		init = true;
	}
	uint64_t x = state.s;
	x ^= x >> 12;
	x ^= x << 25;
	x ^= x >> 27;
	state.s = x;
	uint64_t r = x * 0x2545F4914F6CDD1DULL;
	// 53 bits de mantisa -> [0,1)
	return (r >> 11) * (1.0 / 9007199254740992.0);
}
