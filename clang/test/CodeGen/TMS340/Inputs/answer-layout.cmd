MEMORY
{
    CODE : origin = 01000h, length = 01000h
    DATA : origin = 02000h, length = 01000h
}

SECTIONS
{
    .text : {} > CODE
    .data : {} > DATA
}
