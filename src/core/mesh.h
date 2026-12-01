#pragma once

#include <glad/gl.h>

#include "vertex.h"

// Dueña del VAO/VBO/EBO de una malla. Move-only: al destruirse libera sola
// los recursos de la GPU (RAII), evitando fugas de memoria en la GPU.
class Mesh
{
public:
	Mesh() = default;
	~Mesh();

	Mesh(const Mesh&) = delete;
	Mesh& operator=(const Mesh&) = delete;

	Mesh(Mesh&& other) noexcept;
	Mesh& operator=(Mesh&& other) noexcept;

	// Sube los datos (vertices + indices) a la GPU, armando VBO, EBO y VAO.
	void load(const MeshData& data);

	// Libera los recursos de la GPU (VAO/VBO/EBO). La llama el destructor.
	void clear();

	GLuint vao() const { return vao_; }
	GLsizei count() const { return count_; } // cantidad de indices

private:
	GLuint vao_ = 0;
	GLuint vbo_ = 0;
	GLuint ebo_ = 0;
	GLsizei count_ = 0;
};
