INCLUDE Irvine32.inc

GetLogicalDrives   PROTO
GetFileAttributesA PROTO, lpFileName:PTR BYTE
SetErrorMode       PROTO, uMode:DWORD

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

Sesion PROC USES ebx esi edi
    INVOKE Est_MsgDetectada
    INVOKE Mostrar, eax, COLOR_DETECTA
    INVOKE Sleep, 1500

    INVOKE Mostrar, ADDR msgLeyendo, COLOR_LEYENDO
    INVOKE Sleep, 1500
    INVOKE Est_CargarLecturas
    cmp eax, 0
    jg Hay
    INVOKE Mostrar, ADDR msgErrAbrir, COLOR_ROJO
    jmp Salir

Hay:
    mov edi, eax
    mov ebx, 0
Muestra:
    cmp ebx, edi
    jae Guarda
    INVOKE Est_MsgLectura, ebx
    INVOKE Mostrar, eax, COLOR_VERDE
    INVOKE Est_Intervalo
    INVOKE Sleep, eax
    inc ebx
    jmp Muestra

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

main PROC
    INVOKE SetErrorMode, 1
    call Clrscr
    INVOKE Mostrar, ADDR msgEspera, COLOR_ESPERA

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
    mov rutaIni, al
    mov unidadTxt, al
    INVOKE GetFileAttributesA, ADDR rutaIni
    cmp eax, INVALID_FILE_ATTRIBUTES
    je Siguiente
    INVOKE Est_CargarPerfil, ADDR unidadTxt
    cmp eax, 0
    je Siguiente

    mov unidadActiva, esi
    INVOKE Sesion
    jmp Sondeo
Siguiente:
    inc esi
    jmp Revisa
main ENDP
END main
