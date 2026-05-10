#include "rsa.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// dump n, e, d into a binary file. format is just len, then bytes, repeat 3x
static void dump_key_blob(const char *path, const RsaKeyBlob *key) {
    FILE *f = fopen(path, "wb");
    if (!f) return;

    fwrite(&key->n.len, sizeof(size_t), 1, f);
    fwrite(key->n.chunks, 1, key->n.len * 8, f);
    fwrite(&key->e.len, sizeof(size_t), 1, f);
    fwrite(key->e.chunks, 1, key->e.len * 8, f);
    fwrite(&key->d.len, sizeof(size_t), 1, f);
    fwrite(key->d.chunks, 1, key->d.len * 8, f);

    fclose(f);
}

// reads back what dump_key_blob wrote. blows up nicely if the file is bogus
static void slurp_key_blob(RsaKeyBlob *key, const char *key_file) {
    FILE *f = fopen(key_file, "rb");
    if (!f) {
        key->n.len = 0; // sentinel = "we failed sry"
        return;
    }

    size_t n_sz, e_sz, d_sz;

    if (fread(&n_sz, sizeof(size_t), 1, f) != 1) { fclose(f); return; }
    summon_big_number(&key->n, n_sz * 64);
    fread(key->n.chunks, 1, n_sz * 8, f);

    if (fread(&e_sz, sizeof(size_t), 1, f) != 1) { fclose(f); return; }
    summon_big_number(&key->e, e_sz * 64);
    fread(key->e.chunks, 1, e_sz * 8, f);

    if (fread(&d_sz, sizeof(size_t), 1, f) != 1) { fclose(f); return; }
    summon_big_number(&key->d, d_sz * 64);
    fread(key->d.chunks, 1, d_sz * 8, f);

    fclose(f);
}

void make_rsa_keys(const char *key_file, size_t bits) {
    // standard RSA recipie:
    //   pick two big primes p, q
    //   n = p*q
    //   phi = (p-1)*(q-1)
    //   e = 65537
    //   d = e^-1 mod phi
    BigNum p, q, n, phi, e, d;

    cook_up_a_prime(&p, bits / 2);
    cook_up_a_prime(&q, bits / 2);

    summon_big_number(&n, 0);
    times_em_up(&n, &p, &q);

    // p-1 and q-1 (using subtract instead of fiddling with carries by hand)
    BigNum one, p_minus_1, q_minus_1;
    summon_big_number(&one, 64);
    one.chunks[0] = 1;

    summon_big_number(&p_minus_1, 0);
    take_away(&p_minus_1, &p, &one);

    summon_big_number(&q_minus_1, 0);
    take_away(&q_minus_1, &q, &one);

    summon_big_number(&phi, 0);
    times_em_up(&phi, &p_minus_1, &q_minus_1);

    summon_big_number(&e, 64);
    e.chunks[0] = 65537; // the usual suspect

    summon_big_number(&d, 0);
    flip_it_mod(&d, &e, &phi);

    RsaKeyBlob key = {n, e, d};
    dump_key_blob(key_file, &key);

    nuke_big_number(&p); nuke_big_number(&q); nuke_big_number(&n);
    nuke_big_number(&phi); nuke_big_number(&e); nuke_big_number(&d);
    nuke_big_number(&p_minus_1); nuke_big_number(&q_minus_1);
    nuke_big_number(&one);
}

