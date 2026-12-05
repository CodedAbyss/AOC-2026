#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

typedef uint8_t  u8;
typedef int8_t   i8;
typedef uint16_t u16;
typedef int16_t  i16;
typedef uint32_t u32;
typedef int32_t  i32;
typedef uint64_t u64;
typedef int64_t  i64;

#define TOKEN_IDS(FUNC) \
    FUNC(TOKEN_END,   0, 0) \
    FUNC(TOKEN_ERR,   0, 0) \
    FUNC(TOKEN_ID,    0, 0) \
    FUNC(TOKEN_PTR,   "^", 0) \
    FUNC(TOKEN_AS,    "~", 0) \
    FUNC(TOKEN_OPMIN, 0, 0) \
    FUNC(TOKEN_SEMI,  ";",  3) \
    FUNC(TOKEN_SET,   "=",  4) \
    FUNC(TOKEN_COLON, ":",  5) \
    FUNC(TOKEN_COMMA, ",",  6) \
    FUNC(TOKEN_EQ,    "==", 7) \
    FUNC(TOKEN_XOR,   "!",  8) \
    FUNC(TOKEN_AND,   "&",  8) \
    FUNC(TOKEN_OR,    "|",  8) \
    FUNC(TOKEN_PLUS,  "+",  9) \
    FUNC(TOKEN_MINUS, "-",  9) \
    FUNC(TOKEN_MUL,   "*",  10) \
    FUNC(TOKEN_DIV,   "/",  10) \
    FUNC(TOKEN_ARROW, "->", 11) \
    FUNC(TOKEN_DOT,   ".",  12) \
    FUNC(TOKEN_OPMAX, 0, 0) \
    FUNC(TOKEN_LCB,   "{", 0) \
    FUNC(TOKEN_LSB,   "[", 0) \
    FUNC(TOKEN_LP,    "(", 0) \
    FUNC(TOKEN_RCB,   "}", 0) \
    FUNC(TOKEN_RSB,   "]", 0) \
    FUNC(TOKEN_RP,    ")", 0) \
    FUNC(TOKEN_IF,    0, 0) \
    FUNC(TOKEN_ELSE,  0, 0) \
    FUNC(TOKEN_FOR,   0, 0) \
    FUNC(TOKEN_WHILE, 0, 0) \
    FUNC(TOKEN_DEFER, 0, 0) \
    FUNC(TOKEN_MATCH, 0, 0) \
    FUNC(TOKEN_CHAR,  0, 0) \
    FUNC(TOKEN_TEXT,  0, 0) \
    FUNC(TOKEN_INT,   0, 0) \
    FUNC(TOKEN_COMNT, 0, 0)

#define DEF_ENUM(NAME, REP, PREC) NAME,
#define DEF_TOK_REP(NAME, REP, PREC) [NAME] = REP,
#define DEF_OP_PREC(NAME, REP, PREC) [NAME] = PREC,

enum { TOKEN_IDS(DEF_ENUM) };
char *TOKEN_STRS[] = { TOKEN_IDS(DEF_TOK_REP) };
i32 op_precidence[] = { TOKEN_IDS(DEF_OP_PREC) };

typedef struct str_t {
    char *ptr;
    i32 len;
    i32 _;
} str_t;

typedef union token_t {
    struct {
        char *ptr;
        i32 len;
        i32 type;
        i32 index;
        i32 line;
    };
    str_t str;
} token_t;

i32 is_delim(char *s) {
    switch(*s) {
        case ' ':
        case '\t':
        case '\r':
        case '\n': return 1;
        default: return 0;
    }
}

void print_token(token_t token) {
    char *token_str = 0;
    #define TOKEN_CASE(TOKEN, REP, PREC) case TOKEN: token_str = #TOKEN; break;
    switch(token.type) { TOKEN_IDS(TOKEN_CASE) }
    #undef TOKEN_CASE
    printf("%-11s %02d:%02d %.*s\n", token_str, token.line, token.index, token.len, token.ptr);
}

i32 is_sym(char *s, i32 *type) {
    switch(*s) {
        case '+': return *type = TOKEN_PLUS, 1;
        case '.': return *type = TOKEN_DOT, 1;
        case '^': return *type = TOKEN_PTR, 1;
        case '[': return *type = TOKEN_LSB, 1;
        case ']': return *type = TOKEN_RSB, 1;
        case '{': return *type = TOKEN_LCB, 1;
        case '}': return *type = TOKEN_RCB, 1;
        case '(': return *type = TOKEN_LP, 1;
        case ')': return *type = TOKEN_RP, 1;
        case ':': return *type = TOKEN_COLON, 1;
        case ';': return *type = TOKEN_SEMI, 1;
        case ',': return *type = TOKEN_COMMA, 1;
        case '&': return *type = TOKEN_AND, 1;
        case '|': return *type = TOKEN_OR, 1;
        case '!': return *type = TOKEN_XOR, 1;
        case '*': return *type = TOKEN_MUL, 1;
        case '=': return s[1] == '=' ? (*type = TOKEN_EQ, 2) : (*type = TOKEN_SET, 1);
        case '\'':
        case '"': {
            i32 i = 0;
            while(s[i] == '\\' || s[i + 1] != *s) i++;
            *type = (*s == '"' ? TOKEN_TEXT : TOKEN_CHAR);
            return i + 2;
        }
        case '-': return s[1] == '>' ? (*type = TOKEN_ARROW, 2) : (*type = TOKEN_MINUS, 1);
        case '/':
            if (s[1] == '/') {
                char *end = s + 2;
                while(*end && *end != '\n' && *end != '\r') end++;
                return *type = TOKEN_COMNT, end - s;
            }
            return *type = TOKEN_DIV, 1;
        default: return 0;
    }
}

i32 token_id(token_t *tok) {
    i32 len = tok->len;
    char *s = tok->ptr;
    if(len == 0) return s[0] ? TOKEN_ERR : TOKEN_END;
    if(len == 2 && !strncmp(s, "if", 2)) return TOKEN_IF;
    if(len == 4 && !strncmp(s, "else", 4)) return TOKEN_ELSE;

    if(!isalpha(*s) && *s != '_') goto not_id;
    for(i32 i = 1; i < len; i++)
        if(!isalnum(s[i]) && s[i] != '-' && s[i] != '?' && s[i] != '_')
            goto not_id;
    return TOKEN_ID;
not_id:;
    for(i32 i = 0; i < len; i++)
        if(!isdigit(s[i]))
            goto not_num;
    return TOKEN_INT;
not_num:
    return TOKEN_ERR;
}

void token_adv(token_t *tok) {
    i32 n = 0, s = 0, i = tok->index + tok->len, l = tok->line;
    char *str = tok->ptr + tok->len;
    // skip delimeters
    while(is_delim(str)) {
        if(*str == '\n') {
            i = 0;
            l++;
        } else i++;
        str++;
    }
    for(; str[n]; n++) {
        if(is_delim(str + n)) {
            *tok = (token_t) { str, n, 0, i, l };
            tok->type = token_id(tok);
            return;
        }
        i32 type;
        if((s = is_sym(str + n, &type))) {
            if(n) break;
            *tok = (token_t) { str, s, type, i, l };
            return;
        }
    }
    *tok = (token_t) { str, n, 0, i, l };
    tok->type = token_id(tok);
    return;
}

