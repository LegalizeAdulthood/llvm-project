MEMORY
{
    CODE : origin = 10000h, length = 90000h
    DATA : origin = 02800h, length = 00800h
}

SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
    .bss : {} > DATA
}
