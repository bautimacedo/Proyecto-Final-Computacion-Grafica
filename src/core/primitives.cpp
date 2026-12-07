#include "primitives.h"

#include <algorithm>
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

MeshData toro(float radio, float grosor, int gajos, int lados)
{
	MeshData data;

	// Dos vueltas: u recorre el aro grande y v recorre el circulito del tubo.
	for (int i = 0; i <= gajos; ++i) {
		const float u = 2.0f * kPi * i / gajos;
		const glm::vec3 afuera(std::cos(u), std::sin(u), 0.0f);	// del centro al tubo
		for (int j = 0; j <= lados; ++j) {
			const float v = 2.0f * kPi * j / lados;
			const glm::vec3 normal = afuera * std::cos(v) + glm::vec3(0.0f, 0.0f, std::sin(v));
			const glm::vec3 pos = afuera * radio + normal * grosor;
			data.vertices.push_back({pos, normal, {float(i) / gajos, float(j) / lados}});
		}
	}

	// Dos triangulos por cada cuadradito de la grilla (u, v).
	for (int i = 0; i < gajos; ++i) {
		for (int j = 0; j < lados; ++j) {
			const unsigned int a = i * (lados + 1) + j;
			const unsigned int b = a + lados + 1;	// mismo j, siguiente gajo
			data.indices.insert(data.indices.end(), {a, b, b + 1, a, b + 1, a + 1});
		}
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

//Terreno tiene N,Paso y le pasamos la Altura que involucra frecuencia, amplitud y semila
MeshData terreno(int N, float paso, const Alturas& altura)
{
	MeshData data;
	const int lado = N + 1;	// vertices por lado: hay N celdas, asi que N+1 puntos
	data.vertices.reserve(lado * lado);
	data.indices.reserve(N * N * 6);

	// Altura de un vecino. En el borde no hay vecino afuera: se usa el del
	// borde mismo (clamp), asi la normal nunca queda en cero.
	auto h = [&](int i, int j) { return altura(std::clamp(i, 0, N), std::clamp(j, 0, N)); };

	//Definimos la posicion,normal,uv de cada vertice
	for (int i = 0; i <= N; ++i) {
		for (int j = 0; j <= N; ++j) {
			Vertex v;
			v.position = glm::vec3(j * paso, altura(i, j), i * paso);
			// Normal por diferencias centradas: cuanto sube el terreno hacia cada lado.
			v.normal = glm::normalize(glm::vec3(h(i, j - 1) - h(i, j + 1),
							    2.0f * paso,
							    h(i - 1, j) - h(i + 1, j)));
			v.tex_coords = glm::vec2(float(j) / N, float(i) / N);
			data.vertices.push_back(v);
		}
	}

	//Definimos los triangulos utilizando los vertices
	auto idx = [lado](int i, int j) { return static_cast<unsigned int>(i * lado + j); };
	for (int i = 0; i < N; ++i) {
		for (int j = 0; j < N; ++j) {
			const unsigned int a = idx(i, j),     b = idx(i, j + 1);
			const unsigned int d = idx(i + 1, j), c = idx(i + 1, j + 1);
			data.indices.insert(data.indices.end(), {a, d, c});
			data.indices.insert(data.indices.end(), {a, c, b});
		}
	}
	return data;
}

} // namespace primitives
