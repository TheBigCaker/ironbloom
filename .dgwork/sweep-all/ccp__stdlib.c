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

int SnumTensor(void) { return 0; }
int array(void) { return 0; }
int zeros(void) { return 0; }
int ones(void) { return 0; }
int arange(void) { return 0; }
int dot(void) { return 0; }
int matmul(void) { return 0; }
int sum_(void) { return 0; }
int mean_(void) { return 0; }
int max_(void) { return 0; }
int min_(void) { return 0; }
int argmax_(void) { return 0; }
int argmin_(void) { return 0; }
int silu(void) { return 0; }
int gelu(void) { return 0; }
int softmax(void) { return 0; }
int mat(void) { return 0; }
int uniform(void) { return 0; }
int gauss(void) { return 0; }
int randrange(void) { return 0; }
int shuffle(void) { return 0; }
int seed(void) { return 0; }
int choice(void) { return 0; }
int sample(void) { return 0; }
int random(void) { return 0; }
int ndarray;
int float32;
int float64;
int float16;
int int32;
int int64;
int int8;
int uint8;
int bool_;
int first;
int M;
int N;
int _stack_n;
int data;
int _stack_i;
int j;
int _allclose_i;
int _isclose_i;
int v;
int _tensor_d;
int fh;
int line;
int indent;
char* content;
char* item;
char* key;
int _;
char* val;
int target;
int text;
int s;
int req;
int resp;
int body;
int buf;
int __yaml_scalar_n;

int iterable_n;
int* iterable;

double rtol;
double atol;

int cpython_list_buf[DRYGON_SLOT_CAP]; static int * cpython_list = cpython_list_buf;
static int cpython_list_cap = DRYGON_SLOT_CAP;
int cpython_list_n;
int stack_buf[DRYGON_SLOT_CAP]; static int * stack = stack_buf;
static int stack_cap = DRYGON_SLOT_CAP;
int stack_n;
char* stack_lx[DRYGON_SLOT_CAP];
int stack_k0[DRYGON_SLOT_CAP];
int stack_k1[DRYGON_SLOT_CAP];
char* stack_s0[DRYGON_SLOT_CAP];
char* stack_s1[DRYGON_SLOT_CAP];
int cur_buf[DRYGON_SLOT_CAP]; static int * cur = cur_buf;
static int cur_cap = DRYGON_SLOT_CAP;
int cur_n;
int docs_buf[DRYGON_SLOT_CAP]; static int * docs = docs_buf;
static int docs_cap = DRYGON_SLOT_CAP;
int docs_n;
double flat_buf[DRYGON_SLOT_CAP]; static double * flat = flat_buf;
static int flat_cap = DRYGON_SLOT_CAP;
int flat_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int stack_th0_buf[DRYGON_SLOT_CAP]; static int * stack_th0 = stack_th0_buf;
static int stack_th0_cap = DRYGON_SLOT_CAP;
int stack_th0_n;

int out_k[DRYGON_SLOT_CAP];
int out_v[DRYGON_SLOT_CAP];
int out_n;
int out_kk[DRYGON_SLOT_CAP];
int new_k[DRYGON_SLOT_CAP];
int new_v[DRYGON_SLOT_CAP];
int new_n;
int new_kk[DRYGON_SLOT_CAP];
char* kwargs_k[DRYGON_SLOT_CAP];
int kwargs_v[DRYGON_SLOT_CAP];
int kwargs_n;
int kwargs_kk[DRYGON_SLOT_CAP];
char* _load_d_k[DRYGON_SLOT_CAP];
int _load_d_v[DRYGON_SLOT_CAP];
int _load_d_n;
int _load_d_kk[DRYGON_SLOT_CAP];
char* kw_k[DRYGON_SLOT_CAP];
int kw_v[DRYGON_SLOT_CAP];
int kw_n;
int kw_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int flat_k[DRYGON_SLOT_CAP];
double flat_v[DRYGON_SLOT_CAP];
int flat_n;
int flat_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
int _dylit1[2];
int _dylit2[2];
int _dylit3[3];

