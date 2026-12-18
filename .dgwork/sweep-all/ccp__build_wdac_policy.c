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

char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int annotations(void) { return 0; }
char* nm;
int _Path_suffixes_n;
int dot;
int _Path_suffixes_i;
int start;
int _Path_parts_n;
int _Path_parts_i;
int _Path_iterdir_i;
int _Path_glob_i;
int _Path_rglob_i;
int n;
int x;
int p;
int v;
int i;
int c;
int _der_oid_out;
int tag_byte;
char* driver_bytes;
char* driver_hash_sha256;
char* cert_bytes;
char* cert_hash_sha256;
int PLATFORM_ID;
int signer;
char* file_rule;
char* signing_scenario;
int OPTION_ENABLED;
int OPTION_DISABLED;
int OPTION_TYPE_UMCI;
int OPTION_TYPE_BOOTMENU;
int OPTION_TYPE_WHQL;
int OPTION_TYPE_MS_INTERNAL;
int OPTION_TYPE_ALLOW_SUPPL;
int OPTION_TYPE_FLIGHT;
int rules;
char* content;
int pkcs7_signed_oid;
int policy;
int driver_path;
int cert_path;
int out_path;
int policy_bytes;

int iterable_n;
int* iterable;

char* _Path_suffixes_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_suffixes_out = _Path_suffixes_out_buf;
static int _Path_suffixes_out_cap = DRYGON_SLOT_CAP;
int _Path_suffixes_out_n;
char* _Path_parts_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_parts_out = _Path_parts_out_buf;
static int _Path_parts_out_cap = DRYGON_SLOT_CAP;
int _Path_parts_out_n;
char* _Path_iterdir_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_iterdir_out = _Path_iterdir_out_buf;
static int _Path_iterdir_out_cap = DRYGON_SLOT_CAP;
int _Path_iterdir_out_n;
char* _Path_glob_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_glob_out = _Path_glob_out_buf;
static int _Path_glob_out_cap = DRYGON_SLOT_CAP;
int _Path_glob_out_n;
char* _Path_rglob_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_rglob_out = _Path_rglob_out_buf;
static int _Path_rglob_out_cap = DRYGON_SLOT_CAP;
int _Path_rglob_out_n;
int _der_len_out_buf[DRYGON_SLOT_CAP]; static int * _der_len_out = _der_len_out_buf;
static int _der_len_out_cap = DRYGON_SLOT_CAP;
int _der_len_out_n;
int _der_int_out_buf[DRYGON_SLOT_CAP]; static int * _der_int_out = _der_int_out_buf;
static int _der_int_out_cap = DRYGON_SLOT_CAP;
int _der_int_out_n;
int encoded_buf[DRYGON_SLOT_CAP]; static int * encoded = encoded_buf;
static int encoded_cap = DRYGON_SLOT_CAP;
int encoded_n;
int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
int parts_buf[DRYGON_SLOT_CAP]; static int * parts = parts_buf;
static int parts_cap = DRYGON_SLOT_CAP;
int parts_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _Path_iterdir_parts_buf[DRYGON_SLOT_CAP]; static char* * _Path_iterdir_parts = _Path_iterdir_parts_buf;
static int _Path_iterdir_parts_cap = DRYGON_SLOT_CAP;
int _Path_iterdir_parts_n;
char* _Path_glob_parts_buf[DRYGON_SLOT_CAP]; static char* * _Path_glob_parts = _Path_glob_parts_buf;
static int _Path_glob_parts_cap = DRYGON_SLOT_CAP;
int _Path_glob_parts_n;
char* _Path_rglob_parts_buf[DRYGON_SLOT_CAP]; static char* * _Path_rglob_parts = _Path_rglob_parts_buf;
static int _Path_rglob_parts_cap = DRYGON_SLOT_CAP;
int _Path_rglob_parts_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[1];
int _dylit2[1];
int _dylit3[1];