token_t token_next(token_t tok) {
    token_adv(&tok);
    return tok;
}

#define STR(str) (str_t) { str, sizeof(str) }

// #define HASH_SEED 0x811C9DC5
// u32 str_hash(u32 seed, str_t str) {
//     for(i32 i = 0; i < str.len; i++) {
//         seed ^= str.ptr[i];
//         seed *= 0x1000193;
//         seed |= 0x80000000; // forces hash to be non-zero
//     }
//     return seed;
// }

#define HASH_SEED64 0xcbf29ce484222325
u64 str_hash64(u64 seed, str_t str) {
    for(i32 i = 0; i < str.len; i++) {
        seed ^= str.ptr[i];
        seed *= 0x100000001b3;
        seed |= ((u64)1 << 63); // force non-zero hash
    }
    return seed;
}

typedef struct pool_t {
    u8 *data;
    u32 cnt;
    u16 elem_sz;
    u16 cap;
    u32 head;
} pool_t;

void *pool_alloc(pool_t *pool) {
    if(pool->head >= (1 << pool->cap)) {
        pool->cap++;
        pool->data = realloc(pool->data, 1 << pool->cap);
        printf("REALLOC\n");
        for(u32 n, i = pool->head; i < (1 << pool->cap); i = n)
            n = *(u32*)(pool->data + i) = i + pool->elem_sz;
    }
    u32 *ret = (u32*)(pool->data + pool->head);
    pool->head = *ret;
    memset(ret, 0, pool->elem_sz);
    return ret;
}

//#define pool_alloc(a) (void*)(printf("Alloc %d, %p\n", __LINE__, (void*)get_stack()), pool_alloc(a))

void pool_init(pool_t *pool, u32 capacity, u32 elem_sz) {
    union { float f; i32 i; } tmp = { .f = (float)(capacity - 1) };
    pool->cap = (tmp.i >> 23) - 126;
    pool->cnt = 0;
    pool->elem_sz = elem_sz;
    pool->data = (u8*)malloc(capacity);
    pool->head = 0;
    for(u32 n, i = 0; i < (1 << pool->cap); i = n)
        n = *(u32*)(pool->data + i) = i + elem_sz;
    pool_alloc(pool);
}

void pool_free(pool_t *pool, void *ptr) {
    *(u32*)ptr = pool->head;
    pool->head = (u8*)ptr - pool->data;
    memset(ptr, 0, pool->elem_sz);
}

typedef union buf_t {
    struct {
        u8 *data;
        u32 cnt;
        u16 alignsub1;
        u16 cap;
    };
    str_t str;
} buf_t;

bool buf_init(buf_t *buf, u32 capacity, u32 alignment) {
    if (alignment & (alignment - 1)) return false;
    union { float f; i32 i; } tmp = { .f = (float)(capacity - 1) };
    buf->cap = (tmp.i >> 23) - 126;
    buf->cnt = 0;
    buf->alignsub1 = alignment - 1;
    buf->data = (u8*)malloc(capacity);
    return true;
}

u32 buf_save(buf_t *buf) { return buf->cnt; }
void buf_restore(buf_t *buf, u32 savepoint) { buf->cnt = savepoint; }
void *buf_alloc(buf_t *buf, u32 bytes) {
    bytes = (bytes + buf->alignsub1) & ~buf->alignsub1;
    if(buf->cnt + bytes > (1 << buf->cap))
        buf->data = realloc(buf->data, 1 << buf->cap++);
    u8 *ret = buf->data + buf->cnt;
    buf->cnt += bytes;
    return ret;
}
void *buf_peek(buf_t *buf, u32 bytes) { return buf->data + buf->cnt - ((bytes + buf->alignsub1) & ~buf->alignsub1); }
void *buf_at(buf_t *buf, u32 index) { return buf->data + index; }


typedef struct set_t {
    bool (*eq)(void *user_data, id_t id1, id_t id2);
    u32 (*hash)(void *user_data, id_t id1);
    void *user_data;
    u64 *table;
    u32 cap;
    u32 cnt;
} set_t;

void set_init(set_t *map, void *user_data, u32 (*hash)(void*, id_t), bool (*eq)(void*, id_t, id_t)) {
    *map = (set_t) {
        .cap = 32,
        .table = calloc(sizeof(u64), 32),
        .user_data = user_data,
        .hash = hash,
        .eq = eq
    };
}

void set_add(set_t *map, id_t id) {
    u32 hash = map->hash(map->user_data, id);
    i32 slot = hash % map->cap;
    while(map->table[slot]) slot = (slot + 1) % map->cap;
    map->table[slot] = (u64)hash | ((u64)id << 32);
}

id_t set_has(set_t *map, id_t key) {
    u32 hash = map->hash(map->user_data, key);
    i32 slot = hash % map->cap;
    for(; map->table[slot]; slot = (slot + 1) % map->cap) {
        // assert hash matches
        u64 entry = map->table[slot];
        if((entry & 0xFFFFFFFF) != hash) continue;
        // assert value matches
        if(!map->eq(map->user_data, key, entry >> 32)) continue;
        return entry >> 32;
    }
    return 0;
}

typedef struct type_map_t {
    set_t type_set;
    pool_t types;
    set_t str_set;
    buf_t strings;
    buf_t defaults;
} type_map_t;

u32 hash_combine(u32 a, u32 b) {
    u32 ret = (a >> 5) | (a << (32 - 5));
    return (ret * 0x1000193) ^ b;
}

bool str_eq(buf_t *buf, id_t str1, id_t str2) {
    if(str1 == str2) return true;
    u8 *data1 = buf->data + str1;
    u8 *data2 = buf->data + str2;
    while(*data1 && (*data1 == *data2)) data1++, data2++;
    return !*data2; // when loop exists data1 has reached null terminator. data2 must be there too
}

u32 str_hash(buf_t *buf, id_t str) {
    u32 hash = 0x811C9DC5;
    u8 *data = buf->data + str;
    for(i32 i = 0; data[i]; i++) {
        hash ^= data[i];
        hash *= 0x1000193;
    }
    return hash;
}

u32 types_hash(type_map_t *types, tid_t tid) {
    type_t *t = (type_t*)(types->types.data + tid);
    u32 *ptr = (u32*)t;
    switch (t->_.kind) {
        case TYPE_UNKNOWN:
        case TYPE_SIGNED:
        case TYPE_UNSIGNED:
        case TYPE_FLOATING:
        case TYPE_LAZY:
        case TYPE_PTR:
        case TYPE_ARRAY:
        case TYPE_DYNARR:
            return hash_combine(hash_combine(ptr[0], ptr[1]), ptr[2]);
        case TYPE_TUPLE: {
            u32 hash = hash_combine(ptr[0], ptr[1]);
            type_field_t *field;
            for(tid_t fid = t->tuple.field; fid; fid = field->next_field) {
                field = (type_field_t*)(types->types.data + fid);
                hash = hash_combine(hash_combine(hash, field->offset), field->type);
            }
            return hash;
        }
        case TYPE_STRUCT: {
            u32 hash = hash_combine(ptr[0], ptr[1]);
            type_member_t *member;
            for(tid_t mid = t->struc.member; mid; mid = t->struc.member) {
                member = (type_member_t*)(types->types.data + mid);
                hash = hash_combine(hash_combine(hash, member->name), member->next_member);
                // should name be based on the string value?
            }
            return hash;
        }
        default: return 0;
    }
}

