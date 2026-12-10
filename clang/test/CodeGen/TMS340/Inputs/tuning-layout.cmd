MEMORY
{
    CODE : origin = 10000h, length = 10000h
    DATA : origin = 05000h, length = 00400h
    BSS  : origin = 30000h, length = 10000h
}
SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
    .bss  : {} > BSS
}
