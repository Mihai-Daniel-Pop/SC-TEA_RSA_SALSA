#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "ttea.h"

// DO NOT CHANGE
#define DELTA 0x9e3779b9

// TEA, 32 rounds
static void tea_squish(uint32_t* v, uint32_t* k) {
    uint32_t v0 = v[0], v1 = v[1], sum = 0;
    for (int i = 0; i < 32; i++) {
        sum += DELTA;
        v0 += ((v1 << 4) + k[0]) ^ (v1 + sum) ^ ((v1 >> 5) + k[1]);
        v1 += ((v0 << 4) + k[2]) ^ (v0 + sum) ^ ((v0 >> 5) + k[3]);
    }
    v[0] = v0; v[1] = v1;
}

int tea_do_the_thing(int mode, const char *input, const char *key_file, const char *output) {
    //TEA used in CTR, XOR the .txt
    FILE *fin = fopen(input, "rb");
    FILE *fout = fopen(output, "wb");
    FILE *fkey = fopen(key_file, "rb");

    if (!fin || !fout || !fkey) {
        fprintf(stderr, "couldnt open one of the files, check paths\n");
        if (fin) fclose(fin);
        if (fout) fclose(fout);
        if (fkey) fclose(fkey);
        return 1;
    }

    uint32_t key[4];
    if (fread(key, 1, 16, fkey) < 16) {
        fprintf(stderr, "key file gotta be at least 16 bytes so try again\n");
        fclose(fin); fclose(fout); fclose(fkey);
        return 1;
    }
    fclose(fkey);

    uint32_t counter[2];
    if (mode == 1) {
        // no more rand(), no time for it come back later
        srand((unsigned int)time(NULL));
        for (int i = 0; i < 2; i++) {
            counter[i] = (uint32_t)rand();
        }
        fwrite(counter, 1, 8, fout);
    } else if (mode == 2) {
        if (fread(counter, 1, 8, fin) < 8) {
            fprintf(stderr, "encrypted file is missing its IV header\n");
            fclose(fin); fclose(fout);
            return 1;
        }
    } else {
        fprintf(stderr, "what mode is that even\n");
        fclose(fin); fclose(fout);
        return 1;
    }

    uint8_t buffer[8];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, 8, fin)) > 0) {
        uint32_t keystream_block[2];
        memcpy(keystream_block, counter, 8);
        tea_squish(keystream_block, key);
        for (size_t i = 0; i < bytes_read; i++) {
            buffer[i] ^= ((uint8_t*)keystream_block)[i];
        }
        fwrite(buffer, 1, bytes_read, fout);
        counter[0]++;
        if (counter[0] == 0) counter[1]++;
    }
    fclose(fin);
    fclose(fout);
    return 0;
}
