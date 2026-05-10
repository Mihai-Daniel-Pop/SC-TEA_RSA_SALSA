#include "maths.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// chops off the trailling zero chunks
void big_number_chop_chop(BigNum *b) {
    while (b->len > 1 && b->chunks[b->len - 1] == 0) {
        b->len--;
    }
}

void summon_big_number(BigNum *b, size_t bits) {
    b->len = (bits + 63) / 64;
    if (b->len == 0) b->len = 1; // dont give me a 0 sized thing pls
    b->chunks = (uint64_t*)calloc(b->len, sizeof(uint64_t));
}

void nuke_big_number(BigNum *b) {
    if (b && b->chunks) {
        free(b->chunks);
        b->chunks = NULL;
    }
    b->len = 0;
}

void clone_big_number(BigNum *dest, const BigNum *src) {
    if (dest == src) return; // come on now
    uint64_t *ptr = realloc(dest->chunks, src->len * sizeof(uint64_t));
    if (ptr) {
        dest->chunks = ptr;
        dest->len = src->len;
        memcpy(dest->chunks, src->chunks, src->len * sizeof(uint64_t));
    }
}

int who_is_bigger(const BigNum *a, const BigNum *b) {
    if (a->len != b->len) return (a->len > b->len) ? 1 : -1;
    for (int i = (int)a->len - 1; i >= 0; i--) {
        if (a->chunks[i] > b->chunks[i]) return 1;
        if (a->chunks[i] < b->chunks[i]) return -1;
    }
    return 0;
}

void smoosh_em_together(BigNum *res, const BigNum *a, const BigNum *b) {
    size_t max_s = (a->len > b->len) ? a->len : b->len;
    uint64_t *temp_chunks = calloc(max_s + 1, sizeof(uint64_t));
    uint64_t carry = 0;

    for (size_t i = 0; i < max_s || carry; i++) {
        if (i >= max_s && carry) {
            temp_chunks = realloc(temp_chunks, (i + 1) * sizeof(uint64_t));
            max_s = i + 1;
        }
        uint64_t av = (i < a->len) ? a->chunks[i] : 0;
        uint64_t bv = (i < b->len) ? b->chunks[i] : 0;
        unsigned __int128 sum = (unsigned __int128)av + bv + carry;
        temp_chunks[i] = (uint64_t)sum;
        carry = (uint64_t)(sum >> 64);
    }

    if (res->chunks) free(res->chunks);
    res->chunks = temp_chunks;
    res->len = max_s;
    big_number_chop_chop(res);
}

void take_away(BigNum *res, const BigNum *a, const BigNum *b) {
    size_t needed = a->len;

    if (res != a) {
        if (!res->chunks || res->len < needed) {
            free(res->chunks);
            res->chunks = (uint64_t*)calloc(needed, sizeof(uint64_t));
        }
        res->len = needed;
    }

    uint64_t borrow = 0;
    for (size_t i = 0; i < a->len; i++) {
        uint64_t av = a->chunks[i];
        uint64_t bv = (i < b->len) ? b->chunks[i] : 0;
        uint64_t next_borrow;
        uint64_t out;
        if (borrow) {
            next_borrow = (av <= bv) ? 1 : 0;
            out = av - bv - 1;
        } else {
            next_borrow = (av < bv) ? 1 : 0;
            out = av - bv;
        }
        res->chunks[i] = out;
        borrow = next_borrow;
    }
    big_number_chop_chop(res);
}

void times_em_up(BigNum *res, const BigNum *a, const BigNum *b) {
    size_t total_size = a->len + b->len;
    uint64_t *temp = (uint64_t*)calloc(total_size, sizeof(uint64_t));

    for (size_t i = 0; i < a->len; i++) {
        uint64_t carry = 0;
        for (size_t j = 0; j < b->len; j++) {
            unsigned __int128 prod = (unsigned __int128)a->chunks[i] * b->chunks[j] + temp[i + j] + carry;
            temp[i + j] = (uint64_t)prod;
            carry = (uint64_t)(prod >> 64);
        }
        temp[i + b->len] = carry;
    }

    if (res->chunks) free(res->chunks);
    res->chunks = temp;
    res->len = total_size;
    big_number_chop_chop(res);
}

