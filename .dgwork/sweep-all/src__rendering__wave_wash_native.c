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
int array(void) { return 0; }
int Any(void) { return 0; }
int Dict(void) { return 0; }
int Optional(void) { return 0; }
int Tuple(void) { return 0; }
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
int _ROOT;
int _load_attempted;
int _STATS_SLOTS;
char* env;
int name;
int _lib;
int path;
int __load_lib;
int _abi_version_lib;
int _strings_per_node_lib;
int _wash_field_lib;
int n_strings;
int want;
int floats;
int cfield;
int out;
int stats;
int rc;

int iterable_n;
int* iterable;

double threshold;
double _PEAK_SCALE;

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
char* _LIB_NAMES_buf[DRYGON_SLOT_CAP]; static char* * _LIB_NAMES = _LIB_NAMES_buf;
static int _LIB_NAMES_cap = DRYGON_SLOT_CAP;
int _LIB_NAMES_n;
int paths_buf[DRYGON_SLOT_CAP]; static int * paths = paths_buf;
static int paths_cap = DRYGON_SLOT_CAP;
int paths_n;
int paths_oc0[DRYGON_SLOT_CAP];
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

char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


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
int* _candidate_paths(void) {
        paths_n = 0;
    env = drygon_dget_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_WAVE_LIB");
    if ((drygon_slen(env) != 0)) {
        paths_oc0[paths_n] = env;
        paths[paths_n] = 0;
        paths_n = paths_n + 1;
    }
    {
        char* name;
        int _dyi1 = 0;
        while (_dyi1 < _LIB_NAMES_n) {
            name = _LIB_NAMES[_dyi1];
            if (paths_n >= paths_cap) { paths = (void*)drygon_slot_grow((void*)paths, &paths_cap, paths_n + 1, (int)sizeof(*paths)); }
            paths[paths_n] = drygon_pdiv((double)(drygon_pdiv((double)(drygon_pdiv((double)(drygon_pdiv((double)(_ROOT), (double)("src"))), (double)("native"))), (double)("build"))), (double)(name));
            paths_n = paths_n + 1;
            _dyi1 = _dyi1 + 1;
        }
    }
    drygon_rl_n = paths_n;
    int _drlc = 0;
    while (_drlc < paths_n) { drygon_rl[_drlc] = paths[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
long _load(void) {
    if (_load_attempted) {
        return _lib;
    }
    _load_attempted = 1;
    _candidate_paths();
    { int path; int _gi = 0;
        while (_gi < drygon_rl_n) { path = drygon_rl[_gi];
{
            if ((!path.exists())) {
                continue;
            }
            pyx_clear();
{
                __load_lib = ctypes.CDLL(itoa10(path));
                if (pyx_pendq()) goto _pyxL0;
            }
            _pyxL0: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
pyx_clear();
{
                continue;
            }
}
            __load_lib.hnswge_wave_abi.restype = ctypes.c_int;
            __load_lib.hnswge_wave_strings.restype = ctypes.c_int;
            __load_lib.hnswge_wash_voxels.restype = ctypes.c_int;
            __load_lib.hnswge_wash_voxels.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.c_int, ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
            _lib = __load_lib;
            return _lib;
        }
        _gi = _gi + 1; }
    }
    return NULL;
}
int available(void) {
    "True when the native wave wash library has been built and loaded.";
    return (_load() != 0);
}
int abi_version(void) {
    _abi_version_lib = _load();
    return ((_abi_version_lib) ? (_abi_version_lib.hnswge_wave_abi()) : (0));
}
int strings_per_node(void) {
    _strings_per_node_lib = _load();
    return ((_strings_per_node_lib) ? (_strings_per_node_lib.hnswge_wave_strings()) : (12));
}
int* wash_field(double field, double n_nodes, double width, double height, double threshold) {
    "Wash a packed field (n_nodes * 12 floats) into RGB8 bytes.\n\n    Returns (rgb_bytes, stats) or None when the native library is unavailable.\n    stats keys: prims, taps, splats, pixels, peak (a float, the frame's peak\n    energy -- 0..1 for a field wash, larger when energies sum) and dropped\n    (primitives the allocator refused: there is no fixed primitive ceiling).\n    ";
    _wash_field_lib = _load();
    if ((((((((_wash_field_lib == 0)) ? ((_wash_field_lib == 0)) : ((n_nodes <= 0)))) ? ((((_wash_field_lib == 0)) ? ((_wash_field_lib == 0)) : ((n_nodes <= 0)))) : ((width <= 0)))) ? ((((((_wash_field_lib == 0)) ? ((_wash_field_lib == 0)) : ((n_nodes <= 0)))) ? ((((_wash_field_lib == 0)) ? ((_wash_field_lib == 0)) : ((n_nodes <= 0)))) : ((width <= 0)))) : ((height <= 0)))) {
        return NULL;
    }
    n_strings = _wash_field_lib.hnswge_wave_strings();
    want = (n_nodes * n_strings);
    if (((isinstance(field, array)) ? ((field.typecode == "f")) : (isinstance(field, array)))) {
        floats = field;
    }
    else {
        floats = array("f", field);
    }
    if ((drygon_bytes_len(floats) >= want)) {
        floats = drygon_substr(floats, 0, want);
    }
    else {
        floats = array("f", (floats + ((int)drygon_alloc(256))));
    }
    cfield = (ctypes.c_float * want)();
    out = (ctypes.c_ubyte * ((long long)((width * height)) * (long long)(3)))();
    stats = (ctypes.c_long * _STATS_SLOTS)();
    rc = _wash_field_lib.hnswge_wash_voxels(cfield, n_nodes, (double)(threshold), width, height, out, stats);
    if ((rc != 0)) {
        return NULL;
    }
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = bytes(out);
    drygon_rl[1] = 0;
    return drygon_rl;
}
static Path* _obg0(int i) { _gct0._s = paths_oc0[i]; return &_gct0; }

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_Path_suffixes_out = _Path_suffixes_out_buf; }
    {_Path_parts_out = _Path_parts_out_buf; }
    {_Path_iterdir_out = _Path_iterdir_out_buf; }
    {_Path_glob_out = _Path_glob_out_buf; }
    {_Path_rglob_out = _Path_rglob_out_buf; }
    {_LIB_NAMES = _LIB_NAMES_buf; }
    {paths = paths_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_Path_iterdir_parts = _Path_iterdir_parts_buf; }
    {_Path_glob_parts = _Path_glob_parts_buf; }
    {_Path_rglob_parts = _Path_rglob_parts_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "ctypes binding for the native HNSW-GE wave wash engine (src/native).\n\nThe renderer itself is C: tap_gemm.c, wavector.c, tapsor.c, wave_wash.c and\nnative_fb.c compiled into libhnswge_wave.so. This module only hands the packed\n12-string field across the ABI boundary; it does no math and holds no pixels.\n\nBuild the library first:\n\n    make -f src/native/Makefile\n";
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    /* import */
    /* import */
    _ROOT = (Path___init__(&_gcs0, __file__), Path_resolve(&_gcs0)).parents[2];
    if (1 > _LIB_NAMES_cap) { _LIB_NAMES = (void*)drygon_slot_grow((void*)_LIB_NAMES, &_LIB_NAMES_cap, 1, (int)sizeof(*_LIB_NAMES)); }
    _LIB_NAMES[0] = "libhnswge_wave.so";
    if (2 > _LIB_NAMES_cap) { _LIB_NAMES = (void*)drygon_slot_grow((void*)_LIB_NAMES, &_LIB_NAMES_cap, 2, (int)sizeof(*_LIB_NAMES)); }
    _LIB_NAMES[1] = "libhnswge_wave.dylib";
    if (3 > _LIB_NAMES_cap) { _LIB_NAMES = (void*)drygon_slot_grow((void*)_LIB_NAMES, &_LIB_NAMES_cap, 3, (int)sizeof(*_LIB_NAMES)); }
    _LIB_NAMES[2] = "hnswge_wave.dll";
    _LIB_NAMES_n = 3;
    long _lib[ctypes];
    _load_attempted = 0;
    _PEAK_SCALE = 1000000.0;
    _STATS_SLOTS = 6;
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