bool types_eq(type_map_t *types, tid_t id1, tid_t id2) {
    if(id1 == id2) return true;
    type_t *t1 = (type_t*)(types->types.data + id1);
    type_t *t2 = (type_t*)(types->types.data + id2);
    if(t1->_.kind != t2->_.kind || t1->_.flags != t2->_.flags) return false;
    switch (t1->_.kind) {
        case TYPE_UNKNOWN: return true;
        //case TYPE_LAZY: return t1->lazy.name == t2->lazy.name;
        case TYPE_SIGNED:
        case TYPE_UNSIGNED:
        case TYPE_FLOATING:
        case TYPE_PTR:
        case TYPE_ARRAY:
        case TYPE_DYNARR: return t1->prim.parent == t2->prim.parent && t1->prim.size == t2->prim.size;
        case TYPE_STRUCT: {
            tid_t mid1 = t1->struc.member, mid2 = t2->struc.member;
            while(mid1 && mid2) {
                type_member_t *m1 = (type_member_t*)(types->types.data + mid1);
                type_member_t *m2 = (type_member_t*)(types->types.data + mid2);
                if(str_eq(&types->strings, m1->name, m2->name)) return false;
                if(m1->def_val != m2->def_val) {
                    u8 *def1 = types->defaults.data + m1->def_val;
                    u8 *def2 = types->defaults.data + m2->def_val;
                    if(*(u32*)def1 != *(u32*)def2) return false; // length of default values is different (maybe ignore?)
                    if(memcmp(def1 + sizeof(u32), def2 + sizeof(u32), *(u32*)def1)) return false; // value of defaults is different
                }
                mid1 = m1->next_member, mid2 = m2->next_member;
            }
            if(mid1 || mid2) return false;
            t1 = (type_t*)(types->types.data + t1->struc.tuple);
            t2 = (type_t*)(types->types.data + t2->struc.tuple);
            if(t1 == t2) return true;
        }
        case TYPE_TUPLE: {
            if(t1->tuple.size != t2->tuple.size) return false;
            tid_t fid1 = t1->tuple.field, fid2 = t2->tuple.field;
            while(fid1 && fid2) {
                type_field_t *f1 = (type_field_t*)(types->types.data + fid1);
                type_field_t *f2 = (type_field_t*)(types->types.data + fid2);
                if(f1->offset != f2->offset || f1->type != f2->type) return false;
                fid1 = f1->next_field, fid2 = f2->next_field;
            }
            return fid1 == 0 && fid2 == 0;
        }
    }
    return true;
}

void types_init(type_map_t *types) {
    set_init(&types->type_set, types, (u32(*)(void*,tid_t))types_hash, (bool(*)(void*,tid_t,tid_t))types_eq);
    set_init(&types->str_set, &types->strings, (u32(*)(void*,tid_t))str_hash, (bool(*)(void*,tid_t,tid_t))str_eq);
    pool_init(&types->types, 256, sizeof(type_t));
    buf_init(&types->strings, 256, 1);
    buf_init(&types->defaults, 256, sizeof(u32));

    // change the count so nothing gets an id of 0. 0 is reserved as the null id
    pool_alloc(&types->types);
    types->strings.cnt++;
    types->defaults.cnt += sizeof(u32);
}

tid_t type_commit(type_map_t *types, type_t *type) {
    tid_t new_tid = (u8*)type - types->types.data;
    tid_t stored_tid = set_has(&types->type_set, new_tid);
    if(!stored_tid) {
        set_add(&types->type_set, new_tid);
        return new_tid;
    }
    // free the type
    type_t *t = (type_t*)type;
    switch (t->_.kind) {
        case TYPE_UNKNOWN:
        case TYPE_SIGNED:
        case TYPE_UNSIGNED:
        case TYPE_FLOATING:
        case TYPE_LAZY:
        case TYPE_PTR:
        case TYPE_ARRAY:
        case TYPE_DYNARR: pool_free(&types->types, t); break;
        case TYPE_STRUCT: {
            tid_t mid = t->struc.member;
            while(mid) {
                type_member_t *m = (type_member_t*)(types->types.data + mid);
                mid = m->next_member;
                pool_free(&types->types, m);
            }
            t->struc.tuple = type_commit(types, (type_t*)(types->types.data + t->struc.tuple));
        } break;
        case TYPE_TUPLE: {
            tid_t fid = t->tuple.field;
            while(fid) {
                type_field_t *m = (type_field_t*)(types->types.data + fid);
                fid = m->next_field;
                pool_free(&types->types, m);
            }
        } break;
    }
    return stored_tid;
}

u32 type_sizeof(type_map_t *types, tid_t tid) {
    type_t *t = (type_t*)(types->types.data + tid);
    switch (t->_.kind) {
        case TYPE_STRUCT: t = (type_t*)(types->types.data + t->struc.tuple);
        case TYPE_UNKNOWN:
        case TYPE_SIGNED:
        case TYPE_UNSIGNED:
        case TYPE_FLOATING:
        case TYPE_PTR:
        case TYPE_ARRAY:
        case TYPE_DYNARR:
        case TYPE_TUPLE: return t->prim.size; break;
    }
    return 0;
}

tid_t type_make(type_map_t *types, u16 kind, u16 flags, u32 bits, tid_t parent) {
    type_t *t = (type_t*)pool_alloc(&types->types);
    t->prim = (type_prim_t) { ._.kind = kind, .size = bits, .parent = parent };
    return type_commit(types, &t->_);
}

tid_t type_uint(type_map_t *types, u32 bits) { return type_make(types, TYPE_UNSIGNED, 0, bits, 0); }
tid_t type_int(type_map_t *types, u32 bits) { return type_make(types, TYPE_SIGNED, 0, bits, 0); }
tid_t type_ptr_of(type_map_t *types, tid_t tid) { return type_make(types, TYPE_PTR, 0, sizeof(void*) * 8, tid); }
tid_t type_arr_of(type_map_t *types, tid_t tid, i32 count) { return type_make(types, TYPE_ARRAY, 0, type_sizeof(types, tid) * count, tid); }

type_tuple_t *type_tuple_begin(type_map_t *types) {
    type_tuple_t *tuple = (type_tuple_t*)pool_alloc(&types->types);
    tuple->_.kind = TYPE_TUPLE;
    return tuple;
}

bool type_tuple_add(type_map_t *map, type_tuple_t *tuple, u32 offset, tid_t type) {
    tid_t *head = &tuple->field;
    type_field_t *next, *t = (type_field_t*)pool_alloc(&map->types);
    // enter the new field in a well defined order
    for(; *head; head = &next->next_field) {
        next = (type_field_t*)(map->types.data + *head);
        if(next->offset < offset) continue; // order in ascending offset
        if(next->offset > offset) break;
        if(next->type < type) continue; // secondary order in ascending tid (makes unions of same types equivelent)
        if(next->type > type) break;
        return false; // entry exists
    }
    *t = (type_field_t) {
        .next_field = *head,
        .offset = offset,
        .type = type
    };
    *head = (u8*)t - map->types.data;
    return true;
}

type_struct_t *type_struct_begin(type_map_t *types) {
    type_struct_t *struc = (type_struct_t*)pool_alloc(&types->types);
    struc->_.kind = TYPE_STRUCT;
    struc->tuple = (u8*)type_tuple_begin(types) - types->types.data;
    return struc;
}

