#include "obj_loader.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

namespace {

std::map<std::string, ObjMaterial> leer_mtl(const std::string& ruta)
{
	std::map<std::string, ObjMaterial> materiales;
	std::ifstream archivo(ruta);
	if (!archivo) {
		std::cerr << "No se pudo abrir el .mtl: " << ruta << std::endl;
		return materiales;
	}

	std::string linea, actual;
	while (std::getline(archivo, linea)) {
		std::istringstream ss(linea);
		std::string clave;
		ss >> clave;
		if (clave == "newmtl") {
			ss >> actual;
			materiales[actual] = ObjMaterial{};
		} else if (clave == "Kd") {
			glm::vec3& kd = materiales[actual].kd;
			ss >> kd.x >> kd.y >> kd.z;
		} else if (clave == "Ks") {
			glm::vec3& ks = materiales[actual].ks;
			ss >> ks.x >> ks.y >> ks.z;
		} else if (clave == "Ns") {
			ss >> materiales[actual].ns;
		}
	}
	return materiales;
}

} // namespace

std::vector<ObjParte> cargar_obj(const std::string& ruta)
{
	std::ifstream archivo(ruta);
	if (!archivo) {
		std::cerr << "No se pudo abrir el .obj: " << ruta << std::endl;
		return {};
	}

	const size_t barra = ruta.find_last_of('/');
	const std::string carpeta = (barra == std::string::npos) ? "" : ruta.substr(0, barra + 1);

	// Las 3 listas del .obj. Las caras ("f") las referencian por numero de fila.
	std::vector<glm::vec3> posiciones;
	std::vector<glm::vec3> normales;
	std::vector<glm::vec2> uvs;

	std::map<std::string, ObjMaterial> materiales;
	std::vector<ObjParte> partes;
	std::map<std::string, size_t> indice_de_parte; // nombre de material -> posicion en 'partes'
	size_t actual = 0;
	bool hay_actual = false;

	// Devuelve la parte de ese material, creandola la primera vez. El .obj puede
	// volver a pedir un material ya usado: esas caras van a la misma parte.
	auto parte_de = [&](const std::string& nombre) {
		auto it = indice_de_parte.find(nombre);
		if (it == indice_de_parte.end()) {
			partes.push_back({MeshData{}, materiales[nombre]});
			it = indice_de_parte.emplace(nombre, partes.size() - 1).first;
		}
		return it->second;
	};

	std::string linea;
	while (std::getline(archivo, linea)) {
		std::istringstream ss(linea); //lee la linea
		std::string clave; //la primera palabra es la clave
		ss >> clave; //la almacena

		if (clave == "v") {
			glm::vec3 p;
			ss >> p.x >> p.y >> p.z;
			posiciones.push_back(p);
		} else if (clave == "vn") {
			glm::vec3 n;
			ss >> n.x >> n.y >> n.z;
			normales.push_back(n);
		} else if (clave == "vt") {
			glm::vec2 uv;
			ss >> uv.x >> uv.y;
			uvs.push_back(uv);
		} else if (clave == "mtllib") { //abrir este catalogo de metariales
			std::string nombre;
			ss >> nombre;
			materiales = leer_mtl(carpeta + nombre);
		} else if (clave == "usemtl") { //las proximas caras usan este material
			std::string nombre;
			ss >> nombre;
			actual = parte_de(nombre);
			hay_actual = true;
		} else if (clave == "f") {
			if (!hay_actual) {
				actual = parte_de("default");
				hay_actual = true;
			}
			MeshData& malla = partes[actual].malla;
			const unsigned int base = static_cast<unsigned int>(malla.vertices.size());

			// Cada esquina "pos/uv/normal" (numeros desde 1) pasa a ser un Vertex completo.
			//Ya armamos los vertices de las caras
			std::string esquina; //guarda "2/1/1"
			unsigned int cantidad = 0;
			while (ss >> esquina) {
				int p = 0, t = 0, n = 0;
				std::sscanf(esquina.c_str(), "%d/%d/%d", &p, &t, &n);
				malla.vertices.push_back({posiciones[p - 1], normales[n - 1], uvs[t - 1]});
				++cantidad;
			}

			//Armamos tirnauglos con vertices
			// Triangulacion en abanico: n esquinas -> n-2 triangulos, todos desde la 1a.
			for (unsigned int i = 1; i + 1 < cantidad; ++i) {
				malla.indices.insert(malla.indices.end(), {base, base + i, base + i + 1});
			}
		}
	}

	return partes;
}