int rsa_do_the_thing(int mode, const char *input, const char *key_file, const char *output) {
    RsaKeyBlob key;
    slurp_key_blob(&key, key_file);
    if (key.n.len == 0) {
        fprintf(stderr, "couldnt load the keys, did u run -g first?\n");
        return 1;
    }

    FILE *fin = fopen(input, "rb");
    FILE *fout = fopen(output, "wb");
    if (!fin || !fout) {
        if (fin) fclose(fin);
        if (fout) fclose(fout);
        nuke_big_number(&key.n); nuke_big_number(&key.e); nuke_big_number(&key.d);
        return 1;
    }

    size_t cipher_block = key.n.len * 8;
    size_t plain_block  = cipher_block - 1;
    size_t chunk_in;
    uint64_t original_size = 0;

    if (mode == 1) {
        // stick the original size on the front so decrypt can chop padding off
        if (fseek(fin, 0, SEEK_END) != 0) {
            fprintf(stderr, "seek went poof on input file\n");
            fclose(fin); fclose(fout);
            nuke_big_number(&key.n); nuke_big_number(&key.e); nuke_big_number(&key.d);
            return 1;
        }
        long fsz = ftell(fin);
        fseek(fin, 0, SEEK_SET);
        if (fsz < 0) {
            fprintf(stderr, "couldnt figure out the input size, weird\n");
            fclose(fin); fclose(fout);
            nuke_big_number(&key.n); nuke_big_number(&key.e); nuke_big_number(&key.d);
            return 1;
        }
        original_size = (uint64_t)fsz;
        uint8_t hdr[8];
        for (int i = 0; i < 8; i++) hdr[i] = (uint8_t)(original_size >> (i * 8));
        fwrite(hdr, 1, 8, fout);
        chunk_in = plain_block;
    } else {
        uint8_t hdr[8];
        if (fread(hdr, 1, 8, fin) != 8) {
            fprintf(stderr, "encrypted file is missing the header somehow\n");
            fclose(fin); fclose(fout);
            nuke_big_number(&key.n); nuke_big_number(&key.e); nuke_big_number(&key.d);
            return 1;
        }
        for (int i = 0; i < 8; i++) original_size |= (uint64_t)hdr[i] << (i * 8);
        chunk_in = cipher_block;
    }

    uint8_t *in_buf  = (uint8_t*)malloc(chunk_in);
    uint8_t *out_buf = (uint8_t*)malloc(cipher_block);
    if (!in_buf || !out_buf) {
        fprintf(stderr, "outta memory ☠\n");
        free(in_buf); free(out_buf);
        fclose(fin); fclose(fout);
        nuke_big_number(&key.n); nuke_big_number(&key.e); nuke_big_number(&key.d);
        return 1;
    }

    uint64_t total_written = 0;
    size_t bytes_read;

    while ((bytes_read = fread(in_buf, 1, chunk_in, fin)) > 0) {
        BigNum m, c;
        summon_big_number(&m, key.n.len * 64);
        summon_big_number(&c, 0);

        // shove the input bytes into the BigNum, lowest byte goes lowest
        memset(m.chunks, 0, m.len * sizeof(uint64_t));
        for (size_t i = 0; i < bytes_read; i++) {
            m.chunks[i / 8] |= ((uint64_t)in_buf[i] << ((i % 8) * 8));
        }
        big_number_chop_chop(&m);

        if (mode == 1) {
            mod_pow_magic(&c, &m, &key.e, &key.n);   // c = m^e mod n
        } else {
            mod_pow_magic(&c, &m, &key.d, &key.n);   // m = c^d mod n
        }

        size_t to_write = (mode == 1) ? cipher_block : plain_block;
        if (mode == 2) {
            uint64_t remaining = original_size - total_written;
            if (remaining < (uint64_t)to_write) to_write = (size_t)remaining;
        }

        memset(out_buf, 0, cipher_block);
        for (size_t i = 0; i < to_write; i++) {
            if (i / 8 < c.len) {
                out_buf[i] = (c.chunks[i / 8] >> ((i % 8) * 8)) & 0xFF;
            }
        }

        fwrite(out_buf, 1, to_write, fout);
        total_written += to_write;

        nuke_big_number(&m);
        nuke_big_number(&c);

        if (mode == 2 && total_written >= original_size) break;
    }

    free(in_buf);
    free(out_buf);
    fclose(fin);
    fclose(fout);
    nuke_big_number(&key.n);
    nuke_big_number(&key.e);
    nuke_big_number(&key.d);
    return 0;
}