static int Path_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Path {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* _s;
} Path;
static Path _gcs0;
static Path _gct0;
static Path* _gt10(Path v) { _gcs0 = v; return &_gcs0; }
static Path* _gt20(Path v) { _gct0 = v; return &_gct0; }
static void Path___init__(Path* self, char* s) {
    if (drygon_streq(s, "")) {
        self->_s = ".";
    }
    else {
        self->_s = s;
    }
}
static char* Path___str__(Path* self) {
    return self->_s;
}
static char* Path___repr__(Path* self) {
    return self->_s;
}
static char* Path___fspath__(Path* self) {
    return self->_s;
}
static int Path___hash__(Path* self) {
    return drygon_path_len(self->_s);
}
static int Path___eq__(Path* self, Path* o) {
    return drygon_streq(self->_s, o->_s);
}
static int Path___ne__(Path* self, Path* o) {
    return (drygon_streq(self->_s, o->_s) == 0);
}
static Path  Path___truediv__(Path* self, char* o) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(self->_s, o));
    return __ret;
}
static Path  Path___rtruediv__(Path* self, char* o) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(o, self->_s));
    return __ret;
}
static char* Path_name(Path* self) {
    return drygon_path_name(self->_s);
}
static char* Path_stem(Path* self) {
    return drygon_path_stem(self->_s);
}
static char* Path_suffix(Path* self) {
    return drygon_path_suffix(self->_s);
}
static char** Path_suffixes(Path* self) {
        _Path_suffixes_out_n = 0;
    nm = self->_s;
    _Path_suffixes_n = drygon_path_len(drygon_path_name(nm));
    dot = (0 - 1);
    _Path_suffixes_i = 1;
    while ((_Path_suffixes_i < _Path_suffixes_n)) {
        if ((dot < 0)) {
            if (drygon_path_charis(drygon_path_name(nm), _Path_suffixes_i, 46)) {
                dot = _Path_suffixes_i;
            }
        }
        _Path_suffixes_i = (_Path_suffixes_i + 1);
    }
    if ((dot >= 0)) {
        start = dot;
        _Path_suffixes_i = (dot + 1);
        while ((_Path_suffixes_i <= _Path_suffixes_n)) {
            if ((_Path_suffixes_i == _Path_suffixes_n)) {
                if (_Path_suffixes_out_n >= _Path_suffixes_out_cap) { _Path_suffixes_out = (void*)drygon_slot_grow((void*)_Path_suffixes_out, &_Path_suffixes_out_cap, _Path_suffixes_out_n + 1, (int)sizeof(*_Path_suffixes_out)); }
                _Path_suffixes_out[_Path_suffixes_out_n] = str_concat(".", drygon_path_sub(drygon_path_name(nm), (start + 1), _Path_suffixes_i));
                _Path_suffixes_out_n = _Path_suffixes_out_n + 1;
            }
            else {
                if (drygon_path_charis(drygon_path_name(nm), _Path_suffixes_i, 46)) {
                    if (_Path_suffixes_out_n >= _Path_suffixes_out_cap) { _Path_suffixes_out = (void*)drygon_slot_grow((void*)_Path_suffixes_out, &_Path_suffixes_out_cap, _Path_suffixes_out_n + 1, (int)sizeof(*_Path_suffixes_out)); }
                    _Path_suffixes_out[_Path_suffixes_out_n] = str_concat(".", drygon_path_sub(drygon_path_name(nm), (start + 1), _Path_suffixes_i));
                    _Path_suffixes_out_n = _Path_suffixes_out_n + 1;
                    start = _Path_suffixes_i;
                }
            }
            _Path_suffixes_i = (_Path_suffixes_i + 1);
        }
    }
    drygon_rls_n = _Path_suffixes_out_n;
    int _drlc = 0;
    while (_drlc < _Path_suffixes_out_n) { drygon_rls[_drlc] = _Path_suffixes_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static Path  Path_parent(Path* self) {
    Path __ret;
    Path___init__(&__ret, drygon_path_parent(self->_s));
    return __ret;
}
static char** Path_parts(Path* self) {
        _Path_parts_out_n = 0;
    _Path_parts_n = drygon_path_nparts(self->_s);
    _Path_parts_i = 0;
    while ((_Path_parts_i < _Path_parts_n)) {
        if (_Path_parts_out_n >= _Path_parts_out_cap) { _Path_parts_out = (void*)drygon_slot_grow((void*)_Path_parts_out, &_Path_parts_out_cap, _Path_parts_out_n + 1, (int)sizeof(*_Path_parts_out)); }
        _Path_parts_out[_Path_parts_out_n] = drygon_path_part(self->_s, _Path_parts_i);
        _Path_parts_out_n = _Path_parts_out_n + 1;
        _Path_parts_i = (_Path_parts_i + 1);
    }
    drygon_rls_n = _Path_parts_out_n;
    int _drlc = 0;
    while (_drlc < _Path_parts_out_n) { drygon_rls[_drlc] = _Path_parts_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static char* Path_as_posix(Path* self) {
    return self->_s;
}
static int Path_is_absolute(Path* self) {
    return drygon_path_isabs(self->_s);
}
static int Path_exists(Path* self) {
    return drygon_fs_exists(self->_s);
}
static int Path_is_dir(Path* self) {
    return drygon_fs_isdir(self->_s);
}
static int Path_is_file(Path* self) {
    return drygon_fs_isfile(self->_s);
}
static int Path_is_symlink(Path* self) {
    return drygon_fs_islink(self->_s);
}
static Path  Path_absolute(Path* self) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(drygon_fs_getcwd(), self->_s));
    return __ret;
}
static Path  Path_resolve(Path* self) {
    Path __ret;
    Path___init__(&__ret, drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), self->_s)));
    return __ret;
}
static char** Path_iterdir(Path* self) {
        _Path_iterdir_out_n = 0;
    { char** _sl1 = drygon_splitlines(drygon_fs_listdir(self->_s)); _Path_iterdir_parts_n = drygon_nlines_; int _si1; for (_si1 = 0; _si1 < _Path_iterdir_parts_n; _si1++) _Path_iterdir_parts[_si1] = _sl1[_si1]; }
        _Path_iterdir_i = 0;
    while ((_Path_iterdir_i < drygon_nlines_)) {
        if (_Path_iterdir_out_n >= _Path_iterdir_out_cap) { _Path_iterdir_out = (void*)drygon_slot_grow((void*)_Path_iterdir_out, &_Path_iterdir_out_cap, _Path_iterdir_out_n + 1, (int)sizeof(*_Path_iterdir_out)); }
        _Path_iterdir_out[_Path_iterdir_out_n] = drygon_path_join(self->_s, _Path_iterdir_parts[(_Path_iterdir_i) < 0 ? _Path_iterdir_parts_n + (_Path_iterdir_i) : (_Path_iterdir_i)]);
        _Path_iterdir_out_n = _Path_iterdir_out_n + 1;
        _Path_iterdir_i = (_Path_iterdir_i + 1);
    }
    drygon_rls_n = _Path_iterdir_out_n;
    int _drlc = 0;
    while (_drlc < _Path_iterdir_out_n) { drygon_rls[_drlc] = _Path_iterdir_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static char** Path_glob(Path* self, char* pat) {
        _Path_glob_out_n = 0;
    { char** _sl2 = drygon_splitlines(drygon_fs_glob(self->_s, pat)); _Path_glob_parts_n = drygon_nlines_; int _si2; for (_si2 = 0; _si2 < _Path_glob_parts_n; _si2++) _Path_glob_parts[_si2] = _sl2[_si2]; }
        _Path_glob_i = 0;
    while ((_Path_glob_i < drygon_nlines_)) {
        if (_Path_glob_out_n >= _Path_glob_out_cap) { _Path_glob_out = (void*)drygon_slot_grow((void*)_Path_glob_out, &_Path_glob_out_cap, _Path_glob_out_n + 1, (int)sizeof(*_Path_glob_out)); }
        _Path_glob_out[_Path_glob_out_n] = drygon_path_join("", _Path_glob_parts[(_Path_glob_i) < 0 ? _Path_glob_parts_n + (_Path_glob_i) : (_Path_glob_i)]);
        _Path_glob_out_n = _Path_glob_out_n + 1;
        _Path_glob_i = (_Path_glob_i + 1);
    }
    drygon_rls_n = _Path_glob_out_n;
    int _drlc = 0;
    while (_drlc < _Path_glob_out_n) { drygon_rls[_drlc] = _Path_glob_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static char** Path_rglob(Path* self, char* pat) {
        _Path_rglob_out_n = 0;
    { char** _sl3 = drygon_splitlines(drygon_fs_rglob(self->_s, pat)); _Path_rglob_parts_n = drygon_nlines_; int _si3; for (_si3 = 0; _si3 < _Path_rglob_parts_n; _si3++) _Path_rglob_parts[_si3] = _sl3[_si3]; }
        _Path_rglob_i = 0;
    while ((_Path_rglob_i < drygon_nlines_)) {
        if (_Path_rglob_out_n >= _Path_rglob_out_cap) { _Path_rglob_out = (void*)drygon_slot_grow((void*)_Path_rglob_out, &_Path_rglob_out_cap, _Path_rglob_out_n + 1, (int)sizeof(*_Path_rglob_out)); }
        _Path_rglob_out[_Path_rglob_out_n] = drygon_path_join("", _Path_rglob_parts[(_Path_rglob_i) < 0 ? _Path_rglob_parts_n + (_Path_rglob_i) : (_Path_rglob_i)]);
        _Path_rglob_out_n = _Path_rglob_out_n + 1;
        _Path_rglob_i = (_Path_rglob_i + 1);
    }
    drygon_rls_n = _Path_rglob_out_n;
    int _drlc = 0;
    while (_drlc < _Path_rglob_out_n) { drygon_rls[_drlc] = _Path_rglob_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static int Path_mkdir(Path* self) {
    return drygon_fs_mkdir(self->_s);
}
static int Path_mkdirp(Path* self) {
    return drygon_fs_mkdirp(self->_s);
}
static int Path_rmdir(Path* self) {
    return drygon_fs_rmdir(self->_s);
}
static int Path_unlink(Path* self) {
    return drygon_fs_unlink(self->_s);
}
static int Path_touch(Path* self) {
    return drygon_fs_write(self->_s, "");
}
static int Path_rename(Path* self, char* o) {
    return drygon_fs_rename(self->_s, o);
}
static int Path_stat_size(Path* self) {
    return drygon_fs_size(self->_s);
}
static int Path_write_text(Path* self, char* data) {
    return drygon_fs_write(self->_s, data);
}
static int Path_write_bytes(Path* self, char* data) {
    return drygon_fs_write(self->_s, data);
}
static char* Path_read_text(Path* self) {
    return drygon_fs_read(self->_s);
}
static char* Path_read_bytes(Path* self) {
    return drygon_fs_read(self->_s);
}
static Path  Path_with_suffix(Path* self, char* sfx) {
    Path __ret;
    Path___init__(&__ret, drygon_path_with_suffix(self->_s, sfx));
    return __ret;
}
static Path  Path_with_name(Path* self, char* nm) {
    Path __ret;
    Path___init__(&__ret, drygon_path_with_name(self->_s, nm));
    return __ret;
}
static Path  Path_joinpath(Path* self, char* a, char* b) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(drygon_path_join(self->_s, a), b));
    return __ret;
}
char* der_len(int n) {
    if ((n < 0x80)) {
        _dylit0[0] = n;
        return bytes(((int[]){n}));
    }
        _der_len_out_n = 0;
    while (n) {
        drygon_lins_int(_der_len_out, _der_len_out_n, 0, (n & 0xff));
        _der_len_out_n = _der_len_out_n + 1;
        n >>= 8;
    }
    _dylit1[0] = (0x80 | _der_len_out_n);
    return (bytes(((int[]){(0x80 | _der_len_out_n)})) + bytes(_der_len_out));
}
char* der_tlv(int tag, int value) {
    _dylit2[0] = tag;
    return ((bytes(((int[]){tag})) + der_len(drygon_bytes_len(value))) + value);
}
char* der_tlv__2(int tag, char* value) {
    _dylit2[0] = tag;
    return str_concat((bytes(((int[]){tag})) + der_len(drygon_bytes_len(value))), value);
}
char* der_seq(char* value) {
    return der_tlv(0x30, value);
}
char* der_seq__0(int value) {
    return der_tlv(0x30, value);
}
char* der_int(int n) {
    if ((n == 0)) {
        return der_tlv__2(0x02, "'");
    }
        _der_int_out_n = 0;
    while (n) {
        drygon_lins_int(_der_int_out, _der_int_out_n, 0, (n & 0xff));
        _der_int_out_n = _der_int_out_n + 1;
        n >>= 8;
    }
    if ((_der_int_out[drygon_lidx(0, _der_int_out_n)] & 0x80)) {
        drygon_lins_int(_der_int_out, _der_int_out_n, 0, 0);
        _der_int_out_n = _der_int_out_n + 1;
    }
    return der_tlv(0x02, bytes(_der_int_out));
}
char* der_oid(char* oid_str) {
        parts_n = 0;
    {
        char* _dysl1[64];
        int _dysn1 = drygon_split(_dysl1, oid_str, ".", 64);
        char* x;
        int _dyi1 = 0;
        while (_dyi1 < _dysn1) {
            x = _dysl1[_dyi1];
            parts[(parts_n) < 0 ? parts_n + (parts_n) : (parts_n)] = drygon_int_ck(x);
            parts_n = (parts_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    if (1 > encoded_cap) { encoded = (void*)drygon_slot_grow((void*)encoded, &encoded_cap, 1, (int)sizeof(*encoded)); }
    encoded[0] = (((long long)(40) * (long long)(parts[drygon_lidx(0, parts_n)])) + parts[drygon_lidx(1, parts_n)]);
    encoded_n = 1;
    _dysq0_n = drygon_lslice_i(_dysq0, parts, parts_n, 2, 2147483647);
    {
        int p;
        int _dyi2 = 0;
        while (_dyi2 < _dysq0_n) {
            p = _dysq0[_dyi2];
            if ((p < 128)) {
                if (encoded_n >= encoded_cap) { encoded = (void*)drygon_slot_grow((void*)encoded, &encoded_cap, encoded_n + 1, (int)sizeof(*encoded)); }
                encoded[encoded_n] = p;
                encoded_n = encoded_n + 1;
            }
            else {
                                chunks_n = 0;
                v = p;
                while (v) {
                    if (chunks_n >= chunks_cap) { chunks = (void*)drygon_slot_grow((void*)chunks, &chunks_cap, chunks_n + 1, (int)sizeof(*chunks)); }
                    chunks[chunks_n] = (v & 0x7f);
                    chunks_n = chunks_n + 1;
                    v >>= 7;
                }
                drygon_lrev_int(chunks, chunks_n);
                {
                    int c;
                    int i;
                    int _dyi3 = 0;
                    while (_dyi3 < chunks_n) {
                        i = _dyi3;
                        c = chunks[_dyi3];
                        if ((i < (chunks_n - 1))) {
                            chunks[(i) < 0 ? chunks_n + (i) : (i)] |= 0x80;
                        }
                        _dyi3 = _dyi3 + 1;
                    }
                }
                { int _xk4 = 0; while (_xk4 < chunks_n) { if (encoded_n >= encoded_cap) { encoded = (void*)drygon_slot_grow((void*)encoded, &encoded_cap, encoded_n + 1, (int)sizeof(*encoded)); }
                encoded[encoded_n] = chunks[_xk4]; encoded_n = encoded_n + 1; _xk4 = _xk4 + 1; } }
                ;
            }
            _dyi2 = _dyi2 + 1;
        }
    }
    _der_oid_out = bytes(encoded);
    return der_tlv(0x06, _der_oid_out);
}
char* der_octet_string(char* b) {
    return der_tlv(0x04, b);
}
char* der_octet_string__0(int b) {
    return der_tlv(0x04, b);
}
char* der_utf8(char* s) {
    return der_tlv(0x0c, s);
}
char* der_bit_string(char* b) {
    return der_tlv__2(0x03, str_concat("'", b));
}
char* der_ctx(int tag_num, int value, int constructed) {
    tag_byte = (((constructed) ? (0xa0) : (0x80)) | tag_num);
    _dylit3[0] = tag_byte;
    return ((bytes(((int[]){tag_byte})) + der_len(drygon_bytes_len(value))) + value);
}
char* der_seq_of(int* items, int items_n) {
    return der_seq(drygon_join("", (char**)0, 0));
}
char* der_set(int* items, int items_n) {
    return der_tlv__2(0x31, drygon_join("", (char**)0, 0));
}
char* build_policy(Path* driver_path, Path* cert_path) {
    driver_bytes = Path_read_bytes(driver_path);
    driver_hash_sha256 = drygon_hash("sha256", driver_bytes, 0);
    cert_bytes = Path_read_bytes(cert_path);
    cert_hash_sha256 = drygon_hash("sha256", cert_bytes, 0);
    PLATFORM_ID = drygon_fromhex("2E07F7E4944C49D7BF769ACB22CF4F4C");
    signer = der_seq__0((der_utf8("HNSW-GE Test Driver Signing") + der_ctx(1, der_octet_string(cert_bytes), 0)));
    file_rule = der_seq(((der_utf8("ID_ALLOW_HNSWGE_DRIVER") + der_utf8("HnswGeAudio Driver")) + der_seq(der_octet_string(driver_hash_sha256))));
    signing_scenario = der_seq(str_concat(der_int(0), der_seq(der_seq(der_int(0)))));
    OPTION_ENABLED = 0x0001;
    OPTION_DISABLED = 0x0000;
    OPTION_TYPE_UMCI = 0x0001;
    OPTION_TYPE_BOOTMENU = 0x0010;
    OPTION_TYPE_WHQL = 0x0002;
    OPTION_TYPE_MS_INTERNAL = 0x0003;
    OPTION_TYPE_ALLOW_SUPPL = 0x0007;
    OPTION_TYPE_FLIGHT = 0x000a;
    drygon_rl_n = drygon_rl_n;
    rules = der_seq__0((((((rule_option(OPTION_TYPE_UMCI, OPTION_ENABLED) + rule_option(OPTION_TYPE_BOOTMENU, OPTION_ENABLED)) + rule_option(OPTION_TYPE_WHQL, OPTION_DISABLED)) + rule_option(OPTION_TYPE_MS_INTERNAL, OPTION_ENABLED)) + rule_option(OPTION_TYPE_ALLOW_SUPPL, OPTION_ENABLED)) + rule_option(OPTION_TYPE_FLIGHT, OPTION_ENABLED)));
    content = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(der_int(0x0a00), der_octet_string__0(PLATFORM_ID)), der_ctx(1, rules, 1)), der_ctx(2, der_seq__0(signer), 1)), der_ctx(3, der_seq__0(file_rule), 1)), der_ctx(4, der_seq__0(signing_scenario), 1)), der_int(1));
    pkcs7_signed_oid = drygon_fromhex("2A864886F70D010702");
    policy = der_seq((der_tlv(0x06, pkcs7_signed_oid) + der_ctx(0, der_seq(content), 1)));
    return policy;
}
void main(void) {
    Path driver_path;
    driver_path.__dn = 0;
    Path___init__(&driver_path, "C:\\HNSW-GE\\ccp\\driver_install\\hnswge_driver.sys");
    Path cert_path;
    cert_path.__dn = 0;
    Path___init__(&cert_path, "C:\\HNSW-GE\\ccp\\hnswge_test_cert.cer");
    Path out_path;
    out_path.__dn = 0;
    Path___init__(&out_path, "C:\\HNSW-GE\\ccp\\hnswge_wdac_explicit.cip");
    if ((!Path_exists(&driver_path))) {
        printf("%s\n", str_concat("ERROR: driver not found at ", itoa10(driver_path)));
        sys_exit(1);
    }
    if ((!Path_exists(&cert_path))) {
        printf("%s\n", str_concat("ERROR: cert not found at ", itoa10(cert_path)));
        sys_exit(1);
    }
    policy_bytes = build_policy(&driver_path, &cert_path);
    Path_write_bytes(&out_path, policy_bytes);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("Wrote ", itoa10(out_path)), " ("), itoa10(drygon_bytes_len(policy_bytes))), " bytes)"));
    printf("%s\n", str_concat("Driver SHA256: ", drygon_hash("sha256", Path_read_bytes(&driver_path), 1)));
    printf("%s\n", str_concat("Cert SHA256:   ", drygon_hash("sha256", Path_read_bytes(&cert_path), 1)));
}
char* rule_option(int opt_type, int opt_value) {
    return der_seq__0(drygon_struct_pack("<HH", opt_type, opt_value));
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_Path_suffixes_out = _Path_suffixes_out_buf; }
    {_Path_parts_out = _Path_parts_out_buf; }
    {_Path_iterdir_out = _Path_iterdir_out_buf; }
    {_Path_glob_out = _Path_glob_out_buf; }
    {_Path_rglob_out = _Path_rglob_out_buf; }
    {_der_len_out = _der_len_out_buf; }
    {_der_int_out = _der_int_out_buf; }
    {encoded = encoded_buf; }
    {chunks = chunks_buf; }
    {parts = parts_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_Path_iterdir_parts = _Path_iterdir_parts_buf; }
    {_Path_glob_parts = _Path_glob_parts_buf; }
    {_Path_rglob_parts = _Path_rglob_parts_buf; }
    {_dysq0 = _dysq0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nBuild a WDAC policy binary that:\n1. Keeps HVCI ON (HvciOptions = 1 = Strict Mode)\n2. Keeps Microsoft preproduction signing trust ON\n3. Allows our specific test cert as a signer (kernel + user mode)\n4. Allows our specific driver file by SHA256 hash\n\nThis is a Code Integrity policy (.cip) that adds an EXCEPTION to\nCredential Guard / HVCI for our driver specifically. Deploy via:\n    CiTool --update-policy C:\\HNSW-GE\\ccp\\hnswge_wdac_explicit.cip\n\nThe policy is constructed by hand-coding the ASN.1 DER structure of\nSiPolicy, since the ConfigCI PowerShell cmdlets are limited in this build.\n\nStructure of the policy (simplified):\n    SEQUENCE {\n        OBJECT IDENTIFIER 1.3.6.1.4.1.311.97.1.1  (sipolicy)\n        [1] {\n            VersionEx INTEGER 10.0\n            PlatformID OCTET STRING (16 bytes)\n            Rules [1] {\n                Rule[0] -- enabled:UMCI\n                Rule[1] -- enabled:AdvancedBootOptions\n                Rule[2] -- required:WHQL\n                Rule[3] -- enabled:MicrosoftInternal\n            }\n            Signers [2] {\n                SEQUENCE {\n                    Name UTF8String \"HNSW-GE Test Driver Signing\"\n                    CertRoot CHOICE {\n                        CERTIFICATE BLOB  (SHA256 of cert blob)\n                    }\n                }\n            }\n            FileRules [3] {\n                SEQUENCE {\n                    RuleId UTF8String \"ID_ALLOW_HNSWGE_DRIVER\"\n                    FriendlyName UTF8String \"HnswGeAudio Driver\"\n                    Hash SHA256 (32 bytes)\n                }\n            }\n            SigningScenarios [4] {\n                SEQUENCE {\n                    id 0  -- kernel mode\n                    ProductSigners SEQUENCE {\n                        AllowedSigners SEQUENCE {\n                            signerRef 0\n                        }\n                    }\n                }\n            }\n            HvciOptions INTEGER 1\n        }\n    }\n";
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    if (drygon_streq(__name__, "__main__")) {
        main();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
