#include "hud.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

// Fuente de letras de un solo archivo: de un texto devuelve cuadraditos.
// (Trae funciones que no usamos: se apaga ese aviso solo para este include.)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "stb_easy_font.h"
#pragma GCC diagnostic pop

namespace {
const char* vs_hud =
    "#version 460 core\n"
    "layout(location = 0) in vec2 aPos;\n"	// posicion en pixeles
    //Con ortogonal nos interesa que el HUD se vea siempre igual, y expresar las cosas en PIXELES.
	"uniform mat4 uProjection;\n"		
    "void main() {\n"
    "    gl_Position = uProjection * vec4(aPos, 0.0, 1.0);\n"
    "}\n";

const char* fs_hud =
    "#version 460 core\n"
    "uniform vec3 uColor;\n"
    "out vec4 FragColor;\n"
    "void main() {\n"
    "    FragColor = vec4(uColor, 1.0);\n"	// color plano: el HUD no se ilumina
    "}\n";
}

Hud::~Hud()
{
	glDeleteVertexArrays(1, &vao_);
	glDeleteBuffers(1, &vbo_);
}

void Hud::init()
{
	shader_.compile_from_source(vs_hud, fs_hud);

	// Un VBO vacio (se llena en cada cuadro) y un VAO que dice como leerlo:
	glCreateBuffers(1, &vbo_);
	glCreateVertexArrays(1, &vao_);
	glVertexArrayVertexBuffer(vao_, 0, vbo_, 0, sizeof(glm::vec2));
	glEnableVertexArrayAttrib(vao_, 0);
	glVertexArrayAttribFormat(vao_, 0, 2, GL_FLOAT, GL_FALSE, 0);
	glVertexArrayAttribBinding(vao_, 0, 0);
}

//Crea una linea en base a dos puntos
void Hud::linea(glm::vec2 a, glm::vec2 b)
{
	puntos_.push_back(a);
	puntos_.push_back(b);
}

void Hud::texto(glm::vec2 pos, const std::string& s, float escala)
{
	// stb devuelve cuadrados de 4 vertices; cada vertice son x, y, z y un color
	// (16 bytes). Su "y" crece hacia ABAJO, al reves que la nuestra.
	struct V { float x, y, z; unsigned char color[4]; };
	static V buffer[4000];
	const int cuadrados = stb_easy_font_print(0.0f, 0.0f, const_cast<char*>(s.c_str()),
						  nullptr, buffer, sizeof(buffer));
	for (int q = 0; q < cuadrados; ++q) {
		glm::vec2 p[4];
		for (int k = 0; k < 4; ++k) {
			p[k] = pos + glm::vec2(buffer[4 * q + k].x, -buffer[4 * q + k].y) * escala;
		}
		// Cada cuadrado son 2 triangulos.
		triangulos_.insert(triangulos_.end(), {p[0], p[1], p[2], p[0], p[2], p[3]});
	}
}

//Un numero con su recuadro (4 lineas) y su unidad arriba
void Hud::indicador(glm::vec2 pos, float valor, const std::string& unidad)
{
	const float ancho = 100.0f, alto = 30.0f; //tamaño fijo
	linea(pos, pos + glm::vec2(ancho, 0.0f));
	linea(pos + glm::vec2(ancho, 0.0f), pos + glm::vec2(ancho, alto));
	linea(pos + glm::vec2(ancho, alto), pos + glm::vec2(0.0f, alto));
	linea(pos + glm::vec2(0.0f, alto), pos);

	texto(pos + glm::vec2(10.0f, 23.0f), std::to_string((int)std::lround(valor)), 2.5f);
	texto(pos + glm::vec2(0.0f, alto + 20.0f), unidad, 2.0f);
}

//Centro de pantalla, alto en pixeles, cabeceo/alaveo en radianes
void Hud::horizonte(glm::vec2 centro, int alto, float cabeceo, float alabeo)
{
	// El alabeo inclina el dibujo: cada punto sale de un triangulo rectangulo,
	// con cateto adyacente = hipotenusa * coseno y opuesto = hipotenusa * seno.
	const float coseno = std::cos(alabeo);
	const float seno   = std::sin(alabeo);

	// Distancia en pixeles del ojo a la pantalla (fov vertical de 45 grados).
	const float focal = alto * 0.5f / std::tan(glm::radians(22.5f));

	// Una marca cada 5 grados; la de 0 grados es el horizonte.
	for (int grados = -60; grados <= 60; grados += 5) {

		//Calculamos D en pixeles, distancia entre el horizonte y donde estamos mirando.
		//D = Focal (ady) * Tangente(angulo) -> Sacamos la distancia que seria el Opuesto
		const float d = focal * std::tan(glm::radians(float(grados)) - cabeceo);
		if (std::abs(d) > 160.0f) //Para no dibujar todos los grados
			continue;	// queda fuera de la zona central

		//El centro de la marca
		const glm::vec2 m(centro.x - d * seno, centro.y + d * coseno);

		const float largo = (grados == 0) ? 130.0f : 70.0f;

		// Punto A: donde empieza la rayita (a 40 px del medio, deja el hueco).
		const float ax = 40.0f * coseno;	// desplazamiento en x
		const float ay = 40.0f * seno;		// desplazamiento en y
		// Punto B: donde termina (a "largo" px del medio).
		const float bx = largo * coseno;
		const float by = largo * seno;

		// Rayita derecha: se suman los desplazamientos. Izquierda: se restan.
		//Linea: (M+A,M+B)
		linea(glm::vec2(m.x + ax, m.y + ay), glm::vec2(m.x + bx, m.y + by));
		linea(glm::vec2(m.x - ax, m.y - ay), glm::vec2(m.x - bx, m.y - by));

		if (grados != 0) { //El horizonte no lleva numero
			// El numero va 12 px despues del punto B de la derecha.
			const float tx = m.x + (largo + 12.0f) * coseno - 8.0f;
			const float ty = m.y + (largo + 12.0f) * seno + 7.0f;
			texto(glm::vec2(tx, ty), std::to_string(grados), 2.0f);
		}
	}
}

