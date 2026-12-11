#include <algorithm>        // min
#include <cmath>            // abs
#include <cstdio>           // printf
#include <cstdlib>          // EXIT_FAILURE, EXIT_SUCCESS
#include <iostream>
#include <string>
#include <vector>

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <dlfdm/defines.h>
#include <dlfdm/fdmsolver.h>
#include <dlfdm/models/aircraft/jettrainer.h>

#include "aircraft.h"
#include "camera.h"
#include "circuito.h"
#include "hud.h"
#include "mesh.h"
#include "primitives.h"
#include "shader.h"
#include "texture.h"

static const char* kWindowTitle     = "Final Computacion Grafica";
static constexpr int kWindowWidth   = 1280;
static constexpr int kWindowHeight  = 720;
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
    "    vec4 mundo = uModel * vec4(aPos, 1.0);\n" //posicion del vertice en el mundo
    "    vNormal = mat3(uModel) * aNormal;\n" //levamos la normal al mundo
    "    vPosMundo = vec3(mundo);\n" //La copiamos a la salida (vPos es out)
    "    gl_Position = uProjection * uView * mundo;\n" //posicion en pantalla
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
    "layout(binding = 0) uniform sampler2D uSuelo;\n" // textura del piso (unidad 0)
    "uniform float uTesela;\n" // metros que cubre una repeticion de la textura; 0 = sin textura
    "out vec4 FragColor;\n"
    "const float kAmbiente = 0.2;\n"
    "const vec3  kSolColor = vec3(0.80, 0.78, 0.75);\n" // luz del sol: menos de 1 para que el blanco no sature, levemente calida
    "const vec3  kNieblaColor  = vec3(0.78, 0.83, 0.91);\n" // el celeste del horizonte del cielo
    "const float kNieblaInicio = 500.0;\n"  // metros: mas cerca, nada de niebla
    "const float kNieblaFin    = 6000.0;\n" // metros: mas lejos, todo niebla
    "void main() {\n"
    "    vec3 N = normalize(vNormal);\n"
    "    vec3 L = normalize(uLuzDir);\n"
    "    vec3 V = normalize(uCamPos - vPosMundo);\n"
    "    vec3 R = reflect(-L, N);\n"
    "    float difusa = max(dot(N, L), 0.0);\n"
    "    float espec = difusa > 0.0 ? pow(max(dot(R, V), 0.0), uBrillo) : 0.0;\n"
    "    vec3 base = uColor;\n"
    "    if (uTesela > 0.0) {\n" // piso: el color sale de la textura
    "        vec2 uv = vPosMundo.xz / uTesela;\n" // cada uTesela metros, u y v suben 1
    "        base = texture(uSuelo, uv).rgb;\n"
    "    }\n"
    "    vec3 color = base * (kAmbiente + kSolColor * difusa) + uEspecular * kSolColor * espec;\n"
    // Niebla: cuanto mas lejos de la camara, mas se mezcla con el color del cielo.
    "    float distancia = length(uCamPos - vPosMundo);\n" //A cuantos mts de la camara esta el pixel
	//Cuantos metros esta dentro del tramo / lo que mide el tramo entero = 0.50, esta en el 50% del tramo, por lo tanto 50% de niebla
    "    float niebla = clamp((distancia - kNieblaInicio) / (kNieblaFin - kNieblaInicio), 0.0, 1.0);\n"
    "    color = mix(color, kNieblaColor, niebla);\n" //Interpolacion lineal
    "    FragColor = vec4(color, 1.0);\n" //Color resultante
    "}\n";

// Shaders del cielo. Se dibuja un cubo chico centrado en la camara y cada
// pixel del cubo busca su color en el cubemap usando como direccion la
// posicion del propio cubo (desde el centro hacia afuera).
static const char* vs_cielo_source =
    "#version 460 core\n"
    "layout(location = 0) in vec3 aPos;\n" //Posicion de un vertice del cubo
    "uniform mat4 uView;\n" // la vista SIN la traslacion de la camara
    "uniform mat4 uProjection;\n"
    "out vec3 vDireccion;\n"
    "void main() {\n"
    "    vDireccion = aPos;\n" //Hacia donde mira un punto
    "    gl_Position = uProjection * uView * vec4(aPos, 1.0);\n"
    "}\n";