void slice_em_up(BigNum *q, BigNum *r, const BigNum *a, const BigNum *b) {
    // long division, bit by bit
    if (b->len == 0 || (b->len == 1 && b->chunks[0] == 0)) {
        fprintf(stderr, "yo we cant divide by 0 wtf\n");
        return;
    }

    summon_big_number(q, 0);
    summon_big_number(r, 0);

    for (int i = (int)a->len * 64 - 1; i >= 0; i--) {
        uint64_t carry = 0;
        for (size_t j = 0; j < r->len; j++) {
            uint64_t next_carry = r->chunks[j] >> 63;
            r->chunks[j] = (r->chunks[j] << 1) | carry;
            carry = next_carry;
        }
        if (carry) {
            r->chunks = realloc(r->chunks, (r->len + 1) * sizeof(uint64_t));
            r->chunks[r->len++] = carry;
        }

        // pull in the next bit of a
        if ((size_t)(i / 64) < a->len && (a->chunks[i / 64] >> (i % 64)) & 1) {
            if (r->len == 0) {
                r->chunks = malloc(sizeof(uint64_t));
                r->len = 1;
            }
            r->chunks[0] |= 1;
        }

        if (who_is_bigger(r, b) >= 0) {
            take_away(r, r, b);
            // q |= (1 << i)
            if (q->len <= (size_t)(i / 64)) {
                uint64_t *new_chunks = calloc((i / 64) + 1, sizeof(uint64_t));
                if (q->chunks) {
                    memcpy(new_chunks, q->chunks, q->len * sizeof(uint64_t));
                    free(q->chunks);
                }
                q->chunks = new_chunks;
                q->len = (i / 64) + 1;
            }
            q->chunks[i / 64] |= (1ULL << (i % 64));
        }
    }
    big_number_chop_chop(q);
    big_number_chop_chop(r);
}

void mod_pow_magic(BigNum *res, const BigNum *base, const BigNum *exp, const BigNum *mod) {
    // clone_big_number uses realloc so the dest must start zeroed
    BigNum b = {0}, e = {0};
    clone_big_number(&b, base);
    clone_big_number(&e, exp);

    BigNum result;
    summon_big_number(&result, 64);
    result.chunks[0] = 1;

    while (e.len > 0 && (e.len > 1 || e.chunks[0] > 0)) {
        if (e.chunks[0] & 1) {
            BigNum temp, q, r;
            summon_big_number(&temp, 0);
            times_em_up(&temp, &result, &b);
            slice_em_up(&q, &r, &temp, mod);
            clone_big_number(&result, &r);
            nuke_big_number(&temp);
            nuke_big_number(&q);
            nuke_big_number(&r);
        }

        BigNum b_sq, q_sq, r_sq;
        summon_big_number(&b_sq, 0);
        times_em_up(&b_sq, &b, &b);
        slice_em_up(&q_sq, &r_sq, &b_sq, mod);
        clone_big_number(&b, &r_sq);

        nuke_big_number(&b_sq);
        nuke_big_number(&q_sq);
        nuke_big_number(&r_sq);

        uint64_t carry = 0;
        for (int i = (int)e.len - 1; i >= 0; i--) {
            uint64_t next_carry = (e.chunks[i] & 1) << 63;
            e.chunks[i] = (e.chunks[i] >> 1) | carry;
            carry = next_carry;
        }
        big_number_chop_chop(&e);
    }
    clone_big_number(res, &result);
    big_number_chop_chop(res);

    nuke_big_number(&result);
    nuke_big_number(&b);
    nuke_big_number(&e);
}

void flip_it_mod(BigNum *res, const BigNum *a, const BigNum *n) {
    BigNum t, newt, r, newr;
    summon_big_number(&t, 64); t.chunks[0] = 0;
    summon_big_number(&newt, 64); newt.chunks[0] = 1;
    summon_big_number(&r, 0); clone_big_number(&r, n);
    summon_big_number(&newr, 0); clone_big_number(&newr, a);

    while (newr.len > 1 || newr.chunks[0] != 0) {
        BigNum q, rem;
        slice_em_up(&q, &rem, &r, &newr);

        clone_big_number(&r, &newr);
        clone_big_number(&newr, &rem);

        BigNum mul_qt, next_t;
        summon_big_number(&mul_qt, 0);
        times_em_up(&mul_qt, &q, &newt);

        summon_big_number(&next_t, 0);

        if (who_is_bigger(&t, &mul_qt) < 0) {
            BigNum temp_wrap, ignored_q, final_rem;
            summon_big_number(&temp_wrap, 0);
            take_away(&temp_wrap, &mul_qt, &t);

            summon_big_number(&ignored_q, 0);
            summon_big_number(&final_rem, 0);
            slice_em_up(&ignored_q, &final_rem, &temp_wrap, n);

            // edge case: if (q*newt - t) divides n cleanly, answer is 0 not n
            if (final_rem.len == 1 && final_rem.chunks[0] == 0) {
                next_t.chunks[0] = 0;
            } else {
                take_away(&next_t, n, &final_rem);
            }

            nuke_big_number(&temp_wrap); nuke_big_number(&ignored_q); nuke_big_number(&final_rem);
        } else {
            take_away(&next_t, &t, &mul_qt);
        }

        clone_big_number(&t, &newt);
        clone_big_number(&newt, &next_t);

        nuke_big_number(&q); nuke_big_number(&rem);
        nuke_big_number(&mul_qt); nuke_big_number(&next_t);
    }

    clone_big_number(res, &t);
    nuke_big_number(&t); nuke_big_number(&newt); nuke_big_number(&r); nuke_big_number(&newr);
}

