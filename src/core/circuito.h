#pragma once

#include <glm/glm.hpp>

// Circuito de navegacion: los aros que hay que atravesar, en orden. Estan
// repartidos sobre una circunferencia que arranca donde empieza el avion.
namespace circuito {

constexpr int   kCantidadAros = 5;
constexpr float kRadioAro     = 100.0f;	// metros

// Centro del aro k (0 = el primero), en coordenadas del mundo.
glm::vec3 centro_aro(int k);

// Matriz de modelo del aro k: lo lleva a su lugar y lo pone de frente.
glm::mat4 modelo_aro(int k);

// true si "pos" esta adentro del aro k: a menos de kRadioAro de su centro.
bool dentro_del_aro(int k, const glm::vec3& pos);

} // namespace circuito
