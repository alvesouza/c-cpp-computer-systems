int x1(void);
int fp(void) { return 1; }               /* defined in p.o, needed by libx.a */
int main(void) { return x1() - 2; }      /* exit status 0 when everything resolved */
