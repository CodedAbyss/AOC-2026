#include <stdio.h>
#include <string.h>
#include "util.h"

i32 repl_N_with_9(i32 num, i32 n) {
    i32 high = num > 9 ? repl_N_with_9(num / 10, n) : 0;
    if(num % 10 == n) return high * 10 + 9;
    return high * 10 + num % 10;
}

i32 octal(i32 num) {
    if(num == 0) return 0;
    i32 high = octal(num / 8);
    return high * 10 + num % 8;
}

i32 test_all(i32 num, i32 len, bool set[10000]) {
    i32 total = 0;
    if(!set[num]) {
        total += num;
        set[num] = true;
    } else if(len < 0) return 0;
    if(len == 0) return total;
    for(i32 inst = 0; inst < 9; inst++) {
        i32 next = 0;
        switch(inst) { 
            // input: [1->9] [*6] [6] [*9] [oct] [3] [bksp] [0->9] [/2]
            case 0: next = repl_N_with_9(num, 1); break;
            case 1: next = num * 6; break;
            case 2: next = num * 10 + 6; break;
            case 3: next = num * 9; break;
            case 4: next = octal(num); break;
            case 5: next = num * 10 + 3; break;
            case 6: next = num / 10; break;
            case 7: next = repl_N_with_9(num, 0); break;
            case 8: next = num / 2; break;
        }
        if(next > 9999) next = num;
        total += test_all(next, len - 1, set);
    }
    return total;
}

i32 main() {
    bool set[10000] = { 0 };
    printf("P1: %d\n", test_all(0, 3, set));
    memset(set, 0, sizeof(set));
    printf("P2: %d\n", test_all(0, -1, set));
}