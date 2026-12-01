#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "mesh.h"

// Una pieza lista para dibujar: a que malla apunta, con que matriz final
// y de que color. main.cpp solo recorre esta lista, no sabe nada de como
// esta armado el avion por dentro.
struct RenderItem
{
	const Mesh* mesh;
	glm::mat4 model;
	glm::vec3 color;
};

// Compone varias primitivas (fuselaje, nariz, ala, cola) en un solo
// cuerpo rigido. Las matrices "locales" (como esta armado el avion) se
// calculan una sola vez en init(). La matriz de "pose" (donde esta y
// hacia donde mira el avion completo) se recalcula en cada cuadro con
// update().
class Aircraft
{
public:
	void init();

	// angulo_cabeceo: rotacion de la nariz hacia arriba/abajo, en grados.
	void update(const glm::vec3& posicion, float angulo_cabeceo);

	// Agrega una RenderItem por pieza, con model = pose * local.
	void collect(std::vector<RenderItem>& items) const;

private:
	// Mismo indice en las 3 listas = misma pieza (malla, matriz local, color).
	std::vector<Mesh> piezas_;
	std::vector<glm::mat4> locales_;
	std::vector<glm::vec3> colores_;

	glm::mat4 pose_{1.0f};
};
