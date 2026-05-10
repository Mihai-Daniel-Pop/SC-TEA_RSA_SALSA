#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "algoTEA/ttea.h"
#include "algoSalsa/salsa20.h"
#include "algoRSA/rsa.h"

// the cli glue. parses argv  to whichever algo

static void show_help_pls(void) {
    printf("Usage\n");
    printf("  crypto <algo> -e <plaintext> -k <key> -o <output>\n");
    printf("  crypto <algo> -d <enc_file>  -k <key> -o <decrypted>\n");
    printf("  crypto rsa    -g <key_file> [-b <bits>]   (generate RSA keys)\n");
    printf("\nAlgorithms: tea, salsa, rsa\n");
}

static int pick_algo(const char *algo, int mode, const char *input,
                     const char *key_file, const char *output) {
    if (strcmp(algo, "tea") == 0)   return tea_do_the_thing(mode, input, key_file, output);
    if (strcmp(algo, "salsa") == 0) return salsa_do_the_thing(mode, input, key_file, output);
    if (strcmp(algo, "rsa") == 0)   return rsa_do_the_thing(mode, input, key_file, output);

    fprintf(stderr, "no idea what algo '%s' is supposed to be\n", algo);
    show_help_pls();
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        show_help_pls();
        return 1;
    }

    const char *algo = argv[1];
    int mode = 0; // 1=encrypt, 2=decrypt, 3=keygen
    const char *input = NULL;
    const char *key_file = NULL;
    const char *output = NULL;
    size_t bits = 1024; // default RSA size if user didnt say

    // hand rolled arg parser. getopt would be nicer but eh
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-e") == 0 && i + 1 < argc) {
            mode = 1;
            input = argv[++i];
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            mode = 2;
            input = argv[++i];
        } else if (strcmp(argv[i], "-g") == 0 && i + 1 < argc) {
            mode = 3;
            key_file = argv[++i];
        } else if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
            key_file = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output = argv[++i];
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            bits = (size_t)strtoul(argv[++i], NULL, 10);
        } else {
            fprintf(stderr, "weird argument: %s\n", argv[i]);
            show_help_pls();
            return 1;
        }
    }

    // keygen path is its own thing
    if (mode == 3) {
        if (strcmp(algo, "rsa") != 0) {
            fprintf(stderr, "Key gen(-g) is only for rsa.\n");
            return 1;
        }
        if (!key_file) {
            show_help_pls();
            return 1;
        }
        if (bits < 1024) {
            fprintf(stderr, "RSA bits must be at least 1024 (got %lu)\n", (unsigned long)bits);
            return 1;
        }
        printf("Generating %lu-bit RSA keys%s...\n", (unsigned long)bits, key_file);
        make_rsa_keys(key_file, bits);
        printf("Done\n");
        return 0;
    }

    if (mode == 0 || !input || !key_file || !output) {
        show_help_pls();
        return 1;
    }

    return pick_algo(algo, mode, input, key_file, output);
}
