#pragma once

#include "alturas.h"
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

// Terreno: grilla de N x N celdas (N+1 vertices por lado), separados "paso"
// metros. La altura de cada vertice la da "altura". Va de (0,0,0) a
// (N*paso, *, N*paso): x crece con la columna j, z con la fila i.
// Las normales salen de las alturas vecinas (diferencias centradas).
MeshData terreno(int N, float paso, const Alturas& altura);

// Toro (una dona) centrado en el origen: el agujero mira hacia el eje Z.
// "radio" va del centro al medio del tubo y "grosor" es el radio del tubo.
MeshData toro(float radio, float grosor, int gajos, int lados);

} // namespace primitives
