#include "aircraft.h"

#include <utility>

#include <glm/gtc/matrix_transform.hpp>

#include "obj_loader.h"

namespace {
// Agrega una pieza a las 5 listas paralelas (misma posicion = misma pieza).
void agregar_pieza(std::vector<Mesh>& piezas, std::vector<glm::mat4>& locales,
		    std::vector<glm::vec3>& colores, std::vector<glm::vec3>& especulares,
		    std::vector<float>& brillos, Mesh malla, const glm::mat4& local,
		    const ObjMaterial& material)
{
	piezas.push_back(std::move(malla));
	locales.push_back(local);
	colores.push_back(material.kd);
	especulares.push_back(material.ks);
	brillos.push_back(material.ns);
}
}

void Aircraft::init()
{
	// El .obj del S-211 ya viene con todas las piezas en su lugar, centrado en
	// el origen, pero con la nariz hacia -X y las alas a lo largo de Z. En OpenGL
	// "adelante" es -Z (el norte del simulador), asi que todas las piezas comparten
	// este giro de -90 grados alrededor de Y: la nariz pasa de -X a -Z.
	// Ademas se escala para que 1 unidad = 1 metro, como en el simulador: el
	// modelo mide 3,9 de largo y el S-211 real unos 9,3 m.
	const float kEscala = 2.4f;
	glm::mat4 local = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(0, 1, 0));
	local = glm::scale(local, glm::vec3(kEscala));


	//Recorre las partes, las sube a la GPU y las anota en las listas
	for (const ObjParte& parte : cargar_obj("assets/aircraft/s211-v3.obj")) {
		Mesh malla;
		malla.load(parte.malla);
		agregar_pieza(piezas_, locales_, colores_, especulares_, brillos_,
			      std::move(malla), local, parte.material);
	}
}

void Aircraft::update(const PoseGl& pose)
{
	// El modelo esta centrado en el origen, asi que rota alrededor de si mismo:
	// primero se rota y despues se traslada (glm aplica primero la ultima
	// llamada escrita). La actitud va en el orden guinada, cabeceo, alabeo.
	pose_ = glm::translate(glm::mat4(1.0f), pose.posicion);
	pose_ = glm::rotate(pose_, pose.psi,   glm::vec3(0, 1, 0));
	pose_ = glm::rotate(pose_, pose.theta, glm::vec3(1, 0, 0));
	pose_ = glm::rotate(pose_, pose.phi,   glm::vec3(0, 0, 1));
}

void Aircraft::collect(std::vector<RenderItem>& items) const
{
	for (size_t i = 0; i < piezas_.size(); ++i) {
		items.push_back({&piezas_[i], pose_ * locales_[i], colores_[i], especulares_[i], brillos_[i]});
	}
}
