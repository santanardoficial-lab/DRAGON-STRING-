# DRAGON STRING - FAST FIRE PRO (VST3, JUCE 8, C++17)

Instrumento virtual de cuerdas: 16 voces, 10 motores de sonido, 30 presets,
distorsion, chorus, sync delay, reverb y teclado MIDI visual.

## 1. Requisitos (Windows 10/11 de 64 bits)
- Visual Studio 2026 (Community es gratis) con la carga **Desarrollo para el escritorio con C++**.
- Git para Windows (para descargar JUCE la primera vez).
- Conexion a internet la primera vez.

## 2. Compilar
Doble clic en `Scripts\build.bat` (o ejecutalo desde una consola).
La primera vez tarda bastante porque descarga y compila JUCE.

Resultado: `Build\DragonStringFastFire_artefacts\Release\VST3\DragonStringFastFire.vst3`
(es una carpeta; es el formato normal de VST3).

Consejo: usa una ruta corta, por ejemplo `C:\DragonString`, para evitar errores
por rutas demasiado largas.

## 3. Abrir en Visual Studio 2026
Opcion A: **Archivo > Abrir > Carpeta** y elige `DragonStringFastFire`. Visual Studio
detecta `CMakeLists.txt`. Elige una configuracion x64 Release y el destino
`DragonStringFastFire_VST3`.

Opcion B: ejecuta `Scripts\build.bat` una vez y abre la solucion que queda en `Build`.

Para depurar sin FL Studio, compila el destino `DragonStringFastFire_Standalone`.

## 4. Compilar sin instalar nada (GitHub Actions)
1. Crea un repositorio en GitHub y sube todo el contenido de esta carpeta,
   incluida la carpeta oculta `.github`.
2. Pestana **Actions > Compilar VST3 para Windows > Run workflow**.
3. Cuando termine, descarga el artefacto `DragonStringFastFire-VST3-Windows-x64`.
4. Descomprimelo y copia `DragonStringFastFire.vst3` a `C:\Program Files\Common Files\VST3\`.

## 5. Instalar
Clic derecho en `Scripts\install.bat` > **Ejecutar como administrador**.
Destino por defecto: `C:\Program Files\Common Files\VST3\`.
Otra carpeta: `Scripts\install.bat "D:\MisVST3"`

## 6. Usarlo en FL Studio
1. **Options > Manage plugins > Find installed plugins**.
2. Busca "Dragon String - Fast Fire Pro" y marcalo como favorito.
3. En el Channel rack pulsa **+** y elige el plugin.
4. Toca con el teclado MIDI o el piano roll.

Automatizacion: mueve un control y usa **Tools > Last tweaked > Create automation clip**.
El estado se guarda dentro del proyecto `.flp`.

## 7. Controles
| Zona | Funcion |
|---|---|
| Flechas y nombre superior | Preset anterior/siguiente; clic en el nombre para la lista |
| ABRIR / GUARDAR | Presets propios (`.dspreset`) |
| Selector bajo el preset | Motor de sonido (10) |
| Faders A D S R | Envolvente; las barras laterales son el medidor de salida |
| RESONANCIA / AMPLITUD | Resonancia del filtro / anchura estereo |
| FILTER | CORTE, tipo (LP, HP, BP) y voz (Poly, Mono, Legato) |
| SYNC DELAY IZQ/DER | "Libre" usa TIEMPO; los demas valores siguen el tempo del proyecto |
| Piano | Se ilumina con el MIDI; tambien se toca con el raton |

Doble clic en un control lo devuelve a su valor inicial. La ventana se puede
redimensionar desde la esquina.

MIDI: Note On/Off, velocity, pitch bend (+/- 2 semitonos), rueda de modulacion
(vibrato y brillo), pedal de sustain.

Octavas: se usa la numeracion de FL Studio (C5 = nota MIDI 60).

## 8. Pruebas automaticas
    cmake -S . -B Build -A x64 -DDSFF_BUILD_TESTS=ON
    cmake --build Build --config Release --target DsffTests

Ejecuta el `DsffTests.exe` que queda dentro de `Build`.

## 9. Estado de verificacion y errores corregidos
Compilado y probado en **Linux** con JUCE 8.0.18. **No se ha compilado en Windows ni
probado en FL Studio**: el entorno donde se creo no tiene el compilador de Microsoft.

Errores encontrados y corregidos durante el desarrollo:
1. Advertencia de compilacion: una variable `flags` ocultaba un miembro de JUCE.
2. Los presets cortos (String Attack y Fire Blade) sonaban demasiado bajos; se subio
   el nivel de las voces y de esos presets.
3. El arte de fondo dejaba rectangulos grises al borrar los mandos originales.
4. Los valores de 100 o mas se habrian mostrado con decimales largos.
