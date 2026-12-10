// stb_image es de solo encabezado: este define activa su codigo, y debe
// escribirse en UN solo .cpp del proyecto.
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "texture.h"

#include <algorithm>
#include <cmath>
#include <iostream>

bool cargar_imagen(const std::string& ruta, Imagen& salida, bool voltear)
{
	// OpenGL cuenta la altura desde abajo y los archivos desde arriba.
	stbi_set_flip_vertically_on_load(voltear);

	int canales = 0;
	// El ultimo 3 pide siempre 3 canales (RGB), aunque el archivo traiga mas.
	unsigned char* bytes = stbi_load(ruta.c_str(), &salida.ancho, &salida.alto, &canales, 3);
	if (!bytes) {
		std::cerr << "No se pudo leer la imagen '" << ruta << "': "
			  << stbi_failure_reason() << "\n";
		return false;
	}

	// Se copian a un vector (que se libera solo) y se devuelve la memoria de stb.
	salida.rgb.assign(bytes, bytes + salida.ancho * salida.alto * 3);
	stbi_image_free(bytes);
	return true;
}

GLuint subir_textura(const Imagen& imagen) //PC -> GPU
{
	// 1. Crear la textura (vacia). "tex" es su nombre.
	GLuint tex = 0;
	glCreateTextures(GL_TEXTURE_2D, 1, &tex);

	// 2. Reservar memoria: tamano, formato (RGB, 8 bits por canal) y mipmaps
	const int niveles = 1 + (int)std::floor(std::log2((float)std::max(imagen.ancho, imagen.alto)));
	glTextureStorage2D(tex, niveles, GL_RGB8, imagen.ancho, imagen.alto); //reserva lugar

	// 3. Copiar los colores de la PC a la GPU. Los bytes vienen pegados, sin
	// relleno entre filas.
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTextureSubImage2D(tex, 0, 0, 0, imagen.ancho, imagen.alto,
			    GL_RGB, GL_UNSIGNED_BYTE, imagen.rgb.data()); //copia datos de la PC a la memoria de la GPU

	// 4. Como se lee: versiones reducidas, filtros y repeticion en u y v.
	glGenerateTextureMipmap(tex);
	glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(tex, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTextureParameteri(tex, GL_TEXTURE_WRAP_T, GL_REPEAT);

	return tex;
}

GLuint subir_cubemap(const Imagen caras[6])
{
	// 1. Crear la textura: del tipo cubemap, no 2D.
	GLuint tex = 0;
	glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &tex);

	// 2. Reservar memoria para las 6 caras (todas miden lo mismo).
	const int ancho = caras[0].ancho;
	const int alto = caras[0].alto;
	const int niveles = 1 + (int)std::floor(std::log2((float)std::max(ancho, alto)));
	glTextureStorage2D(tex, niveles, GL_RGB8, ancho, alto);

	// 3. Copiar cada cara a su lugar. En un cubemap las caras se numeran 0 a 5
	// (+X, -X, +Y, -Y, +Z, -Z) como si fueran capas de una pila de imagenes.
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	for (int k = 0; k < 6; ++k) {
		glTextureSubImage3D(tex, 0, 0, 0, k, ancho, alto, 1,
				    GL_RGB, GL_UNSIGNED_BYTE, caras[k].rgb.data());
	}

	// 4. Como se lee: mipmaps y filtros como el pasto, pero en los bordes se
	// repite el ultimo pixel (CLAMP_TO_EDGE) en vez de repetir la imagen, y el
	// filtro mezcla pixeles de caras vecinas para que no se vea la costura.
	glGenerateTextureMipmap(tex);
	glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(tex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(tex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTextureParameteri(tex, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

	return tex;
}