bool type_struct_add(type_map_t *map, type_struct_t *struc, u32 offset, str_t name, tid_t type, void *value) {
    type_tuple_t *tuple = (type_tuple_t*)(map->types.data + struc->tuple);
    type_member_t *member;
    type_field_t *field;

    // get a name_id
    u32 save = buf_save(&map->strings);
    u8 *string = buf_alloc(&map->strings, name.len + 1);
    memcpy(string, name.ptr, name.len);
    string[name.len] = 0;
    id_t name_id = string - map->strings.data;
    id_t stored_id = set_has(&map->str_set, name_id);
    if(stored_id) {
        buf_restore(&map->strings, save);
        name_id = stored_id;
    }

    // check if the new field/member would be valid
    u32 sz = type_sizeof(map, type);
    for(tid_t mid = struc->member, fid = tuple->field; mid; mid = member->next_member, fid = field->next_field) {
        member = (type_member_t*)(map->types.data + mid);
        field = (type_field_t*)(map->types.data + fid);
        // cannot have two members with the same name
        if(member->name == name_id) return false;
        if(!value || !member->def_val) continue;
        // if a default value was provided, and there's a default value for this member, they must not overlap
        u32 field_sz = type_sizeof(map, fid);
        u32 idx[4] = { offset, field->offset, sz, field_sz };
        idx[2] += idx[0];
        idx[3] += idx[1];
        if((idx[0] > idx[1] ? idx[0] : idx[1]) > (idx[2] < idx[3] ? idx[2] : idx[3])) return false;
    }

    // enter the new field in a well defined order
    tid_t *mid = &struc->member;
    tid_t *fid = &tuple->field;
    for(; *fid; fid = &field->next_field, mid = &member->next_member) {
        field = (type_field_t*)(map->types.data + *fid);
        member = (type_member_t*)(map->types.data + *mid);
        // order by offset / tid / name / value
        if(field->offset < offset) continue; // order in ascending offset
        if(field->offset > offset) break;
        if(field->type < type) continue; // secondary order in ascending tid (makes unions of same types equivelent)
        if(field->type > type) break;
        return false;
    }
    type_field_t *new_field = (type_field_t*)pool_alloc(&map->types);
    type_member_t *new_member = (type_member_t*)pool_alloc(&map->types);
    *new_field = (type_field_t) { .next_field = *fid, .offset = offset, .type = type };
    *new_member = (type_member_t) { .next_member = *mid, .name = name_id, .def_val = 0 }; // TODO: implement default value
    *fid = (u8*)new_field - map->types.data;
    *mid = (u8*)new_member - map->types.data;
    return true;
}

str_t str_ofs(str_t s, i32 n) { return (str_t) { .ptr = s.ptr + n, .len = s.len - n }; }

bool parse_int(str_t str, i32 *out) {
    if(str.len == 0) return false;
    i32 n = 0;
    for(i32 i = 0; i < str.len; i++) {
        char c = str.ptr[i];
        if(c < '0' || c > '9') return false;
        n = n * 10 + c - '0';
    }
    *out = n;
    return true;
}

void type_str(type_map_t *types, tid_t tid, str_t *buffer, bool expand) {
    type_t *type = (type_t*)(types->types.data + tid);
    type_struct_t *struc = 0;
    switch(type->_.kind) {
        case TYPE_UNKNOWN: *buffer->ptr = '?'; buffer->len = 1; return;
        case TYPE_SIGNED:
        case TYPE_UNSIGNED:
        case TYPE_FLOATING: {
            buffer->len = snprintf(buffer->ptr, buffer->len, "%c%d", " iuf"[type->_.kind], type->prim.size);
        } break;
        case TYPE_PTR:
        case TYPE_ARRAY:
        case TYPE_DYNARR: {
            char *fmts[] = { "^", "[%d]", "[]"};
            i32 n = snprintf(buffer->ptr, buffer->len, fmts[type->_.kind - TYPE_PTR], type->arr.size);
            str_t str = str_ofs(*buffer, n);
            type_str(types, type->arr.parent, &str, expand);
            buffer->len = n + str.len;
        } break;
        case TYPE_STRUCT: struc = &type->struc; type = (type_t*)(types->types.data + type->struc.tuple);
        case TYPE_TUPLE: {
            *buffer->ptr = '(';
            i32 ofs = 1;
            type_field_t *field;
            tid_t mid = struc ? struc->member : 0;
            for(tid_t fid = type->tuple.field; fid; fid = field->next_field) {
                field = (type_field_t*)(types->types.data + type->struc.tuple);
                if(struc) {
                    type_member_t *member = (type_member_t*)(types->types.data + mid);
                    i32 n = snprintf(buffer->ptr + ofs, buffer->len - ofs, "%s ", types->strings.data + member->name);
                    ofs += n;
                    mid = member->next_member;
                }
                if(expand) {
                    i32 n = snprintf(buffer->ptr + ofs, buffer->len - ofs, "%X:", field->offset);
                    ofs += n;
                    str_t str = str_ofs(*buffer, ofs);
                    type_str(types, field->type, &str, expand);
                    ofs += str.len;
                    buffer->ptr[ofs++] = ',';
                } else {
                    i32 n = snprintf(buffer->ptr + ofs, buffer->len - ofs, "%X:%X,", field->offset, field->type);
                    ofs += n;
                    buffer->ptr[ofs++] = ',';
                }
            }
        } break;
    }
}

// SYNTAX

// Literals:
// "..."
// 1230
// (<literal>, <literal>)
// (x = <literal>, y = <literal>)

// var ::= <id> | <var> '.' <id>
// call := <var> <struct-literal>
// atom ::= <literal> | <var> | <call>
// decl ::= <id> <var> | <id> ':=' <atom> | <id> <var> '=' <atom>

// test [0]u32

// tid_t parse_type(token_t *token) {
//     token_t tok = *token;
//     token_next(&tok);
//     if(tok.type == TOKEN_PTR) {
//         tid_t t = parse_type(&tok);
//         if(!t) return 0;
//         type_ptr_t *ptr = pool_alloc(&env.types);
//         *ptr = (type_ptr_t) {
//             ._.kind = TYPE_PTR,
//             .parent = t,
//             .size = 64
//         };
//         str_t scratch = { .ptr = env.scratch, .len = sizeof(env.scratch) };
//         type_str((u8*)ptr - types->types.data, &scratch, false);
//         //map_get(&env.type_map, scratch, )
//         return *token = tok, t;
//     }
//     else if(tok.type == TOKEN_LSB) {
//         token_next(&tok);
//         if(tok.type == TOKEN_RSB) {
//         }
//         tid_t t = parse_type(env, &tok);
//         if(!t) return 0;
//         return *token = tok, t;
//     }
//     tid_t t = parse_type_id(env, tok);
//     if(t) return *token = tok, t;
//     if(tok.type == TOKEN_LP) {
//         u32 savepoint = buf_save(&env->defaults);
//         token_next(&tok);
//         if(tok.type == TOKEN_ID) {
//             t = parse_type_id(env, tok);
//             if(t) {
//                 buf_alloc(&env->defaults, 0);
//             }
//         }
//     }
// }

typedef u32 aid_t;

