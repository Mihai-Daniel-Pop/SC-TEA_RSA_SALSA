#ifndef SC_MATHS_H
#define SC_MATHS_H

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

typedef struct {
    uint64_t *chunks; // little-endian, lowest bits first (i think)
    size_t len;       // how many chunks
} BigNum;

// the basics
void summon_big_number(BigNum *b, size_t bits);
void nuke_big_number(BigNum *b);
void clone_big_number(BigNum *dest, const BigNum *src);
void big_number_chop_chop(BigNum *b); // trims off the leading zero chunks

// math things
int  who_is_bigger(const BigNum *a, const BigNum *b);
void smoosh_em_together(BigNum *res, const BigNum *a, const BigNum *b);
void take_away(BigNum *res, const BigNum *a, const BigNum *b);
void times_em_up(BigNum *res, const BigNum *a, const BigNum *b);
void slice_em_up(BigNum *q, BigNum *r, const BigNum *a, const BigNum *b);

// RSA bits
void mod_pow_magic(BigNum *res, const BigNum *base, const BigNum *exp, const BigNum *mod);
void flip_it_mod(BigNum *res, const BigNum *a, const BigNum *n);
bool is_it_prime_pls(const BigNum *n, int rounds);
void cook_up_a_prime(BigNum *p, size_t bits);

// disk stuff
void slurp_big_num(BigNum *b, const char *path);
void spit_big_num(const BigNum *b, const char *path);

#endif