static int _NoGrad_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct _NoGrad {
    char* __dk[64];
    char* __dv[64];
    int __dn;
} _NoGrad;
static void _NoGrad___enter__(_NoGrad* self) {
    /* pass */
}
static int _NoGrad___exit__(_NoGrad* self, char* et, char* ev, char* tb) {
    /* pass */
    return 0;
}
static int _Resp_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct _Resp {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* _body;
    int status_code;
} _Resp;
static _Resp _gcs0;
static _Resp _gct0;
static _Resp* _gt10(_Resp v) { _gcs0 = v; return &_gcs0; }
static _Resp* _gt20(_Resp v) { _gct0 = v; return &_gct0; }
static void _Resp___init__(_Resp* self, char* body, int status) {
    self->_body = body;
    self->status_code = status;
}
static int _Resp_json(_Resp* self) {
    /* import */
    return stdjson.loads(self->_body);
}
static char* _Resp_text(_Resp* self) {
    return self->_body;
}
static char* _Resp_content(_Resp* self) {
    return self->_body;
}
static int BaseModel_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct BaseModel {
    char* __dk[64];
    char* __dv[64];
    int __dn;
} BaseModel;
static void BaseModel___post_init__(BaseModel* self) {
    /* pass */
}
static int str_stub_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct str_stub {
    char* __dk[64];
    char* __dv[64];
    int __dn;
} str_stub;
int* shape(int a) {
    if (isinstance(a, SnumTensor)) {
        return a.shape;
    }
    if (0) {
        drygon_rl_n = 1;
        drygon_rlXn = 0;
        drygon_rl[0] = drygon_bytes_len(a);
        return drygon_rl;
    }
    drygon_rl_n = 0;
    drygon_rlXn = 0;
    return drygon_rl;
}
char* dtype(int a) {
    return "float32";
}
int size(int a) {
    if (isinstance(a, SnumTensor)) {
        return a.size;
    }
    return 1;
}
int ndim(int a) {
    if (isinstance(a, SnumTensor)) {
        return a.ndim;
    }
    return 0;
}
int reshape(int a, int* new_shape, int new_shape_n) {
    return a.reshape();
}
int transpose(int a, int* axes, int axes_n) {
    if (isinstance(a, SnumTensor)) {
        return a.transpose();
    }
    pyx_setargs(); pyx_setargsn();
    pyx_addarg("transpose: not implemented for non-SnumTensor");
    py_raise_str("TypeError", "transpose: not implemented for non-SnumTensor");
}
int concatenate(int tensors, int axis) {
    return cygemm_concatenate(tensors);
}
double stack(double tensors, double axis) {
    cpython_list[0] = tensors;
    if ((!(cpython_list_n != 0))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg("stack: empty list");
        py_raise_str("ValueError", "stack: empty list");
    }
    first = cpython_list[drygon_lidx(0, cpython_list_n)];
    M = first.shape[0];
    N = (((first.ndim == 2)) ? (first.shape[1]) : (1));
    _stack_n = cpython_list_n;
    shape = (((first.ndim == 2)) ? (((int[]){_stack_n, M, N})) : (((int[]){_stack_n})));
    data = _arr("f", bytes(((long long)((shape[0] * shape[1])) * (long long)(4))));
    for (_stack_i = (0 - 1); ((_stack_i + 1) < shape[0]); _stack_i = _stack_i) {
        _stack_i = _stack_i + 1;
        for (j = (0 - 1); ((j + 1) < shape[1]); j = j) {
            j = j + 1;
            data[((_stack_i * shape[1]) + j)] = (((j < drygon_bytes_len(cpython_list[(_stack_i) < 0 ? cpython_list_n + (_stack_i) : (_stack_i)].data))) ? (cpython_list[(_stack_i) < 0 ? cpython_list_n + (_stack_i) : (_stack_i)].data[j]) : (0.0));
        }
    }
    return SnumTensor(data);
}
int add(int x, int y) {
    if (isinstance(x, SnumTensor)) {
        return (x + y);
    }
    return (x + y);
}
int multiply(int x, int y) {
    if (isinstance(x, SnumTensor)) {
        return (x * y);
    }
    return (x * y);
}
int allclose(int a, int b) {
    if (((isinstance(a, SnumTensor)) ? (isinstance(b, SnumTensor)) : (isinstance(a, SnumTensor)))) {
        if ((a.shape != b.shape)) {
            return 0;
        }
        for (_allclose_i = (0 - 1); ((_allclose_i + 1) < a.size); _allclose_i = _allclose_i) {
            _allclose_i = _allclose_i + 1;
            if ((a.data[_allclose_i] != b.data[_allclose_i])) {
                return 0;
            }
        }
        return 1;
    }
    return (a == b);
}
int isclose(int a, int b, int rtol, int atol) {
    if (((isinstance(a, SnumTensor)) ? (isinstance(b, SnumTensor)) : (isinstance(a, SnumTensor)))) {
        if ((a.shape != b.shape)) {
            return 0;
        }
        for (_isclose_i = (0 - 1); ((_isclose_i + 1) < a.size); _isclose_i = _isclose_i) {
            _isclose_i = _isclose_i + 1;
            if ((drygon_abs((a.data[_isclose_i] - b.data[_isclose_i])) > (atol + (rtol * drygon_abs(b.data[_isclose_i]))))) {
                return 0;
            }
        }
        return 1;
    }
    return (drygon_abs((a - b)) <= (atol + (rtol * drygon_abs(b))));
}
int no_grad(void) {
    "torch.no_grad() substitute - cygemm doesn't track gradients natively.";
        return ((void*)1);
}
int cuda_is_available(void) {
    return 0;
}
int tensor(int data, char** kwargs_k, int* kwargs_v, int kwargs_n) {
    if (isinstance(data, SnumTensor)) {
        return SnumTensor(drygon_substr(data.data, 0, 2147483647));
    }
    if (isinstance(data, ((int[]){list, tuple}))) {
                flat_n = 0;
        {
            int v;
            int _dyi1 = 0;
            while (_dyi1 < 0) {
                flat[(flat_n) < 0 ? flat_n + (flat_n) : (flat_n)] = (double)(v);
                flat_n = (flat_n + 1);
                _dyi1 = _dyi1 + 1;
            }
        }
        if ((!(flat_n != 0))) {
            pyx_setargs(); pyx_setargsn();
            pyx_addarg("tensor: empty data");
            py_raise_str("ValueError", "tensor: empty data");
        }
        {
            int _tensor_d;
            int _dyi2 = 0;
            while (_dyi2 < data_n) {
                _tensor_d = data[_dyi2];
                /* pass */
                _dyi2 = _dyi2 + 1;
            }
        }
        return SnumTensor(flat);
    }
    if (isinstance(data, _arr)) {
        if ((data.typecode == "f")) {
            return SnumTensor(data);
        }
        return SnumTensor(_arr("f", data));
    }
    pyx_setargs(); pyx_setargsn();
    pyx_addarg(drygon_pfmt("tensor: unsupported data type %r", 0, 2, 0, 0, 0, 0, 0));
    py_raise_str("TypeError", drygon_pfmt("tensor: unsupported data type %r", 0, 2, 0, 0, 0, 0, 0));
}
int from_numpy(int a) {
    "torch.from_numpy replacement.";
    if (isinstance(a, SnumTensor)) {
        return SnumTensor(drygon_substr(a.data, 0, 2147483647));
    }
    if (((isinstance(a, _arr)) ? ((a.typecode == "f")) : (isinstance(a, _arr)))) {
        return SnumTensor(a);
    }
    pyx_setargs(); pyx_setargsn();
    pyx_addarg("from_numpy: need SnumTensor or array.array('f')");
    py_raise_str("TypeError", "from_numpy: need SnumTensor or array.array('f')");
}
int py_long(int x) {
    return x;
}
int py_float(char* x) {
    return drygon_atof(x);
}
double py_float__0(int x) {
    return (double)(x);
}
void save(int obj, int path) {
    "torch.save replacement - dump dataclass / list-of-tensors to pickle.\n\n    Note: cygemm tensors are float32 'f' arrays. We pickle them via a\n    small dict wrapper that round-trips.\n    ";
    /* import */
    if (isinstance(obj, SnumTensor)) {
                fh = dg_open(path, "wb");
{
            pickle.dump(0, fh);
        }
        dg_fdclose(fh);
        return;
    }
        fh = dg_open(path, "wb");
{
        pickle.dump(0, fh);
    }
    dg_fdclose(fh);
}
int load(int path, int map_location) {
    "torch.load replacement.";
    /* import */
        fh = dg_open(path, "rb");
{
        _load_d = pickle.load(fh);
    }
    dg_fdclose(fh);
    if ((drygon_dget_is(_load_d_k, _load_d_v, _load_d_n, "type") == "SnumTensor")) {
        return SnumTensor(drygon_dgeta_is(_load_d_k, _load_d_v, _load_d_n, "data"));
    }
    return drygon_dget_is(_load_d_k, _load_d_v, _load_d_n, "data");
}
int yaml_load(char* text) {
    "Minimal YAML -> Python loader. Supports a tiny subset:\n    - top-level key: value\n    - lists of scalars\n    - numbers, strings (no quotes), booleans, null\n\n    For anything real, write JSON. This is just so legacy code doesn't\n    crash on import.\n    ";
        out_n = 0;
        stack[0] = 0;
    stack_lx[0] = "(0, out)";
    stack_k0[0] = 0;
    stack_k1[0] = out;
    stack_th0_n = 2;
    stack_th0[0] = 0;
    stack_th0[1] = out;
    stack[0] = (int)stack_th0;
    stack_n = 1;
    {
        int line;
        int _dyi3 = 0;
        while (_dyi3 < 0) {
            if ((((!(drygon_slen(line.strip()) != 0))) ? ((!(drygon_slen(line.strip()) != 0))) : (drygon_startswith(line.strip(), "#")))) {
                continue;
            }
            indent = (drygon_bytes_len(line) - drygon_bytes_len(line.lstrip()));
            content = line.strip();
            if (drygon_startswith(content, "- ")) {
                item = drygon_strip(drygon_substr(content, 2, 2147483647));
                cur[0] = stack_k1[(- 1)];
                if ((!1)) {
                                        cur_n = 0;
                    stack[stack_n + (- 1)] = ((int[]){stack_k0[(- 1)], cur});
                }
                if (cur_n >= cur_cap) { cur = (void*)drygon_slot_grow((void*)cur, &cur_cap, cur_n + 1, (int)sizeof(*cur)); }
                cur[cur_n] = (((!drygon_instr(item, ":"))) ? (_yaml_scalar(item)) : (0));
                cur_n = cur_n + 1;
                continue;
            }
            if (drygon_instr(content, ":")) {
                char** _tup1 = drygon_partition(content, ":", 0);
                key = _tup1[0];
                _ = _tup1[1];
                val = _tup1[2];
                key = drygon_strip(key);
                val = drygon_strip(val);
                cur[0] = stack_k1[(- 1)];
                while (((stack) ? ((stack_k0[(- 1)] >= indent)) : (stack))) {
                    stack_n = stack_n - 1;
                }
                target = (((stack_n != 0)) ? (stack_k1[(- 1)]) : (out));
                if ((!(drygon_slen(val) != 0))) {
                                        new_n = 0;
                    target[key] = new;
                    _dylit2[0] = indent;
                    _dylit2[1] = new;
                    stack_k0[stack_n] = indent;
                    stack_k1[stack_n] = new;
                    stack[stack_n] = 0;
                    stack_n = stack_n + 1;
                }
                else {
                    target[key] = _yaml_scalar(val);
                }
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    drygon_rdn = out_n;
    int _drlc = 0;
    while (_drlc < out_n) { drygon_rdk[_drlc] = out_k[_drlc]; drygon_rdvsk[_drlc] = itoa10(out_v[_drlc]); drygon_rdv[_drlc] = out_v[_drlc]; _drlc = _drlc + 1; }
    return 0;
}
int yaml_load__0(int text) {
    "Minimal YAML -> Python loader. Supports a tiny subset:\n    - top-level key: value\n    - lists of scalars\n    - numbers, strings (no quotes), booleans, null\n\n    For anything real, write JSON. This is just so legacy code doesn't\n    crash on import.\n    ";
        out_n = 0;
        stack[0] = 0;
    stack_lx[0] = "(0, out)";
    stack_k0[0] = 0;
    stack_k1[0] = out;
    stack_th0_n = 2;
    stack_th0[0] = 0;
    stack_th0[1] = out;
    stack[0] = (int)stack_th0;
    stack_n = 1;
    {
        int line;
        int _dyi4 = 0;
        while (_dyi4 < 0) {
            if ((((!(drygon_slen(line.strip()) != 0))) ? ((!(drygon_slen(line.strip()) != 0))) : (drygon_startswith(line.strip(), "#")))) {
                continue;
            }
            indent = (drygon_bytes_len(line) - drygon_bytes_len(line.lstrip()));
            content = line.strip();
            if (drygon_startswith(content, "- ")) {
                item = drygon_strip(drygon_substr(content, 2, 2147483647));
                cur[0] = stack_k1[(- 1)];
                if ((!1)) {
                                        cur_n = 0;
                    stack[stack_n + (- 1)] = ((int[]){stack_k0[(- 1)], cur});
                }
                if (cur_n >= cur_cap) { cur = (void*)drygon_slot_grow((void*)cur, &cur_cap, cur_n + 1, (int)sizeof(*cur)); }
                cur[cur_n] = (((!drygon_instr(item, ":"))) ? (_yaml_scalar(item)) : (0));
                cur_n = cur_n + 1;
                continue;
            }
            if (drygon_instr(content, ":")) {
                char** _tup2 = drygon_partition(content, ":", 0);
                key = _tup2[0];
                _ = _tup2[1];
                val = _tup2[2];
                key = drygon_strip(key);
                val = drygon_strip(val);
                cur[0] = stack_k1[(- 1)];
                while (((stack) ? ((stack_k0[(- 1)] >= indent)) : (stack))) {
                    stack_n = stack_n - 1;
                }
                target = (((stack_n != 0)) ? (stack_k1[(- 1)]) : (out));
                if ((!(drygon_slen(val) != 0))) {
                                        new_n = 0;
                    target[key] = new;
                    _dylit2[0] = indent;
                    _dylit2[1] = new;
                    stack_k0[stack_n] = indent;
                    stack_k1[stack_n] = new;
                    stack[stack_n] = 0;
                    stack_n = stack_n + 1;
                }
                else {
                    target[key] = _yaml_scalar(val);
                }
            }
            _dyi4 = _dyi4 + 1;
        }
    }
    drygon_rdn = out_n;
    int _drlc = 0;
    while (_drlc < out_n) { drygon_rdk[_drlc] = out_k[_drlc]; drygon_rdvsk[_drlc] = itoa10(out_v[_drlc]); drygon_rdv[_drlc] = out_v[_drlc]; _drlc = _drlc + 1; }
    return 0;
}
int* _yaml_scalar(char* s) {
    if (((drygon_streq(s, "null")) ? (drygon_streq(s, "null")) : (drygon_streq(s, "~")))) {
        return itoa10(NULL);
    }
    if (((drygon_streq(s, "true")) ? (drygon_streq(s, "true")) : (drygon_streq(s, "True")))) {
        return itoa10(1);
    }
    if (((drygon_streq(s, "false")) ? (drygon_streq(s, "false")) : (drygon_streq(s, "False")))) {
        return itoa10(0);
    }
    pyx_clear();
{
                char* _ryv = itoa10(drygon_int_ck(s));
        if (pyx_pendq()) goto _pyxL0;
                return _ryv;
        if (pyx_pendq()) goto _pyxL0;
        except(ValueError, TypeError);
        if (pyx_pendq()) goto _pyxL0;
        ;
        if (pyx_pendq()) goto _pyxL0;
        /* pass */
        if (pyx_pendq()) goto _pyxL0;
        pyx_clear();
{
                        char* _ryv = ftoa(drygon_dbits(drygon_atof(s)));
            if (pyx_pendq()) goto _pyxL1;
                                    return _ryv;
            if (pyx_pendq()) goto _pyxL1;
            except(ValueError, TypeError);
            if (pyx_pendq()) goto _pyxL1;
            ;
            if (pyx_pendq()) goto _pyxL1;
            /* pass */
            if (pyx_pendq()) goto _pyxL1;
            if (((drygon_startswith(s, "\"")) ? (drygon_endswith(s, "\"")) : (drygon_startswith(s, "\"")))) {
                                char* _ryv = drygon_substr(s, 1, (- 1));
                if (pyx_pendq()) goto _pyxL1;
                                                return _ryv;
            }
            if (pyx_pendq()) goto _pyxL1;
            if (((drygon_startswith(s, "'")) ? (drygon_endswith(s, "'")) : (drygon_startswith(s, "'")))) {
                                char* _ryv = drygon_substr(s, 1, (- 1));
                if (pyx_pendq()) goto _pyxL1;
                                                return _ryv;
            }
            if (pyx_pendq()) goto _pyxL1;
                        char* _ryv = s;
            if (pyx_pendq()) goto _pyxL1;
                                    return _ryv;
            if (pyx_pendq()) goto _pyxL1;
        }
        _pyxL1: ;
        if (pyx_pendq()) goto _pyxL0;
                int yaml_dump(int obj) {
            "Minimal YAML emitter. Just dumps JSON.";
            /* import */
                        int _ryv = json.dumps(obj);
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
                int safe_load(int stream_or_text) {
            if (0) {
                text = stream_or_text.read();
            }
            else {
                text = stream_or_text;
            }
                        int _ryv = yaml_load__0(text);
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
                int* safe_load_all(int stream_or_text) {
                        docs_n = 0;
            text = ((0) ? (stream_or_text.read()) : (stream_or_text));
            drygon_rl_n = 1;
            drygon_rl[0] = yaml_load__0(text);
            return drygon_rl;
        }
        if (pyx_pendq()) goto _pyxL0;
                int safe_dump(int obj, int stream) {
            s = yaml_dump(obj);
            if ((stream != 0)) {
                stream.write(s);
                                int _ryv = NULL;
                if (pyx_pendq()) goto _pyxL0;
                                return _ryv;
            }
                        int _ryv = s;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
                int requests_get(int url, char** kwargs_k, int* kwargs_v, int kwargs_n) {
            /* import */
            req = urllib.request.Request(url);
            {
                resp = urllib.request.urlopen(req);
{
                                        int _ryv = ((void*)1);
                    if (pyx_pendq()) goto _pyxL0;
                                        return _ryv;
                }
            }
        }
        if (pyx_pendq()) goto _pyxL0;
                int requests_post(int url, int json, int data, char** kwargs_k, int* kwargs_v, int kwargs_n) {
            /* import */
            body = (((json != 0)) ? (stdjson.dumps(json).encode()) : (data));
            req = urllib.request.Request(url);
            if ((json != 0)) {
                req.add_header("Content-Type", "application/json");
            }
            {
                resp = urllib.request.urlopen(req);
{
                                        int _ryv = ((void*)1);
                    if (pyx_pendq()) goto _pyxL0;
                                        return _ryv;
                }
            }
        }
        if (pyx_pendq()) goto _pyxL0;
                if (pyx_pendq()) goto _pyxL0;
                if (pyx_pendq()) goto _pyxL0;
                int Field(int default, int default_factory, char** kw_k, int* kw_v, int kw_n) {
            if ((default_factory != 0)) {
                                int _ryv = default_factory();
                if (pyx_pendq()) goto _pyxL0;
                                return _ryv;
            }
                        int _ryv = default;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
                if (pyx_pendq()) goto _pyxL0;
                int frombuffer(int* args, int args_n, char** kwargs_k, int* kwargs_v, int kwargs_n) {
            "numpy.frombuffer replacement: read bytes as float array of given length.";
            buf = args[drygon_lidx(0, args_n)];
            if ((!isinstance(buf, ((int[]){bytes, bytearray, memoryview})))) {
                pyx_setargs(); pyx_setargsn();
                pyx_addarg("frombuffer: need bytes-like object");
                py_raise_str("TypeError", "frombuffer: need bytes-like object");
            }
            __yaml_scalar_n = (drygon_dhas_s(kwargs_k, kwargs_n, "count") ? drygon_dget_is(kwargs_k, kwargs_v, kwargs_n, "count") : drygon_floordiv(drygon_bytes_len(buf), 4));
            flat[0] = _arr("f", bytes(drygon_substr(buf, 0, ((long long)(__yaml_scalar_n) * (long long)(4)))));
                        int _ryv = SnumTensor(flat);
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
}
char* _yaml_scalar__0(int s) {
    if (((drygon_streq(s, "null")) ? (drygon_streq(s, "null")) : (drygon_streq(s, "~")))) {
        return itoa10(NULL);
    }
    if (((drygon_streq(s, "true")) ? (drygon_streq(s, "true")) : (drygon_streq(s, "True")))) {
        return itoa10(1);
    }
    if (((drygon_streq(s, "false")) ? (drygon_streq(s, "false")) : (drygon_streq(s, "False")))) {
        return itoa10(0);
    }
    pyx_clear();
{
                double _ryv = itoa10(drygon_int_ck(s));
        if (pyx_pendq()) goto _pyxL2;
                return _ryv;
        if (pyx_pendq()) goto _pyxL2;
        except(ValueError, TypeError);
        if (pyx_pendq()) goto _pyxL2;
        ;
        if (pyx_pendq()) goto _pyxL2;
        /* pass */
        if (pyx_pendq()) goto _pyxL2;
        pyx_clear();
{
                        double _ryv = ftoa(drygon_dbits(drygon_atof(s)));
            if (pyx_pendq()) goto _pyxL3;
                                    return _ryv;
            if (pyx_pendq()) goto _pyxL3;
            except(ValueError, TypeError);
            if (pyx_pendq()) goto _pyxL3;
            ;
            if (pyx_pendq()) goto _pyxL3;
            /* pass */
            if (pyx_pendq()) goto _pyxL3;
            if (((drygon_startswith(s, "\"")) ? (drygon_endswith(s, "\"")) : (drygon_startswith(s, "\"")))) {
                                double _ryv = drygon_substr(s, 1, (- 1));
                if (pyx_pendq()) goto _pyxL3;
                                                return _ryv;
            }
            if (pyx_pendq()) goto _pyxL3;
            if (((drygon_startswith(s, "'")) ? (drygon_endswith(s, "'")) : (drygon_startswith(s, "'")))) {
                                double _ryv = drygon_substr(s, 1, (- 1));
                if (pyx_pendq()) goto _pyxL3;
                                                return _ryv;
            }
            if (pyx_pendq()) goto _pyxL3;
                        double _ryv = s;
            if (pyx_pendq()) goto _pyxL3;
                                    return _ryv;
            if (pyx_pendq()) goto _pyxL3;
        }
        _pyxL3: ;
        if (pyx_pendq()) goto _pyxL2;
                int yaml_dump(int obj) {
            "Minimal YAML emitter. Just dumps JSON.";
            /* import */
                        int _ryv = json.dumps(obj);
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
                int safe_load(int stream_or_text) {
            if (0) {
                text = stream_or_text.read();
            }
            else {
                text = stream_or_text;
            }
                        int _ryv = yaml_load__0(text);
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
                int* safe_load_all(int stream_or_text) {
                        docs_n = 0;
            text = ((0) ? (stream_or_text.read()) : (stream_or_text));
            drygon_rl_n = 1;
            drygon_rl[0] = yaml_load__0(text);
            return drygon_rl;
        }
        if (pyx_pendq()) goto _pyxL2;
                int safe_dump(int obj, int stream) {
            s = yaml_dump(obj);
            if ((stream != 0)) {
                stream.write(s);
                                int _ryv = NULL;
                if (pyx_pendq()) goto _pyxL2;
                                return _ryv;
            }
                        int _ryv = s;
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
                int requests_get(int url, char** kwargs_k, int* kwargs_v, int kwargs_n) {
            /* import */
            req = urllib.request.Request(url);
            {
                resp = urllib.request.urlopen(req);
{
                                        int _ryv = ((void*)1);
                    if (pyx_pendq()) goto _pyxL2;
                                        return _ryv;
                }
            }
        }
        if (pyx_pendq()) goto _pyxL2;
                int requests_post(int url, int json, int data, char** kwargs_k, int* kwargs_v, int kwargs_n) {
            /* import */
            body = (((json != 0)) ? (stdjson.dumps(json).encode()) : (data));
            req = urllib.request.Request(url);
            if ((json != 0)) {
                req.add_header("Content-Type", "application/json");
            }
            {
                resp = urllib.request.urlopen(req);
{
                                        int _ryv = ((void*)1);
                    if (pyx_pendq()) goto _pyxL2;
                                        return _ryv;
                }
            }
        }
        if (pyx_pendq()) goto _pyxL2;
                if (pyx_pendq()) goto _pyxL2;
                if (pyx_pendq()) goto _pyxL2;
                int Field(int default, int default_factory, char** kw_k, int* kw_v, int kw_n) {
            if ((default_factory != 0)) {
                                int _ryv = default_factory();
                if (pyx_pendq()) goto _pyxL2;
                                return _ryv;
            }
                        int _ryv = default;
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
                if (pyx_pendq()) goto _pyxL2;
                int frombuffer(int* args, int args_n, char** kwargs_k, int* kwargs_v, int kwargs_n) {
            "numpy.frombuffer replacement: read bytes as float array of given length.";
            buf = args[drygon_lidx(0, args_n)];
            if ((!isinstance(buf, ((int[]){bytes, bytearray, memoryview})))) {
                pyx_setargs(); pyx_setargsn();
                pyx_addarg("frombuffer: need bytes-like object");
                py_raise_str("TypeError", "frombuffer: need bytes-like object");
            }
            __yaml_scalar_n = (drygon_dhas_s(kwargs_k, kwargs_n, "count") ? drygon_dget_is(kwargs_k, kwargs_v, kwargs_n, "count") : drygon_floordiv(drygon_bytes_len(buf), 4));
            flat[0] = _arr("f", bytes(drygon_substr(buf, 0, ((long long)(__yaml_scalar_n) * (long long)(4)))));
                        int _ryv = SnumTensor(flat);
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {cpython_list = cpython_list_buf; }
    {stack = stack_buf; }
    {cur = cur_buf; }
    {docs = docs_buf; }
    {flat = flat_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {stack_th0 = stack_th0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nccp.stdlib\n==========\nDrop-in compatible with the small subset of numpy / torch / yaml /\nrequests that your code uses. Pure standard library + array.array('f')\nunderneath. No third-party deps.\n\nSurface:\n  snumblits.ndarray         -> stdlib.SnumTensor  (cygemm.snumblits.SnumTensor)\n  snumblits.array, snumblits.zeros, snumblits.ones, snumblits.arange, snumblits.dot, snumblits.matmul, snumblits.sum,\n  snumblits.mean, snumblits.max, snumblits.min, snumblits.argmax, snumblits.argmin, snumblits.reshape,\n  snumblits.transpose, snumblits.concatenate, snumblits.zeros_like, snumblits.ones_like,\n  snumblits.load, snumblits.save       -> .npz file format, not .npy\n  snumblits.float32, snumblits.int32, ... -> built-in float / int (32-bit cast)\n  snumblits.allclose, snumblits.isclose  -> exact equality on flat vectors\n\n  torch.Tensor       -> stdlib.SnumTensor (same class as above)\n  torch.from_numpy(a) -> SnumTensor(a.data)\n  torch.zeros, torch.ones, torch.arange  -> stdlib equivalents\n  torch.load, torch.save   -> .pt file format with pickle+json header\n\n  yaml.safe_load       -> json.loads if not yaml, else parser\n  yaml.safe_dump       -> json.dumps\n  requests.get/post    -> urllib.request.urlopen + json\n  pydantic.BaseModel   -> dataclass + __post_init__ validators\n\nThis module's purpose is to replace ALL YOUR runtime third-party deps.\nThe goal: `import ccp_stdlib as snumblits` works in place of `import cygemm.snumblits as snumblits`\nfor everything cygemm-related.\n";
    /* import */
    /* import */
    ndarray = SnumTensor;
    float32 = py_float;
    float64 = py_float;
    float16 = py_float;
    int32 = int;
    int64 = int;
    int8 = int;
    uint8 = int;
    bool_ = bool;
    /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