enum AST_TYPE {
    AST_NONE = 0,
    // PHASE 1
    AST_OP,
    AST_LIT,
    AST_ADDR,
    AST_DEREF,
    AST_REF,
    AST_CALL,
    AST_CHAIN,
    AST_BODY,
    AST_PAREN,
    AST_ARR,
    AST_DECL,
    // PHASE 2
    AST_VAR,
    AST_MEMBER,
    AST_SET_TYPE,
    AST_SET_STRUCT,
    AST_CHAIN_FIRST,
    AST_CHAIN_LAST,
    AST_TYPE_PTR,
    AST_TYPE_ARR,
    AST_TYPE_TUPLE,
    AST_TYPE_STRUCT,
    AST_TYPE_FIELD,
    AST_TYPE_MEMBER,
    AST_ENTRY,
    AST_ENTRY_STRUCT
};

typedef struct ast_header_t { u16 ast_type, flags; } ast_header_t;

// lazy evaluation of types is necessary for generics and comptime
// typedef struct ast_type_var_t { ast_header_t _; aid_t type; id_t name; aid_t val_or_def; } ast_type_var_t;
// typedef struct ast_type_misc_t { ast_header_t _; aid_t type; u32 cnt; } ast_type_ptr_t, ast_type_arr_t;
// typedef struct ast_type_tuple_t  { ast_header_t _; tid_t type; aid_t field; u32 _padding; } ast_type_tuple_t;
// typedef struct ast_type_struct_t { ast_header_t _; tid_t type; aid_t tuple; aid_t member; } ast_type_struct_t;
// typedef struct ast_type_field_t  { ast_header_t _; aid_t next; aid_t type; i32 offset; } ast_type_field_t;
// typedef struct ast_type_member_t { ast_header_t _; aid_t next; aid_t name; aid_t value; } ast_type_member_t;

// typedef struct ast_func_t { ast_header_t _; tid_t type; aid_t ; } ast_chain_t;

typedef struct ast_assign_t { ast_header_t _; tid_t type; aid_t target; aid_t value; } ast_assign_t;
// typedef struct ast_chain_t { ast_header_t _; tid_t type; aid_t link_head; aid_t link_tail; } ast_chain_t;
// typedef struct ast_link_t { aid_t links[3], next; } ast_link_t;

typedef struct ast_var_t { ast_header_t _; tid_t type; id_t name; aid_t val_or_def; } ast_var_t;

typedef struct ast_ref_t { ast_header_t _; tid_t type; id_t name; u32 _padding; } ast_ref_t;
typedef struct ast_lit_t { ast_header_t _; tid_t type; void *data; } ast_lit_t;
typedef struct ast_member_t { ast_header_t _; tid_t type; aid_t src; id_t member; } ast_member_t;
typedef struct ast_call_t { ast_header_t _; tid_t type; aid_t src; aid_t arg; } ast_call_t;
typedef struct ast_chain_t { ast_header_t _; tid_t type; aid_t lhs; aid_t rhs; } ast_chain_t;
typedef struct ast_op_t { ast_header_t _; tid_t type; aid_t lhs; aid_t rhs; } ast_op_t;
typedef struct ast_group_t { ast_header_t _; tid_t type; aid_t in; u32 _padding; } ast_group_t;
typedef struct ast_decl_t { ast_header_t _; aid_t type; aid_t name, value; } ast_decl_t;

// used for both literals, types, arrays, etc.
// typedef struct ast_set_t { ast_header_t _; tid_t type; aid_t first; u32 _padding; } ast_set_t;
// typedef struct ast_entry_t { ast_header_t _; aid_t values[2]; aid_t next; } ast_entry_t;
// typedef struct ast_entry_struct_t { ast_header_t _; id_t name; aid_t value; aid_t next; } ast_entry_struct_t;

typedef union ast_t {
    ast_header_t _;
    ast_ref_t ref;
    ast_call_t call;
    ast_chain_t chain;
    ast_op_t op;
    ast_lit_t lit;
    // paren / array / body
    ast_group_t group;
    ast_decl_t decl;
} ast_t;

typedef struct env_t {
    type_map_t types;
    buf_t ast_stack;
    pool_t ast;
    set_t str_set;
    buf_t strings;
    u32 group_type;
} env_t;

static env_t env;

void env_init(env_t *env) {
    *env = (env_t) { 0 };
    buf_init(&env->ast_stack, 256, sizeof(u32));
    buf_init(&env->strings, 256, 1);
    set_init(&env->str_set, &env->strings, (u32(*)(void*,id_t))str_hash, (bool(*)(void*,id_t,id_t))str_eq);
    pool_init(&env->ast, 512, sizeof(ast_t));
    types_init(&env->types);
}

u32 env_group(env_t *env, u32 type) {
    u32 ret = env->group_type;
    env->group_type = type;
    return ret;
}



void env_scope_push(env_t *env, str_t str) {
    // if(str.len + env->scope.len + 2 > env->scope._) {
    //     str._ *= 2;
    //     str.ptr = realloc(str.ptr, str._);
    // }
    // char *scope = env->scope.ptr + env->scope.len;
    // *scope++ = '/';
    // memcpy(scope, str.ptr, str.len);
    // scope[str.len] = 0;
}

void env_scope_pop(env_t *env) {
    // if(env->scope.ptr[0] == '/' && env->scope.len > 0)
    //     while(env->scope.ptr[env->scope.len--] != '/');
}

void type_print(env_t *env, tid_t type) {
    printf("?");
}

#define AID_OF(x) ((u8*)x - env->ast.data)
#define AST_AT(x) ((void*)((x) + env->ast.data))

void ast_print(env_t *env, aid_t ast, i32 indent) {
    static char *SPACES = "                                                                ";
    ast_t *a = AST_AT(ast);
    printf("%.*s", indent, SPACES);
    switch(a->_.ast_type) {
        case AST_NONE: printf("(NA ?)\n"); break;
        case AST_REF: printf("(REF "); type_print(env, a->ref.type); printf(" %s)\n", env->strings.data + a->ref.name); break;
        case AST_LIT: {
            printf("(LIT ");
            type_print(env, a->lit.type);
            printf(" ");
            u8 *data = (u8*)a->lit.data;
            u32 sz = type_sizeof(&env->types, a->lit.type) / 8;
            for(i32 i = 0; i < sz; i++)
                printf("%c%02X", i ? ' ' : '{', data[i]);
            printf("})\n");
        } break;
        case AST_BODY:
        case AST_PAREN:
        case AST_ARR: {
            char *labels[] = { "BODY", "PAREN", "ARR" };
            printf("(%s ", labels[a->_.ast_type - AST_BODY]); type_print(env, a->call.type); printf("\n");
            ast_print(env, a->group.in, indent + 2);
            printf("%.*s)\n", indent, SPACES);
        } break;
        case AST_DECL: {
            printf("(DECL\n");
            ast_print(env, a->decl.type, indent + 2);
            ast_print(env, a->decl.name, indent + 2);
            ast_print(env, a->decl.value, indent + 2);
            printf("%.*s)\n", indent, SPACES);
        } break;
        case AST_CHAIN: {
            void ast_print_chain(env_t *env, ast_chain_t *chain, i32 indent);
            printf("(CHAIN "); type_print(env, a->chain.type); printf("\n");
            ast_print_chain(env, &a->chain, indent + 2);
            printf("%.*s)\n", indent, SPACES);
        } break;
        case AST_CALL: {
            printf("(CALL "); type_print(env, a->call.type); printf("\n");
            ast_print(env, a->call.src, indent + 2);
            ast_print(env, a->call.arg, indent + 2);
            printf("%.*s)\n", indent, SPACES);
        } break;
        case AST_OP: {
            printf("(OP \"%s\" ", TOKEN_STRS[a->_.flags]); type_print(env, a->op.type); printf("\n");
            ast_print(env, a->op.lhs, indent + 2);
            ast_print(env, a->op.rhs, indent + 2);
            printf("%.*s)\n", indent, SPACES);
        } break;
        default: printf("Huh %d\n", a->_.ast_type);
    }
}

