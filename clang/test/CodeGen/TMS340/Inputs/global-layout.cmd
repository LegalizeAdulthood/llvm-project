MEMORY
{
    CODE : origin = 01000h, length = 02000h
    DATA : origin = 03000h, length = 00200h
    BSS  : origin = 03200h, length = 00200h
    INIT : origin = 05000h, length = 01000h
}

SECTIONS
{
    .text  : {} > CODE
    .cinit : {} > INIT
    .data  : {} > DATA
    .bss   : {} > BSS
}
