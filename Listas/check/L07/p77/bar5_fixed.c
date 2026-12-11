/* bar5.c, fixed: static makes x a local linker symbol of this module */
static double x;

void f()
{
    x = -0.0;
}