bool is_it_prime_pls(const BigNum *n, int rounds) {
    // miller-rabin. probabilistic but good enouhg for us
    if (n->len == 1) {
        if (n->chunks[0] < 2) return false;
        if (n->chunks[0] < 4) return true;
    }
    if ((n->chunks[0] & 1) == 0) return false;

    BigNum one, n_minus_1, d;
    summon_big_number(&one, 64); one.chunks[0] = 1;
    summon_big_number(&n_minus_1, 0);
    take_away(&n_minus_1, n, &one);

    summon_big_number(&d, 0);
    clone_big_number(&d, &n_minus_1);
    int s = 0;
    while ((d.chunks[0] & 1) == 0) {
        for (size_t i = 0; i < d.len; i++) {
            d.chunks[i] >>= 1;
            if (i + 1 < d.len) {
                d.chunks[i] |= (d.chunks[i + 1] & 1) << 63;
            }
        }
        big_number_chop_chop(&d);
        s++;
    }

    bool is_prime = true;

    for (int iter = 0; iter < rounds && is_prime; iter++) {
        BigNum a;
        summon_big_number(&a, n->len * 64);
        do {
            for (size_t j = 0; j < a.len; j++) {
                a.chunks[j] = ((uint64_t)rand() << 48) | ((uint64_t)rand() << 32) |
                              ((uint64_t)rand() << 16) | (uint64_t)rand();
            }
            big_number_chop_chop(&a);
        } while (who_is_bigger(&a, &n_minus_1) >= 0 ||
                 (a.len == 1 && a.chunks[0] < 2));

        BigNum x;
        summon_big_number(&x, 0);
        mod_pow_magic(&x, &a, &d, n);

        bool maybe_prime = false;
        if ((x.len == 1 && x.chunks[0] == 1) ||
            who_is_bigger(&x, &n_minus_1) == 0) {
            maybe_prime = true;
        } else {
            for (int rr = 1; rr < s; rr++) {
                BigNum x_sq, q_tmp, r_tmp;
                summon_big_number(&x_sq, 0);
                times_em_up(&x_sq, &x, &x);
                summon_big_number(&q_tmp, 0);
                summon_big_number(&r_tmp, 0);
                slice_em_up(&q_tmp, &r_tmp, &x_sq, n);
                clone_big_number(&x, &r_tmp);
                nuke_big_number(&x_sq);
                nuke_big_number(&q_tmp);
                nuke_big_number(&r_tmp);

                if (x.len == 1 && x.chunks[0] == 1) {
                    break;
                }
                if (who_is_bigger(&x, &n_minus_1) == 0) {
                    maybe_prime = true;
                    break;
                }
            }
        }

        nuke_big_number(&a);
        nuke_big_number(&x);

        if (!maybe_prime) is_prime = false;
    }

    nuke_big_number(&one);
    nuke_big_number(&n_minus_1);
    nuke_big_number(&d);
    return is_prime;
}

void cook_up_a_prime(BigNum *p, size_t bits) {
    // just keep trying random odd numbers till one passes miller rabin
    summon_big_number(p, bits);
    while (1) {
        for (size_t i = 0; i < p->len; i++) {
            p->chunks[i] = ((uint64_t)rand() << 48) | ((uint64_t)rand() << 32) |
                           ((uint64_t)rand() << 16) | (uint64_t)rand();
        }
        p->chunks[0] |= 1;
        p->chunks[p->len - 1] |= (1ULL << 63);

        if (is_it_prime_pls(p, 10)) break;
    }
}

void slurp_big_num(BigNum *b, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return;

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fsize > 0) {
        size_t to_read = ((size_t)fsize < b->len * 8) ? (size_t)fsize : b->len * 8;
        memset(b->chunks, 0, b->len * 8);
        fread(b->chunks, 1, to_read, f);
    }

    fclose(f);
    big_number_chop_chop(b);
}

void spit_big_num(const BigNum *b, const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fwrite(b->chunks, 1, b->len * 8, f);
    fclose(f);
}
