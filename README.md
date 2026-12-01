# AcroFS — Simulador de vuelo (Proyecto Final CGyAV 2026)

Entorno 3D interactivo con la aeronave SIAI-Aermacchi S-211, dinámica de vuelo
provista por la cátedra (`dlfdm`) y un circuito de navegación con checkpoints.
Proyecto final de Computación Gráfica y Ambientes Virtuales (IUA, 2026).

## Compilar y correr

```sh
make
./bin/acrofs
```

## Estructura

- `src/core/` — shader, mesh (VAO/VBO/EBO), primitivas, el avión (de los
  Prácticos 1-4; se va a ir reemplazando por el modelo real y las piezas
  nuevas del proyecto).
- `src/main.cpp` — punto de entrada, ventana GLFW.
- `libs/dlfdm/` — modelo de dinámica de vuelo provisto por la cátedra (no se
  modifica su lógica física).
- `assets/aircraft/` — modelo poligonal del S-211 (AC3D y OBJ).
- `third_party/glad/` — loader de OpenGL, vendorizado.

## Estado

Esqueleto inicial: compila, integra `dlfdm`, no tiene todavía terreno,
cámaras, HUD, ni el modelo real cargado (sigue el avión de primitivas del
template). Fases pendientes: terreno+cielo, carga del `.obj`, cámaras,
loop de física con paso fijo, HUD, circuito de navegación, mejoras gráficas.