void ast_print_chain(env_t *env, ast_chain_t *chain, i32 indent) {
    ast_t *lhs = AST_AT(chain->lhs);
    if(lhs->_.ast_type == AST_CHAIN) ast_print_chain(env, &lhs->chain, indent);
    else ast_print(env, chain->lhs, indent);
    ast_print(env, chain->rhs, indent);
}

aid_t parse_expr(env_t *env, token_t *token);

// parse expressions which cannot be chained
// Ex: variable definitions / references, literals, struct literals, types

id_t tok_to_id(env_t *env, token_t tok) {
    i32 save = buf_save(&env->strings);
    u8 *buf = buf_alloc(&env->strings, tok.len + 1);
    memcpy(buf, tok.ptr, tok.len);
    buf[tok.len] = 0;
    id_t new_id = buf - env->strings.data;
    id_t old_id = set_has(&env->str_set, new_id);
    if(old_id) {
        buf_restore(&env->strings, save);
        return old_id;
    }
    set_add(&env->str_set, new_id);
    return new_id;
}

// append a bunch of stuff to a chain
aid_t ast_ref(env_t *env, token_t tok) {
    ast_t *ret = pool_alloc(&env->ast);
    ret->ref = (ast_ref_t) {
        ._ = { AST_REF },
        .name = tok_to_id(env, tok)
    };
    return (u8*)ret - env->ast.data;
}

void ast_free(env_t *env, ast_t *ast) {

}

aid_t parse_phase1(env_t *env, token_t *token, i32 min_prec) {
    token_t tok = token_next(*token);
    while(tok.type == TOKEN_COMNT) tok = token_next(tok);
    printf("TYPE: %d\n", tok.type);
    aid_t ret = 0;
    switch(tok.type) {
        case TOKEN_PTR: {
            token_t ptr = token_next(tok);
            if(ptr.line != tok.line || tok.index + 1 != ptr.index) break;
            ast_t *ast = pool_alloc(&env->ast);
            ast->op = (ast_op_t) {
                ._ = { AST_OP, TOKEN_PTR },
                .rhs = parse_phase1(env, &tok, min_prec)
            };
            ret = AID_OF(ast);
        } break;
        case TOKEN_ID: {
            ast_t *ref = pool_alloc(&env->ast);
            ref->ref = (ast_ref_t) {
                ._ = { AST_REF, 0 },
                .name = tok_to_id(env, tok)
            };
            ret = AID_OF(ref);
        } break;
        case TOKEN_INT: {
            ast_t *lit = pool_alloc(&env->ast);
            u32 *n = malloc(sizeof(u32));
            sscanf(tok.ptr, "%d", n);
            lit->lit = (ast_lit_t) {
                ._ = { AST_LIT, 0 },
                .data = n,
                .type = type_int(&env->types, 32)
            };
            ret = AID_OF(lit);
        } break;
        case TOKEN_TEXT: {
            ast_t *lit = pool_alloc(&env->ast);
            tid_t str_type = type_arr_of(&env->types, type_uint(&env->types, 8), tok.len - 1);
            u8 *str = malloc(tok.len - 1);
            memcpy(str, tok.ptr + 1, tok.len - 2);
            str[tok.len - 1] = 0;
            lit->lit = (ast_lit_t) {
                ._ = { AST_LIT, 0 },
                .data = str,
                .type = str_type
            };
            ret = AID_OF(lit);
        } break;
        case TOKEN_LCB:
        case TOKEN_LSB:
        case TOKEN_LP: {
            static i32 ast_types[3] = { AST_BODY, AST_ARR, AST_PAREN };
            i32 tok_closing_idx = tok.type - TOKEN_LCB;
            i32 tok_closing = tok_closing_idx + TOKEN_RCB;
            token_t end = token_next(tok);
            aid_t in = 0;
            if(end.type != tok_closing) {
                in = parse_phase1(env, &tok, 0);
                if(!in) return 0;
                end = token_next(tok);
                if(end.type != tok_closing) return 0;
            }
            ast_t *new = pool_alloc(&env->ast);
            new->group = (ast_group_t) {
                ._ = { ast_types[tok_closing_idx] },
                .in = in
            };
            ret = AID_OF(new);
            tok = end;
        } break;
        default: return 0;
    }
    while(ret) {
        token_t optok = token_next(tok);
        i32 op = optok.type;
        if(op == TOKEN_END) break;
        if(op == TOKEN_PTR &&
            tok.line == optok.line &&
            tok.index + tok.len == optok.index &&
            ((ast_t*)AST_AT(ret))->_.ast_type != AST_ARR) {
            ast_t *new = pool_alloc(&env->ast);
            new->_.ast_type = AST_OP;
            new->_.flags = TOKEN_PTR;
            new->chain.lhs = ret;
            tok = optok;
            ret = AID_OF(new);
            printf("RET3 %d\n", ret);
            continue;
        }
        if(op >= TOKEN_RCB && op <= TOKEN_RP) break;
        i32 prec = op_precidence[op];
        i32 ast_type = AST_OP, flags = 0, next_prec = prec;
        if(prec > 0) {
            if(prec <= min_prec) break;
            tok = optok;
            flags = op;

            printf("op %s\n", TOKEN_STRS[op]);
        }
        else if(optok.line == tok.line && min_prec < op_precidence[TOKEN_DOT]) {
            next_prec = op_precidence[TOKEN_DOT];
            ast_type = AST_CALL;
        } else if(optok.line != tok.line && min_prec < 1) {
            next_prec = 1;
            ast_type = AST_CHAIN;
        } else break;


        aid_t rhs = parse_phase1(env, &tok, next_prec);
        printf("RHS %d\n", rhs);
        ast_print(env, rhs, 2);

        ast_t *lhs = AST_AT(ret);
        if(lhs->_.ast_type == AST_OP && lhs->op._.flags == TOKEN_COLON
        && (op == TOKEN_COLON || op == TOKEN_SET)) {
            ast_t *decl = pool_alloc(&env->ast);
            lhs = AST_AT(ret);
            decl->decl = (ast_decl_t) {
                ._ = { AST_DECL, op == TOKEN_COLON },
                .type = lhs->op.rhs,
                .name = lhs->op.lhs,
                .value = rhs
            };
            ret = AID_OF(decl);
        } else {
            ast_t *new = pool_alloc(&env->ast);
            new->chain.lhs = ret;
            new->chain.rhs = rhs;
            new->_.ast_type = ast_type;
            new->_.flags = flags;
            ret = AID_OF(new);
            // printf("OP:\n");
            // ast_print(env, ret, 2);
            // printf("\n");

        }
    }
    *token = tok;
    printf("RETURN %d\n", ret);
    ast_print(env, ret, 2);
    return ret;
}

