/*
 * monitoreo.c - Parte en C del programa hibrido (MASM + C)
 *
 * Agregar al MISMO proyecto de Visual Studio que estacion.asm.
 * (No lo llames estacion.c: estacion.asm tambien genera estacion.obj.)
 *
 * La estructura Estacion guarda los valores (sitio, intervalo, temperaturas)
 * y las funciones Est_* trabajan sobre ella. MASM las llama con INVOKE.
 *
 * Solo usa funciones de Windows (CreateFile, ReadFile, WriteFile...), sin
 * depender de la libreria estandar de C, porque el programa arranca en el
 * "main" de MASM y no en el inicio de C.
 */
#include <windows.h>

#ifndef SEP
#define SEP '\\'
#endif

#define MAX_LECTURAS 512
#define LONG_TEMP    16
#define LONG_SITIO   64
#define BUF_ENTRADA  16384
#define BUF_SALIDA   32768

typedef struct {
    char  unidad[260];                        /* "E:" */
    char  sitio[LONG_SITIO];
    DWORD intervaloMs;
    int   total;
    char  temperaturas[MAX_LECTURAS][LONG_TEMP];
    char  mensaje[128];                       /* texto listo para la consola */
} Estacion;

static Estacion est;
static char bufEntrada[BUF_ENTRADA + 1];
static char bufSalida[BUF_SALIDA];
static char rutaArchivo[300];

/* ---------- utilidades de texto (sin libreria estandar) ---------- */

