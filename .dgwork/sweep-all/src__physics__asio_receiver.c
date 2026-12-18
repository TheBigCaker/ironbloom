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

char* drygon_rls[DRYGON_SLOT_CAP]; int drygon_rls_n;

static char drygon_ljbuf[262144];
char* drygon_ljson(void* kv, int n) { char* r = drygon_ljbuf; void** k = (void**)kv; int m = 0; int i = 0; int j = 0; char* b = 0; char** bk = 0; char** bv = 0; int cnt = 0; r[m] = 91; m = m + 1; while (i < n && m < 260000) { if (i > 0) { r[m] = 44; m = m + 1; } b = (char*)(long)k[i]; r[m] = 123; m = m + 1; if ((long)b > 4096) { bk = (char**)((long long*)b)[1]; bv = (char**)((long long*)b)[2]; cnt = (int)((long long*)b)[0]; j = 0; while (j < cnt && m < 259000) { if (j > 0) { r[m] = 44; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (bk && bk[j]) ? bk[j] : ""); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; if (bv && bv[j]) { m = drygon_dcat(r, m, bv[j]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } j = j + 1; } } r[m] = 125; m = m + 1; i = i + 1; } r[m] = 93; m = m + 1; r[m] = 0; return r; }
char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int annotations(void) { return 0; }
int array(void) { return 0; }
int Optional(void) { return 0; }
int List(void) { return 0; }
int MAGIC_NUMBER;
int VERSION;
int STRINGS_PER_NODE;
int SLOT_SIZE;
int HEADER_SIZE;
int magic;
int version;
int n_nodes;
int n_strings;
int timestamp;
int checksum;
int copy_size;
int _AsioBufferReceiver_pull_fro_result;
int _AsioBufferReceiver_pull_fro_node_idx;
int _AsioBufferReceiver_pull_fro_slot_start;
double* _AsioBufferReceiver_pull_fro_node_data;
int f;
char* buffer;
int _AsioBufferReceiver_pull_pro_result;

int iterable_n;
int* iterable;

char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* _AsioBufferReceiver_pull_fro_header_k[DRYGON_SLOT_CAP];
int _AsioBufferReceiver_pull_fro_header_v[DRYGON_SLOT_CAP];
int _AsioBufferReceiver_pull_fro_header_n;
int _AsioBufferReceiver_pull_fro_header_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


static int AsioBufferReceiver_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int AsioBufferReceiver_MAGIC_NUMBER = 0x484E5357;
static int AsioBufferReceiver_VERSION = 1;
static int AsioBufferReceiver_STRINGS_PER_NODE = 12;
static int AsioBufferReceiver_SLOT_SIZE = 64;
static int AsioBufferReceiver_HEADER_SIZE = 32;
typedef struct AsioBufferReceiver {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int MAGIC_NUMBER;
    int VERSION;
    int STRINGS_PER_NODE;
    int SLOT_SIZE;
    int HEADER_SIZE;
    int capacity;
    int loopback_file;
    char* buffer;
} AsioBufferReceiver;
static AsioBufferReceiver _gcs0;
static AsioBufferReceiver _gct0;
static AsioBufferReceiver* _gt10(AsioBufferReceiver v) { _gcs0 = v; return &_gcs0; }
static AsioBufferReceiver* _gt20(AsioBufferReceiver v) { _gct0 = v; return &_gct0; }
static void AsioBufferReceiver___init__(AsioBufferReceiver* self, int capacity, long loopback_file) {
    "Initialize receiver.";
    self->capacity = capacity;
    self->loopback_file = loopback_file;
    self->buffer = dba_newn((AsioBufferReceiver_HEADER_SIZE + (capacity * AsioBufferReceiver_SLOT_SIZE)));
}
static int AsioBufferReceiver__read_header(AsioBufferReceiver* self, char* buffer) {
    "Read and validate frame header.";
    /* import */
    long long* _tup1 = (long long*)(drygon_struct_unpack("<IIIQQ", drygon_substr(buffer, 0, AsioBufferReceiver_HEADER_SIZE)));
    magic = _tup1[0];
    version = _tup1[1];
    n_nodes = _tup1[2];
    n_strings = _tup1[3];
    timestamp = _tup1[4];
    checksum = _tup1[5];
    if ((magic != AsioBufferReceiver_MAGIC_NUMBER)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Invalid magic number: ", drygon_hex(magic)));
        py_raise_str("ValueError", str_concat("Invalid magic number: ", drygon_hex(magic)));
    }
    if ((version != AsioBufferReceiver_VERSION)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Unsupported version: ", itoa10(version)));
        py_raise_str("ValueError", str_concat("Unsupported version: ", itoa10(version)));
    }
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
static int AsioBufferReceiver_pull_from_memory(AsioBufferReceiver* self, long source_buffer, int n_nodes) {
    "Pull processed field from memory.";
    if ((n_nodes > self->capacity)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("Cannot receive ", itoa10(n_nodes)), " nodes, capacity is "), itoa10(self->capacity)));
        py_raise_str("ValueError", str_concat(str_concat(str_concat("Cannot receive ", itoa10(n_nodes)), " nodes, capacity is "), itoa10(self->capacity)));
    }
    copy_size = (AsioBufferReceiver_HEADER_SIZE + (n_nodes * AsioBufferReceiver_SLOT_SIZE));
    if ((drygon_bytes_len(source_buffer) < copy_size)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("Source buffer too small: ", itoa10(drygon_bytes_len(source_buffer))), " < "), itoa10(copy_size)));
        py_raise_str("ValueError", str_concat(str_concat(str_concat("Source buffer too small: ", itoa10(drygon_bytes_len(source_buffer))), " < "), itoa10(copy_size)));
    }
    ((char*)(self->buffer))[0] = bytes(drygon_substr(source_buffer, 0, copy_size));
        { int _drc = AsioBufferReceiver__read_header(self, bytes(drygon_substr(self->buffer, 0, AsioBufferReceiver_HEADER_SIZE))); _AsioBufferReceiver_pull_fro_header_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn && _drl < 64) { _AsioBufferReceiver_pull_fro_header_k[_drl] = drygon_rdk[_drl]; _AsioBufferReceiver_pull_fro_header_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
    /* import */
    _AsioBufferReceiver_pull_fro_result = array("f");
    for (_AsioBufferReceiver_pull_fro_node_idx = (0 - 1); ((_AsioBufferReceiver_pull_fro_node_idx + 1) < drygon_dgeta_is(_AsioBufferReceiver_pull_fro_header_k, _AsioBufferReceiver_pull_fro_header_v, _AsioBufferReceiver_pull_fro_header_n, "n_nodes")); _AsioBufferReceiver_pull_fro_node_idx = _AsioBufferReceiver_pull_fro_node_idx) {
        _AsioBufferReceiver_pull_fro_node_idx = _AsioBufferReceiver_pull_fro_node_idx + 1;
        _AsioBufferReceiver_pull_fro_slot_start = (AsioBufferReceiver_HEADER_SIZE + (_AsioBufferReceiver_pull_fro_node_idx * AsioBufferReceiver_SLOT_SIZE));
        _AsioBufferReceiver_pull_fro_node_data = drygon_struct_unpack("<12f", drygon_substr(self->buffer, _AsioBufferReceiver_pull_fro_slot_start, (_AsioBufferReceiver_pull_fro_slot_start + 48)));
        _AsioBufferReceiver_pull_fro_result.extend(_AsioBufferReceiver_pull_fro_node_data);
    }
    return _AsioBufferReceiver_pull_fro_result;
}
static void AsioBufferReceiver_pull_from_file(AsioBufferReceiver* self, int n_nodes) {
    "Pull processed field from file.";
    if ((self->loopback_file == 0)) {
        return NULL;
    }
    pyx_clear();
{
                f = dg_open(self->loopback_file, "rb");
{
            buffer = dg_fdread(f);
        }
        dg_fdclose(f);
        if (pyx_pendq()) goto _pyxL0;
        if ((drygon_bytes_len(buffer) < AsioBufferReceiver_HEADER_SIZE)) {
                        int _ryv = NULL;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
                { int _drc = AsioBufferReceiver__read_header(self, drygon_substr(buffer, 0, AsioBufferReceiver_HEADER_SIZE)); _AsioBufferReceiver_pull_fro_header_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn && _drl < 64) { _AsioBufferReceiver_pull_fro_header_k[_drl] = drygon_rdk[_drl]; _AsioBufferReceiver_pull_fro_header_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        if (pyx_pendq()) goto _pyxL0;
        /* import */
        if (pyx_pendq()) goto _pyxL0;
        _AsioBufferReceiver_pull_fro_result = array("f");
        if (pyx_pendq()) goto _pyxL0;
        for (_AsioBufferReceiver_pull_fro_node_idx = (0 - 1); ((_AsioBufferReceiver_pull_fro_node_idx + 1) < drygon_dgeta_is(_AsioBufferReceiver_pull_fro_header_k, _AsioBufferReceiver_pull_fro_header_v, _AsioBufferReceiver_pull_fro_header_n, "n_nodes")); _AsioBufferReceiver_pull_fro_node_idx = _AsioBufferReceiver_pull_fro_node_idx) {
            _AsioBufferReceiver_pull_fro_node_idx = _AsioBufferReceiver_pull_fro_node_idx + 1;
            _AsioBufferReceiver_pull_fro_slot_start = (AsioBufferReceiver_HEADER_SIZE + (_AsioBufferReceiver_pull_fro_node_idx * AsioBufferReceiver_SLOT_SIZE));
            _AsioBufferReceiver_pull_fro_node_data = drygon_struct_unpack("<12f", drygon_substr(buffer, _AsioBufferReceiver_pull_fro_slot_start, (_AsioBufferReceiver_pull_fro_slot_start + 48)));
            _AsioBufferReceiver_pull_fro_result.extend(_AsioBufferReceiver_pull_fro_node_data);
        }
        if (pyx_pendq()) goto _pyxL0;
                int _ryv = _AsioBufferReceiver_pull_fro_result;
        if (pyx_pendq()) goto _pyxL0;
                return _ryv;
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq() && (pyx_is("FileNotFoundError"))) {
pyx_clear();
{
                return NULL;
    }
}
}
static int AsioBufferReceiver_pull_processed_field(AsioBufferReceiver* self, int n_nodes) {
    "\n        Pull processed resonance field from hardware.\n        \n        Main entry point for Hardware Ping echo loopback.\n        ";
    if (self->loopback_file) {
        _AsioBufferReceiver_pull_pro_result = AsioBufferReceiver_pull_from_file(self, n_nodes);
        if ((_AsioBufferReceiver_pull_pro_result != 0)) {
            return _AsioBufferReceiver_pull_pro_result;
        }
    }
    return array("f", ((int)drygon_alloc(256)));
}
AsioBufferRecei create_receiver(int capacity, int loopback_file) {
    "Factory function to create AsioBufferReceiver.";
    return capacity == 0x484E5357 ? AsioBufferReceiver_MAGIC_NUMBER : capacity == 1 ? AsioBufferReceiver_VERSION : capacity == 12 ? AsioBufferReceiver_STRINGS_PER_NODE : capacity == 64 ? AsioBufferReceiver_SLOT_SIZE : capacity == 32 ? AsioBufferReceiver_HEADER_SIZE : 0;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nAsioBufferReceiver - Receives processed resonance field from ASIO hardware loopback.\n\nThis is the return path in the Hardware Ping sequence:\n1. AsioBufferPacker.pack() → ASIO hardware output\n2. Hardware DSP processes the resonance field\n3. AsioBufferReceiver.pull_processed_field() ← ASIO hardware input\n\nThe receiver reads the processed buffer back into the Python/Cython domain,\nenabling closed-loop resonance verification.\n";
    /* import */
    /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
