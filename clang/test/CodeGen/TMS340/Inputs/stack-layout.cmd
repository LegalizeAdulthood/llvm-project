MEMORY
{
    CODE : origin = 06000h, length = 07000h
    DATA : origin = 03000h, length = 00200h
    BSS  : origin = 03200h, length = 00400h
    INIT : origin = 05000h, length = 01000h
}

SECTIONS
{
    .text  : {} > CODE
    .cinit : {} > INIT
    .data  : {} > DATA
    .bss   : {} > BSS
}
