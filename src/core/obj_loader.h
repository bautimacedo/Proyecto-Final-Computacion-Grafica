#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "vertex.h"

// Los datos de un material del .mtl que usa nuestro shader de Phong.
struct ObjMaterial
{
	glm::vec3 kd{1.0f};   // color base (difuso)
	glm::vec3 ks{0.0f};   // color del brillo especular
	float ns = 32.0f;     // shininess (exponente del especular)
};

// Una malla lista para subir a la GPU + el material con el que se dibuja.
struct ObjParte
{
	MeshData malla;
	ObjMaterial material;
};

// Lee un .obj (y el .mtl que nombra con mtllib) y devuelve una parte por
// cada material distinto. Triangula las caras de 4 o mas vertices.
// Si no puede abrir el archivo, imprime el error y devuelve una lista vacia.
std::vector<ObjParte> cargar_obj(const std::string& ruta);
