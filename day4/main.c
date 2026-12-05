#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"

// premature optimization is the root of all evil
i32 speedy_length(char *inst) {
    u64 target = 0;
    i32 i = 0;
    // each instruction is a power of 2, '?' is 0
    u8 table[256] = {
        ['r'] = 1+1,
        ['o'] = 1+2,
        ['y'] = 1+4,
        ['g'] = 1+8,
        ['b'] = 1+16,
        ['v'] = 1+32,
        ['?'] = 1+0,
    };
    // create bitwise representation of the instruction
    for(; table[inst[i]] != 0; i++)
        target |= ((u64)(table[inst[i]] - 1) << (i * 8));
    // try all possible lengths
    for(i32 n = 1; n < 8; n++) {
        u64 guess = target;
        // the guess is the target bitwise-or-ed on itself shifted by n repeatedly
        // if any of the bytes in guess are not powers of 2 or zero,
        // repeating n instructions repeatedly cannot represent the given instruction set
        for(i32 k = n; k < 8; k += n)
            guess |= (u64)target << (8 * k);
        // (bits & (bits - 1)) == 0 is a quick way to check if a number is a power of 2 or zero
        // to do this for each byte in guess, we do (bits & (bits + 0xFF)) instead for each byte
        // we split it into even and odd bytes to avoid carry bits from (bits + 0xFF) from affecting the result
        u64 even = guess & 0x00FF00FF00FF00FF;
        u64 odd  = guess & 0xFF00FF00FF00FF00;
        u64 bad_even = even & (even + 0x00FF00FF00FF00FF);
        u64 bad_odd =  odd  & (odd  + 0xFF00FF00FF00FF00);
        if((bad_even | bad_odd) == 0)
            return n;
    }
    return 8;
}

i32 inst_len(char *target) {
    i32 len = strlen(target);
    char *guess = malloc(len+1);
    guess[len] = '\0';
    for(i32 n = 1; n < len; n++) {
        memcpy(guess, target, len);
        // instead of overlaying the whole string on itself like in speedy_length,
        // we take each non-'?' character and overlay it on itself shifted by n
        // if it overlays a '?', we set it to the character.
        // if there's a contradiction, we skip to the next length.
        for(i32 c = 0; c < len; c++) {
            if(guess[c] == '?') continue;
            for(i32 l = c + n; l < len; l += n) {
                if(guess[l] == '?') guess[l] = guess[c];
                else if (guess[l] != guess[c]) goto SKIP;
            }
        }
        free(guess);
        return n;
        SKIP:;
    }
    free(guess);
    return len;
}

i32 main() {
    char line[16];
    FILE *fp = fopen("input.txt", "rb");
    fseek(fp, 0, SEEK_END);
    i32 max_sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    i32 n = 0;
    char *full = malloc(max_sz);
    i32 p1 = 0;
    while(fgets(line, sizeof(line), fp)) {
        i32 span = strcspn(line, "\r\n");
        line[span] = 0;
        memcpy(full + n, line, span);
        n += span;
        p1 += speedy_length(line);
    }
    fclose(fp);
    full[n] = 0;
    printf("p1: %d\n", p1);
    i32 p2 = inst_len(full);
    printf("p2: %d\n", p2);
}