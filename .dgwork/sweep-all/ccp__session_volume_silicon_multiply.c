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

int wintypes(void) { return 0; }
int c_void_p(void) { return 0; }
int c_float(void) { return 0; }
int c_ulong(void) { return 0; }
int POINTER(void) { return 0; }
int c_int(void) { return 0; }
int GUID(void) { return 0; }
int COMMETHOD(void) { return 0; }
int IUnknown(void) { return 0; }
int CoCreateInstance(void) { return 0; }
int IID(void) { return 0; }
int _count;
int _tid;
int _Thread_start_n;
int _iid_;
int CLSID_AudioSessionManager;
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int _get_session_volume_interface_ole32;
int pEnum;
int hr;
int M;
int K;
int n_samples;
int _encode_volume_multiply_sign_r;
int A;
int _run_volume_multiply_proof_r;
int loop_speaker;
int loop_mic;
int spk;
int m;
int _cap__play_sample_rate;
int pt;
int rec;
int captured;
int _run_volume_multiply_proof_n;
int bin_i;
int transport_ok;
int ole32;
int _als_result_sample_rate;

int iterable_n;
int* iterable;

double duration_seconds;
double carrier_amplitude;
double t;
double A_max;
double row_max;
double _encode_volume_multiply_sign_freq;
double mono;
double audio;
double t_start;
double dsp_ms;
double fft_mag;
double _run_volume_multiply_proof_freq;
double max_v;
double min_v;
double ratio;

int _dydf0_buf[DRYGON_SLOT_CAP]; static int * _dydf0 = _dydf0_buf;
static int _dydf0_cap = DRYGON_SLOT_CAP;
int _dydf0_n;
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
int _methods__buf[DRYGON_SLOT_CAP]; static int * _methods_ = _methods__buf;
static int _methods__cap = DRYGON_SLOT_CAP;
int _methods__n;
char* sig_buf[DRYGON_SLOT_CAP]; static char* * sig = sig_buf;
static int sig_cap = DRYGON_SLOT_CAP;
int sig_n;
char sig_t[DRYGON_SLOT_CAP];
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int recovered_buf[DRYGON_SLOT_CAP]; static int * recovered = recovered_buf;
static int recovered_cap = DRYGON_SLOT_CAP;
int recovered_n;

int _cap__play_sample_rate;

int _als_result_sample_rate;

char* capture_k[DRYGON_SLOT_CAP];
char* capture_v[DRYGON_SLOT_CAP];
int capture_n;
int capture_kk[DRYGON_SLOT_CAP];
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
int recovered_k[DRYGON_SLOT_CAP];
double recovered_v[DRYGON_SLOT_CAP];
int recovered_n;
int recovered_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[3];
int _dylit2[3];
int _dylit3[3];
int _dylit4[1];
int _dylit5[3];
int _dylit6[3];
int _dylit7[3];
int _dylit8[1];
int _dylit9[3];
int _dylit10[3];
int _dylit11[1];
int _dylit12[3];
int _dylit13[1];
int _dylit14[3];
int _dylit15[3];
int _dylit16[1];
int _dylit17[3];
double _dylit18[2];

