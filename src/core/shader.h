#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

// Dueño del programa de shaders linkeado. Move-only: al destruirse libera
// solo el programa de la GPU (RAII).
class Shader
{
public:
	Shader() = default;
	~Shader();

	Shader(const Shader&) = delete;
	Shader& operator=(const Shader&) = delete;

	Shader(Shader&& other) noexcept;
	Shader& operator=(Shader&& other) noexcept;

	// Compila vertex+fragment shader y linkea el programa. Imprime por
	// consola el log de error si algo falla (compilacion o linkeo).
	void compile_from_source(const char* vs_src, const char* fs_src);

	void use() const;

	// Busca el uniform por nombre y le manda el valor (glProgramUniform*, DSA).
	void set_uniform(const std::string& nombre, const glm::mat4& m) const;
	void set_uniform(const std::string& nombre, const glm::vec3& v) const;
	void set_uniform(const std::string& nombre, float x) const;

	// Libera el programa de la GPU. La llama el destructor.
	void clear();

private:
	GLuint program_ = 0;
};
