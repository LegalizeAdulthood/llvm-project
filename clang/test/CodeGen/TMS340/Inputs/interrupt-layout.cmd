MEMORY
{
    CODE : origin = 01000h, length = 02000h
    DATA : origin = 03000h, length = 00600h
    VEC1 : origin = 0FFFFFFC0h, length = 020h
}

SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
    .bss : {} > DATA
    .trap : {} > VEC1
}