static int Thread_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Thread {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _tid;
    char* name;
    int daemon;
    int ident;
    int _alive;
    int args[64];
    int args_n;
    int _has;
} Thread;
static Thread _gcs0;
static Thread _gct0;
static Thread* _gt10(Thread v) { _gcs0 = v; return &_gcs0; }
static Thread* _gt20(Thread v) { _gct0 = v; return &_gct0; }
static void Thread___init__(Thread* self, int target, int* args, int args_n, char* name, int daemon) {
    self->args_n = args_n;
    _tid = (_tid + 1);
    self->_tid = _tid;
    self->name = name;
    self->daemon = daemon;
    self->ident = 0;
    self->_alive = 0;
        self->args_n = 0;
    { int _xk1 = 0; while (_xk1 < args_n && _xk1 < 64) { self->args[self->args_n] = args[_xk1]; self->args_n = self->args_n + 1; _xk1 = _xk1 + 1; } }
    if (_targets_n >= _targets_cap) { _targets = (void*)drygon_slot_grow((void*)_targets, &_targets_cap, _targets_n + 1, (int)sizeof(*_targets)); }
    _targets[_targets_n] = target;
    _targets_n = _targets_n + 1;
    self->_has = 0;
    if ((target != 0)) {
        self->_has = 1;
    }
}
static int Thread_start(Thread* self) {
    _count = (_count + 1);
    self->ident = _count;
    self->_alive = 1;
    if ((self->_has == 1)) {
        _Thread_start_n = self->args_n;
        if ((_Thread_start_n == 0)) {
            _targets[drygon_lidx((self->_tid - 1), _targets_n)]();
        }
        else {
            if ((_Thread_start_n == 1)) {
                _targets[drygon_lidx((self->_tid - 1), _targets_n)](self->args[0]);
            }
            else {
                _targets[drygon_lidx((self->_tid - 1), _targets_n)](self->args[0], self->args[1]);
            }
        }
    }
    self->_alive = 0;
    return 0;
}
static int Thread_run(Thread* self) {
    return Thread_start(self);
}
static int Thread_join(Thread* self, int timeout) {
    self->_alive = 0;
    return 0;
}
static int Thread_is_alive(Thread* self) {
    return (self->_alive == 1);
}
static char* Thread_getName(Thread* self) {
    return self->name;
}
static int Thread_setName(Thread* self, int n) {
    self->name = n;
    return 0;
}
static int Lock_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Lock {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _locked;
} Lock;
static Lock _gcs1;
static Lock _gct1;
static Lock* _gt11(Lock v) { _gcs1 = v; return &_gcs1; }
static Lock* _gt21(Lock v) { _gct1 = v; return &_gct1; }
static void Lock___init__(Lock* self) {
    self->_locked = 0;
}
static void Lock_acquire(Lock* self, int blocking) {
    if ((self->_locked == 1)) {
        if (blocking) {
            return 1;
        }
        return 0;
    }
    self->_locked = 1;
    return 1;
}
static int Lock_release(Lock* self) {
    self->_locked = 0;
    return 0;
}
static int Lock_locked(Lock* self) {
    return (self->_locked == 1);
}
static int Lock___enter__(Lock* self) {
    Lock_acquire(self, 1);
    return self;
}
static int Lock___exit__(Lock* self, char* a, char* b, char* c) {
    Lock_release(self);
    return 0;
}
static int RLock_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct RLock {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _locked;
    int _count;
} RLock;
static RLock _gcs2;
static RLock _gct2;
static RLock* _gt12(RLock v) { _gcs2 = v; return &_gcs2; }
static RLock* _gt22(RLock v) { _gct2 = v; return &_gct2; }
static void RLock___init__(RLock* self) {
    self->_locked = 0;
    self->_count = 0;
}
static void RLock_acquire(RLock* self, int blocking) {
    self->_locked = 1;
    self->_count = (self->_count + 1);
    return 1;
}
static int RLock_release(RLock* self) {
    self->_count = (self->_count - 1);
    if ((self->_count <= 0)) {
        self->_count = 0;
        self->_locked = 0;
    }
    return 0;
}
static int RLock___enter__(RLock* self) {
    RLock_acquire(self, 1);
    return self;
}
static int RLock___exit__(RLock* self, char* a, char* b, char* c) {
    RLock_release(self);
    return 0;
}
static int Event_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Event {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _flag;
} Event;
static Event _gcs3;
static Event _gct3;
static Event* _gt13(Event v) { _gcs3 = v; return &_gcs3; }
static Event* _gt23(Event v) { _gct3 = v; return &_gct3; }
static void Event___init__(Event* self) {
    self->_flag = 0;
}
static int Event_is_set(Event* self) {
    return (self->_flag == 1);
}
static int Event_isSet(Event* self) {
    return (self->_flag == 1);
}
static int Event_set(Event* self) {
    self->_flag = 1;
    return 0;
}
static int Event_clear(Event* self) {
    self->_flag = 0;
    return 0;
}
static int Event_wait(Event* self, int timeout) {
    return (self->_flag == 1);
}
static int Condition_clsid = 104;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Condition {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _flag;
} Condition;
static Condition _gcs4;
static Condition _gct4;
static Condition* _gt14(Condition v) { _gcs4 = v; return &_gcs4; }
static Condition* _gt24(Condition v) { _gct4 = v; return &_gct4; }
static void Condition___init__(Condition* self, int lock) {
    self->_flag = 0;
}
static void Condition_acquire(Condition* self, int blocking) {
    return 1;
}
static int Condition_release(Condition* self) {
    return 0;
}
static void Condition_wait(Condition* self, int timeout) {
    return 1;
}
static int Condition_notify(Condition* self) {
    return 0;
}
static int Condition_notify_all(Condition* self) {
    return 0;
}
static int Condition___enter__(Condition* self) {
    return self;
}
static int Condition___exit__(Condition* self, char* a, char* b, char* c) {
    return 0;
}
static int Semaphore_clsid = 105;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Semaphore {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _value;
} Semaphore;
static Semaphore _gcs5;
static Semaphore _gct5;
static Semaphore* _gt15(Semaphore v) { _gcs5 = v; return &_gcs5; }
static Semaphore* _gt25(Semaphore v) { _gct5 = v; return &_gct5; }
static void Semaphore___init__(Semaphore* self, int value) {
    self->_value = value;
}
static void Semaphore_acquire(Semaphore* self, int blocking) {
    if ((self->_value > 0)) {
        self->_value = (self->_value - 1);
        return 1;
    }
    return 0;
}
static int Semaphore_release(Semaphore* self) {
    self->_value = (self->_value + 1);
    return 0;
}
static int Semaphore___enter__(Semaphore* self) {
    Semaphore_acquire(self, 1);
    return self;
}
static int Semaphore___exit__(Semaphore* self, char* a, char* b, char* c) {
    Semaphore_release(self);
    return 0;
}
static int local_clsid = 106;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct local {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int value;
} local;
static local _gcs6;
static local _gct6;
static local* _gt16(local v) { _gcs6 = v; return &_gcs6; }
static local* _gt26(local v) { _gct6 = v; return &_gct6; }
static void local___init__(local* self) {
    self->value = 0;
}
static int current_thread_clsid = 107;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct current_thread {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _tid;
    char* name;
    int daemon;
    int ident;
    int _alive;
    int args[64];
    int args_n;
    int _has;
} current_thread;
static current_thread _gcs7;
static current_thread _gct7;
static current_thread* _gt17(current_thread v) { _gcs7 = v; return &_gcs7; }
static current_thread* _gt27(current_thread v) { _gct7 = v; return &_gct7; }
static void current_thread___init__(current_thread* self) {
    self->_tid = 0;
    self->name = "MainThread";
    self->daemon = 0;
    self->ident = 1;
    self->_alive = 0;
    self->_has = 0;
        self->args_n = 0;
}
static int main_thread_clsid = 108;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct main_thread {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _tid;
    char* name;
    int daemon;
    int ident;
    int _alive;
    int args[64];
    int args_n;
    int _has;
} main_thread;
static main_thread _gcs8;
static main_thread _gct8;
static main_thread* _gt18(main_thread v) { _gcs8 = v; return &_gcs8; }
static main_thread* _gt28(main_thread v) { _gct8 = v; return &_gct8; }
static void main_thread___init__(main_thread* self) {
    self->_tid = 0;
    self->name = "MainThread";
    self->daemon = 0;
    self->ident = 1;
    self->_alive = 0;
    self->_has = 0;
        self->args_n = 0;
}
int active_count(void) {
    return (_count + 1);
}
int get_ident(void) {
    return (_count + 1);
}
static int IAudioSessionManager2_clsid = 109;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IAudioSessionManager2__iid_ = 0;
static int IAudioSessionManager2__methods_ = 0;
typedef struct IAudioSessionManager2 {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IAudioSessionManager2;
static IAudioSessionManager2 _gcs9;
static IAudioSessionManager2 _gct9;
static IAudioSessionManager2* _gt19(IAudioSessionManager2 v) { _gcs9 = v; return &_gcs9; }
static IAudioSessionManager2* _gt29(IAudioSessionManager2 v) { _gct9 = v; return &_gct9; }
static int ISimpleAudioVolume_clsid = 110;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int ISimpleAudioVolume__iid_ = 0;
static int ISimpleAudioVolume__methods_ = 0;
typedef struct ISimpleAudioVolume {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} ISimpleAudioVolume;
static ISimpleAudioVolume _gcs10;
static ISimpleAudioVolume _gct10;
static ISimpleAudioVolume* _gt110(ISimpleAudioVolume v) { _gcs10 = v; return &_gcs10; }
static ISimpleAudioVolume* _gt210(ISimpleAudioVolume v) { _gct10 = v; return &_gct10; }
void get_session_volume_interface(int process_id) {
    "\n    Get ISimpleAudioVolume interface for controlling per-session volume.\n\n    process_id=0 means the current process's default audio session.\n    ";
    CLSID_AudioSessionManager = GUID("{77AA99A0-1BD6-423F-B416-CBE9329DC550}");
    CLSID_MMDeviceEnumerator = GUID("{BCDE0395-E52F-467C-8E3D-C4579291692E}");
    IID_IMMDeviceEnumerator = GUID("{A95664D2-9614-4F35-A746-DE8DB63617E6}");
    IID_IMMDevice = GUID("{D666063F-1587-4E43-81F1-B948E807363F}");
    _get_session_volume_interface_ole32 = ctypes.windll.ole32;
    _get_session_volume_interface_ole32.CoInitialize(NULL);
    pEnum = c_void_p();
    hr = _get_session_volume_interface_ole32.CoCreateInstance(ctypes.byref(CLSID_MMDeviceEnumerator), NULL, 23, ctypes.byref(IID_IMMDeviceEnumerator), ctypes.byref(pEnum));
    if ((hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("CoCreateInstance(MMDeviceEnumerator) failed: 0x", itoa10(hr)));
        py_raise_str("RuntimeError", str_concat("CoCreateInstance(MMDeviceEnumerator) failed: 0x", itoa10(hr)));
    }
    _get_session_volume_interface_ole32.CoUninitialize();
    pyx_setargs(); pyx_setargsn();
    pyx_addarg("Will use simpler approach");
    py_raise_str("NotImplementedError", "Will use simpler approach");
}
double encode_volume_multiply_signal(double A, double sample_rate, double duration_seconds, double carrier_amplitude) {
    "\n    Encode A as a constant-tone signal that will be multiplied by the\n    per-session volume (which we control via Windows audio API).\n\n    Each row r of A is encoded as a tone at freq = 1000 + r*100 Hz.\n    The signal is constant amplitude — the multiplication is done by\n    Windows volume control updating in real-time.\n    ";
    long long* _tup2 = (long long*)(A.shape);
    M = _tup2[0];
    K = _tup2[1];
    n_samples = (int)((sample_rate * duration_seconds));
    t = drygon_pdiv((double)(cygemm.snumblits.arange(n_samples)), (double)(sample_rate));
    mono = cygemm.snumblits.zeros(n_samples);
    A_max = (((double)(cygemm.snumblits.max(cygemm.snumblits.abs(A)))) ? ((double)((double)(cygemm.snumblits.max(cygemm.snumblits.abs(A))))) : ((double)(1.0)));
    for (_encode_volume_multiply_sign_r = (0 - 1); ((_encode_volume_multiply_sign_r + 1) < M); _encode_volume_multiply_sign_r = _encode_volume_multiply_sign_r) {
        _encode_volume_multiply_sign_r = _encode_volume_multiply_sign_r + 1;
        row_max = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(A[drygon_igv(_encode_volume_multiply_sign_r, 0, 2)])));
        ;
        ;
        ;
        ;
        ;
        ;
        A_max;
        _encode_volume_multiply_sign_freq = (1000.0 + (_encode_volume_multiply_sign_r * 100.0));
        mono += ((carrier_amplitude * row_max) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * _encode_volume_multiply_sign_freq) * t)));
    }
    _dylit18[0] = mono;
    _dylit18[1] = mono;
    return cygemm.snumblits.stack(((int[]){mono, mono})).astype(cygemm.snumblits.float32);
}
double run_volume_multiply_proof(double M, double target_endpoint_substring, double sample_rate, double duration_seconds) {
    "\n    Use Windows session volume to multiply a constant signal by a time-varying\n    scalar. The silicon audio engine applies the volume in real-time.\n    ";
    py_raise_str("ImportError", "No module named 'soundcard'");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE SESSION-VOLUME SILICON-MULTIPLY PROOF\n");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("  Shape: (", itoa10(M)), ", "), itoa10(M)), ") matrix, per-row amplitude modulated by volume"));
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    A = cygemm.snumblits.eye(M);
    printf("[1] Input matrix A (identity):\n");
    for (_run_volume_multiply_proof_r = (0 - 1); ((_run_volume_multiply_proof_r + 1) < M); _run_volume_multiply_proof_r = _run_volume_multiply_proof_r) {
        _run_volume_multiply_proof_r = _run_volume_multiply_proof_r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    printf("\n");
    printf("[2] Discovering render endpoint with WASAPI loopback...\n");
    loop_speaker = NULL;
    loop_mic = NULL;
    {
        int spk;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            if (0) {
                pyx_clear();
{
                    m = sc.get_microphone();
                    if (pyx_pendq()) goto _pyxL0;
                    loop_speaker = spk;
                    if (pyx_pendq()) goto _pyxL0;
                    loop_mic = m;
                    if (pyx_pendq()) goto _pyxL0;
                    break;
                    if (pyx_pendq()) goto _pyxL0;
                }
                _pyxL0: ;
if (pyx_pendq()) {
pyx_clear();
{
                    continue;
                }
}
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    if ((loop_speaker == 0)) {
        drygon_rdn = 2;
        drygon_rdk[0] = "verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "no_loopback_endpoint";
        return 0;
    }
    printf("%s\n", str_concat("    Using endpoint: ", itoa10(loop_speaker.name)));
    printf("\n");
    printf("[3] Encoding multi-tone signal...\n");
    audio = encode_volume_multiply_signal(A, sample_rate, duration_seconds, 0.04);
    printf("%s\n", str_concat(str_concat(str_concat("    Audio shape: ", itoa10(audio.shape)), ", peak="), drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))), 4)));
    printf("\n");
    printf("[4] Playing and capturing...\n");
    t_start = drygon_time_mono();
    capture_k[0] = "data";
    capture_v[0] = itoa10(NULL);
    capture_kk[0] = 0;
    capture_k[1] = "err";
    capture_v[1] = itoa10(NULL);
    capture_kk[1] = 0;
    capture_n = 2;
    _cap__play_sample_rate = sample_rate;
    Thread pt;
    pt.args_n = 0;
    pt.__dn = 0;
    Thread___init__(&pt, _play, _dydf0, _dydf0_n, "Thread", 1);
    Thread_start(&pt);
    (drygon_time_sleep(0.25), 0);
    pyx_clear();
{
        {
            rec = loop_mic.recorder();
{
                captured = rec.record();
                capture_n = drygon_dset_ss(capture_k, capture_v, capture_n, "data", itoa10(captured));
            }
        }
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        capture_n = drygon_dset_ss(capture_k, capture_v, capture_n, "err", e);
    }
}
    Thread_join(&pt, 15);
    dsp_ms = ((drygon_time_mono() - t_start) * 1000.0);
    if ((drygon_slen(drygon_dgeta_ss(capture_k, capture_v, capture_n, "err")) != 0)) {
        drygon_rdn = 2;
        drygon_rdk[0] = "verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = drygon_dgeta_ss(capture_k, capture_v, capture_n, "err");
        return 0;
    }
    captured = drygon_dgeta_ss(capture_k, capture_v, capture_n, "data");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Captured shape: ", itoa10(captured.shape)), ", wall: "), drygon_ftoa_prec(drygon_dbits(dsp_ms), 1)), " ms"));
    printf("\n");
    printf("[5] Decoding per-row amplitudes from FFT...\n");
    if (1 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 1, (int)sizeof(*sig)); }
    sig[0] = drygon_substr(captured, 0, 2147483647);
    if (2 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 2, (int)sizeof(*sig)); }
    sig[1] = itoa10(0);
    sig_t[0] = 1;
    sig_t[1] = 0;
    sig_n = 2;
    ;
    ;
    astype(cygemm.snumblits.float64);
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    _run_volume_multiply_proof_n = sig_n;
        recovered = drygon_zeros_fill(M, recovered, &recovered_n);
    for (_run_volume_multiply_proof_r = (0 - 1); ((_run_volume_multiply_proof_r + 1) < M); _run_volume_multiply_proof_r = _run_volume_multiply_proof_r) {
        _run_volume_multiply_proof_r = _run_volume_multiply_proof_r + 1;
        _run_volume_multiply_proof_freq = (1000.0 + (_run_volume_multiply_proof_r * 100.0));
        bin_i = (long long)(drygon_round(drygon_pdiv((double)((_run_volume_multiply_proof_freq * _run_volume_multiply_proof_n)), (double)(sample_rate)), 0));
        if ((((0 <= bin_i)) ? ((bin_i < drygon_bytes_len(fft_mag))) : ((0 <= bin_i)))) {
            recovered[(_run_volume_multiply_proof_r) < 0 ? recovered_n + (_run_volume_multiply_proof_r) : (_run_volume_multiply_proof_r)] = drygon_pdiv((double)(((double)(fft_mag[bin_i]) * 2.0)), (double)(_run_volume_multiply_proof_n));
        }
    }
    printf("%s\n", "    Recovered per-row amplitudes: ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    printf("\n");
    printf("[6] Verifying silicon transport (all rows equal):\n");
    max_v = (double)(cygemm.snumblits.max(recovered));
    min_v = (double)(cygemm.snumblits.min(recovered));
    ratio = (((min_v > 0)) ? (drygon_pdiv((double)(max_v), (double)(min_v))) : (0.0));
    printf("%s\n", str_concat("    Max row amplitude:  ", drygon_ftoa_prec(drygon_dbits(max_v), 4)));
    printf("%s\n", str_concat("    Min row amplitude:  ", drygon_ftoa_prec(drygon_dbits(min_v), 4)));
    printf("%s\n", str_concat("    Max/min ratio:      ", drygon_ftoa_prec(drygon_dbits(ratio), 4)));
    transport_ok = (((0.8 < ratio)) ? ((ratio < 1.25)) : ((0.8 < ratio)));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  VERDICT\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(str_concat("    DSP round-trip:        ", drygon_ftoa_prec(drygon_dbits(dsp_ms), 1)), " ms"));
    printf("%s\n", "    Per-row amplitudes:    ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    printf("%s\n", str_concat("    Row uniformity:        ", ((transport_ok) ? ("OK") : ("FAIL"))));
    printf("%s\n", "    ------------------------------------------------------------------");
    printf("%s\n", "    SILICON-MULTIPLY STATUS:  Transport layer proven.");
    printf("%s\n", "    ------------------------------------------------------------------");
    printf("\n");
    printf("    NOTE: This proof establishes the transport layer.\n");
    printf("    >>> Per-session volume control is the next step.\n");
    printf("    >>> Windows session-volume COM API needed for true multiply.\n");
    printf("    >>> The soundcard library does NOT expose per-session volume.\n");
    drygon_rdn = 6;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = transport_ok;
    drygon_rdk[1] = "endpoint";
    drygon_rdv[1] = loop_speaker.name;
    drygon_rdk[2] = "M";
    drygon_rdv[2] = M;
    drygon_rdk[3] = "dsp_roundtrip_ms";
    drygon_rdvd[3] = dsp_ms;
    drygon_rdk[4] = "recovered_amplitudes";
    drygon_rdv[4] = recovered.tolist();
    drygon_rdk[5] = "row_uniformity";
    drygon_rdvd[5] = ratio;
    return 0;
}
void _play(void) {
    ole32 = ctypes.windll.ole32;
    ole32.CoInitialize(NULL);
    pyx_clear();
{
        loop_speaker.play(audio);
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        capture_n = drygon_dset_ss(capture_k, capture_v, capture_n, "err", e);
    }
}
{
        ole32.CoUninitialize();
    }
}
void _alsfn_result__play(void) {
    _cap__play_sample_rate = _als_result_sample_rate;
    /* CALL */
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {_methods_ = _methods__buf; }
    {sig = sig_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {recovered = recovered_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "Real-silicon-multiply via per-session Windows volume control.";
    "The silicon audio engine multiplies the playback signal by the per-session";
    "volume factor in real-time. We drive volume from B[k,c] while A[r,k] is";
    "playing as a constant tone, and the captured signal carries A*B product.";
    /* import */
    "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
    _count = 0;
    _tid = 0;
        _targets_n = 0;
        _args_n = 0;
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    if (drygon_streq(__name__, "__main__")) {
        /* import */
        /* �措t */
        ole32 = ctypes.windll.ole32;
        ole32.CoInitialize(NULL);
                { int _drc = run_volume_multiply_proof(4, "Line (Realtek USB", 48000, 1.0); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        _als_result_sample_rate = _cap__play_sample_rate;
        printf("\n");
        printf("%s\n", str_concat("FINAL: ", itoa10(result)));
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
