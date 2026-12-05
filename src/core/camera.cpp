#include "camera.h"

namespace {

constexpr glm::vec3 kArribaMundo(0.0f, 1.0f, 0.0f);

// Offsets relativos al avion, en unidades del mundo (mismas unidades que
// kLargoFuselaje en aircraft.cpp). Se ajustan a ojo mirando el resultado.
constexpr float kCabinaAdelante = 1.0f;
constexpr float kCabinaArriba   = 0.3f;

constexpr float kChaseDetras = 6.0f;
constexpr float kChaseArriba = 2.0f;

constexpr float kLateralCostado = 8.0f;
constexpr float kLateralArriba  = 1.5f;

} // namespace

//Devuelve eye,center,up segun el modo del avion
ViewParams camara_para(CameraMode modo,
			const glm::vec3& pos_avion, //vector posicion
			const glm::vec3& adelante_avion, //vector hacia donde mira
			const glm::vec3& arriba_avion) //vector arriba del avion
{
	switch (modo) {
	case CameraMode::Cabina: {
		const glm::vec3 eye = pos_avion + adelante_avion * kCabinaAdelante
					+ arriba_avion * kCabinaArriba;
		return { eye, eye + adelante_avion, arriba_avion };
	}
	case CameraMode::TerceraPersona: {
		const glm::vec3 eye = pos_avion - adelante_avion * kChaseDetras
					+ kArribaMundo * kChaseArriba;
		return { eye, pos_avion, kArribaMundo };
	}
	case CameraMode::Lateral:
	default: {
		const glm::vec3 derecha_avion = glm::cross(adelante_avion, arriba_avion);
		const glm::vec3 eye = pos_avion + derecha_avion * kLateralCostado
					+ kArribaMundo * kLateralArriba;
		return { eye, pos_avion, kArribaMundo };
	}
	}
}
