#include "shader.h"

#include <iostream>
#include <string>

namespace {

GLuint compile(GLenum type, const char* src, const char* label)
{
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &src, nullptr);
	glCompileShader(shader);

	GLint ok = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		GLint largo = 0;
		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &largo);
		std::string log(largo, '\0');
		glGetShaderInfoLog(shader, largo, nullptr, log.data());
		std::cout << label << ": " << log << std::endl;
	}
	return shader;
}

} // namespace

Shader::~Shader()
{
	clear();
}

Shader::Shader(Shader&& other) noexcept : program_(other.program_)
{
	other.program_ = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept
{
	if (this != &other) {
		clear();
		program_ = other.program_;
		other.program_ = 0;
	}
	return *this;
}

void Shader::compile_from_source(const char* vs_src, const char* fs_src)
{
	clear();

	GLuint vs = compile(GL_VERTEX_SHADER, vs_src, "Vertex shader");
	GLuint fs = compile(GL_FRAGMENT_SHADER, fs_src, "Fragment shader");

	program_ = glCreateProgram();
	glAttachShader(program_, vs);
	glAttachShader(program_, fs);
	glLinkProgram(program_);

	GLint ok = 0;
	glGetProgramiv(program_, GL_LINK_STATUS, &ok);
	if (!ok) {
		GLint largo = 0;
		glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &largo);
		std::string log(largo, '\0');
		glGetProgramInfoLog(program_, largo, nullptr, log.data());
		std::cout << "Program link: " << log << std::endl;
	}

	glDeleteShader(vs);
	glDeleteShader(fs);
}

void Shader::use() const
{
	glUseProgram(program_);
}

void Shader::set_uniform(const std::string& nombre, const glm::mat4& m) const
{
	const int loc = glGetUniformLocation(program_, nombre.c_str());
	glProgramUniformMatrix4fv(program_, loc, 1, GL_FALSE, &m[0][0]);
}

void Shader::set_uniform(const std::string& nombre, const glm::vec3& v) const
{
	const int loc = glGetUniformLocation(program_, nombre.c_str());
	glProgramUniform3fv(program_, loc, 1, &v[0]);
}

void Shader::set_uniform(const std::string& nombre, float x) const
{
	const int loc = glGetUniformLocation(program_, nombre.c_str());
	glProgramUniform1f(program_, loc, x);
}

void Shader::clear()
{
	if (program_) { glDeleteProgram(program_); program_ = 0; }
}
