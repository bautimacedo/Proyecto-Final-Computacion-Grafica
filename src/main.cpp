#include <cmath>            // sin
#include <cstdlib>          // EXIT_FAILURE, EXIT_SUCCESS
#include <iostream>
#include <string>
#include <vector>

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "aircraft.h"
#include "mesh.h"
#include "primitives.h"
#include "shader.h"

static const char* kWindowTitle     = "OpenGL template project";
static constexpr int kWindowWidth   = 800;
static constexpr int kWindowHeight  = 600;
static constexpr int kGLVerMajor    = 4;
static constexpr int kGLVerMinor    = 6;

static int glfw_error_code{};
static std::string glfw_error_str{};

// Angulos de "camara" (en realidad orbitan la escena entera), controlados
// con las flechas del teclado en processInput. Todavia no hay matriz de
// vista/proyeccion real (eso es Unidad VII); esto es una version minima.
static float g_angulo_x = 20.0f;
static float g_angulo_y = -30.0f;

static void error_callback(int error, const char *description);
static void framebuffer_size_callback(GLFWwindow* window,
                                      int width, int height);
static void processInput(GLFWwindow *window);
static void print_gl_version(void);

 // 1. Shaders: el vertice ahora tiene posicion+normal+uv (Practico 3, sin
 // color). El color y la matriz de modelo llegan como uniform, uno por
 // pieza dibujada. La normal y el uv todavia no se usan (se preparan para
 // iluminacion y texturas mas adelante), pero hay que declararlos igual
 // porque son parte de la tupla del vertice.
static const char* vs_source =
    "#version 460 core\n"
    "layout(location = 0) in vec3 aPos;\n"
    "layout(location = 1) in vec3 aNormal;\n"
    "layout(location = 2) in vec2 aTexCoords;\n"
    "uniform mat4 uModel;\n"
    "void main() {\n"
    "    gl_Position = uModel * vec4(aPos, 1.0);\n"
    "}\n";
static const char* fs_source =
    "#version 460 core\n"
    "uniform vec3 uColor;\n"
    "out vec4 FragColor;\n"
    "void main() { FragColor = vec4(uColor, 1.0); }\n";

int main()
{
	 // Set error callback before initialization so we can be notified
	glfwSetErrorCallback(error_callback);
	
	// Init GLFW
	if (!glfwInit()) {
		const std::string error_msg = "GLFW initialization failed!";
        const std::string glfw_error_msg = std::to_string(glfw_error_code) +
                                           "): " + glfw_error_str;
		std::cout << error_msg + " - GLFW(" + glfw_error_msg << std::endl;
		return EXIT_FAILURE;
	}
	
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, kGLVerMajor);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, kGLVerMinor);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	
	GLFWwindow* window = glfwCreateWindow(kWindowWidth,
					      kWindowHeight,
					      kWindowTitle, nullptr, nullptr);
	
	if (window == nullptr){
		// Clean resources already created
		glfwTerminate();
		
		const std::string error_msg = "GLFW window creation failed!";
        const std::string glfw_error_msg = std::to_string(glfw_error_code) +
                                           "): " + glfw_error_str;
		std::cout << error_msg + " - GLFW(" + glfw_error_msg << std::endl;
		
		return EXIT_FAILURE;
	}
	
	glfwMakeContextCurrent(window);
	
	// Load GLAD pointers in the current GLFW context
	if (!gladLoadGL(glfwGetProcAddress)) {
		// Clean resources already created
		glfwDestroyWindow(window);
		glfwTerminate();
		
		std::cout << "GLAD initialization failed!" << std::endl;
		
		return EXIT_FAILURE;
	}

	// Show current system OpenGL info
	print_gl_version();

	// RAII: shader y malla se liberan solas al salir de este bloque,
	// antes de destruir el contexto de OpenGL (antes de glfwTerminate).
	{
	// 8. Creamos el shader (compila + linkea, con chequeo de logs)
	Shader shader;
	shader.compile_from_source(vs_source, fs_source);

	// 2-3. Practico 4: el avion arma sus propias mallas y matrices locales
	// una sola vez en init(). update()/collect() se llaman cada cuadro.
	Aircraft avion;
	avion.init();
	std::vector<RenderItem> items;

	glEnable(GL_DEPTH_TEST);

	
	
	// Set GLFW callbacks
	//glViewport(0, 0, kWindowWidth, kWindowHeight);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// Configure sync with monitor
    // interval: the number of screen updates to wait from the time
    // glfwSwapBuffers was called before swapping the buffers and returning.
	// 0 -> run at code speed (don't sync to monitor)
	// 1 -> sync with motinor refresh rate (code run at monitor refresh rate)
    // 2 -> sync with half monitor refresh rate (code run at half monitor
    //      refresh rate)
	glfwSwapInterval(1);
	
	while(!glfwWindowShouldClose(window)){
		// input
		processInput(window);

		// "camara": orbita la escena entera segun los angulos actuales
		// (se actualizan en processInput con las flechas). El escalado
		// (aplicado de ultimo) achica todo por igual, como un zoom-out,
		// ya que todavia no hay una proyeccion real (Unidad VII).
		glm::mat4 vista = glm::scale(glm::mat4(1.0f), glm::vec3(0.5f));
		vista = glm::rotate(vista, glm::radians(g_angulo_x), glm::vec3(1, 0, 0));
		vista = glm::rotate(vista, glm::radians(g_angulo_y), glm::vec3(0, 1, 0));

		// rendering commands here
		glClearColor(51.0f/256, 55.0f/256, 76.0f/256, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// 9. Practico 4: el avion cabecea solo (nariz sube y baja) para
		// mostrar que todas las piezas giran juntas, alrededor del mismo
		// punto de referencia (no cada una por su lado).
		float angulo_cabeceo = std::sin((float)glfwGetTime()) * 30.0f;
		avion.update(glm::vec3(0.0f, 0.0f, 0.0f), angulo_cabeceo);

		items.clear();
		avion.collect(items);

		shader.use();
		for (const RenderItem& item : items) {
			shader.set_uniform("uModel", vista * item.model);
			shader.set_uniform("uColor", item.color);
			glBindVertexArray(item.mesh->vao());
			glDrawElements(GL_TRIANGLES, item.mesh->count(), GL_UNSIGNED_INT, nullptr);
		}
		
		// check and call events and swap the buffers
		glfwSwapBuffers(window);
		glfwPollEvents();
	}
	} // fin del bloque RAII: shader y avion ya liberaron sus recursos GPU

	// Clean resources before close
	glfwDestroyWindow(window);
	glfwTerminate();
	
	return EXIT_SUCCESS;
}

void error_callback(int error, const char *description){
    glfw_error_code = error;
    glfw_error_str = std::string(description);
}

void framebuffer_size_callback([[maybe_unused]]  GLFWwindow* window,
                               int width, int height){
	glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window){
	if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS){
		glfwSetWindowShouldClose(window, true);
	}

	const float velocidad = 1.0f; // grados por cuadro
	if(glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  g_angulo_y -= velocidad;
	if(glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) g_angulo_y += velocidad;
	if(glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    g_angulo_x -= velocidad;
	if(glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  g_angulo_x += velocidad;
}

void print_gl_version(void){
    // show gl info
    std::cout << " OpenGL Vendor: "
              << glGetString(GL_VENDOR) << std::endl;
    std::cout << " OpenGL Renderer: "
              << glGetString(GL_RENDERER) << std::endl;
    std::cout << " OpenGL Version: "
              << glGetString(GL_VERSION) << std::endl;
    std::cout << " GLSL Version: "
              << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
}
