# Sombra y Llave

Juego 2D de **plataformas, sigilo y disparos** hecho en **C++17** con **[raylib](https://www.raylib.com/)**.
Recorres una base industrial a oscuras haciendo parkour, evitas las linternas de los guardias
(o los eliminas), consigues la llave que lleva uno de ellos y la llevas a la puerta. En el nivel 5
te espera el jefe.

Todo el arte está dibujado con las funciones de raylib (rectángulos, círculos, triángulos y
líneas) y los efectos de sonido se generan por código: el juego no usa imágenes externas, y el
único audio externo es la música de fondo.

![Pelea contra el jefe en el nivel 5](docs/capturas/jefe.png)

| Pantalla de inicio | Nivel 1 (tutorial) | Sigilo: te han visto |
|---|---|---|
| ![Inicio](docs/capturas/inicio.png) | ![Tutorial](docs/capturas/tutorial.png) | ![Sigilo](docs/capturas/sigilo.png) |

## Características

- **5 niveles** + pantallas de inicio, "Te abatieron", "Nivel completado" y victoria.
- **Parkour:** aceleración suave, salto de 3.5 bloques con caída más pesada y **salto en pared**.
- **Sigilo:** escenario oscuro; los guardias patrullan con una linterna cuyo cono se corta con las
  paredes (raycast). Agachado te ven desde menos lejos y tus pasos no hacen ruido.
- **Alerta compartida:** si un guardia te ve, todos van a tu última posición conocida (marcada con una X),
  buscan unos segundos mirando a ambos lados y vuelven a patrullar.
- **Combate:** disparas con el mouse; abates en silencio con **E** si el enemigo no te ve.
- **Enemigos:**
  - **Guardia:** pistola, muere de 1 disparo.
  - **Pesado:** escopeta de 3 balas (arriba, centro y abajo), muere de 3 disparos.
  - **Jefe (Comandante Krag):** 1.5 veces más grande, muere de 5 disparos, hace 5 de daño, no se le
    puede abatir y una vez que te detecta no te olvida.
- **Efectos:** destello del cañón, chispas, partículas, números de daño flotantes y temblor de cámara.
- **Sonido:** 11 efectos generados por código y música de fondo synthwave (ver Créditos).

## Controles

| Acción | Tecla |
|---|---|
| Moverse | **A / D** |
| Saltar / salto en pared | **W** o **Espacio** |
| Agacharse (te ven menos y no haces ruido) | **S** |
| Apuntar | **Mouse** |
| Disparar | **Click izquierdo** |
| Abatir cuerpo a cuerpo (de cerca y sin que te vean) | **E** |
| Reiniciar nivel | **R** |
| Empezar / continuar | **Enter** |

## Cómo jugar

1. Encuentra al guardia que lleva la llave: al eliminarlo la suelta. En el nivel 5 la lleva el jefe.
2. Recógela y toca la puerta. La puerta está **roja** sin llave y **verde** con ella.
3. El indicador **ESTADO** (abajo a la izquierda) te dice si estás **OCULTO**, si te están
   **BUSCANDO** o si te han **DETECTADO**. El color del cono significa lo mismo: amarillo, naranja o rojo.
4. Tienes **15 de vida** y se recupera al empezar cada nivel. Los enemigos quitan 2 por golpe en los
   niveles 1–2 y 3 en los niveles 3–5. Disparar hace ruido; abatir con E es silencioso.

**Consejo:** acércate **agachado** por la espalda para abatir sin que te oigan. Las cajas sirven de
cobertura: agachado detrás de una, la linterna no te alcanza.

## Cómo compilar

No hace falta instalar raylib: **CMake la descarga sola** la primera vez (con `FetchContent`).
Necesitas conexión a internet en esa primera compilación.

### Requisitos

- Windows con **Visual Studio 2022 o posterior** y la carga de trabajo
  **"Desarrollo para el escritorio con C++"** (incluye el compilador y CMake).
- Git.

### Opción A — Visual Studio

1. *Archivo → Abrir → Carpeta…* y elige la carpeta del proyecto. Visual Studio detecta el
   `CMakeLists.txt` y configura el proyecto (la primera vez tarda un poco porque descarga raylib).
2. Arriba, en el selector de destino, elige **SombraYLlave.exe**.
3. Pulsa **▶**.

### Opción B — Terminal

Abre **"Developer PowerShell for VS"** (desde el menú Inicio; así `cmake` está disponible) en la
carpeta del proyecto y ejecuta:

```
cmake -B build
cmake --build build --config Release
```

El juego queda en `build\Release\SombraYLlave.exe`.

### Opciones de desarrollo

El ejecutable acepta algunas opciones, útiles para probar o sacar capturas:

| Opción | Qué hace |
|---|---|
| `--nivel N` | Empieza directamente en el nivel N (1–5), sin pantalla de inicio |
| `--pos COL FILA` | Coloca al jugador en ese bloque del mapa (junto con `--nivel`) |
| `--captura archivo.png` | Guarda una captura tras 90 frames (1.5 s) y cierra el juego |

Ejemplo (así se sacó la captura del jefe):

```
build\Release\SombraYLlave.exe --nivel 5 --pos 45 17 --captura jefe.png
```

## Ajustar y modificar

- **`src/config.h`** reúne todos los números del juego: velocidades, salto, vida, daño por nivel,
  cadencia de disparo, alcance y apertura de las linternas, oído de los guardias, datos del jefe y
  del Pesado, nivel de oscuridad, etc.
- **`src/levels.h`** contiene los 5 niveles como arrays de strings, un carácter por bloque de 48 px:

| Carácter | Significado |
|---|---|
| `.` | vacío |
| `#` | bloque de metal |
| `B` | caja (cobertura) |
| `=` | plataforma (se atraviesa desde abajo) |
| `P` | inicio del jugador |
| `E` | guardia |
| `H` | Pesado |
| `J` | jefe |
| `D` | puerta (marca el bloque de abajo; ocupa 2 de alto) |
| `L` | lámpara de emergencia |

Para diseñar: un salto sube como máximo 3.5 bloques (deja escalones de 3 como mucho) y los pozos
para saltar entre paredes deben medir 2–3 bloques de ancho.

### Música de fondo propia

Si pones un archivo **`assets/musica.ogg`** (o `assets/musica.mp3`) y vuelves a compilar, el juego
lo reproduce en bucle como música de fondo. Si no hay ninguno, usa la música ambiental generada por
código. Como el proyecto está en GitHub, usa solo música que puedas compartir (propia, libre de
derechos o con una licencia que lo permita) e indica su autor en los créditos.

## Estructura del código

```
CMakeLists.txt        configuración; descarga raylib con FetchContent
src/main.cpp          bucle principal, lógica de la partida y orden de dibujo
src/game.h            estado de una partida (jugador, enemigos, balas, llave...)
src/config.h          constantes ajustables
src/player.h/.cpp     movimiento, salto, salto en pared, agacharse, daño
src/enemy.h/.cpp      guardias, Pesado y jefe: estados, visión, oído y ataques
src/level.h/.cpp      carga de niveles, colisiones con la cuadrícula y raycast (DDA)
src/levels.h          los 5 niveles
src/combat.h/.cpp     balas
src/lighting.h/.cpp   oscuridad en una RenderTexture recortada por las luces
src/art.h/.cpp        todo el arte (soldados, escenario, fondo con parallax)
src/effects.h/.cpp    chispas, partículas, números de daño, temblor de cámara
src/hud.h/.cpp        HUD y pantallas
src/audio.h/.cpp      sonidos y música generados por código
assets/               música propia opcional (se copia junto al ejecutable)
docs/capturas/        capturas para este README
```

## Créditos

- **[raylib](https://github.com/raysan5/raylib)** — biblioteca para videojuegos creada por
  Ramon Santamaria ([@raysan5](https://github.com/raysan5)) y colaboradores, con licencia zlib/libpng.
- **Música de fondo:** "Slow Sci-Fi Synthwave Underscore" de **Cyberwave Orchestra**
  ([Pixabay](https://pixabay.com/), Licencia de Contenido de Pixabay). Se incluye solo para la
  entrega de esta tarea; no se distribuye por separado.
- Arte y efectos de sonido originales, generados por código para este proyecto.
