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

int Dict(void) { return 0; }
int Any(void) { return 0; }
int List(void) { return 0; }
int Callable(void) { return 0; }
int Optional(void) { return 0; }
int _instance;
int i;
int registry;
int provider_name;
int provider;

int iterable_n;
int* iterable;

double _SenryuuDragonProvider_proce_state;
double _UrokomaDragonProvider_proce_state;
double _SouryuuDragonProvider_proce_state;
double bb;
double _RyujinDragonProvider_proces_state;

int _SenryuuDragonProvider_proce_res_buf[DRYGON_SLOT_CAP]; static int * _SenryuuDragonProvider_proce_res = _SenryuuDragonProvider_proce_res_buf;
static int _SenryuuDragonProvider_proce_res_cap = DRYGON_SLOT_CAP;
int _SenryuuDragonProvider_proce_res_n;
int _UrokomaDragonProvider_proce_res_buf[DRYGON_SLOT_CAP]; static int * _UrokomaDragonProvider_proce_res = _UrokomaDragonProvider_proce_res_buf;
static int _UrokomaDragonProvider_proce_res_cap = DRYGON_SLOT_CAP;
int _UrokomaDragonProvider_proce_res_n;
int _SouryuuDragonProvider_proce_res_buf[DRYGON_SLOT_CAP]; static int * _SouryuuDragonProvider_proce_res = _SouryuuDragonProvider_proce_res_buf;
static int _SouryuuDragonProvider_proce_res_cap = DRYGON_SLOT_CAP;
int _SouryuuDragonProvider_proce_res_n;
int _RyujinDragonProvider_proces_res_buf[DRYGON_SLOT_CAP]; static int * _RyujinDragonProvider_proces_res = _RyujinDragonProvider_proces_res_buf;
static int _RyujinDragonProvider_proces_res_cap = DRYGON_SLOT_CAP;
int _RyujinDragonProvider_proces_res_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

char* kwargs_k[DRYGON_SLOT_CAP];
double kwargs_v[DRYGON_SLOT_CAP];
int kwargs_n;
int kwargs_kk[DRYGON_SLOT_CAP];
char* payload_k[DRYGON_SLOT_CAP];
double payload_v[DRYGON_SLOT_CAP];
int payload_n;
int payload_kk[DRYGON_SLOT_CAP];
char* result_k[DRYGON_SLOT_CAP];
int result_v[DRYGON_SLOT_CAP];
int result_n;
int result_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _SenryuuDragonProvider_proce_res_k[DRYGON_SLOT_CAP];
double _SenryuuDragonProvider_proce_res_v[DRYGON_SLOT_CAP];
int _SenryuuDragonProvider_proce_res_n;
int _SenryuuDragonProvider_proce_res_kk[DRYGON_SLOT_CAP];
int _UrokomaDragonProvider_proce_res_k[DRYGON_SLOT_CAP];
double _UrokomaDragonProvider_proce_res_v[DRYGON_SLOT_CAP];
int _UrokomaDragonProvider_proce_res_n;
int _UrokomaDragonProvider_proce_res_kk[DRYGON_SLOT_CAP];
int _SouryuuDragonProvider_proce_res_k[DRYGON_SLOT_CAP];
double _SouryuuDragonProvider_proce_res_v[DRYGON_SLOT_CAP];
int _SouryuuDragonProvider_proce_res_n;
int _SouryuuDragonProvider_proce_res_kk[DRYGON_SLOT_CAP];
int _RyujinDragonProvider_proces_res_k[DRYGON_SLOT_CAP];
double _RyujinDragonProvider_proces_res_v[DRYGON_SLOT_CAP];
int _RyujinDragonProvider_proces_res_n;
int _RyujinDragonProvider_proces_res_kk[DRYGON_SLOT_CAP];