static int Largo(const char* s)
{
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

/* Copia s al final de destino sin pasar de 'capacidad' bytes. 1 = cupo */
static int Agregar(char* destino, int capacidad, const char* s)
{
    int n = Largo(destino);
    while (*s != '\0') {
        if (n + 1 >= capacidad) { destino[n] = '\0'; return 0; }
        destino[n++] = *s++;
    }
    destino[n] = '\0';
    return 1;
}

static void AgregarEntero(char* destino, int capacidad, int valor)
{
    char tmp[12];
    int i = 0, j;
    char inv[12];
    if (valor == 0) inv[i++] = '0';
    while (valor > 0) { inv[i++] = (char)('0' + valor % 10); valor /= 10; }
    for (j = 0; j < i; j++) tmp[j] = inv[i - 1 - j];
    tmp[i] = '\0';
    Agregar(destino, capacidad, tmp);
}

static char Mayus(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

static int IgualSinMayus(const char* a, const char* b)
{
    while (*a != '\0' && *b != '\0') {
        if (Mayus(*a) != Mayus(*b)) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* Quita espacios, tabuladores y CR de ambos extremos (modifica la cadena) */
static char* Recortar(char* s)
{
    char* fin;
    while (*s == ' ' || *s == '\t' || *s == '\r') s++;
    fin = s + Largo(s);
    while (fin > s && (fin[-1] == ' ' || fin[-1] == '\t' || fin[-1] == '\r')) fin--;
    *fin = '\0';
    return s;
}

/* Devuelve la siguiente linea ya recortada, o NULL al terminar el texto */
static char* SiguienteLinea(char** cursor)
{
    char* ini = *cursor, * fin;
    if (*ini == '\0') return NULL;
    fin = ini;
    while (*fin != '\0' && *fin != '\n') fin++;
    if (*fin == '\n') { *fin = '\0'; *cursor = fin + 1; }
    else { *cursor = fin; }
    return Recortar(ini);
}

/* Entero decimal positivo; -1 si no es valido */
static long Entero(const char* s)
{
    long v = 0;
    if (*s == '\0') return -1;
    while (*s != '\0') {
        if (*s < '0' || *s > '9') return -1;
        v = v * 10 + (*s - '0');
        if (v > 3600000L) return -1;
        s++;
    }
    return v;
}

/* Valida  -?digitos(.digitos)?  */
static int EsTemperatura(const char* s)
{
    int digitos = 0;
    if (*s == '-') s++;
    while (*s >= '0' && *s <= '9') { s++; digitos++; }
    if (digitos == 0) return 0;
    if (*s == '.') {
        s++;
        digitos = 0;
        while (*s >= '0' && *s <= '9') { s++; digitos++; }
        if (digitos == 0) return 0;
    }
    return *s == '\0';
}

/* ---------- archivos (funciones de Windows) ---------- */

static void ArmarRuta(const char* nombre)
{
    int n;
    rutaArchivo[0] = '\0';
    Agregar(rutaArchivo, sizeof rutaArchivo, est.unidad);
    n = Largo(rutaArchivo);
    if (n + 1 < (int)sizeof rutaArchivo) {
        rutaArchivo[n] = SEP;
        rutaArchivo[n + 1] = '\0';
    }
    Agregar(rutaArchivo, sizeof rutaArchivo, nombre);
}

/* Lee todo el archivo en bufEntrada. Devuelve los bytes leidos o -1 */
static int LeerArchivo(const char* nombre)
{
    HANDLE h;
    DWORD leidos = 0;
    BOOL ok;

    ArmarRuta(nombre);
    h = CreateFileA(rutaArchivo, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -1;
    ok = ReadFile(h, bufEntrada, BUF_ENTRADA, &leidos, NULL);
    CloseHandle(h);
    if (!ok || leidos >= BUF_ENTRADA) return -1;
    bufEntrada[leidos] = '\0';            /* solo se procesan los bytes leidos */
    return (int)leidos;
}

static char* InicioTexto(void)
{
    unsigned char* p = (unsigned char*)bufEntrada;
    if (p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) return bufEntrada + 3;  /* BOM */
    return bufEntrada;
}

/* ---------- funciones que llama MASM ---------- */

/* Lee sensor.ini de la unidad ("E:"). 1 = perfil valido, 0 = no */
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

/* Lee lecturas.csv en orden. Devuelve cuantas lecturas hay, o -1 si falla */
int Est_CargarLecturas(void)
{
    char* cursor, * lin;
    int encabezado = 0;

    est.total = 0;
    if (LeerArchivo("lecturas.csv") < 0) return -1;
    cursor = InicioTexto();
    while ((lin = SiguienteLinea(&cursor)) != NULL) {
        if (*lin == '\0') continue;
        if (!encabezado) {
            if (!IgualSinMayus(lin, "temperatura_c")) return -1;
            encabezado = 1;
            continue;
        }
        if (!EsTemperatura(lin) || Largo(lin) >= LONG_TEMP || est.total >= MAX_LECTURAS) {
            est.total = 0;
            return -1;
        }
        est.temperaturas[est.total][0] = '\0';
        Agregar(est.temperaturas[est.total], LONG_TEMP, lin);
        est.total++;
    }
    if (!encabezado) return -1;
    return est.total;
}

DWORD Est_Intervalo(void)
{
    return est.intervaloMs;
}

/* "USB detectada: Tanque_A" */
const char* Est_MsgDetectada(void)
{
    est.mensaje[0] = '\0';
    Agregar(est.mensaje, sizeof est.mensaje, "USB detectada: ");
    Agregar(est.mensaje, sizeof est.mensaje, est.sitio);
    return est.mensaje;
}

/* "Lectura 3: 25.1 C"  (indice desde 0) */
const char* Est_MsgLectura(int indice)
{
    est.mensaje[0] = '\0';
    if (indice < 0 || indice >= est.total) return est.mensaje;
    Agregar(est.mensaje, sizeof est.mensaje, "Lectura ");
    AgregarEntero(est.mensaje, sizeof est.mensaje, indice + 1);
    Agregar(est.mensaje, sizeof est.mensaje, ": ");
    Agregar(est.mensaje, sizeof est.mensaje, est.temperaturas[indice]);
    Agregar(est.mensaje, sizeof est.mensaje, " C");
    return est.mensaje;
}

/* Genera resultados.csv (reemplaza el anterior). 1 = guardado, 0 = error */
int Est_GuardarResultados(void)
{
    HANDLE h;
    DWORD escritos = 0;
    DWORD previstos;
    BOOL ok;
    int i, cupo = 1;

    bufSalida[0] = '\0';
    cupo &= Agregar(bufSalida, BUF_SALIDA, "sitio,numero,temperatura_c\r\n");
    for (i = 0; i < est.total && cupo; i++) {
        cupo &= Agregar(bufSalida, BUF_SALIDA, est.sitio);
        cupo &= Agregar(bufSalida, BUF_SALIDA, ",");
        AgregarEntero(bufSalida, BUF_SALIDA, i + 1);
        cupo &= Agregar(bufSalida, BUF_SALIDA, ",");
        cupo &= Agregar(bufSalida, BUF_SALIDA, est.temperaturas[i]);
        cupo &= Agregar(bufSalida, BUF_SALIDA, "\r\n");
    }
    if (!cupo) return 0;
    previstos = (DWORD)Largo(bufSalida);

    ArmarRuta("resultados.csv");
    h = CreateFileA(rutaArchivo, GENERIC_WRITE, 0, NULL,
        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(h, bufSalida, previstos, &escritos, NULL);
    if (ok) ok = FlushFileBuffers(h);
    CloseHandle(h);
    return (ok && escritos == previstos) ? 1 : 0;   /* comprueba los bytes guardados */
}