aid_t parse_phase2(env_t *env, aid_t id) {
    ast_t *ast = AST_AT(id);
    switch(ast->_.ast_type) {
        case AST_BODY:
        case AST_ARR:
        case AST_PAREN:
            ast->group.in = parse_phase2(env, ast->group.in); break;
        case AST_REF: break;
        case AST_OP: break;
        case AST_LIT: break;
        default: printf("can't processes %d\n", ast->_.ast_type); break;

    }

    return 0;
}
*/

#define SWAP(type, a, b) { type tmp = a; a = b; b = tmp; }

#define KEEP(data) data
#define KEEP_ARG(data) data,
#define DEL(data)
#define DEL_ARG(data)

// SWAP(key_t, keys[0], keys[count / 2]); \
// USAGE(SWAP(data_t, data[0], data[count / 2]);)

// Binary Radix Sort (quicksort style)
#define RAW_MAKE_BRSORT(name, key_t, data_t, USAGE) \
void name(key_t *keys, key_t mask, USAGE##_ARG(data_t *data) i32 count) { \
    if(count < 2 || !mask) return; \
    i32 i = 0, j = count - 1; \
    while(1) { \
        while (!(keys[i] & mask) && i <= j) i++; \
        while ((keys[j] & mask) && i <= j) j--; \
        if (i >= j) break; \
        SWAP(key_t, keys[i], keys[j]); \
        USAGE(SWAP(data_t, data[i], data[j]);) \
    } \
    name(keys, mask >> 1, USAGE##_ARG(data) i); \
    name(keys + i, mask >> 1, USAGE##_ARG(data + i) count - i); \
}
#define MAKE_BRSORT_SWITCH(name, k, v, u, ...) RAW_MAKE_BRSORT(name, k, v, u)
#define MAKE_BRSORT(name, ...) KEEP(MAKE_BRSORT_SWITCH(name, __VA_ARGS__, KEEP, DEL, 0))


#define MAX_LEN (1024 * 1024)
static u64 pairs[MAX_LEN];
static i32 index[MAX_LEN];
static i32 ranks[MAX_LEN];

MAKE_BRSORT(brsort_u64_i32, u64, i32)
MAKE_BRSORT(brsort_u64, u64)

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#define LZCNT(x) __lzcnt(x)
#else
#define LZCNT(x) __builtin_clz(x)
#endif

i32 BWT(u8 *str, u8 *out, i32 len) {
    i32 real_bits = 32 - LZCNT(len - 1), bits = 8;
    //i32 real_bits = 32, bits = 32;
    for(i32 i = 0; i < len; i++) ranks[i] = str[i];
    for(i32 k = 1; k < len; k *= 2) {
        for(i32 i = 0; i < len; i++) {
            pairs[i] = ((u64)ranks[i] << bits) | ((u64)ranks[(i + k) % len]);
            index[i] = i;
        }
        brsort_u64_i32(pairs, (u64)1 << (2*bits - 1), index, len);
        i32 rank = 0;
        ranks[index[0]] = rank;
        for(i32 i = 1; i < len; i++) {
            rank += (pairs[i] != pairs[i - 1]);
            ranks[index[i]] = rank;
        }
        if(rank == len - 1) break;
        bits = real_bits; // first pass must be 8 since it directly uses the byte values
    }
    // printf("p1 done\n");
    // i32 ret = 0;
    // i32 k = 0;
    for(i32 n = 0; n < len; n++) {
        i32 k = 0;
        i32 i = index[n];
        i32 j = index[(n + 1) % len];
        while(str[(i + k) % len] == str[(j + k) % len]) k++;

        //bool overlaps = (i > j && i < j + k) || (j > i && j < i + k);
        while((i > j && i < j + k) || (j > i && j < i + k)) k--;
        printf("%02d | %02d | %s: [%s]\n", n, k, 1 ? "Y" : "N", str + index[n]);
    }

    // 1. Collect and score candidates
    // 2. Sort candidates by score
    // 3. Greedily select candidates
    // - New candidates must be re-scored if they overlap with existing candidates, subtracting the # of occurances

    return 0;
}

void MTF(u8 *in, u8 *out, i32 len) {
    u8 table[256];
    for (int i = 0; i < 256; i++) table[i] = (u8)i;
    for (int i = 0; i < len; i++) {
        u8 sym = in[i];
        i32 pos = 0;
        while (table[pos] != sym) pos++;
        out[i] = (u8)pos;
        for(; pos > 0; pos--) table[pos] = table[pos - 1];
        table[0] = sym;
    }
}


void recur(u64 *table, u32 *bits, i32 idx, i32 lvl) {
    if(idx < 256) {
        bits[idx] = lvl;
        printf("bits %d, %02X\n", lvl, idx);
        return;
    }
    u64 node = table[idx - 256];
    u32 l = (u32)(node & 0xFFFF), r = (u32)(node >> 32);
    recur(table, bits, l, lvl + 1);
    recur(table, bits, r, lvl + 1);
}
void HUFFMAN(u8 *in, u8 *out, i32 len) {
    u32 freq[256] = {0};
    u32 bits[256] = {0};
    u64 table[256] = {0};
    for(i32 i = 0; i < len; i++) freq[in[i]]++;
    for(i32 i = 0; i < 256; i++) table[i] = ((u64)freq[i] << 32) | i;
    //qsort_u64(table, (u64)0x8000000000000000, 256);
    i32 init = 0, lvl = 0;
    while(table[init] <= 0xFFFF) init++;
    for(i32 i = init; i < 256; i++) {
        u64 node = table[i];
        u32 c = (u32)(node & 0xFFFF), f = (u32)(node >> 32);
        printf("node: %02X, freq:%d\n", c, f);
    }
    for(i32 i = init; i < 255; i++) {
        u64 a = table[i], b = table[i + 1];
        table[i] = (a & 0xFFFF) | ((b & 0xFFFF) << 32);
        u64 new = (((a >> 32) + (b >> 32)) << 32) | (256 + i);
        table[i + 1] = new;
        for(i32 j = i + 1; table[j] > table[j + 1] && j < 254; j++) {
            SWAP(u64, table[j], table[j + 1]);
        }
    }
    for(i32 i = init; i < 256; i++) {
        u64 node = table[i];
        u32 l = (u32)(node & 0xFFFF), r = (u32)(node >> 32);
        printf("node: %d:%d\n", l, r);
    }
    recur(table, bits, table[255] & 0xFFFF, 0);

    u64 ret_len = 0;
    for(i32 i = 0; i < 256; i++) {
        ret_len += freq[i] * bits[i];
    }
    printf("compression: %f\n", (float)ret_len / len / 8);
}

void DIFF(u8 *in, u8 *out, i32 len) {
    out[0] = in[0];
    for (int i = 1; i < len; i++) {
        out[i] = (u8)(in[i] - in[i - 1]);
    }
}

i32 ZRLE(u8 *in, u8 *out, i32 len) {
    i32 j = 0;
    for(i32 i = 0; i < len; i++) {
        if(in[i] == 0) {
            i32 cnt = 0;
            while(in[i + cnt + 1] == 0) cnt++;
            out[j++] = 0;
            out[j++] = cnt;
            i += cnt;
        }
        else {
            out[j++] = in[i];
        }
    }
    return j;
}

void inv_BWT(u8 *bwt, u8 *out, i32 len, i32 primary) {
    int count[256] = {0};
    int first[256];
    int *lf = malloc(sizeof(int) * len);

    /* Count character frequencies */
    for (int i = 0; i < len; ++i)
        count[bwt[i]]++;

    /* Compute first occurrence of each character in F */
    int sum = 0;
    for (int c = 0; c < 256; ++c) {
        first[c] = sum;
        sum += count[c];
    }

    /* Build LF mapping */
    int occ[256] = {0};

    for (int i = 0; i < len; ++i) {
        uint8_t c = bwt[i];
        occ[c]++;
        lf[i] = first[c] + occ[c] - 1;
    }

    /* Reconstruct backwards */
    int row = primary;

    for (int i = len - 1; i >= 0; --i) {
        out[i] = bwt[row];
        row = lf[row];
    }

    free(lf);
}

void print_freq(char *title, u8 *str, i32 len) {
    u64 count[256] = {0};
    for(i32 i = 0; i < len; i++) count[str[i]]++;
    double entropy = 0;
    for(i32 i = 0; i < 256; i++) {
        if(!count[i]) continue;
        double p = (double)count[i] / len;
        entropy -= p * log2(p);
    }
    for(i32 i = 0; i < 256; i++) count[i] = (count[i] << 32) | i;
    brsort_u64(count, (u64)0x8000000000000000, 256);
    printf("%s freq:\n", title);
    printf("entropy: %f\n", entropy);
    u64 total_bits = 0;
    for(i32 i = 0; i < 32; i++) {
        i32 j = 255 - i;
        u32 chr = (u32)(count[j]);
        u32 cnt = (u32)(count[j] >> 32);
        float percent = (float)cnt / len;
        i32 est_bits = cnt ? ceil(-log2(percent)) : 0;
        total_bits += cnt * est_bits;
        printf("  [%d] %02X: %d, %f - %d\n", i, chr, cnt, percent, est_bits);
    }
    printf("Compression: %f\n", (float)total_bits / len / 8);
}

i32 main(i32 argc, char **argv) {
    // FILE *fp = fopen("OnyxFWRv4.0.0.18.frm", "rb");
    // fseek(fp, 0, SEEK_END);
    // i32 len = (i32)ftell(fp);
    // fseek(fp, 0, SEEK_SET);
    // char *data = malloc(len);
    // fread(data, 1, len, fp);
    // fclose(fp);


    // len = MAX_LEN;
    // printf("Len: %d\n", len);

    // initial string
    char data[] = "test0: testing testing banananas 123";
    // greedy collapsing
    char R1[] =   "test0:AA bBBBas 123";
    // optimal collapsing
    char R2[] =   "A0: ABABbCCCas 123";
    i32 len = sizeof(data) - 1;

    char *bwt = malloc(len);
    char *mtf = malloc(len);
    i32 primary = BWT((u8*)data, (u8*)bwt, len);
    printf("BWT done\n");
    // MTF((u8*)bwt, (u8*)mtf, len);
    // HUFFMAN((u8*)mtf, NULL, len);
    //print_freq("MTF", (u8*)data, len);

    // printf("Size: %d\n", len);


    // print_freq("Data", (u8*)data, len);


    // fopen("tmp.frm", "wb");
    // fwrite(bwt, 1, len, fp);
    // fclose(fp);

    // printf("done\n");
    
    // char *mtf = malloc(len);
    // MTF((u8*)bwt, (u8*)mtf, len); 
    // print_freq("MTF", (u8*)mtf, len);

    // char *diff = malloc(len);
    // DIFF((u8*)bwt, (u8*)diff, len); 
    // print_freq("DIFF", (u8*)diff, len);

    // char *rle = malloc(len * 2);
    // i32 n = ZRLE((u8*)mtf, (u8*)rle, len); 
    // print_freq("ZRLE-MTF", (u8*)rle, n);

    // char *rle2 = malloc(len * 2);
    // i32 n2 = ZRLE((u8*)diff, (u8*)rle2, len); 
    // print_freq("ZRLE-DIFF", (u8*)rle2, n2);

    //char str[] = "Recommendation: Enforce fail-closed authorization at the trusted network/API boundary and again as appropriate in the configuration service; allow only an authenticated administrator to change SNMP communities or SNMPv3 users. Add integration tests proving authorized changes succeed and unauthorized changes are denied across every exposed interface. Confirm whether the unexplored upstream web/print-server component already enforces this and provide its configuration and end-to-end test evidence.";
    //char str[] = "banana";
    // char out[sizeof(str)] = { 0 };
    // char out2[sizeof(str)] = { 0 };
    // char out3[sizeof(str) * 2] = { 0 };
    // char out4[sizeof(str) * 2] = { 0 };

    // #define LEN (sizeof(str) - 1)

    // print_freq("Data", (u8*)str, LEN);

    // i32 primary = BWT((u8*)str, (u8*)out, LEN);
    
    // print_freq("BWT", (u8*)out, LEN);

    // DIFF((u8*)out, (u8*)out2, LEN); 
    // print_freq("DIFF", (u8*)out2, LEN);

    // MTF((u8*)out, (u8*)out3, LEN); 
    // print_freq("MTF", (u8*)out3, LEN);

    // i32 l = ZRLE((u8*)out3, (u8*)out4, LEN); 
    // print_freq("ZRLE", (u8*)out4, l);

    // i32 len = ZRLE((u8*)out2, (u8*)out3, sizeof(str) - 1);

    // for(i32 i = 0; i < sizeof(str) - 1; i++) {
    //     if(!(i % 16)) printf("\n");
    //     printf("%02X ", out2[i]);
    // }

    // printf("out3\n");
    // for(i32 i = 0; i < sizeof(str) - 1; i++) {
    //     if(!(i % 16)) printf("\n");
    //     printf("%02X ", out3[i]);
    // }
    // printf("compression: %f\n", (float)len / (sizeof(str) - 1));
    //inv_BWT((u8*)out, (u8*)out2, sizeof(str) - 1, primary);
    //printf("OUT: %s -> %s\n", out, out2);

    // FILE *fp = fopen("test/hello.zc", "rb");
    // fseek(fp, 0, SEEK_END);
    // i32 len = (i32)ftell(fp);
    // fseek(fp, 0, SEEK_SET);
    // char *str = malloc(len + 1);
    // fread(str, 1, len, fp);
    // str[len] = 0;
    // token_t token = { str };

    //token_t token = { "x, y : (a: i32 = 3; b := 4)->i32, ()" };
    //token_t token = { "{ ret 0 }" };
    //token_t token = { "main:(args: str)->i32:{ io.print(\"hello!\"); 0 }" };
    //token_t token = { "main:(args: []str)->i32:{ io.print ( \"hello!\" ) 2 + 5 }" };
    //token_t token = { "a * b + c" }; // == g - d * e + f" };
    //printf("TEST: \"%s\"\n", token.ptr);

    // (a : ((i32 = 3) ; ((b : ?) = 4)))

    // token_t token = { "" };
    // i32 i = 0;
    // for(token_adv(&token); token.type != TOKEN_END && token.type != TOKEN_ERR; token_adv(&token)) {
    //     print_token(token);
    // }

    // env_t env;
    // env_init(&env);
    // aid_t ast = parse_phase1(&env, &token, 0);
    // ast_print(&env, ast, 0);
}
