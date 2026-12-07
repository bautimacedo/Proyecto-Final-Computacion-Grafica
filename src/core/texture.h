#pragma once

#include <glad/gl.h>

#include <string>
#include <vector>

// Imagen leida de un archivo, ya decodificada: ancho * alto pixeles, cada
// uno con 3 bytes seguidos (R, G, B), de 0 a 255, fila por fila.
struct Imagen
{
	int ancho = 0;
	int alto = 0;
	std::vector<unsigned char> rgb;
};

// Lee un PNG/JPG a la memoria de la PC. Devuelve false (y avisa por consola)
// si no pudo. Todavia no la sube a la GPU. Las texturas 2D se leen dadas
// vuelta (voltear = true, para que v=0 sea el borde de abajo); las caras de
// un cubemap se leen sin voltear.
bool cargar_imagen(const std::string& ruta, Imagen& salida, bool voltear = true);

// Sube la imagen a la GPU como una textura 2D y devuelve su "nombre" (un
// numero). Deja listos los mipmaps y la repeticion (GL_REPEAT). Hay que
// llamarla una sola vez, con el contexto de OpenGL ya creado, y liberar el
// resultado con glDeleteTextures.
GLuint subir_textura(const Imagen& imagen);

// Sube las 6 caras (todas del mismo tamano, en el orden +X, -X, +Y, -Y, +Z, -Z)
// a la GPU como UNA textura cubemap y devuelve su "nombre". Deja listos los
// mipmaps y el borde sin costuras entre caras. Se libera con glDeleteTextures.
GLuint subir_cubemap(const Imagen caras[6]);
