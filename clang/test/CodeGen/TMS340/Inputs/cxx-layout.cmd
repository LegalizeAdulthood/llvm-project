MEMORY
{
    BSS  : origin = 01000h, length = 01600h
    DATA : origin = 03000h, length = 00200h
    INIT : origin = 05000h, length = 01000h
    CODE : origin = 06000h, length = 07000h
}

SECTIONS
{
    .text  : {} > CODE
    .pinit : {} > INIT
    .cinit : {} > INIT
    .data  : {} > DATA
    .bss   : {} > BSS
}
