/* HW 7.11 companion: a 1 MiB zero-initialised array costs no file space (.bss),
   a 1 MiB array with one non-zero byte does (.data). Build bss.c twice, with and without -DINIT. */
#include <stdio.h>
#ifdef INIT
static char big[1 << 20] = {1};
#else
static char big[1 << 20];
#endif
int main(void)
{
    big[12345] = 7;
    printf("%d\n", big[0] + big[12345]);
    return 0;
}
