#ifndef SC_RSA_H
#define SC_RSA_H

#include "maths.h"

// defining some big numbers, manually...
typedef struct {
    BigNum n;
    BigNum e;
    BigNum d;
} RsaKeyBlob;

int  rsa_do_the_thing(int mode, const char *input, const char *key_file, const char *output);
void make_rsa_keys(const char *key_file, size_t bits);

#endif //SC_RSA_H
