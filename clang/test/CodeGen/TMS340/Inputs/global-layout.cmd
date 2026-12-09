MEMORY
{
    CODE : origin = 01000h, length = 01000h
    DATA : origin = 02000h, length = 00200h
    BSS  : origin = 02200h, length = 00200h
}

SECTIONS
{
    .text  : {} > CODE
    .cinit : {} > CODE
    .data  : {} > DATA
    .bss   : {} > BSS
}
