#ifndef SC_SALSA_H
#define SC_SALSA_H

// salsa20 stream cipher. swirly math, do not touch
int salsa_do_the_thing(int mode, const char *input, const char *key_file, const char *output);

#endif //SC_SALSA_H