void Hud::flecha(glm::vec2 pos, glm::vec2 dir)
{
	const glm::vec2 costado(-dir.y, dir.x);		// dir girada 90 grados
	const glm::vec2 punta = pos + dir * 30.0f;
	const glm::vec2 cola  = pos - dir * 30.0f;
	linea(cola, punta);						// el palo
	linea(punta, punta - dir * 15.0f + costado * 12.0f);	// las dos alitas
	linea(punta, punta - dir * 15.0f - costado * 12.0f);
}

void Hud::texto_centrado(glm::vec2 pos, const std::string& s, float escala)
{
	const float ancho = stb_easy_font_width(const_cast<char*>(s.c_str())) * escala;
	texto(glm::vec2(pos.x - ancho * 0.5f, pos.y), s, escala);
}

void Hud::dibujar(int ancho, int alto, const DatosHud& datos)
{
	//Armar la lista de lineas de este cuadro.
	puntos_.clear();
	triangulos_.clear();

	//Crosshair (son 4 lineas)
	const glm::vec2 c(ancho * 0.5f, alto * 0.5f); //Centro de pantalla
	linea(c + glm::vec2(-24.0f, 0.0f), c + glm::vec2(-8.0f, 0.0f));
	linea(c + glm::vec2(  8.0f, 0.0f), c + glm::vec2(24.0f, 0.0f));
	linea(c + glm::vec2(0.0f, -24.0f), c + glm::vec2(0.0f, -8.0f));
	linea(c + glm::vec2(0.0f,   8.0f), c + glm::vec2(0.0f, 24.0f));

	horizonte(c, alto, datos.cabeceo, datos.alabeo);

	// Velocimetro y altimetros
	indicador(c + glm::vec2(-250.0f, -15.0f), datos.velocidad_kt, "SPD KT");
	indicador(c + glm::vec2( 150.0f, -15.0f), datos.altitud_ft, "ALT FT");

	// Circuito: contador arriba al centro y, debajo, el aviso si hay uno.
	texto_centrado(glm::vec2(c.x, alto - 20.0f), "AROS " + std::to_string(datos.aros_pasados) +
		       "/" + std::to_string(datos.aros_total), 2.5f);
	if (!datos.aviso.empty())
		texto_centrado(glm::vec2(c.x, alto - 60.0f), datos.aviso, 4.0f);

	// Flecha al proximo aro, debajo de la mira, con la distancia abajo.
	if (datos.mostrar_flecha) {
		const glm::vec2 pos(c.x, c.y - 210.0f);
		flecha(pos, datos.flecha_dir);
		texto_centrado(pos + glm::vec2(0.0f, -40.0f),
			       std::to_string(std::lround(datos.distancia_aro)) + " M", 2.0f);
	}

	glDisable(GL_DEPTH_TEST); //Deshabilitamos  depth test porq el HUD va por arriba de todo
	glDisable(GL_CULL_FACE);	// el HUD es 2D: sus triangulos no tienen "atras"
	shader_.use();
	glBindVertexArray(vao_); //Elige los puntos del vao
	glLineWidth(2.0f);	// lineas de 2 pixeles

	// Dibuja todo el HUD de un color, con la proyeccion que le pasen.
	auto pintar = [&](const glm::mat4& proyeccion, const glm::vec3& color) {
		shader_.set_uniform("uProjection", proyeccion);
		shader_.set_uniform("uColor", color);
		glNamedBufferData(vbo_, puntos_.size() * sizeof(glm::vec2), puntos_.data(), GL_STREAM_DRAW);
		glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(puntos_.size()));
		// Las letras son triangulos: mismo buffer y shader, otro dibujo.
		glNamedBufferData(vbo_, triangulos_.size() * sizeof(glm::vec2), triangulos_.data(), GL_STREAM_DRAW);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(triangulos_.size()));
	};

	// Primero la sombra negra, corrida 2 px; encima, lo mismo en verde.
	const glm::mat4 orto = glm::ortho(0.0f, float(ancho), 0.0f, float(alto));
	pintar(glm::translate(orto, glm::vec3(2.0f, -2.0f, 0.0f)), glm::vec3(0.0f));
	pintar(orto, glm::vec3(0.1f, 1.0f, 0.2f));	// verde HUD
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
}
