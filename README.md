🖥️ U4-Proyecto-Estacion-de-Monitoreo-USB
Repositorio oficial que contiene el desarrollo del proyecto integrador de la Unidad 4, correspondiente a la materia de Lenguajes de Interfaz (Programa híbrido: MASM x86 de 32 bits + C).

📋 Datos Generales
- **Materia:** Lenguajes de Interfaz
- **Unidad:** Unidad 4
- **Alumnos:**
  - Erik Vladimir Medina Pacheco
- **Docente:** Dr. Medina Jimenez Jose Luis
- **Horario:** 10:00 - 11:00

📂 Contenido del Repositorio
- `estacion.asm` - Código fuente principal en ensamblador de 32 bits (gestión de consola, sondeo de unidades USB y control de estados).
- `monitoreo.c` - Módulo en C sin librería estándar que implementa funciones de Windows para leer `sensor.ini`, `lecturas.csv` y generar `resultados.csv`.
- `sensor.ini` - Archivo de configuración base con el nombre del sitio y el intervalo de lectura.
- `lecturas.csv` - Archivo de entrada que contiene las temperaturas a monitorear.

📄 Informe del Proyecto

### 1. Descripción General
El sistema consiste en una estación de monitoreo ambiental simulada mediante unidades de almacenamiento extraíbles (USB). El programa opera de forma híbrida combinando código en **Ensamblador x86 (MASM)** para la lógica de bajo nivel, sondeo en tiempo real de unidades lógicas y control de consola con la librería `Irvine32`, junto con un módulo en **C** optimizado que interactúa directamente con la API de Windows (`CreateFile`, `ReadFile`, `WriteFile`) sin depender de la librería estándar de C. Al conectar la unidad con los archivos de configuración y datos (`sensor.ini` y `lecturas.csv`), el sistema detecta automáticamente la ruta, procesa las mediciones en intervalos regulares y genera un archivo de salida (`resultados.csv`).

### 2. Fragmentos Representativos

**Sondeo de unidades y detección en Ensamblador (`estacion.asm`):**
```assembly
Sondeo:
    INVOKE Sleep, 300
    INVOKE GetLogicalDrives
    mov ebx, prevMask
    mov prevMask, eax
    mov curMask, eax
    not ebx
    and ebx, eax
    mov nuevas, ebx

    cmp unidadActiva, SIN_UNIDAD
    je Buscar
```

🛠️ Tecnologías y Entorno
Lenguaje: Ensamblador (x86 - 32 bits) + C
Librería / Herramientas: Irvine32 / MASM / Visual Studio / Win32 API
