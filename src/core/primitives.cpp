#include "primitives.h"

#include <cmath>

namespace primitives {

namespace {
constexpr float kPi = 3.14159265358979323846f;
}

MeshData cube(float sx, float sy, float sz)
{
	const float x = sx * 0.5f;
	const float y = sy * 0.5f;
	const float z = sz * 0.5f;

	MeshData data;

	// Agrega una cara: 4 vertices propios (comparten normal, no se
	// comparten con otras caras porque la normal apunta distinto) + 2 triangulos.
	auto add_face = [&data](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
				 glm::vec3 normal) {
		unsigned int base = static_cast<unsigned int>(data.vertices.size());
		data.vertices.push_back({a, normal, {0.0f, 0.0f}});
		data.vertices.push_back({b, normal, {1.0f, 0.0f}});
		data.vertices.push_back({c, normal, {1.0f, 1.0f}});
		data.vertices.push_back({d, normal, {0.0f, 1.0f}});
		data.indices.insert(data.indices.end(), {
			base + 0, base + 1, base + 2,
			base + 0, base + 2, base + 3
		});
	};

	// Frente (+z)
	add_face({-x, -y, z}, { x, -y, z}, { x, y, z}, {-x, y, z}, {0, 0, 1});
	// Atras (-z)
	add_face({ x, -y, -z}, {-x, -y, -z}, {-x, y, -z}, { x, y, -z}, {0, 0, -1});
	// Derecha (+x)
	add_face({ x, -y, z}, { x, -y, -z}, { x, y, -z}, { x, y, z}, {1, 0, 0});
	// Izquierda (-x)
	add_face({-x, -y, -z}, {-x, -y, z}, {-x, y, z}, {-x, y, -z}, {-1, 0, 0});
	// Arriba (+y)
	add_face({-x, y, z}, { x, y, z}, { x, y, -z}, {-x, y, -z}, {0, 1, 0});
	// Abajo (-y)
	add_face({-x, -y, -z}, { x, -y, -z}, { x, -y, z}, {-x, -y, z}, {0, -1, 0});

	return data;
}

MeshData cylinder(float radio, float largo, int gajos)
{
	MeshData data;
	const int N = gajos;
	const float half_l = largo * 0.5f;

	// Genera un anillo completo (N+1 vertices, el ultimo repite al primero
	// porque la coordenada u difiere en la costura) y devuelve donde empieza.
	auto add_ring = [&data, N, radio](float y, float v) {
		unsigned int inicio = static_cast<unsigned int>(data.vertices.size());
		for (int i = 0; i <= N; ++i) {
			float th = 2.0f * kPi * i / N;
			glm::vec3 pos(radio * std::cos(th), y, radio * std::sin(th));
			glm::vec3 normal(std::cos(th), 0.0f, std::sin(th));
			data.vertices.push_back({pos, normal, {float(i) / N, v}});
		}
		return inicio;
	};

	unsigned int abajo = add_ring(-half_l, 0.0f);
	unsigned int arriba = add_ring(half_l, 1.0f);

	for (int i = 0; i < N; ++i) {
		unsigned int b0 = abajo + i,  b1 = abajo + i + 1;
		unsigned int t0 = arriba + i, t1 = arriba + i + 1;
		data.indices.insert(data.indices.end(), {
			b0, b1, t1,
			b0, t1, t0
		});
	}

	return data;
}

MeshData cone(float radio, float altura, int gajos)
{
	MeshData data;
	const int N = gajos;
	const float half_h = altura * 0.5f;
	const float denom = std::sqrt(altura * altura + radio * radio);

	// Anillo de la base (N+1 vertices), con la normal lateral inclinada
	// (no apunta puro hacia afuera como en el cilindro).
	unsigned int base = static_cast<unsigned int>(data.vertices.size());
	for (int i = 0; i <= N; ++i) {
		float th = 2.0f * kPi * i / N;
		glm::vec3 pos(radio * std::cos(th), -half_h, radio * std::sin(th));
		glm::vec3 normal(std::cos(th) * altura / denom,
				  radio / denom,
				  std::sin(th) * altura / denom);
		data.vertices.push_back({pos, normal, {float(i) / N, 0.0f}});
	}

	// Apice: una copia por gajo (su normal, hacia arriba, difiere de la
	// lateral, asi que no se puede compartir con el anillo de la base).
	unsigned int apice = static_cast<unsigned int>(data.vertices.size());
	for (int i = 0; i < N; ++i) {
		glm::vec3 pos(0.0f, half_h, 0.0f);
		glm::vec3 normal(0.0f, 1.0f, 0.0f);
		data.vertices.push_back({pos, normal, {(i + 0.5f) / N, 1.0f}});
	}

	// Abanico: cada triangulo va de 2 vertices vecinos de la base al apice.
	for (int i = 0; i < N; ++i) {
		data.indices.insert(data.indices.end(), {base + i, base + i + 1, apice + i});
	}

	return data;
}

} // namespace primitives
