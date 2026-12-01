#include "mesh.h"

#include <cstddef> // offsetof

Mesh::~Mesh()
{
	clear();
}

Mesh::Mesh(Mesh&& other) noexcept
	: vao_(other.vao_), vbo_(other.vbo_), ebo_(other.ebo_), count_(other.count_)
{
	other.vao_ = 0;
	other.vbo_ = 0;
	other.ebo_ = 0;
	other.count_ = 0;
}

Mesh& Mesh::operator=(Mesh&& other) noexcept
{
	if (this != &other) {
		clear();
		vao_ = other.vao_;
		vbo_ = other.vbo_;
		ebo_ = other.ebo_;
		count_ = other.count_;
		other.vao_ = 0;
		other.vbo_ = 0;
		other.ebo_ = 0;
		other.count_ = 0;
	}
	return *this;
}

void Mesh::load(const MeshData& data)
{
	clear();

	glCreateBuffers(1, &vbo_);
	glNamedBufferData(vbo_, data.vertices.size() * sizeof(Vertex),
			  data.vertices.data(), GL_STATIC_DRAW);

	glCreateBuffers(1, &ebo_);
	glNamedBufferData(ebo_, data.indices.size() * sizeof(unsigned int),
			  data.indices.data(), GL_STATIC_DRAW);

	glCreateVertexArrays(1, &vao_);
	glVertexArrayVertexBuffer(vao_, 0, vbo_, 0, sizeof(Vertex));
	glVertexArrayElementBuffer(vao_, ebo_);

	// atributo 0: posicion (vec3)
	glVertexArrayAttribFormat(vao_, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
	glVertexArrayAttribBinding(vao_, 0, 0);
	glEnableVertexArrayAttrib(vao_, 0);

	// atributo 1: normal (vec3)
	glVertexArrayAttribFormat(vao_, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, normal));
	glVertexArrayAttribBinding(vao_, 1, 0);
	glEnableVertexArrayAttrib(vao_, 1);

	// atributo 2: coordenadas de textura (vec2)
	glVertexArrayAttribFormat(vao_, 2, 2, GL_FLOAT, GL_FALSE, offsetof(Vertex, tex_coords));
	glVertexArrayAttribBinding(vao_, 2, 0);
	glEnableVertexArrayAttrib(vao_, 2);

	count_ = static_cast<GLsizei>(data.indices.size());
}

void Mesh::clear()
{
	if (vao_) { glDeleteVertexArrays(1, &vao_); vao_ = 0; }
	if (vbo_) { glDeleteBuffers(1, &vbo_); vbo_ = 0; }
	if (ebo_) { glDeleteBuffers(1, &ebo_); ebo_ = 0; }
	count_ = 0;
}
