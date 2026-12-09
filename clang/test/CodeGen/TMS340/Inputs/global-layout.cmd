MEMORY
{
    CODE : origin = 01000h, length = 02000h
    DATA : origin = 03000h, length = 00200h
    BSS  : origin = 03200h, length = 00200h
}

SECTIONS
{
    .text  : {} > CODE
    .cinit : {} > CODE
    .data  : {} > DATA
    .bss   : {} > BSS
}
