/* drygemm primitives — already in drygon monolith, no external include */

#define NULL 0
#define DRYGON_SLOT_CAP 1024
double atof(const char*);
static const char* __name__ = "__main__";
static const char* __file__ = "";
static const char* __doc__ = "";

int drygon_gsend(int* g, int v) { g[0] = g[0] + v; return g[0]; }
int drygon_gclose(int* n) { *n = 0; return 0; }
int drygon_2dget(int* r, int c) { return r[c]; }
void drygon_2dset(int* r, int c, int v) { r[c] = v; }
int drygon_sort_len_s(char** a, int n) { int i = 1; char* v = 0; int j = 0; int done = 0; while (i < n) { v = a[i]; j = i - 1; done = 0; while (done == 0) { if (j >= 0) { if (drygon_slen(a[j]) > drygon_slen(v)) { a[j + 1] = a[j]; j = j - 1; } else { done = 1; } } else { done = 1; } } a[j + 1] = v; i = i + 1; } return n; }
static int pyx_pending = 0;
static char* pyx_type = "";
static char* pyx_msg = "";
void py_raise_str(char* t, char* m) { pyx_pending = 1; pyx_type = t; pyx_msg = m; }
static char* pyx_args[8];
static int pyx_nargs = 0;
static int pyx_coden = 0;
void pyx_setargs(void) { pyx_nargs = 0; pyx_coden = 0; }
void pyx_addarg(char* a) { if (pyx_nargs < 8) { pyx_args[pyx_nargs] = a; pyx_nargs = pyx_nargs + 1; } }
void pyx_addargn(int a) { pyx_coden = a; }
static long long drygon_igv_[8];
long long* drygon_igv(long long a0, long long a1, int n) { drygon_igv_[0] = a0; drygon_igv_[1] = a1; return drygon_igv_; }
long long drygon_lru_k[6144];
long long drygon_lru_v[2048];
static int drygon_lru_n[16];
static int drygon_lru_hs[16];
static int drygon_lru_ms[16];
static int drygon_lru_at[16];
int drygon_lru_find(int s, int k0, int k1, int k2) {
  int i = 0;
  while (i < drygon_lru_n[s]) {
    int b = s * 384 + i * 3;
    if (drygon_lru_k[b] == k0 && drygon_lru_k[b + 1] == k1 && drygon_lru_k[b + 2] == k2) {
      drygon_lru_at[s] = i;
      drygon_lru_hs[s] = drygon_lru_hs[s] + 1;
      return 1;
    }
    i = i + 1;
  }
  drygon_lru_ms[s] = drygon_lru_ms[s] + 1;
  return 0;
}
long long drygon_lru_get_i(int s) { return drygon_lru_v[s * 128 + drygon_lru_at[s]]; }
long long drygon_lru_store_i(int s, int k0, int k1, int k2, long long v) {
  int i = 0;
  while (i < drygon_lru_n[s]) {
    int b = s * 384 + i * 3;
    if (drygon_lru_k[b] == k0 && drygon_lru_k[b + 1] == k1 && drygon_lru_k[b + 2] == k2) {
      drygon_lru_v[s * 128 + i] = v;
      return v;
    }
    i = i + 1;
  }
  if (drygon_lru_n[s] < 128) { i = drygon_lru_n[s]; drygon_lru_n[s] = i + 1; } else { i = 0; }
  drygon_lru_k[s * 384 + i * 3] = k0;
  drygon_lru_k[s * 384 + i * 3 + 1] = k1;
  drygon_lru_k[s * 384 + i * 3 + 2] = k2;
  drygon_lru_v[s * 128 + i] = v;
  return v;
}
void drygon_lru_clear(int s) { drygon_lru_n[s] = 0; drygon_lru_hs[s] = 0; drygon_lru_ms[s] = 0; }
static char* pyx_saved[8];
static int pyx_nsaved = 0;
char** pyx_save_args(void) { int i; for (i = 0; i < pyx_nargs; i++) pyx_saved[i] = pyx_args[i]; pyx_nsaved = pyx_nargs; return pyx_saved; }
void py_raise(char* m, char* t) { pyx_pending = 1; pyx_type = t; pyx_msg = m; }
int pyx_pendq(void) { return pyx_pending; }
int pyx_is(char* t) { if (pyx_pending == 0) return 0; return drygon_streq(pyx_type, t); }
void pyx_clear(void) { pyx_pending = 0; }
char* pyx_type_s(void) { return pyx_type; }
char* pyx_repr(void) { return pyx_msg; }
void py_exc_reraise(void) { pyx_pending = 1; }
static void* drygon_slot_grow(void* p, int* cap, int need, int esz) {
    int nc = *cap ? *cap : 8;
    void* np;
    long i;
    while (nc < need) { if (nc > 536870912) { nc = need; break; } nc = nc * 2; }
    if (nc < need) { const char* m = "drygon: list too large\n"; sys_write(2, (void*)m, 24); sys_exit(1); }
    np = (void*)malloc(nc * esz);
    if (!np) { const char* m = "drygon: out of memory\n"; sys_write(2, (void*)m, 23); sys_exit(1); }
    if (p) { i = 0; while (i < (long)(*cap) * esz) { ((char*)np)[i] = ((char*)p)[i]; i = i + 1; } }
    *cap = nc;
    return np;
}
static char** drygon_slines_[1024];
static int drygon_nlines_ = 0;
char** drygon_splitlines(char* s) {
int start = 0; int i = 0;
drygon_nlines_ = 0;
while (1) {
char c = s[i];
if (c == 10 || c == 13 || c == 0) {
if (i > start) { if (drygon_nlines_ < 1024) { drygon_slines_[drygon_nlines_] = drygon_substr(s, start, i); drygon_nlines_ = drygon_nlines_ + 1; } }
if (c == 13 && s[i + 1] == 10) i = i + 1;
start = i + 1;
if (c == 0) break;
}
i = i + 1;
}
return drygon_slines_;
}
char** drygon_splitlines_k(char* s) {
int start = 0; int i = 0;
drygon_nlines_ = 0;
while (1) {
char c = s[i];
if (c == 10 || c == 13 || c == 0) {
int e = i;
if (c != 0) { e = i + 1; if (c == 13 && s[i + 1] == 10) e = i + 2; }
if (e > start) { if (drygon_nlines_ < 1024) { drygon_slines_[drygon_nlines_] = drygon_substr(s, start, e); drygon_nlines_ = drygon_nlines_ + 1; } }
if (c == 0) break;
i = e;
start = e;
}
else { i = i + 1; }
}
return drygon_slines_;
}
static double _dunpack_res[16];
static char* _dunpack_str[16];
double* drygon_struct_unpack(char* fmt, char* data) {
int is_be; int fi; int off = 0; int vi = 0;
if ((!data) || (!fmt)) return _dunpack_res;
is_be = (fmt[0] == '>' || fmt[0] == '!');
fi = (fmt[0] == '<' || fmt[0] == '>' || fmt[0] == '!' || fmt[0] == '=') ? 1 : 0;
while (fmt[fi] && vi < 16) {
char c = fmt[fi];
if (c == 'b' || c == 'B') { unsigned char v = (unsigned char)data[off]; off += 1; _dunpack_res[vi] = (c == 'b') ? (double)(signed char)v : (double)v; vi += 1; }
else if (c == 'h' || c == 'H') { unsigned short v; if (is_be) { v = (unsigned short)(((unsigned char)data[off] << 8) | (unsigned char)data[off + 1]); } else { v = (unsigned short)(((unsigned char)data[off + 1] << 8) | (unsigned char)data[off]); } off += 2; _dunpack_res[vi] = (c == 'h') ? (double)(short)v : (double)v; vi += 1; }
else if (c == 'i' || c == 'I' || c == 'l' || c == 'L') { unsigned int v = 0; int b; if (is_be) { b = 0; while (b < 4) { v = (v << 8) | (unsigned int)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 3; while (b >= 0) { v = (v << 8) | (unsigned int)(unsigned char)data[off + b]; b -= 1; } off += 4; } _dunpack_res[vi] = (double)(int)v; vi += 1; }
else if (c == 'q' || c == 'Q') { long long v = 0; int b; if (is_be) { b = 0; while (b < 8) { v = (v << 8) | (long long)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 0; while (b < 8) { v = v | ((long long)(unsigned char)data[off] << (b * 8)); off += 1; b += 1; } } _dunpack_res[vi] = (double)v; vi += 1; }
else if (c == 'f') { union { unsigned int u; float f; } fcv; unsigned int fb = 0; int b; if (is_be) { b = 0; while (b < 4) { fb = (fb << 8) | (unsigned int)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 3; while (b >= 0) { fb = (fb << 8) | (unsigned int)(unsigned char)data[off + b]; b -= 1; } off += 4; } fcv.u = fb; _dunpack_res[vi] = (double)fcv.f; vi += 1; }
else if (c == 'd') { if (is_be) { unsigned long long db = 0; int b = 0; double dv; while (b < 8) { db = (db << 8) | (unsigned long long)(unsigned char)data[off]; off += 1; b += 1; } dv = *(double*)&db; _dunpack_res[vi] = dv; vi += 1; } else { _dunpack_res[vi] = *(double*)(data + off); off += 8; vi += 1; } }
else if (c >= '0' && c <= '9') { int cnt = c - '0'; char* s; int k = 0; while (fmt[fi + 1] >= '0' && fmt[fi + 1] <= '9') { cnt = cnt * 10 + (fmt[fi + 1] - '0'); fi += 1; } if (fmt[fi + 1] == 's') { s = drygon_alloc(cnt + 1); while (k < cnt) { s[k] = data[off]; off += 1; k += 1; } s[cnt] = 0; _dunpack_str[0] = s; fi += 1; return (double*)_dunpack_str; } }
fi += 1;
}
return _dunpack_res;
}

int drygon_gen_on; int drygon_gen_i; int drygon_gen_want; int drygon_gen_hit; int drygon_gen_val; int drygon_gen_sends[256];
int drygon_gen_a[DRYGON_SLOT_CAP]; int drygon_gen_b[DRYGON_SLOT_CAP]; char* drygon_gen_lx[DRYGON_SLOT_CAP];
int drygon_rl[DRYGON_SLOT_CAP]; int drygon_rl_n;
int* drygon_sortcopy_i(int* s, int n) {
static int cc[DRYGON_SLOT_CAP];
int i = 0;
while (i < n && i < 1024) { cc[i] = s[i]; i = i + 1; }
i = 1;
while (i < n && i < 1024) { int v = cc[i]; int j = i - 1; int done = 0; while (done == 0) { if (j >= 0) { if (cc[j] > v) { cc[j + 1] = cc[j]; j = j - 1; } else { done = 1; } } else { done = 1; } } cc[j + 1] = v; i = i + 1; }
return cc;
}
char* drygon_dsortkeys_s(char** k, int n) {
static char* bb[DRYGON_SLOT_CAP];
int i = 0;
while (i < n && i < 512) { bb[i] = k[i]; i = i + 1; }
i = 1;
while (i < n && i < 512) { char* v = bb[i]; int j = i - 1; int done = 0; while (done == 0) { if (j >= 0) { if (drygon_strord(bb[j], v) > 0) { bb[j + 1] = bb[j]; j = j - 1; } else { done = 1; } } else { done = 1; } } bb[j + 1] = v; i = i + 1; }
return bb[0];
}
char* drygon_gen_rows_run(int (*fp)(void)) {
int i = 0;
drygon_rl_n = 0;
drygon_gen_on = 0;
fp();
while (i < drygon_rl_n && i < 512) { drygon_gen_lx[i] = dg_pair_lx(itoa10(drygon_gen_a[i]), 0, itoa10(drygon_gen_b[i]), 0); i = i + 1; }
return drygon_2lrepr_x(drygon_gen_lx, drygon_rl_n);
}
int drygon_dq_list(void* p, int* out) { int* w = (int*)p; int i = 0; if (!p) return 0; while (i < w[0]) { out[i] = w[4 + (w[3] + i) % w[1]]; i = i + 1; } return w[0]; }
void drygon_counter_str(char** k, int* v, int* n, char* s) { int m = 0; int i = 0; while (s[i]) { char* q = drygon_alloc(2); q[0] = s[i]; q[1] = 0; int f = -1; int j = 0; while (j < m) { if (drygon_streq(k[j], q)) { f = j; break; } j = j + 1; } if (f < 0) { k[m] = q; v[m] = 1; m = m + 1; } else { v[f] = v[f] + 1; } i = i + 1; } *n = m; }
void drygon_strsort(char** a, int n) { int i = 1; while (i < n) { char* v = a[i]; int j = i - 1; int done = 0; while (done == 0) { if (j >= 0) { if (drygon_strord(a[j], v) > 0) { a[j + 1] = a[j]; j = j - 1; } else { done = 1; } } else { done = 1; } } a[j + 1] = v; i = i + 1; } }

int drygon_rlK[DRYGON_SLOT_CAP]; int drygon_rlL[DRYGON_SLOT_CAP]; int drygon_rlO[DRYGON_SLOT_CAP]; int drygon_rlX[DRYGON_SLOT_CAP]; int drygon_rlXn;

char* drygon_rlD_k[DRYGON_SLOT_CAP]; int drygon_rlD_v[DRYGON_SLOT_CAP]; double drygon_rlD_d[DRYGON_SLOT_CAP]; char* drygon_rlD_s[DRYGON_SLOT_CAP]; int drygon_rlDn[DRYGON_SLOT_CAP]; int drygon_rlDo[DRYGON_SLOT_CAP]; int drygon_rlDc;

char* drygon_rls[DRYGON_SLOT_CAP]; int drygon_rls_n;

static char drygon_ljbuf[262144];
char* drygon_ljson(void* kv, int n) { char* r = drygon_ljbuf; void** k = (void**)kv; int m = 0; int i = 0; int j = 0; char* b = 0; char** bk = 0; char** bv = 0; int cnt = 0; r[m] = 91; m = m + 1; while (i < n && m < 260000) { if (i > 0) { r[m] = 44; m = m + 1; } b = (char*)(long)k[i]; r[m] = 123; m = m + 1; if ((long)b > 4096) { bk = (char**)((long long*)b)[1]; bv = (char**)((long long*)b)[2]; cnt = (int)((long long*)b)[0]; j = 0; while (j < cnt && m < 259000) { if (j > 0) { r[m] = 44; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (bk && bk[j]) ? bk[j] : ""); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; if (bv && bv[j]) { m = drygon_dcat(r, m, bv[j]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } j = j + 1; } } r[m] = 125; m = m + 1; i = i + 1; } r[m] = 93; m = m + 1; r[m] = 0; return r; }
char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int annotations(void) { return 0; }
int Optional(void) { return 0; }
int Tuple(void) { return 0; }
int MAGIC_NUMBER;
int VERSION;
int STRINGS_PER_NODE;
int SLOT_SIZE;
int HEADER_SIZE;
int header;
int _AsioBufferPacker__fnv1a_has_fnv_prime;
int _AsioBufferPacker__fnv1a_has_byte;
int data;
int n_nodes;
int node_idx;
int slot_start;
int data_portion;
int _AsioBufferPacker_pack_checksum;
int magic;
int version;
int n_strings;
int _;
int timestamp;
int checksum;
int window_data;
int _AsioBufferPacker_shift_wind_checksum;
int window_size;
int stored_checksum;
int data_start;
int data_size;
int actual_data_size;
int check_size;
int _validate_packet_fnv_prime;
int _validate_packet_byte;

int iterable_n;
int* iterable;

double _AsioBufferPacker__fnv1a_has_hash_value;
double _validate_packet_hash_value;

char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


static int AsioBufferPacker_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int AsioBufferPacker_MAGIC_NUMBER = 0x484E5357;
static int AsioBufferPacker_VERSION = 1;
static int AsioBufferPacker_STRINGS_PER_NODE = 12;
static int AsioBufferPacker_SLOT_SIZE = 64;
static int AsioBufferPacker_HEADER_SIZE = 40;
typedef struct AsioBufferPacker {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int MAGIC_NUMBER;
    int VERSION;
    int STRINGS_PER_NODE;
    int SLOT_SIZE;
    int HEADER_SIZE;
    int capacity;
    int n_nodes;
    int buffer[64];
    int buffer_n;
} AsioBufferPacker;
static AsioBufferPacker _gcs0;
static AsioBufferPacker _gct0;
static AsioBufferPacker* _gt10(AsioBufferPacker v) { _gcs0 = v; return &_gcs0; }
static AsioBufferPacker* _gt20(AsioBufferPacker v) { _gct0 = v; return &_gct0; }
static void AsioBufferPacker___init__(AsioBufferPacker* self, int capacity) {
    self->capacity = capacity;
    self->n_nodes = 0;
        self->buffer_n = 0;
    AsioBufferPacker__write_header(self, 0, 0);
}
static void AsioBufferPacker__write_header(AsioBufferPacker* self, int timestamp, int checksum) {
    /* import */
    header = drygon_struct_pack("<IIII4xQQ", AsioBufferPacker_MAGIC_NUMBER, AsioBufferPacker_VERSION, self->n_nodes, AsioBufferPacker_STRINGS_PER_NODE, timestamp, checksum);
    self->buffer[0] = header;
}
static int AsioBufferPacker__fnv1a_hash64(AsioBufferPacker* self, char* data) {
    _AsioBufferPacker__fnv1a_has_hash_value = 0xcbf29ce484222325;
    _AsioBufferPacker__fnv1a_has_fnv_prime = 0x100000001b3;
    {
        int _AsioBufferPacker__fnv1a_has_byte;
        int _dyi1 = 0;
        while (_dyi1 < data_n) {
            _AsioBufferPacker__fnv1a_has_byte = data[_dyi1];
            _AsioBufferPacker__fnv1a_has_hash_value ^= _AsioBufferPacker__fnv1a_has_byte;
            _AsioBufferPacker__fnv1a_has_hash_value = ((_AsioBufferPacker__fnv1a_has_hash_value * _AsioBufferPacker__fnv1a_has_fnv_prime) & 0xFFFFFFFFFFFFFFFF);
            _dyi1 = _dyi1 + 1;
        }
    }
    return _AsioBufferPacker__fnv1a_has_hash_value;
}
static int AsioBufferPacker_pack(AsioBufferPacker* self, int field_data, long n_nodes) {
    /* import */
    data = ((0) ? (field_data.tolist()) : (field_data));
    if ((n_nodes == 0)) {
        n_nodes = drygon_floordiv(drygon_bytes_len(data), AsioBufferPacker_STRINGS_PER_NODE);
    }
    if ((n_nodes > self->capacity)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("Field has ", itoa10(n_nodes)), " nodes, but capacity is "), itoa10(self->capacity)));
        py_raise_str("ValueError", str_concat(str_concat(str_concat("Field has ", itoa10(n_nodes)), " nodes, but capacity is "), itoa10(self->capacity)));
    }
    self->n_nodes = n_nodes;
    for (node_idx = (0 - 1); ((node_idx + 1) < n_nodes); node_idx = node_idx) {
        node_idx = node_idx + 1;
        slot_start = (AsioBufferPacker_HEADER_SIZE + (node_idx * AsioBufferPacker_SLOT_SIZE));
        drygon_struct_pack_into("<12f", self->buffer, slot_start);
    }
    data_portion = bytes(drygon_substr(self->buffer, AsioBufferPacker_HEADER_SIZE, (AsioBufferPacker_HEADER_SIZE + (n_nodes * AsioBufferPacker_SLOT_SIZE))));
    _AsioBufferPacker_pack_checksum = AsioBufferPacker__fnv1a_hash64(self, data_portion);
    AsioBufferPacker__write_header(self, _AsioBufferPacker_pack_checksum, 0);
    return bytes(self->buffer);
}
static int AsioBufferPacker_data(AsioBufferPacker* self) {
    return bytes(self->buffer);
}
static int AsioBufferPacker_header_data(AsioBufferPacker* self) {
    /* import */
    long long* _tup1 = (long long*)(drygon_struct_unpack("<IIII4xQQ", drygon_substr(self->buffer, 0, AsioBufferPacker_HEADER_SIZE)));
    magic = _tup1[0];
    version = _tup1[1];
    n_nodes = _tup1[2];
    n_strings = _tup1[3];
    _ = _tup1[4];
    timestamp = _tup1[5];
    checksum = _tup1[6];
    drygon_rdn = 6;
    drygon_rdk[0] = "magic";
    drygon_rdv[0] = drygon_hex(magic);
    drygon_rdk[1] = "version";
    drygon_rdv[1] = version;
    drygon_rdk[2] = "n_nodes";
    drygon_rdv[2] = n_nodes;
    drygon_rdk[3] = "n_strings";
    drygon_rdv[3] = n_strings;
    drygon_rdk[4] = "timestamp";
    drygon_rdv[4] = timestamp;
    drygon_rdk[5] = "checksum";
    drygon_rdv[5] = drygon_hex(checksum);
    return 0;
}
static int AsioBufferPacker_shift_window(AsioBufferPacker* self, int start_idx, int end_idx) {
    /* import */
    if ((((((start_idx < 0)) ? ((start_idx < 0)) : ((end_idx > self->n_nodes)))) ? ((((start_idx < 0)) ? ((start_idx < 0)) : ((end_idx > self->n_nodes)))) : ((start_idx >= end_idx)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("Invalid window: [", itoa10(start_idx)), ":"), itoa10(end_idx)), "] for "), itoa10(self->n_nodes)), " nodes"));
        py_raise_str("ValueError", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("Invalid window: [", itoa10(start_idx)), ":"), itoa10(end_idx)), "] for "), itoa10(self->n_nodes)), " nodes"));
    }
    self->n_nodes = (end_idx - start_idx);
    window_data = bytes(drygon_substr(self->buffer, AsioBufferPacker_HEADER_SIZE, (AsioBufferPacker_HEADER_SIZE + (self->n_nodes * AsioBufferPacker_SLOT_SIZE))));
    _AsioBufferPacker_shift_wind_checksum = AsioBufferPacker__fnv1a_hash64(self, window_data);
    AsioBufferPacker__write_header(self, _AsioBufferPacker_shift_wind_checksum, 0);
    window_size = (AsioBufferPacker_HEADER_SIZE + ((end_idx - start_idx) * AsioBufferPacker_SLOT_SIZE));
    return bytes(drygon_substr(self->buffer, 0, window_size));
}
AsioBufferPacke create_packer(int capacity) {
    return capacity == 0x484E5357 ? AsioBufferPacker_MAGIC_NUMBER : capacity == 1 ? AsioBufferPacker_VERSION : capacity == 12 ? AsioBufferPacker_STRINGS_PER_NODE : capacity == 64 ? AsioBufferPacker_SLOT_SIZE : capacity == 40 ? AsioBufferPacker_HEADER_SIZE : 0;
}
int* validate_packet(char* buffer) {
    /* import */
    HEADER_SIZE = 36;
    SLOT_SIZE = 64;
    if ((drygon_bytes_len(buffer) < HEADER_SIZE)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = "Buffer too small for header";
        return drygon_rl;
    }
    long long* _tup2 = (long long*)(drygon_struct_unpack("<IIII", drygon_substr(buffer, 0, 16)));
    magic = _tup2[0];
    version = _tup2[1];
    n_nodes = _tup2[2];
    n_strings = _tup2[3];
    long long* _tup3 = (long long*)(drygon_struct_unpack("<QQ", drygon_substr(buffer, 20, 36)));
    timestamp = _tup3[0];
    stored_checksum = _tup3[1];
    if ((magic != 0x484E5357)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = str_concat("Invalid magic number: ", drygon_hex(magic));
        return drygon_rl;
    }
    if ((version != 1)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = str_concat("Unsupported version: ", itoa10(version));
        return drygon_rl;
    }
    data_start = HEADER_SIZE;
    data_size = (n_nodes * SLOT_SIZE);
    actual_data_size = (drygon_bytes_len(buffer) - data_start);
    check_size = ((data_size < actual_data_size) ? data_size : actual_data_size);
    if ((check_size < SLOT_SIZE)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = str_concat(str_concat("Buffer too small for ", itoa10(n_nodes)), " nodes");
        return drygon_rl;
    }
    _validate_packet_hash_value = 0xcbf29ce484222325;
    _validate_packet_fnv_prime = 0x100000001b3;
    {
        char* _dyst2 = drygon_substr(buffer, data_start, (data_start + check_size));
        char* _validate_packet_byte;
        int _dyi2 = 0;
        while (_dyst2[_dyi2] != 0) {
            _validate_packet_byte = drygon_substr(_dyst2, _dyi2, _dyi2 + 1);
            _validate_packet_hash_value ^= _validate_packet_byte;
            _validate_packet_hash_value = ((_validate_packet_hash_value * _validate_packet_fnv_prime) & 0xFFFFFFFFFFFFFFFF);
            _dyi2 = _dyi2 + 1;
        }
    }
    if ((_validate_packet_hash_value != stored_checksum)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = str_concat(str_concat(str_concat("Checksum mismatch: calculated ", drygon_hex(hash_value)), ", stored "), drygon_hex(stored_checksum));
        return drygon_rl;
    }
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = 1;
    drygon_rl[1] = "Valid packet";
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nAsioBufferPacker - 64-byte aligned ASIO loopback buffer for HNSW-GE resonance field.\n";
    /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
