MEMORY
{
    CODE : origin = 01000h, length = 01800h
    DATA : origin = 02800h, length = 00800h
    VEC1 : origin = 0FFFFFFC0h, length = 020h
}

SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
    .bss : {} > DATA
    .trap : {} > VEC1
}
