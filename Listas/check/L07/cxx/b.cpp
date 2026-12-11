inline int version() { return 2; }   /* ODR violation: same name, different body */
int version_b() { return version(); }
