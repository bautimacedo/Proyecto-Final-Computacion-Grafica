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
#include "camera.h"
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

// Modo de camara actual, se cambia con las teclas 1/2/3 en processInput.
static CameraMode g_modo_camara = CameraMode::TerceraPersona;

static void error_callback(int error, const char *description);
static void framebuffer_size_callback(GLFWwindow* window,
                                      int width, int height);
static void processInput(GLFWwindow *window);
static void print_gl_version(void);

 // Vertex Shader, dado un vertice sale su posicion en el mundo
static const char* vs_source =
    "#version 460 core\n"
    "layout(location = 0) in vec3 aPos;\n"
    "layout(location = 1) in vec3 aNormal;\n"
    "layout(location = 2) in vec2 aTexCoords;\n"
    "uniform mat4 uModel;\n"
    "uniform mat4 uView;\n"
    "uniform mat4 uProjection;\n"
    "out vec3 vNormal;\n" //normal rotada salida a prox paso
    "out vec3 vPosMundo;\n" //posicion del mundo salida a prox paso
    "void main() {\n"
    "    vec4 mundo = uModel * vec4(aPos, 1.0);\n"
    "    vNormal = mat3(uModel) * aNormal;\n"
    "    vPosMundo = vec3(mundo);\n"
    "    gl_Position = uProjection * uView * mundo;\n"
    "}\n";

//Fragment Shader, dado el triangulo (Post Rasterizacion) se define el color de los pixeles internos del rtiangulo
static const char* fs_source =
    "#version 460 core\n"
    "in vec3 vNormal;\n"
    "in vec3 vPosMundo;\n"
    "uniform vec3 uColor;\n"
    "uniform vec3 uLuzDir;\n"
    "uniform vec3 uCamPos;\n"
    "uniform vec3 uEspecular;\n"
    "uniform float uBrillo;\n"
    "out vec4 FragColor;\n"
    "const float kAmbiente = 0.2;\n"
    "void main() {\n"
    "    vec3 N = normalize(vNormal);\n"
    "    vec3 L = normalize(uLuzDir);\n"
    "    vec3 V = normalize(uCamPos - vPosMundo);\n"
    "    vec3 R = reflect(-L, N);\n"
    "    float difusa = max(dot(N, L), 0.0);\n"
    "    float espec = difusa > 0.0 ? pow(max(dot(R, V), 0.0), uBrillo) : 0.0;\n"
    "    vec3 color = uColor * (kAmbiente + difusa) + uEspecular * espec;\n"
    "    FragColor = vec4(color, 1.0);\n" //Color resultante
    "}\n";

// Direccion HACIA el sol, en coordenadas del mundo (el sol esta tan lejos
// que todos los rayos son paralelos: alcanza con un vector fijo).
static const glm::vec3 kLuzDir = glm::normalize(glm::vec3(0.3f, 1.0f, 0.2f));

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

	// Projection: la misma para las 3 camaras, solo cambia la View segun
	// el modo. fov=45, near/far arbitrarios para esta escena chica.
	const glm::mat4 projection = glm::perspective(
		glm::radians(45.0f),
		(float)kWindowWidth / (float)kWindowHeight,
		0.1f, 100.0f);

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

		// rendering commands here
		glClearColor(51.0f/256, 55.0f/256, 76.0f/256, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// 9. Practico 4: el avion cabecea solo (nariz sube y baja) para
		// mostrar que todas las piezas giran juntas, alrededor del mismo
		// punto de referencia (no cada una por su lado).
		float angulo_cabeceo = std::sin((float)glfwGetTime()) * 30.0f;
		avion.update(glm::vec3(0.0f, 0.0f, 0.0f), angulo_cabeceo);

		// Camara: se recalcula cada cuadro a partir de donde esta el avion
		// AHORA (ya actualizado arriba). View es la unica que cambia segun
		// el modo; Projection es siempre la misma (se armo antes del loop).
		const ViewParams vp = camara_para(g_modo_camara, avion.posicion(),
						   avion.adelante(), avion.arriba());
		const glm::mat4 view = glm::lookAt(vp.eye, vp.center, vp.up);

		items.clear();
		avion.collect(items);

		shader.use();
		shader.set_uniform("uView", view);
		shader.set_uniform("uProjection", projection);
		shader.set_uniform("uLuzDir", kLuzDir);
		shader.set_uniform("uCamPos", vp.eye);
		for (const RenderItem& item : items) {
			shader.set_uniform("uModel", item.model);
			shader.set_uniform("uColor", item.color);
			shader.set_uniform("uEspecular", item.especular);
			shader.set_uniform("uBrillo", item.brillo);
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

	// 1/2/3: cambiar de camara (cabina / tercera persona / lateral).
	if(glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) g_modo_camara = CameraMode::Cabina;
	if(glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) g_modo_camara = CameraMode::TerceraPersona;
	if(glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) g_modo_camara = CameraMode::Lateral;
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
