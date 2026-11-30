# Motor de Videojuegos
Este es un proyecto para crear un motor de videojuegos en su etapa inicial.

Proyecto de engine 3D en C++ usando OpenGL.

## Dependencias
- GLFW
- GLAD
- GLM
- FreeType

## Build
Compilar desde VSCode con la task configurada. Archivos necesarios en la carpeta setup.


Una forma de eliminar el git es:
Remove-Item -Recurse -Force .git


===========================
DEBUG CONSOLE — VS CODE
===========================

La Debug Console permite ejecutar comandos directos del debugger (gdb)
utilizando la instrucción:

    -exec

Su forma general es:

    -exec <comando_gdb>

Esto permite inspeccionar memoria, registros, stack, heap y ejecución
del programa en tiempo real.

EXAMINAR MEMORIA (x)

Sintaxis:

    -exec x/<cantidad><formato><tamaño> <dirección>

Donde:

<cantidad>  : número de elementos a mostrar
<formato>   : cómo se muestran los datos

    x: hexadecimal
    d: decimal
    u: unsigned
    t: binario
    c: char
    f: float

<tamaño>    : tamaño de cada elemento

    b: byte      (1 byte)
    h = halfword (2 bytes)
    w = word     (4 bytes)
    g = giant    (8 bytes)

<dirección> : dirección inicial de memoria


EJEMPLOS:

Si tenemos una variable llamada var,

    -exec x/4xb &var      → 4 bytes en hexadecimal
    -exec x/1dw &var      → 1 int decimal
    -exec x/16xb 0x5ffe6c → 16 bytes en hexadecimal

IMPRIMIR VARIABLES (print)

    -exec p var
    -exec p/x var
    -exec p sizeof(int)
    -exec p &var


-------------------------------------------------
VER REGISTROS DE CPU
-------------------------------------------------

    -exec info registers

Registros importantes:

    RAX, RBX, RCX, RDX  → cálculos
    RSP                 → stack pointer
    RBP                 → base del stack frame
    RIP                 → instrucción actual
    RFLAGS              → estado del CPU


-------------------------------------------------
VER STACK (PILA)
-------------------------------------------------

Stack trace (llamadas de funciones):

    -exec bt

Ver memoria del stack manualmente:

    -exec x/32xg $rsp

Ver variables locales del frame actual:

    -exec info locals


-------------------------------------------------
VER HEAP
-------------------------------------------------

Mapa de memoria del proceso:

    -exec info proc mappings

Permite identificar:

    - código (.text)
    - datos globales (.data)
    - heap
    - stack


-------------------------------------------------
WATCHPOINTS (CAMBIOS DE MEMORIA)
-------------------------------------------------

Detiene el programa cuando una dirección cambia:

    -exec watch *(int*)0x5ffe6c

Muy útil para detectar corrupción de memoria.


-------------------------------------------------
MODIFICAR MEMORIA Y VARIABLES
-------------------------------------------------

Cambiar variable:

    -exec set var x = 100

Cambiar memoria directamente:

    -exec set {int}&var = 50


-------------------------------------------------
ENSAMBLADOR
-------------------------------------------------

Ver instrucciones reales de CPU:

    -exec disassemble

Ejecutar paso a paso en ensamblador:

    -exec stepi


-------------------------------------------------
EJECUTAR FUNCIONES MANUALMENTE
-------------------------------------------------

    -exec call funcion(parametros)


-------------------------------------------------

PARA MÁS INFORMACION:

    -exec help <comando>
    -exec help 
    -exec help all