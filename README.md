# AcroFS — Simulador de vuelo

Proyecto final de Computación Gráfica y Ambientes Virtuales (IUA, 2026).

Entorno 3D interactivo en OpenGL 4.6 con el entrenador SIAI-Aermacchi S-211.
La dinámica de vuelo la calcula la librería `dlfdm` provista por la cátedra.
El objetivo es completar un circuito de 5 aros en orden.

**Integrantes:** Bautista Macedo, [completar]

## Qué incluye

| Requisito de la consigna | Implementación |
|---|---|
| Terreno y cielo | Terreno de 10 × 10 km con relieve por ruido, texturado con pasto. Cielo con cubemap de 6 caras |
| Aeronave con actitud correcta | Modelo `.obj` del S-211 con materiales por pieza. Su pose sale del estado del FDM, convertido de NED a ejes OpenGL |
| HUD con 3+ instrumentos | Horizonte artificial con escalera de cabeceo, velocímetro (kt), altímetro (ft) y mira. Además: contador de aros, avisos y flecha al próximo aro |
| Control por teclado + FDM | Mandos con rampa alrededor del punto de trim. Física a paso fijo de 1/120 s |
| 3 cámaras | Cabina, tercera persona y lateral |
| Circuito de 5+ checkpoints | 5 aros en orden: naranja = el que toca, celeste = ya pasado, gris = pendiente |
| 2+ mejoras gráficas | Niebla por distancia, fundida con el horizonte, y flecha de guía en el HUD |

También: iluminación de Phong por píxel y proyección que se adapta al tamaño de la ventana.

## Compilar y ejecutar

### Dependencias (Linux)

- `g++` con C++17 y `make`
- GLFW 3 (`libglfw3-dev`)
- GLM (`libglm-dev`)
- OpenGL 4.6 (driver de la placa de video)

En Debian/Ubuntu:

```sh
sudo apt install build-essential libglfw3-dev libglm-dev
```

GLAD, stb_image, stb_easy_font y FastNoiseLite ya vienen incluidos en `third_party/`.

### Compilar y correr

Desde la raíz del repositorio (las rutas a `assets/` son relativas):

```sh
make
./bin/acrofs
```

## Controles

| Tecla | Acción |
|---|---|
| W / S | Elevador: nariz abajo / arriba |
| A / D | Alerones: rolar a izquierda / derecha |
| Q / E | Timón de dirección |
| Shift izquierdo / Ctrl izquierdo | Más / menos motor |
| 1 / 2 / 3 | Cámara cabina / tercera persona / lateral |
| Esc | Salir |

Las superficies de control se mueven de a poco y vuelven solas al trim al soltar la tecla. El motor queda donde se lo deja.

## Estructura

```
src/main.cpp            ventana, shaders de escena y cielo, loop principal
src/core/
  vertex.h              Vertex (posición, normal, uv) y MeshData
  mesh.h/.cpp           Mesh: VBO/EBO/VAO, RAII
  shader.h/.cpp         Shader: compilación, link, uniforms, RAII
  texture.h/.cpp        carga de imágenes, textura 2D y cubemap
  obj_loader.h/.cpp     lector propio de .obj/.mtl (una malla por material)
  primitives.h/.cpp     cubo, toro, terreno por grilla
  alturas.h             alturas del terreno con FastNoiseLite
  aircraft.h/.cpp       el avión: matriz local, pose por frame, lista de piezas
  camera.h/.cpp         los 3 modos de cámara (eye/center/up)
  circuito.h/.cpp       ubicación de los aros y detección de paso
  hud.h/.cpp            HUD 2D: líneas, texto, horizonte, flecha
libs/dlfdm/             dinámica de vuelo de la cátedra (sin modificar)
assets/                 modelo del S-211 y texturas (pasto y cielo)
```

## Decisiones técnicas

**Conversión NED → OpenGL.** El FDM entrega la posición en NED (x norte, y este, z abajo). La escena usa los ejes de OpenGL (x este, y arriba, −z norte). `to_world()` reordena los ejes e invierte el signo del alabeo y la guiñada. Con eso, `Aircraft::update` arma la pose como T · Rψ · Rθ · Rφ.

**Física desacoplada de los cuadros.** El FDM avanza en pasos fijos de 1/120 s y los cuadros duran lo que duran. Un acumulador suma el tiempo real de cada cuadro y ejecuta tantos pasos como entren, así el vuelo no depende de la velocidad de la PC. El tiempo de un cuadro se limita a 0,25 s para que un cuadro trabado no dispare cientos de pasos.

**Terreno a 4000 m.** El FDM solo trae un punto de equilibrio a 5000 m, y su atmósfera depende de la altura. En vez de bajar el avión, se subió el terreno: su altura media queda a 4000 m y se vuela unos 1000 m por encima. Debajo hay un piso plano de 100 km que rellena hasta el horizonte.

**Modelo del avión.** El `.obj` se lee con un lector propio que agrupa las caras por material y toma Kd, Ks y Ns del `.mtl`. El modelo venía mirando a −X y en otra escala: una matriz local, calculada una sola vez, lo gira 90° y lo escala ×2,4 para que mida unos 9 m.

**Un solo programa para toda la escena.** Avión, aros, piso y terreno comparten shader: Phong por píxel y niebla. La única diferencia es el color base, que se elige con el uniform `uTesela`: 0 usa el color del material y un valor mayor a 0 usa la textura de pasto, repetida cada `uTesela` metros. Las coordenadas de textura salen de la posición en el mundo (`xz / 50`) y no de la malla, así el piso y el terreno comparten el mismo patrón sin cortes.

**Cielo.** Es un cubo de 2 m centrado en la cámara, con un cubemap. Se le pasa la vista sin traslación para que nunca se acerque. Se dibuja primero y sin escribir profundidad, para que todo lo demás le pinte encima.

**Niebla.** Es lineal según la distancia 3D a la cámara: nula hasta 500 m y total a 6000 m. Su color es el del horizonte del cubemap, así el terreno lejano se funde con el cielo.

**HUD.** Es una segunda pasada 2D en píxeles, con proyección ortográfica y el depth test apagado. Cada cuadro arma una lista de segmentos y triángulos, el texto con stb_easy_font, y la sube a un VBO dinámico. Todo se dibuja dos veces, una en negro corrida 2 px como sombra y otra en verde. El horizonte artificial usa la misma focal que la perspectiva de la escena, así sus marcas coinciden con el mundo. La flecha al próximo aro proyecta su centro con view y projection: si cae fuera de la pantalla, apunta en esa dirección.

**Recursos de GPU con RAII.** `Mesh`, `Shader` y `Hud` liberan sus objetos de OpenGL en el destructor y solo se pueden mover, no copiar. Viven dentro de un bloque que se cierra antes de destruir la ventana, porque OpenGL necesita el contexto activo para liberarlos.

## Créditos

- Dinámica de vuelo (`dlfdm`) y modelo del S-211: material de la cátedra. El modelo está basado en el Dornier Alpha Jet de FlightGear.
- Texturas de pasto y cubemap del cielo: material de los prácticos de la cátedra.
- [GLFW](https://www.glfw.org/), [GLM](https://github.com/g-truc/glm), [GLAD](https://github.com/Dav1dde/glad), [stb_image y stb_easy_font](https://github.com/nothings/stb), [FastNoiseLite](https://github.com/Auburn/FastNoiseLite).
