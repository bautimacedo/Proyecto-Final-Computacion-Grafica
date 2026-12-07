#pragma once

#include "FastNoiseLite.h"

// Fuente de alturas del terreno: dado un vertice (i, j) de la grilla devuelve
// su altura en metros. Es la unica parte que sabe de ruido; la malla del
// terreno solo llama a altura(i, j) y no se entera de como se calcula.
class Alturas
{
public:
	Alturas(int semilla, float frecuencia, float amplitud)
		: amplitud_(amplitud)
	{
		ruido_.SetSeed(semilla);					// cual terreno sale
		ruido_.SetNoiseType(FastNoiseLite::NoiseType_Perlin);		// ruido suave
		ruido_.SetFractalType(FastNoiseLite::FractalType_FBm);		// suma de octavas
		ruido_.SetFractalOctaves(5);					// 5 capas de detalle
		ruido_.SetFrequency(frecuencia);				// ~1/frecuencia vertices por loma
	}

	//Sirve para obtener un Y, le dsa como entrada el vertice i,j y te da el Y
	float operator()(int i, int j) const
	{
		return amplitud_ * ruido_.GetNoise(float(j), float(i));
	}

private:
	FastNoiseLite ruido_;
	float amplitud_;
};
