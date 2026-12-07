#pragma once

#include <string>
#include <vector>

#include <glad/gl.h>
#include <glm/glm.hpp>

#include "shader.h"

// HUD: instrumentos dibujados ENCIMA de la escena, en una segunda pasada. Las
// coordenadas son pixeles de la pantalla, con (0,0) abajo a la izquierda.
// Datos de vuelo que muestra el HUD, ya en unidades de aviacion.
struct DatosHud
{
	float velocidad_kt;	// nudos
	float altitud_ft;	// pies sobre el nivel del mar
	float cabeceo;		// theta [rad], positivo = nariz arriba
	float alabeo;		// phi [rad], positivo = ala derecha abajo
	int aros_pasados;	// cuantos aros del circuito ya se atravesaron
	int aros_total;
	std::string aviso;	// mensaje grande arriba (vacio = no se muestra)
	bool mostrar_flecha = false;	// el proximo aro esta fuera de la pantalla
	glm::vec2 flecha_dir;		// hacia donde apunta, en la pantalla (largo 1)
	float distancia_aro = 0.0f;	// metros hasta el proximo aro
};

class Hud
{
public:
	Hud() = default;
	~Hud();

	Hud(const Hud&) = delete;
	Hud& operator=(const Hud&) = delete;

	// Compila el shader y crea el VAO/VBO. Una vez, con OpenGL ya iniciado.
	void init();

	// Dibuja el HUD
	void dibujar(int ancho, int alto, const DatosHud& datos);

private:
	void linea(glm::vec2 a, glm::vec2 b);	// agrega un segmento a la lista
	void texto(glm::vec2 pos, const std::string& s, float escala);	// pos = arriba a la izquierda
	// Un numero con su recuadro y su unidad; pos = esquina de abajo a la izquierda.
	void indicador(glm::vec2 pos, float valor, const std::string& unidad);

	// Horizonte artificial y escalera de cabeceo alrededor del centro.
	void horizonte(glm::vec2 centro, int alto, float cabeceo, float alabeo);
	// Flecha que apunta en "dir" (largo 1), centrada en "pos".
	void flecha(glm::vec2 pos, glm::vec2 dir);
	// Texto centrado horizontalmente en x; pos.y = borde de arriba.
	void texto_centrado(glm::vec2 pos, const std::string& s, float escala);

	Shader shader_;
	GLuint vao_ = 0;
	GLuint vbo_ = 0;
	std::vector<glm::vec2> puntos_;		// de a pares: cada par es una linea
	std::vector<glm::vec2> triangulos_;	// de a tres: las letras y numeros
};