static const char* fs_cielo_source =
    "#version 460 core\n"
    "in vec3 vDireccion;\n"
    "layout(binding = 1) uniform samplerCube uCielo;\n" //Carga el cubemap
    "out vec4 FragColor;\n"
    "const vec3 kNieblaColor = vec3(0.78, 0.83, 0.91);\n" // el mismo que la niebla de la escena
    "void main() {\n"
    "    vec3 d = normalize(vDireccion);\n"
    "    vec3 cielo = texture(uCielo, d).rgb;\n" // color del cielo en esa direccion
    // Cerca del horizonte se mezcla con el color de la niebla: en el horizonte
    // (d.y = 0) es todo niebla, y a unos 6 grados hacia arriba (d.y = 0.1) ya es
    // todo cielo. Asi no se ve el borde entre el terreno lejano y el cubemap.
    "    float t = clamp(d.y / 0.1, 0.0, 1.0);\n"
    "    FragColor = vec4(mix(kNieblaColor, cielo, t), 1.0);\n"
    "}\n";

// Direccion HACIA el sol, en coordenadas del mundo (el sol esta tan lejos
// que todos los rayos son paralelos: alcanza con un vector fijo).
static const glm::vec3 kLuzDir = glm::normalize(glm::vec3(0.3f, 1.0f, 0.2f));

// Unico lugar donde se pasa de los ejes del simulador (NED) a los de OpenGL.
// Los signos menos de phi y psi solo acomodan el sentido de giro.
static PoseGl to_world(const dlfdm::AircraftState& ned)
{
	PoseGl gl;
	gl.posicion.x =  ned.inertial_position.y;	// este
	gl.posicion.y = -ned.inertial_position.z;	// arriba = -abajo
	gl.posicion.z = -ned.inertial_position.x;	// -norte
	gl.phi   = -ned.phi;
	gl.theta =  ned.theta;
	gl.psi   = -ned.psi;
	return gl;
}

// Acerca "valor" a "objetivo" avanzando como mucho "paso", sin pasarse.
static float rampa(float valor, float objetivo, float paso)
{
	if (valor < objetivo) return std::min(valor + paso, objetivo);
	return std::max(valor - paso, objetivo);
}

// Polling del teclado, una vez por cuadro: modifica los mandos del avion.
// W/S elevador, A/D alerones, Q/E timon, Shift/Ctrl izquierdos motor.
static void leer_controles(GLFWwindow* window, dlfdm::ControlInputs& c,
			   const dlfdm::ControlInputs& trim, const dlfdm::AircraftState& estado,
			   float dt)
{
	const float kMaximo = glm::radians(6.0f);	//Cuanto puede rotar como maximo elevador y alerones
	const float kIda    = glm::radians(12.0f);	//velocidad al apretar
	const float kVuelta = glm::radians(24.0f);	//velocidad al soltar
	const float kMotor  = 0.3f;			// fraccion de potencia por segundo
	const float kMaximoTimon = glm::radians(12.0f);	// el timon tiene mas recorrido: guinar es lento

	auto tecla = [window](int k) { return glfwGetKey(window, k) == GLFW_PRESS ? 1.0f : 0.0f; };

	// Cada eje vale -1, 0 o +1 segun las dos teclas. Signos: elevador + baja
	// la nariz, aleron + baja el ala derecha, timon - lleva la nariz a la derecha.
	const float cabeceo = tecla(GLFW_KEY_W) - tecla(GLFW_KEY_S);
	const float alabeo  = tecla(GLFW_KEY_D) - tecla(GLFW_KEY_A);
	const float guinada = tecla(GLFW_KEY_Q) - tecla(GLFW_KEY_E);
	const float motor   = tecla(GLFW_KEY_LEFT_SHIFT) - tecla(GLFW_KEY_LEFT_CONTROL);

	// Superficies: van hacia trim + desvio, y vuelven al trim al soltar.
	c.elevator = rampa(c.elevator, trim.elevator + cabeceo * kMaximo,
			   (cabeceo != 0.0f ? kIda : kVuelta) * dt);
	c.rudder   = rampa(c.rudder, trim.rudder + guinada * kMaximoTimon,
			   (guinada != 0.0f ? kIda : kVuelta) * dt);

	if (guinada != 0.0f && alabeo == 0.0f) { //Si solo guiñamos
		//Para guinar sin inclinarse, los alerones se mueven solos en contra
		const float phi = std::atan2(std::sin(estado.phi), std::cos(estado.phi)); //angulo de alabeo
		const float p   = estado.body_omega.x;	// velocidad de alabeo
		const float kTope = glm::radians(10.0f); //tope de aleron
		//Cuanto movemos el aleron para enderezar el avion - cuanto mas inclinado, mas aleron en contra
		const float objetivo = std::clamp(trim.aileron - 2.0f * phi - 0.5f * p,
						  trim.aileron - kTope, trim.aileron + kTope);
		c.aileron = rampa(c.aileron, objetivo, 8.0f * kIda * dt);
	} else {
		c.aileron = rampa(c.aileron, trim.aileron + alabeo * kMaximo,
				  (alabeo != 0.0f ? kIda : kVuelta) * dt);
	}

	// El motor no vuelve solo: queda donde se lo deja.
	c.throttle = std::clamp(c.throttle + motor * kMotor * dt, 0.0f, 1.0f);
}

