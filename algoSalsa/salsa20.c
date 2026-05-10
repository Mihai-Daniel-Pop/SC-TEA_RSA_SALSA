#include "salsa20.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// rotate left over and over
#define LEFTY_ROLL(x, b) (((x) << (b)) | ((x) >> (32 - (b))))

// structure taken from spec, "it just works"
static void salsa_swirl(uint32_t output[16], const uint32_t input[16]) {
    uint32_t x[16];
    for (int i = 0; i < 16; i++) x[i] = input[i];

    for (int i = 0; i < 20; i += 2) {
        x[ 4] ^= LEFTY_ROLL(x[ 0]+x[12], 7);  x[ 8] ^= LEFTY_ROLL(x[ 4]+x[ 0], 9);
        x[12] ^= LEFTY_ROLL(x[ 8]+x[ 4], 13); x[ 0] ^= LEFTY_ROLL(x[12]+x[ 8], 18);
        x[ 9] ^= LEFTY_ROLL(x[ 5]+x[ 1], 7);  x[13] ^= LEFTY_ROLL(x[ 9]+x[ 5], 9);
        x[ 1] ^= LEFTY_ROLL(x[13]+x[ 9], 13); x[ 5] ^= LEFTY_ROLL(x[ 1]+x[13], 18);
        x[14] ^= LEFTY_ROLL(x[10]+x[ 6], 7);  x[ 2] ^= LEFTY_ROLL(x[14]+x[10], 9);
        x[ 6] ^= LEFTY_ROLL(x[ 2]+x[14], 13); x[10] ^= LEFTY_ROLL(x[ 6]+x[ 2], 18);
        x[ 3] ^= LEFTY_ROLL(x[15]+x[11], 7);  x[ 7] ^= LEFTY_ROLL(x[ 3]+x[15], 9);
        x[11] ^= LEFTY_ROLL(x[ 7]+x[ 3], 13); x[15] ^= LEFTY_ROLL(x[11]+x[ 7], 18);
        x[ 1] ^= LEFTY_ROLL(x[ 0]+x[ 3], 7);  x[ 2] ^= LEFTY_ROLL(x[ 1]+x[ 0], 9);
        x[ 3] ^= LEFTY_ROLL(x[ 2]+x[ 1], 13); x[ 0] ^= LEFTY_ROLL(x[ 3]+x[ 2], 18);
        x[ 6] ^= LEFTY_ROLL(x[ 5]+x[ 4], 7);  x[ 7] ^= LEFTY_ROLL(x[ 6]+x[ 5], 9);
        x[ 4] ^= LEFTY_ROLL(x[ 7]+x[ 6], 13); x[ 5] ^= LEFTY_ROLL(x[ 4]+x[ 7], 18);
        x[11] ^= LEFTY_ROLL(x[10]+x[ 9], 7);  x[ 8] ^= LEFTY_ROLL(x[11]+x[10], 9);
        x[ 9] ^= LEFTY_ROLL(x[ 8]+x[11], 13); x[10] ^= LEFTY_ROLL(x[ 9]+x[ 8], 18);
        x[12] ^= LEFTY_ROLL(x[15]+x[14], 7);  x[13] ^= LEFTY_ROLL(x[12]+x[15], 9);
        x[14] ^= LEFTY_ROLL(x[13]+x[12], 13); x[15] ^= LEFTY_ROLL(x[14]+x[13], 18);
    }
    for (int i = 0; i < 16; i++) output[i] = x[i] + input[i]; // dont forget to add input back
}

int salsa_do_the_thing(int mode, const char *input, const char *key_file, const char *output) {
    // encrypt and decrypt for salsa are the same thing, just rotate left
    (void)mode;

    FILE *f_in = fopen(input, "rb");
    FILE *f_out = fopen(output, "wb");
    FILE *f_key = fopen(key_file, "rb");

    if (!f_in || !f_out || !f_key) {
        fprintf(stderr, "Salsa: couldnt open the files, check paths :3\n");
        return 1;
    }

    uint32_t key_words[8];
    if (fread(key_words, 1, 32, f_key) < 32) {
        fprintf(stderr, "Salsa: key file has to be 32 bytes exactly, \n");
        fclose(f_in); fclose(f_out); fclose(f_key);
        return 1;
    }
    fclose(f_key);

    // build up the salsa state matrix
    uint32_t state[16];
    state[0] = 0x61707865; state[5] = 0x3320646e;
    state[10] = 0x79622d32; state[15] = 0x6b206574;

    state[1] = key_words[0]; state[2] = key_words[1];
    state[3] = key_words[2]; state[4] = key_words[3];
    state[11] = key_words[4]; state[12] = key_words[5];
    state[13] = key_words[6]; state[14] = key_words[7];

    state[6] = 0; state[7] = 0;
    state[8] = 0; state[9] = 0;   // block counter

    uint8_t buffer[64];
    uint32_t block_keystream[16];
    size_t n;

    while ((n = fread(buffer, 1, 64, f_in)) > 0) {
        salsa_swirl(block_keystream, state);
        uint8_t *stream_ptr = (uint8_t*)block_keystream;
        for (size_t i = 0; i < n; i++) {
            buffer[i] ^= stream_ptr[i];
        }
        fwrite(buffer, 1, n, f_out);

        // tick the counter for the next block
        state[8]++;
        if (state[8] == 0) state[9]++;
    }

    fclose(f_in);
    fclose(f_out);
    return 0;
}
