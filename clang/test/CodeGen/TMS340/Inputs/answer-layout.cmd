MEMORY
{
    CODE : origin = 01000h, length = 01800h
    DATA : origin = 02800h, length = 00800h
}

SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
    .bss : {} > DATA
}
