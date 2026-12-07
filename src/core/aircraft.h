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
	glm::vec3 especular;
	float brillo;
};

// Compone varias primitivas (fuselaje, nariz, ala, cola) en un solo
// cuerpo rigido. Las matrices "locales" (como esta armado el avion) se
// calculan una sola vez en init(). La matriz de "pose" (donde esta y
// hacia donde mira el avion completo) se recalcula en cada cuadro con
// update().

// Pose del avion ya expresada en los ejes de la escena (OpenGL).
struct PoseGl {
	glm::vec3 posicion;	// x = este, y = arriba, z = -norte
	float phi, theta, psi;	// alabeo, cabeceo, guinada [rad]
};

class Aircraft
{
public:
	void init();

	// Arma pose_ a partir de la posicion y la actitud del avion.
	void update(const PoseGl& pose);

	// Agrega una RenderItem por pieza, con model = pose * local.
	void collect(std::vector<RenderItem>& items) const;

	// Para la camara: posicion del avion, y hacia donde apuntan su nariz
	// ("adelante") y su dorso ("arriba") en coordenadas del mundo. Se
	// derivan de pose_: la traslacion es la 4ta columna, y adelante/arriba
	// salen de rotar los ejes locales (0,0,-1) y (0,1,0) con la PARTE DE
	// ROTACION de pose_ (por eso mat3: descarta la traslacion, un vector
	// de direccion no se traslada).
	glm::vec3 posicion() const { return glm::vec3(pose_[3]); }
	glm::vec3 adelante() const { return glm::mat3(pose_) * glm::vec3(0.0f, 0.0f, -1.0f); }
	glm::vec3 arriba()   const { return glm::mat3(pose_) * glm::vec3(0.0f, 1.0f, 0.0f); }

private:
	// Mismo indice en las 5 listas = misma pieza (malla, matriz local, y los
	// tres datos de su material: color, especular y brillo).
	std::vector<Mesh> piezas_;
	std::vector<glm::mat4> locales_;
	std::vector<glm::vec3> colores_;
	std::vector<glm::vec3> especulares_;
	std::vector<float> brillos_;

	glm::mat4 pose_{1.0f};
};
