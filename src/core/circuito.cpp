#include "circuito.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace circuito {

namespace {

constexpr float kRadioCircuito = 2500.0f;	// metros
constexpr float kAltura        = 5000.0f;	// la altura a la que arranca el avion

// Cuanto de la vuelta lleva recorrido el aro k: 36, 108, 180, 252 y 324 grados.
float angulo(int k)
{
	return glm::radians(36.0f + 72.0f * k);
}

} // namespace

glm::vec3 centro_aro(int k)
{
	// El avion arranca en (0, 0) mirando a -Z y la vuelta es hacia la derecha:
	// el centro de la circunferencia queda en x = radio.
	const float a = angulo(k);
	return glm::vec3(kRadioCircuito * (1.0f - std::cos(a)),
			 kAltura,
			 -kRadioCircuito * std::sin(a));
}

glm::mat4 modelo_aro(int k)
{
	// Primero se gira (sobre Y) para que mire en la direccion de avance y
	// despues se traslada a su lugar.
	const glm::mat4 m = glm::translate(glm::mat4(1.0f), centro_aro(k));
	return glm::rotate(m, -angulo(k), glm::vec3(0.0f, 1.0f, 0.0f));
}

bool dentro_del_aro(int k, const glm::vec3& pos)
{
	return glm::distance(pos, centro_aro(k)) < kRadioAro;
}

} // namespace circuito
