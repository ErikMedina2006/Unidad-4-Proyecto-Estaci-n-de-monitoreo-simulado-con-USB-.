🖥️ U4-Proyecto-Estacion-de-Monitoreo-USB
---
Repositorio oficial que contiene el desarrollo del proyecto integrador de la Unidad 4, correspondiente a la materia de Lenguajes de Interfaz (Programa híbrido: MASM x86 de 32 bits + C).
---
📋 Datos Generales
- **Materia:** Lenguajes de Interfaz
- **Unidad:** Unidad 4
- **Alumnos:**
-Erik Vladimir Medina Pacheco
-Jennifer Scarlet Lugo Matinez
-Oscar Mario Velarde Barraza- **Docente:** Dr. Medina Jimenez Jose Luis
- **Horario:** 10:00 - 11:00
---
📂 Contenido del Repositorio
- `estacion.asm` - Código fuente principal en ensamblador de 32 bits (gestión de consola, sondeo de unidades USB y control de estados).
- `monitoreo.c` - Módulo en C sin librería estándar que implementa funciones de Windows para leer `sensor.ini`, `lecturas.csv` y generar `resultados.csv`.
- `sensor.ini` - Archivo de configuración base con el nombre del sitio y el intervalo de lectura.
- `lecturas.csv` - Archivo de entrada que contiene las temperaturas a monitorear.
---
📄 Informe del Proyecto

### Descripción General
El sistema consiste en una estación de monitoreo ambiental simulada mediante unidades de almacenamiento extraíbles (USB). Su propósito es detectar en tiempo real la conexión de una unidad extraíble, validar sus archivos de configuración y lecturas (`sensor.ini` y `lecturas.csv`), procesar los registros de temperatura a intervalos específicos y generar de forma automatizada un archivo de resultados (`resultados.csv`). Para lograrlo, combina la eficiencia de bajo nivel de **Ensamblador x86 (MASM)** con la gestión directa de la API de Windows en **C** sin utilizar la librería estándar.

---
### Fragmentos Representativos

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
Lectura de perfiles mediante API de Windows (monitoreo.c): Abre y procesa el archivo de configuración sensor.ini utilizando llamadas directas a las funciones de Win32 sin requerir la librería estándar de C.
**C**
```
int Est_CargarPerfil(const char* unidad)
{
    char* cursor, * lin, * igual, * clave, * valor;
    int enSensor = 0, tieneSitio = 0;
    long iv = -1;

    est.unidad[0] = '\0';
    Agregar(est.unidad, sizeof est.unidad, unidad);
    est.sitio[0] = '\0';
    est.intervaloMs = 0;
    est.total = 0;

    if (LeerArchivo("sensor.ini") < 0) return 0;
    cursor = InicioTexto();
    while ((lin = SiguienteLinea(&cursor)) != NULL) {
        if (*lin == '\0' || *lin == ';') continue;
        if (*lin == '[') { enSensor = IgualSinMayus(lin, "[sensor]"); continue; }
        if (!enSensor) continue;
        igual = lin;
        while (*igual != '\0' && *igual != '=') igual++;
        if (*igual == '\0') continue;
        *igual = '\0';
        clave = Recortar(lin);
        valor = Recortar(igual + 1);
        if (IgualSinMayus(clave, "SITIO") && *valor != '\0') {
            est.sitio[0] = '\0';
            Agregar(est.sitio, sizeof est.sitio, valor);
            tieneSitio = 1;
        }
        else if (IgualSinMayus(clave, "INTERVALO_MS")) {
            iv = Entero(valor);
        }
    }
    if (!tieneSitio || iv <= 0) return 0;
    est.intervaloMs = (DWORD)iv;
    return 1;
}
```

---
🛠️ Tecnologías y Entorno
Lenguaje: Ensamblador (x86 - 32 bits) + C
Librería / Herramientas: Irvine32 / MASM / Visual Studio / Win32 API
