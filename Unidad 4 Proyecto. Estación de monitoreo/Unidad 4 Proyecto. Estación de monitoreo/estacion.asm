; ==========================================================
; Proyecto Unidad 4 - Estacion de monitoreo (simulada con USB)
; Programa hibrido: MASM x86 (32 bits) + C
;
; MASM : detecta la unidad (GetLogicalDrives + bits), busca sensor.ini,
;        controla la consola (Gotoxy / SetTextColor) y los estados.
; C    : monitoreo.c guarda los valores (sitio, intervalo, temperaturas)
;        y lee sensor.ini / lecturas.csv y genera resultados.csv con
;        funciones de Windows. MASM las llama con INVOKE.
; ==========================================================
INCLUDE Irvine32.inc

GetLogicalDrives   PROTO
GetFileAttributesA PROTO, lpFileName:PTR BYTE
SetErrorMode       PROTO, uMode:DWORD

; ---- funciones escritas en C (monitoreo.c) ----
Est_CargarPerfil     PROTO C, unidad:PTR BYTE
Est_CargarLecturas   PROTO C
Est_Intervalo        PROTO C
Est_MsgDetectada     PROTO C
Est_MsgLectura       PROTO C, indice:DWORD
Est_GuardarResultados PROTO C

FILA_ESTADO   = 2
ANCHO_CAMPO   = 60
SIN_UNIDAD    = -1
INVALID_FILE_ATTRIBUTES = 0FFFFFFFFh

COLOR_ESPERA  = lightGray + (black SHL 4)
COLOR_DETECTA = cyan + (black SHL 4)
COLOR_LEYENDO = white + (blue SHL 4)
COLOR_VERDE   = lightGreen + (black SHL 4)
COLOR_ROJO    = lightRed + (black SHL 4)

.data
msgEspera    BYTE "Esperando memoria USB...",0
msgLeyendo   BYTE "Leyendo archivo...",0
msgFin       BYTE "Proceso terminado. Puede retirar la USB.",0
msgErrAbrir  BYTE "Error al abrir lecturas.csv",0
msgErrGuardar BYTE "Error al escribir resultados.csv",0
rutaIni      BYTE "?:\sensor.ini",0
unidadTxt    BYTE "?:",0
prevMask     DWORD 0
curMask      DWORD 0
nuevas       DWORD 0
unidadActiva SDWORD SIN_UNIDAD

.code
; ----------------------------------------------------------
; Mostrar: limpia el campo completo del renglon de estado y
; escribe el texto con el color indicado.
; ----------------------------------------------------------
Mostrar PROC USES eax ecx edx, texto:PTR BYTE, color:DWORD
    mov eax, color
    call SetTextColor
    mov dh, FILA_ESTADO
    mov dl, 0
    call Gotoxy
    mov ecx, ANCHO_CAMPO
Limpia:
    mov al, ' '
    call WriteChar
    loop Limpia
    mov dh, FILA_ESTADO
    mov dl, 0
    call Gotoxy
    mov edx, texto
    call WriteString
    ret
Mostrar ENDP

; ----------------------------------------------------------
; Sesion: una sesion completa para la unidad detectada.
; Entrada: unidadTxt = "X:"  (el perfil ya fue validado)
; ----------------------------------------------------------
Sesion PROC USES ebx esi edi
    ; Etapa 2: USB detectada: <sitio>
    INVOKE Est_MsgDetectada
    INVOKE Mostrar, eax, COLOR_DETECTA
    INVOKE Sleep, 1500

    ; Etapa 3: abrir el archivo
    INVOKE Mostrar, ADDR msgLeyendo, COLOR_LEYENDO
    INVOKE Sleep, 1500
    INVOKE Est_CargarLecturas
    cmp eax, 0
    jg Hay
    INVOKE Mostrar, ADDR msgErrAbrir, COLOR_ROJO   ; se mantiene hasta retirar la USB
    jmp Salir

Hay:
    mov edi, eax                    ; EDI = total de lecturas
    mov ebx, 0                      ; EBX = indice actual
    ; Etapa 4: una medicion por intervalo, en el mismo renglon
Muestra:
    cmp ebx, edi
    jae Guarda
    INVOKE Est_MsgLectura, ebx
    INVOKE Mostrar, eax, COLOR_VERDE
    INVOKE Est_Intervalo
    INVOKE Sleep, eax
    inc ebx
    jmp Muestra

    ; Etapa 5: guardar resultados.csv
Guarda:
    INVOKE Est_GuardarResultados
    cmp eax, 0
    jne Exito
    INVOKE Mostrar, ADDR msgErrGuardar, COLOR_ROJO
    jmp Salir
Exito:
    INVOKE Mostrar, ADDR msgFin, COLOR_VERDE
Salir:
    ret
Sesion ENDP

; ----------------------------------------------------------
main PROC
    INVOKE SetErrorMode, 1          ; sin cuadros de error por unidades vacias
    call Clrscr
    INVOKE Mostrar, ADDR msgEspera, COLOR_ESPERA

Sondeo:
    INVOKE Sleep, 300
    INVOKE GetLogicalDrives         ; EAX = mascara de unidades (bit 0 = A:)
    mov ebx, prevMask
    mov prevMask, eax
    mov curMask, eax
    not ebx
    and ebx, eax                    ; bits que antes eran 0 y ahora son 1
    mov nuevas, ebx

    cmp unidadActiva, SIN_UNIDAD
    je Buscar

    ; Hay una sesion: se mantiene el estado hasta que se retire la unidad
    mov ecx, unidadActiva
    bt curMask, ecx
    jc Sondeo
    mov unidadActiva, SIN_UNIDAD
    INVOKE Mostrar, ADDR msgEspera, COLOR_ESPERA
    jmp Sondeo

Buscar:
    cmp nuevas, 0
    je Sondeo
    mov esi, 0
Revisa:
    cmp esi, 26
    jae Sondeo
    bt nuevas, esi
    jnc Siguiente
    mov eax, esi
    add al, 'A'
    mov rutaIni, al                 ; "X:\sensor.ini"
    mov unidadTxt, al               ; "X:"
    INVOKE GetFileAttributesA, ADDR rutaIni
    cmp eax, INVALID_FILE_ATTRIBUTES
    je Siguiente                    ; sin perfil: sigue esperando
    INVOKE Est_CargarPerfil, ADDR unidadTxt
    cmp eax, 0
    je Siguiente                    ; perfil invalido: sigue esperando

    mov unidadActiva, esi           ; una sola sesion por conexion
    INVOKE Sesion
    jmp Sondeo
Siguiente:
    inc esi
    jmp Revisa
main ENDP
END main