int main()
{
	// La imagen se lee del archivo antes de crear la ventana (no necesita
	// OpenGL); si falla, se sale sin tener nada que limpiar.
	Imagen imagen_pasto;  //disco -> PC
	if (!cargar_imagen("assets/textures/grass.png", imagen_pasto)) {
		return EXIT_FAILURE;
	}

	// Las 6 caras del cielo, en el orden que pide OpenGL para un cubemap:
	// +X (derecha), -X (izquierda), +Y (arriba), -Y (abajo), +Z (frente), -Z (atras).
	const char* kCarasCielo[6] = { "right", "left", "top", "bottom", "front", "back" };
	Imagen imagenes_cielo[6];
	for (int k = 0; k < 6; ++k) {
		const std::string ruta = std::string("assets/textures/cielo/") + kCarasCielo[k] + ".png";
		if (!cargar_imagen(ruta, imagenes_cielo[k], false)) {	// sin voltear
			return EXIT_FAILURE;
		}
	}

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
	// Antialiasing (MSAA): el framebuffer guarda 4 muestras por pixel y al
	// final las promedia. Es supersampling hecho por la GPU.
	glfwWindowHint(GLFW_SAMPLES, 4);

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
	//el shader compila + linkea
	Shader shader;
	shader.compile_from_source(vs_source, fs_source);
	Shader shader_cielo;
	shader_cielo.compile_from_source(vs_cielo_source, fs_cielo_source);

	Hud hud;
	hud.init();

	// 2-3. Practico 4: el avion arma sus propias mallas y matrices locales
	// una sola vez en init(). update()/collect() se llaman cada cuadro.
	Aircraft avion;
	avion.init();
	std::vector<RenderItem> items;

	// Piso provisorio: un cuadrado horizontal en y = 0 (altura cero del
	// simulador), de 100 km de lado, hecho con 2 triangulos.
	const float kMedioLado = 50000.0f;
	const glm::vec3 arriba(0.0f, 1.0f, 0.0f);
	MeshData datos_piso;
	datos_piso.vertices = {
		{ {-kMedioLado, 0.0f, -kMedioLado}, arriba, {0.0f, 0.0f} },
		{ { kMedioLado, 0.0f, -kMedioLado}, arriba, {1.0f, 0.0f} },
		{ { kMedioLado, 0.0f,  kMedioLado}, arriba, {1.0f, 1.0f} },
		{ {-kMedioLado, 0.0f,  kMedioLado}, arriba, {0.0f, 1.0f} },
	};
	datos_piso.indices = { 0, 2, 1,  0, 3, 2 };	// antihorario visto desde arriba
	Mesh piso;
	piso.load(datos_piso);

	// Cubo del cielo: de -1 a +1 (2 x 2 x 2), centrado en el origen. Solo importa
	// hacia donde apunta cada punto, no el tamano.
	Mesh cubo_cielo;
	cubo_cielo.load(primitives::cube(2.0f, 2.0f, 2.0f));

	// Terreno: grilla de 400 x 400 celdas de 25 m = 10 km de lado, con alturas
	// de ruido. La malla va de (0,0) a (10000,10000); se corre medio lado para
	// que el centro quede justo donde arranca el avion (0,0).
	// Las alturas llegan a -368 m, asi que el piso plano de arriba se baja a
	// -400 m: queda de fondo, por debajo del terreno, y no lo tapa.
	const Alturas altura(1337, 0.01f, 800.0f);	// semilla, frecuencia, amplitud
	Mesh terreno;
	terreno.load(primitives::terreno(800, 25.0f, altura));
	// El avion arranca a 5000 m (la unica condicion de equilibrio que trae el FDM,
	// y su atmosfera depende de la altura), asi que en vez de bajar el avion se
	// sube el terreno: su altura media queda a 4000 m sobre el nivel del mar y el
	// avion vuela unos 1000 m por encima, donde el relieve se nota.
	const float kAlturaSuelo = 4000.0f;
	const glm::mat4 modelo_terreno = glm::translate(glm::mat4(1.0f), glm::vec3(-2500.0f, kAlturaSuelo, -5000.0f));
	const glm::mat4 modelo_piso = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, kAlturaSuelo - 400.0f, 0.0f));

	// Textura del piso: se sube a la GPU una sola vez.
	const GLuint tex_pasto = subir_textura(imagen_pasto);

	// Textura del cielo: las 6 caras suben juntas, como un solo cubemap.
	const GLuint tex_cielo = subir_cubemap(imagenes_cielo);

	// Aros del circuito: una sola malla, que se dibuja 5 veces.
	Mesh aro;
	aro.load(primitives::toro(circuito::kRadioAro, 12.0f, 48, 12));

	//cuando llega a la variable K se termino la vuelta
	int aro_siguiente = 0;
	double t_ultimo_aro = -100.0;	// cuando se paso el ultimo aro (para el aviso)

	// Simulador de vuelo
	// Cada fdm.update() avanza el avion 1/120 s de vuelo.
	dlfdm::FDMSolver fdm(dlfdm::jettrainer::load_model()); //se carga el modelo 
	const dlfdm::TrimPoint trim = dlfdm::jettrainer::get_trim_condition(
		dlfdm::jettrainer::TrimCondition::kISA5000TAS150);
	fdm.setState(trim.state); //arranca en punto de equilibrio
	dlfdm::ControlInputs controles = trim.controls;

	// Acumulador de tiempo: desacopla los cuadros de pantalla (irregulares)
	// de la fisica (pasos fijos de 1/120 s).
	constexpr double kPasoFisica = 1.0 / 120.0;
	constexpr double kMaxTiempoCuadro = 0.25; // evita la espiral si un cuadro se traba
	double acumulador = 0.0;
	const double t_inicio = glfwGetTime();
	double t_anterior = t_inicio;
	double t_ultimo_print = t_inicio;

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);	// usar las 4 muestras pedidas con GLFW_SAMPLES
	// Back-face culling: no rasterizar las caras que miran hacia atras
	// (vertices en sentido horario en pantalla). Los objetos son cerrados y se
	// ven desde afuera, asi que esas caras nunca se ven.
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);		// "de frente" = antihorario

	// Set GLFW callbacks
	//glViewport(0, 0, kWindowWidth, kWindowHeight);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSwapInterval(1); //Activamos vsync para evitar screen tearing. Hacemos swap cuando el monitor termino de mostrar una imagen completa
	
	while(!glfwWindowShouldClose(window)){ //CADA VUELTA ES UN FRAME
		// input
		processInput(window); //Modo de ventana

		//Pintamos la escena de azul
		glClearColor(51.0f/256, 55.0f/256, 76.0f/256, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// Fisica: se suma el tiempo real de este cuadro al acumulador y se
		// avanza el simulador tantos pasos de 1/120 s como entren.
		const double t_ahora = glfwGetTime(); //que hora es
		const double dt_cuadro = std::min(t_ahora - t_anterior, kMaxTiempoCuadro); //cuanto duro el frame
		acumulador += dt_cuadro; //sumar tiempo del frame al acumulador
		t_anterior = t_ahora; //actualiamos

		// Teclado: actualiza los mandos antes de avanzar la fisica.
		leer_controles(window, controles, trim.controls, fdm.getState(), (float)dt_cuadro);

		while (acumulador >= kPasoFisica) {
			fdm.update(controles);
			acumulador -= kPasoFisica;
		}

		// Comprobacion por consola (1 vez por segundo): el tiempo simulado
		if (t_ahora - t_ultimo_print >= 1.0) {
			t_ultimo_print = t_ahora;
			std::printf("tiempo real = %5.2f s   tiempo simulado = %5.2f s   norte = %7.1f m\n",
				    t_ahora - t_inicio, fdm.get_sim_time(),
				    fdm.getState().inertial_position.x);
		}

		// La pose del avion sale del estado actual del simulador.
		avion.update(to_world(fdm.getState()));

		//Chequeas si quedan aros, en ese caso comparas la posicion del avion con la del siguiente aro
		if (aro_siguiente < circuito::kCantidadAros &&
		    circuito::dentro_del_aro(aro_siguiente, avion.posicion())) {
			++aro_siguiente;
			t_ultimo_aro = glfwGetTime();
			std::printf("Aro %d/%d atravesado\n", aro_siguiente, circuito::kCantidadAros);
		}

		// Camara: se recalcula cada cuadro a partir de donde esta el avion
		const ViewParams vp = camara_para(g_modo_camara, avion.posicion(),
						   avion.adelante(), avion.arriba());

		//Traslada todo para que la camara quede en el origen
		//Funcion libreria GLM
		const glm::mat4 view = glm::lookAt(vp.eye, vp.center, vp.up);

		// Projection: la misma para las 3 camaras. Se arma en cada cuadro con
		// el tamaño actual de la ventana, para que la imagen no se estire al
		// agrandarla (max evita dividir por cero si esta minimizada).
		// fov=45, far grande para ver el suelo desde 5000 m.
		int ancho_px = 0, alto_px = 0;
		glfwGetFramebufferSize(window, &ancho_px, &alto_px); //Cuanto mide la ventana
		const glm::mat4 projection = glm::perspective( //Armar matriz de perspectiva
			glm::radians(45.0f), //fov
			float(ancho_px) / float(std::max(alto_px, 1)), //RA
			0.5f, 50000.0f); //near,far

		// Cielo: se dibuja PRIMERO. La vista pierde la traslacion (mat3 se
		// queda solo con la rotacion), asi el cubo siempre esta centrado en el
		// ojo y el cielo no se acerca al volar. Sin escribir profundidad
		// (DepthMask false) todo lo que se dibuje despues lo tapa.
		glDepthMask(GL_FALSE); //El cubo esta a 1m, lo desactivamos porq sino veriamos todo cielo
		glDisable(GL_CULL_FACE);	// el cubo se ve desde ADENTRO: con culling desapareceria
		shader_cielo.use();
		shader_cielo.set_uniform("uView", glm::mat4(glm::mat3(view)));
		shader_cielo.set_uniform("uProjection", projection);
		glBindTextureUnit(1, tex_cielo); //cubemap en casillero 1
		glBindVertexArray(cubo_cielo.vao()); 
		glDrawElements(GL_TRIANGLES, cubo_cielo.count(), GL_UNSIGNED_INT, nullptr); //dibujar
		glDepthMask(GL_TRUE);
		glEnable(GL_CULL_FACE);

		items.clear();
		avion.collect(items); //aca se llena la lista con las piezas del avion

		//Avion
		shader.use();
		shader.set_uniform("uView", view);
		shader.set_uniform("uProjection", projection);
		shader.set_uniform("uLuzDir", kLuzDir);
		shader.set_uniform("uCamPos", vp.eye);
		shader.set_uniform("uTesela", 0.0f);	//Esto se usa para el piso
		for (const RenderItem& item : items) { //se recorre cada item a pintarsss
			shader.set_uniform("uModel", item.model);
			shader.set_uniform("uColor", item.color);
			shader.set_uniform("uEspecular", item.especular);
			shader.set_uniform("uBrillo", item.brillo);
			glBindVertexArray(item.mesh->vao());
			glDrawElements(GL_TRIANGLES, item.mesh->count(), GL_UNSIGNED_INT, nullptr);
		}

		// Aros: misma malla; cambian el uModel y el color segun el estado:
		// celeste = ya pasado, naranja = el que toca, gris = todavia no.
		glBindVertexArray(aro.vao());
		for (int k = 0; k < circuito::kCantidadAros; ++k) {
			glm::vec3 color(0.55f);					// gris
			if (k < aro_siguiente)  color = glm::vec3(0.2f, 0.7f, 1.0f);	// celeste
			if (k == aro_siguiente) color = glm::vec3(1.0f, 0.55f, 0.0f);	// naranja
			shader.set_uniform("uColor", color);
			shader.set_uniform("uModel", circuito::modelo_aro(k));
			glDrawElements(GL_TRIANGLES, aro.count(), GL_UNSIGNED_INT, nullptr);
		}

		// Piso de fondo y terreno: no se mueven, y comparten textura y uniforms
		shader.set_uniform("uColor", glm::vec3(1.0f));	// el color lo da la textura
		shader.set_uniform("uEspecular", glm::vec3(0.0f));
		shader.set_uniform("uBrillo", 1.0f);
		shader.set_uniform("uTesela", 50.0f);		// la foto se repite cada 50 m
		glBindTextureUnit(0, tex_pasto);		//En el casillero 0 pone el pasto
		shader.set_uniform("uModel", modelo_piso);
		glBindVertexArray(piso.vao());
		glDrawElements(GL_TRIANGLES, piso.count(), GL_UNSIGNED_INT, nullptr);
		shader.set_uniform("uModel", modelo_terreno);
		glBindVertexArray(terreno.vao());
		glDrawElements(GL_TRIANGLES, terreno.count(), GL_UNSIGNED_INT, nullptr);

		// HUD: segunda pasada, despues de toda la escena 3D.
		const dlfdm::AircraftState& estado = fdm.getState();
		DatosHud datos;
		datos.velocidad_kt = glm::length(estado.body_velocity) * 1.944f;
		datos.altitud_ft = -estado.inertial_position.z * 3.281f;
		datos.cabeceo = estado.theta;
		datos.alabeo = estado.phi;
		datos.aros_pasados = aro_siguiente;
		datos.aros_total = circuito::kCantidadAros;
		// Aviso: "ARO n OK" durante 2 s; al terminar, queda fijo.
		if (aro_siguiente == circuito::kCantidadAros)
			datos.aviso = "CIRCUITO COMPLETO";
		else if (glfwGetTime() - t_ultimo_aro < 2.0)
			datos.aviso = "ARO " + std::to_string(aro_siguiente) + " OK";

		// Flecha al proximo aro (si queda alguno).
		if (aro_siguiente < circuito::kCantidadAros) {
			const glm::vec3 aro_mundo = circuito::centro_aro(aro_siguiente); //Donde esta el aro
			// Mismo camino que un vertice: con view queda relativo a la camara
			// (x derecha, y arriba); con projection, en la pantalla (NDC, -1 a 1).
			const glm::vec4 aro_camara = view * glm::vec4(aro_mundo, 1.0f); //Pasarlo a espacio camara
			const glm::vec4 aro_clip = projection * aro_camara;
			const bool en_pantalla = aro_clip.w > 0.0f &&
						 std::abs(aro_clip.x / aro_clip.w) < 1.0f &&
						 std::abs(aro_clip.y / aro_clip.w) < 1.0f;
			const glm::vec2 lado(aro_camara.x, aro_camara.y);	// cuanto a la derecha y arriba
			datos.mostrar_flecha = !en_pantalla && glm::length(lado) > 0.001f;
			if (datos.mostrar_flecha)
				datos.flecha_dir = glm::normalize(lado);
			datos.distancia_aro = glm::distance(avion.posicion(), aro_mundo);
		}
		hud.dibujar(ancho_px, alto_px, datos);
		
		// check and call events and swap the buffers
		glfwSwapBuffers(window); //Swapear el front con el back
		glfwPollEvents(); //Que paso desde eel ultimo frame
	}
	glDeleteTextures(1, &tex_pasto);
	glDeleteTextures(1, &tex_cielo);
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
