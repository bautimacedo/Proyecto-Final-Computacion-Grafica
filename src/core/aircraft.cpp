#include "aircraft.h"

#include <utility>

#include <glm/gtc/matrix_transform.hpp>

#include "primitives.h"

namespace {
constexpr float kLargoFuselaje = 3.0f;
constexpr float kRadioFuselaje = 0.3f;
constexpr float kAlturaNariz = 0.8f;
constexpr float kOffsetNariz = kLargoFuselaje * 0.5f + kAlturaNariz * 0.5f;

// Punto que queda fijo al rotar (aprox. 0.438 del largo del fuselaje
// desde la nariz, como indica la guia). Sin esto, el avion rotaria
// alrededor del origen del modelo (la nariz) en vez de este punto.
const glm::vec3 kPuntoReferencia(0.0f, 0.0f, kOffsetNariz - kLargoFuselaje * 0.438f);

// Agrega una pieza a las 3 listas paralelas (misma posicion = misma pieza).
void agregar_pieza(std::vector<Mesh>& piezas, std::vector<glm::mat4>& locales,
		    std::vector<glm::vec3>& colores, Mesh malla,
		    const glm::mat4& local, const glm::vec3& color)
{
	piezas.push_back(std::move(malla));
	locales.push_back(local);
	colores.push_back(color);
}
}

void Aircraft::init()
{
	Mesh malla;

	// Fuselaje: el cilindro se genera con el eje en Y, lo rotamos para
	// que quede a lo largo de Z (adelante del avion).
	malla.load(primitives::cylinder(kRadioFuselaje, kLargoFuselaje, 16));
	glm::mat4 local_fuselaje = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(1, 0, 0));
	agregar_pieza(piezas_, locales_, colores_, std::move(malla), local_fuselaje,
		      glm::vec3(0.6f, 0.6f, 0.65f));

	// Nariz: mismo giro que el fuselaje, corrida hasta la punta delantera.
	malla.load(primitives::cone(kRadioFuselaje, kAlturaNariz, 16));
	glm::mat4 local_nariz = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, kOffsetNariz));
	local_nariz = glm::rotate(local_nariz, glm::radians(90.0f), glm::vec3(1, 0, 0));
	agregar_pieza(piezas_, locales_, colores_, std::move(malla), local_nariz,
		      glm::vec3(0.8f, 0.2f, 0.2f));

	// Ala: centrada en el fuselaje, sin rotar.
	malla.load(primitives::cube(3.0f, 0.15f, 0.8f));
	agregar_pieza(piezas_, locales_, colores_, std::move(malla), glm::mat4(1.0f),
		      glm::vec3(0.2f, 0.4f, 0.9f));

	// Empenaje horizontal: como el ala pero mas chica, en la cola.
	malla.load(primitives::cube(1.2f, 0.1f, 0.5f));
	glm::mat4 local_cola_h = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -kLargoFuselaje * 0.5f));
	agregar_pieza(piezas_, locales_, colores_, std::move(malla), local_cola_h,
		      glm::vec3(0.2f, 0.4f, 0.9f));

	// Empenaje vertical: parado sobre el fuselaje, en la cola.
	malla.load(primitives::cube(0.1f, 0.8f, 0.5f));
	glm::mat4 local_cola_v = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.4f, -kLargoFuselaje * 0.5f));
	agregar_pieza(piezas_, locales_, colores_, std::move(malla), local_cola_v,
		      glm::vec3(0.5f, 0.5f, 0.55f));
}

void Aircraft::update(const glm::vec3& posicion, float angulo_cabeceo)
{
	// Trasladar al punto de referencia -> rotar -> trasladar a la
	// posicion final. Se lee de derecha a izquierda (glm aplica primero
	// la ultima llamada escrita).
	pose_ = glm::translate(glm::mat4(1.0f), posicion);
	pose_ = glm::rotate(pose_, glm::radians(angulo_cabeceo), glm::vec3(1, 0, 0));
	pose_ = glm::translate(pose_, -kPuntoReferencia);
}

void Aircraft::collect(std::vector<RenderItem>& items) const
{
	for (size_t i = 0; i < piezas_.size(); ++i) {
		items.push_back({&piezas_[i], pose_ * locales_[i], colores_[i]});
	}
}