static int DragonRuntimeRegistry_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int DragonRuntimeRegistry__instance = NULL;
typedef struct DragonRuntimeRegistry {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _instance;
    char* providers_k[DRYGON_SLOT_CAP];
    int providers_v[DRYGON_SLOT_CAP];
    int providers_n;
} DragonRuntimeRegistry;
static DragonRuntimeRegistry _gcs0;
static DragonRuntimeRegistry _gct0;
static DragonRuntimeRegistry* _gt10(DragonRuntimeRegistry v) { _gcs0 = v; return &_gcs0; }
static DragonRuntimeRegistry* _gt20(DragonRuntimeRegistry v) { _gct0 = v; return &_gct0; }
static int DragonRuntimeRegistry___new__(DragonRuntimeRegistry* self, DragonRuntimeRegistry* cls, long args, char** kwargs_k, double* kwargs_v, int kwargs_n) {
    if ((DragonRuntimeRegistry__instance == 0)) {
        DragonRuntimeRegistry__instance = ((void)0);
        DragonRuntimeRegistry__instance.providers = 0;
    }
    return DragonRuntimeRegistry__instance;
}
static void DragonRuntimeRegistry___init__(DragonRuntimeRegistry* self, long args, char** kwargs_k, double* kwargs_v, int kwargs_n) {
    if ((!0)) {
                self->providers_n = 0;
    }
    if (((args) ? (1) : (args))) {
        ((void)0);
    }
}
static void DragonRuntimeRegistry_register_provider(DragonRuntimeRegistry* self, char* name, long provider) {
    self->providers_n = drygon_dset_is(self->providers_k, self->providers_v, self->providers_n, name, provider);
    printf("%s\n", str_concat(str_concat("Provider '", itoa10(name)), "' registered in DragonRuntime."));
}
static int DragonRuntimeRegistry_get_provider(DragonRuntimeRegistry* self, char* name) {
    return self->providers.get(name);
}
static int SenryuuDragonProvider_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct SenryuuDragonProvider {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* hormones_k[DRYGON_SLOT_CAP];
    double hormones_v[DRYGON_SLOT_CAP];
    int hormones_n;
} SenryuuDragonProvider;
static SenryuuDragonProvider _gcs1;
static SenryuuDragonProvider _gct1;
static SenryuuDragonProvider* _gt11(SenryuuDragonProvider v) { _gcs1 = v; return &_gcs1; }
static SenryuuDragonProvider* _gt21(SenryuuDragonProvider v) { _gct1 = v; return &_gct1; }
static void SenryuuDragonProvider___init__(SenryuuDragonProvider* self) {
        self->hormones_n = 0;
    self->hormones_k[self->hormones_n] = "dopamine";
    self->hormones_v[self->hormones_n] = 0.5;
    self->hormones_n = self->hormones_n + 1;
    self->hormones_k[self->hormones_n] = "serotonin";
    self->hormones_v[self->hormones_n] = 0.5;
    self->hormones_n = self->hormones_n + 1;
    self->hormones_k[self->hormones_n] = "cortisol";
    self->hormones_v[self->hormones_n] = 0.2;
    self->hormones_n = self->hormones_n + 1;
    for (i = (drygon_bytes_len(self->hormones) - 1); ((i + 1) < 48); i = i) {
        i = i + 1;
        self->hormones_n = drygon_dset_ds(self->hormones_k, self->hormones_v, self->hormones_n, str_concat("hormone_", itoa10(i)), 0.5);
    }
}
static int SenryuuDragonProvider_process(SenryuuDragonProvider* self, char** payload_k, double* payload_v, int payload_n) {
    _SenryuuDragonProvider_proce_state = drygon_dgeta_ds(payload_k, payload_v, payload_n, "state");
    _SenryuuDragonProvider_proce_res[0] = drygon_dgeta_ds(payload_k, payload_v, payload_n, "resonance");
    if ((_SenryuuDragonProvider_proce_state == "GENERATOR")) {
        _SenryuuDragonProvider_proce_res[drygon_lidx(0, _SenryuuDragonProvider_proce_res_n)] += (drygon_dget_ds(self->hormones_k, self->hormones_v, self->hormones_n, "dopamine") * 0.1);
    }
    drygon_rdn = 2;
    drygon_rdk[0] = "output_resonance";
    drygon_rdv[0] = _SenryuuDragonProvider_proce_res;
    drygon_rdk[1] = "result";
    drygon_rdv[1] = str_concat("Senryuu executed ", ftoa(drygon_dbits(_SenryuuDragonProvider_proce_state)));
    return 0;
}
static int UrokomaDragonProvider_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct UrokomaDragonProvider {
    char* __dk[64];
    char* __dv[64];
    int __dn;
} UrokomaDragonProvider;
static UrokomaDragonProvider _gcs2;
static UrokomaDragonProvider _gct2;
static UrokomaDragonProvider* _gt12(UrokomaDragonProvider v) { _gcs2 = v; return &_gcs2; }
static UrokomaDragonProvider* _gt22(UrokomaDragonProvider v) { _gct2 = v; return &_gct2; }
static int UrokomaDragonProvider_process(UrokomaDragonProvider* self, char** payload_k, double* payload_v, int payload_n) {
    _UrokomaDragonProvider_proce_state = drygon_dgeta_ds(payload_k, payload_v, payload_n, "state");
    _UrokomaDragonProvider_proce_res[0] = drygon_dgeta_ds(payload_k, payload_v, payload_n, "resonance");
    if ((_UrokomaDragonProvider_proce_state == "PLANNER")) {
        _UrokomaDragonProvider_proce_res[drygon_lidx(3, _UrokomaDragonProvider_proce_res_n)] *= 1.05;
    }
    drygon_rdn = 2;
    drygon_rdk[0] = "output_resonance";
    drygon_rdv[0] = _UrokomaDragonProvider_proce_res;
    drygon_rdk[1] = "result";
    drygon_rdv[1] = str_concat("Urokoma executed ", ftoa(drygon_dbits(_UrokomaDragonProvider_proce_state)));
    return 0;
}
static int SouryuuDragonProvider_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct SouryuuDragonProvider {
    char* __dk[64];
    char* __dv[64];
    int __dn;
} SouryuuDragonProvider;
static SouryuuDragonProvider _gcs3;
static SouryuuDragonProvider _gct3;
static SouryuuDragonProvider* _gt13(SouryuuDragonProvider v) { _gcs3 = v; return &_gcs3; }
static SouryuuDragonProvider* _gt23(SouryuuDragonProvider v) { _gct3 = v; return &_gct3; }
static int SouryuuDragonProvider_process(SouryuuDragonProvider* self, char** payload_k, double* payload_v, int payload_n) {
    _SouryuuDragonProvider_proce_state = drygon_dgeta_ds(payload_k, payload_v, payload_n, "state");
    _SouryuuDragonProvider_proce_res[0] = drygon_dgeta_ds(payload_k, payload_v, payload_n, "resonance");
    bb = drygon_dgeta_ds(payload_k, payload_v, payload_n, "blackboard");
    if ((_SouryuuDragonProvider_proce_state == "FUZZY")) {
        _SouryuuDragonProvider_proce_res[drygon_lidx(6, _SouryuuDragonProvider_proce_res_n)] += 0.2;
        bb.set("valence", _SouryuuDragonProvider_proce_res[drygon_lidx(6, _SouryuuDragonProvider_proce_res_n)]);
    }
    drygon_rdn = 2;
    drygon_rdk[0] = "output_resonance";
    drygon_rdv[0] = _SouryuuDragonProvider_proce_res;
    drygon_rdk[1] = "result";
    drygon_rdv[1] = str_concat("Souryuu executed ", ftoa(drygon_dbits(_SouryuuDragonProvider_proce_state)));
    return 0;
}
static int RyujinDragonProvider_clsid = 104;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct RyujinDragonProvider {
    char* __dk[64];
    char* __dv[64];
    int __dn;
} RyujinDragonProvider;
static RyujinDragonProvider _gcs4;
static RyujinDragonProvider _gct4;
static RyujinDragonProvider* _gt14(RyujinDragonProvider v) { _gcs4 = v; return &_gcs4; }
static RyujinDragonProvider* _gt24(RyujinDragonProvider v) { _gct4 = v; return &_gct4; }
static int RyujinDragonProvider_process(RyujinDragonProvider* self, char** payload_k, double* payload_v, int payload_n) {
    _RyujinDragonProvider_proces_state = drygon_dgeta_ds(payload_k, payload_v, payload_n, "state");
    _RyujinDragonProvider_proces_res[0] = drygon_dgeta_ds(payload_k, payload_v, payload_n, "resonance");
    if ((_RyujinDragonProvider_proces_state == "MEMORY")) {
        _RyujinDragonProvider_proces_res[drygon_lidx(11, _RyujinDragonProvider_proces_res_n)] *= 0.9;
    }
    drygon_rdn = 2;
    drygon_rdk[0] = "output_resonance";
    drygon_rdv[0] = _RyujinDragonProvider_proces_res;
    drygon_rdk[1] = "result";
    drygon_rdv[1] = str_concat("Ryujin executed ", ftoa(drygon_dbits(_RyujinDragonProvider_proces_state)));
    return 0;
}
int create_default_dragon_registry(void) {
    return registry;
}
int scriptograph_execute_dragon_step(char** kwargs_k, double* kwargs_v, int kwargs_n) {
    "Executes the specific state logic inside the resolved Dragon provider.";
    provider_name = drygon_dget_ds(kwargs_k, kwargs_v, kwargs_n, "provider_name");
    payload = (drygon_dhas_s(kwargs_k, kwargs_n, "payload") ? drygon_dget_ds(kwargs_k, kwargs_v, kwargs_n, "payload") : 0);
    provider = registry.get_provider(provider_name);
    if (((provider) ? (0) : (provider))) {
                { int _drc = provider.process(payload); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn && _drl < 64) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        drygon_rdn = 1;
        drygon_rdk[0] = "event";
        drygon_rdv[0] = result;
        return 0;
    }
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
    drygon_rdn = 1;
    drygon_rdk[0] = "event";
    drygon_rdv[0] = 0;
    return 0;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_SenryuuDragonProvider_proce_res = _SenryuuDragonProvider_proce_res_buf; }
    {_UrokomaDragonProvider_proce_res = _UrokomaDragonProvider_proce_res_buf; }
    {_SouryuuDragonProvider_proce_res = _SouryuuDragonProvider_proce_res_buf; }
    {_RyujinDragonProvider_proces_res = _RyujinDragonProvider_proces_res_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    DragonRuntimeRegistry registry;
    registry.providers_n = 0;
    registry.__dn = 0;
    DragonRuntimeRegistry___init__(&registry);
    DragonRuntimeRegistry_register_provider(&registry, "senryuu", ((void*)1));
    DragonRuntimeRegistry_register_provider(&registry, "urokoma", ((void*)1));
    DragonRuntimeRegistry_register_provider(&registry, "souryuu", ((void*)1));
    DragonRuntimeRegistry_register_provider(&registry, "ryujin", ((void*)1));
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
