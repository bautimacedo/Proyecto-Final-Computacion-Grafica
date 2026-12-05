#pragma once

#include <glm/glm.hpp>

// Los 3 modos minimos que pide la consigna: cabina (primera persona),
// tercera persona (chase cam) y lateral (fija, al costado).
enum class CameraMode {
	Cabina,
	TerceraPersona,
	Lateral,
};

// Los 3 datos que necesita glm::lookAt. No es una matriz todavia: eso lo arma
// quien llama, con glm::lookAt(eye, center, up).
struct ViewParams {
	glm::vec3 eye; //Posicion de la camara
	glm::vec3 center; //Punto hacia donde mira
	glm::vec3 up; //Vector look up
};

// Dado el estado actual del avion (posicion, hacia donde apunta su nariz y
// cual es su "arriba" propio -- los 3 en espacio del mundo, rotan con el
// avion), devuelve eye/center/up para el modo pedido.
//
// Cabina: up = arriba del AVION (rota con el, es realista ir "pegado").
// TerceraPersona y Lateral: up = arriba del MUNDO, fijo (0,1,0) -- la camara
// no se marea cuando el avion rola.
ViewParams camara_para(CameraMode modo,
			const glm::vec3& pos_avion,
			const glm::vec3& adelante_avion,
			const glm::vec3& arriba_avion);
