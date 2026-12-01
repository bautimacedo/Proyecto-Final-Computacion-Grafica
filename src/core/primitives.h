#pragma once

#include "vertex.h"

// Generadores de datos de mallas (vertices + indices). No tocan OpenGL:
// solo calculan numeros en CPU, listos para subir con Mesh::load().
namespace primitives {

// Cubo centrado en el origen. El color ya no va en el vertice (Practico 3):
// cada pieza se pinta con un uniform, por eso alcanza con posicion+normal+uv.
MeshData cube(float sx, float sy, float sz);

// Cilindro centrado en el origen, eje Y. "gajos" controla que tan redondo
// se ve (no el largo). Solo superficie lateral, sin tapas.
MeshData cylinder(float radio, float largo, int gajos);

// Cono centrado en el origen, eje Y, base abajo y apice arriba. Solo
// superficie lateral, sin tapa en la base.
MeshData cone(float radio, float altura, int gajos);

} // namespace primitives
