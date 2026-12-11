# AcroFS — Simulador de vuelo

Proyecto final de Computación Gráfica y Ambientes Virtuales (IUA, 2026).

Entorno 3D interactivo en OpenGL 4.6 con el entrenador SIAI-Aermacchi S-211.
La dinámica de vuelo la calcula la librería `dlfdm` provista por la cátedra.
El objetivo es completar un circuito de 5 aros en orden.

**Integrante:** Bautista Macedo

## Qué incluye

| Requisito de la consigna | Implementación |
|---|---|
| Terreno y cielo | Terreno de 10 × 10 km con relieve por ruido, texturado con pasto. Cielo con cubemap de 6 caras |
| Aeronave con actitud correcta | Modelo `.obj` del S-211 con materiales por pieza. Su pose sale del estado del FDM, convertido de NED a ejes OpenGL |
| HUD con 3+ instrumentos | Horizonte artificial con escalera de cabeceo, velocímetro (kt), altímetro (ft) y mira. Además: contador de aros, avisos y flecha al próximo aro |
| Control por teclado + FDM | Mandos con rampa alrededor del punto de trim. Física a paso fijo de 1/120 s |
| 3 cámaras | Cabina, tercera persona y lateral |
| Circuito de 5+ checkpoints | 5 aros en orden: naranja = el que toca, celeste = ya pasado, gris = pendiente |
| 2+ mejoras gráficas | Niebla por distancia fundida con el horizonte, antialiasing MSAA ×4, mipmaps en las texturas y flecha de guía en el HUD |

También: iluminación de Phong por píxel, back-face culling, proyección que se adapta al tamaño de la ventana y una ayuda de pilotaje que compensa el alabeo al usar solo el timón.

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

Las superficies de control se mueven de a poco y vuelven solas al trim al soltar la tecla. El motor queda donde se lo deja. Si se usa solo el timón (Q/E, sin A/D), los alerones se mueven solos para mantener las alas casi niveladas.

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

**Ayuda de pilotaje con el timón.** En el modelo del S-211, el timón solo hace rolar mucho al avión: al guiñar, el avión queda cruzado respecto del aire (resbalamiento) y, por el efecto diedro del ala, el ala del lado del viento sustenta más y el avión se inclina hacia el lado del giro. Para poder guiñar sin darse vuelta, cuando se usa solo el timón los alerones se calculan como `trim − 2·φ − 0,5·p` (φ = alabeo, p = velocidad de rolido), con un tope de ±10° y una rampa rápida. Es un control proporcional-derivativo sobre los mandos: no modifica el FDM.

**Física desacoplada de los cuadros.** El FDM avanza en pasos fijos de 1/120 s y los cuadros duran lo que duran. Un acumulador suma el tiempo real de cada cuadro y ejecuta tantos pasos como entren, así el vuelo no depende de la velocidad de la PC. El tiempo de un cuadro se limita a 0,25 s para que un cuadro trabado no dispare cientos de pasos.

**Terreno a 4000 m.** El FDM solo trae un punto de equilibrio a 5000 m, y su atmósfera depende de la altura. En vez de bajar el avión, se subió el terreno: su altura media queda a 4000 m y se vuela unos 1000 m por encima. Debajo hay un piso plano de 100 km que rellena hasta el horizonte.

**Modelo del avión.** El `.obj` se lee con un lector propio que agrupa las caras por material y toma Kd, Ks y Ns del `.mtl`. El modelo venía mirando a −X y en otra escala: una matriz local, calculada una sola vez, lo gira 90° y lo escala ×2,4 para que mida unos 9 m.

**Un solo programa para toda la escena.** Avión, aros, piso y terreno comparten shader: Phong por píxel y niebla. La única diferencia es el color base, que se elige con el uniform `uTesela`: 0 usa el color del material y un valor mayor a 0 usa la textura de pasto, repetida cada `uTesela` metros. Las coordenadas de textura salen de la posición en el mundo (`xz / 50`) y no de la malla, así el piso y el terreno comparten el mismo patrón sin cortes.

**Iluminación.** Phong por píxel con un sol direccional. La luz del sol es levemente menor a 1 y cálida (0,80, 0,78, 0,75), para que las piezas blancas del avión no saturen a blanco puro.

**Cielo.** Es un cubo de 2 m centrado en la cámara, con un cubemap. Se le pasa la vista sin traslación para que nunca se acerque. Se dibuja primero y sin escribir profundidad, para que todo lo demás le pinte encima.

**Niebla.** Es lineal según la distancia 3D a la cámara: nula hasta 500 m y total a 6000 m. Su color es el del horizonte del cubemap, así el terreno lejano se funde con el cielo. El shader del cielo también mezcla ese color en la franja del horizonte (hasta unos 6° hacia arriba), para que no quede un corte entre la niebla y el cubemap.

**Antialiasing.** En los bordes, MSAA ×4: con `GLFW_SAMPLES` se pide un framebuffer con 4 muestras por píxel y con `GL_MULTISAMPLE` el rasterizador evalúa la cobertura de cada triángulo en esas 4 muestras. Al mostrar el cuadro se promedian, así que un píxel que el triángulo cubre a medias queda con un color intermedio. Es supersampling por hardware, pero el fragment shader corre una sola vez por píxel. En las texturas, mipmaps con `GL_LINEAR_MIPMAP_LINEAR`: versiones reducidas y promediadas que evitan el titileo del pasto lejano.

**Back-face culling.** Todas las mallas tienen sus triángulos en sentido antihorario visto desde afuera (se verificó comparando el producto cruz de cada triángulo con sus normales), así que con `GL_CULL_FACE` la GPU descarta las caras traseras antes de rasterizarlas: cerca de la mitad de los triángulos del avión y los aros. Se desactiva para el cielo, que se ve desde adentro, y para el HUD, que es 2D.

**HUD.** Es una segunda pasada 2D en píxeles, con proyección ortográfica y el depth test apagado. Cada cuadro arma una lista de segmentos y triángulos, el texto con stb_easy_font, y la sube a un VBO dinámico. Todo se dibuja dos veces, una en negro corrida 2 px como sombra y otra en verde. El horizonte artificial usa la misma focal que la perspectiva de la escena, así sus marcas coinciden con el mundo. La flecha al próximo aro proyecta su centro con view y projection: si cae fuera de la pantalla, apunta en esa dirección.

**Recursos de GPU con RAII.** `Mesh`, `Shader` y `Hud` liberan sus objetos de OpenGL en el destructor y solo se pueden mover, no copiar. Viven dentro de un bloque que se cierra antes de destruir la ventana, porque OpenGL necesita el contexto activo para liberarlos.

## Créditos

- Dinámica de vuelo (`dlfdm`) y modelo del S-211: material de la cátedra. El modelo está basado en el Dornier Alpha Jet de FlightGear.
- Texturas de pasto y cubemap del cielo: material de los prácticos de la cátedra.
- [GLFW](https://www.glfw.org/), [GLM](https://github.com/g-truc/glm), [GLAD](https://github.com/Dav1dde/glad), [stb_image y stb_easy_font](https://github.com/nothings/stb), [FastNoiseLite](https://github.com/Auburn/FastNoiseLite).
