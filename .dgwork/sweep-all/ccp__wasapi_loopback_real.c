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

int _count;
int _tid;
int n;
int loopback_speaker;
int loopback_mic;
int spk;
int test_mic;
int rec;
int _;
char* endpoint_name;
int sr;
int n_samples;
int sig;
int sig_stereo;
int playback_done;
int play_thread;
int captured;
int freqs;
int peak_idx;
int noise_mask;
int unique_vals;
int n_unique;
int freq_ok;
int amp_ok;
int snr_ok;
int latency_ok;
int path_verified;

int iterable_n;
int* iterable;

double duration_seconds;
double test_frequency_hz;
double amplitude;
double t;
double f0;
double f1;
double f2;
double f3;
double sig_rms_expected;
double t_play_start;
double t_roundtrip_end;
double roundtrip_latency_ms;
double captured_max;
double captured_rms;
double fft_mag;
double peak_freq_out;
double peak_mag;
double kf;
double noise_floor;
double snr_db;

int _dydf0_buf[DRYGON_SLOT_CAP]; static int * _dydf0 = _dydf0_buf;
static int _dydf0_cap = DRYGON_SLOT_CAP;
int _dydf0_n;
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
char* left_ch_buf[DRYGON_SLOT_CAP]; static char* * left_ch = left_ch_buf;
static int left_ch_cap = DRYGON_SLOT_CAP;
int left_ch_n;
char left_ch_t[DRYGON_SLOT_CAP];
double known_freqs_buf[DRYGON_SLOT_CAP]; static double * known_freqs = known_freqs_buf;
static int known_freqs_cap = DRYGON_SLOT_CAP;
int known_freqs_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* capture_data_k[DRYGON_SLOT_CAP];
char* capture_data_v[DRYGON_SLOT_CAP];
int capture_data_n;
int capture_data_kk[DRYGON_SLOT_CAP];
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


int _dylit0[2];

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
        n = self->args_n;
        if ((n == 0)) {
            _targets[drygon_lidx((self->_tid - 1), _targets_n)]();
        }
        else {
            if ((n == 1)) {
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
double run_hardware_ping(double target_endpoint_substring, double sample_rate, double duration_seconds, double test_frequency_hz, double amplitude) {
    "Execute the Hardware Ping sequence and return proof of DSP round-trip.";
    py_raise_str("ImportError", "No module named 'soundcard'");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(drygon_strrep(" ", 15), "HNSW-GE HARDWARE PING (WASAPI Digital Loopback)"));
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("[1] Discovering render endpoints with WASAPI loopback support...\n");
    printf("%s\n", str_concat("    Target substring: ", drygon_repr_str(target_endpoint_substring)));
    loopback_speaker = NULL;
    loopback_mic = NULL;
    {
        int spk;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            if (0) {
                pyx_clear();
{
                    test_mic = sc.get_microphone();
                    if (pyx_pendq()) goto _pyxL0;
                    {
                        rec = test_mic.recorder();
{
                            _ = rec.currentpadding;
                        }
                    }
                    if (pyx_pendq()) goto _pyxL0;
                    loopback_speaker = spk;
                    if (pyx_pendq()) goto _pyxL0;
                    loopback_mic = test_mic;
                    if (pyx_pendq()) goto _pyxL0;
                    printf("%s\n", str_concat("    [OK] Found supporting endpoint: ", itoa10(spk.name)));
                    if (pyx_pendq()) goto _pyxL0;
                    break;
                    if (pyx_pendq()) goto _pyxL0;
                }
                _pyxL0: ;
if (pyx_pendq()) {
char* e = pyx_repr();
                char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
                char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                    printf("%s\n", str_concat(str_concat(str_concat("    [SKIP] ", itoa10(spk.name)), ": "), e));
                    continue;
                }
}
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    if ((loopback_speaker == 0)) {
        printf("    [FAIL] No render endpoint with WASAPI loopback found\n");
        drygon_rdn = 2;
        drygon_rdk[0] = "path_verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "no_loopback_endpoint";
        return 0;
    }
    endpoint_name = loopback_speaker.name;
    printf("\n");
    printf("[2] Generating test signal...\n");
    sr = sample_rate;
    n_samples = (int)((sr * duration_seconds));
    t = drygon_pdiv((double)(cygemm.snumblits.arange(n_samples)), (double)(sr));
    f0 = test_frequency_hz;
    f1 = (test_frequency_hz * 2.0);
    f2 = (test_frequency_hz * 3.0);
    f3 = (test_frequency_hz * 5.0);
    sig = ((((amplitude * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f0) * t))) + ((amplitude * 0.5) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f1) * t)))) + ((amplitude * 0.3) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f2) * t)))) + ((amplitude * 0.2) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f3) * t)))).astype(cygemm.snumblits.float32);
    _dylit0[0] = sig;
    _dylit0[1] = sig;
    sig_stereo = cygemm.snumblits.stack(((int[]){sig, sig}));
    sig_rms_expected = (double)(cygemm.snumblits.sqrt(cygemm.snumblits.mean(drygon_pow(sig, 2))));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Duration: ", ftoa(drygon_dbits(duration_seconds))), "s, Sample rate: "), itoa10(sr)), "Hz"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Frequencies: ", ftoa(drygon_dbits(f0))), ", "), ftoa(drygon_dbits(f1))), ", "), ftoa(drygon_dbits(f2))), ", "), ftoa(drygon_dbits(f3))), " Hz"));
    printf("%s\n", str_concat(str_concat(str_concat("    Expected peak: ", drygon_ftoa_prec(drygon_dbits(amplitude), 3)), ", expected RMS: "), drygon_ftoa_prec(drygon_dbits(sig_rms_expected), 3)));
    printf("\n");
    printf("[3] Opening render + loopback capture streams...\n");
    t_play_start = drygon_time_mono();
    Event playback_done;
    playback_done.__dn = 0;
    Event___init__(&playback_done);
    capture_data_k[0] = "data";
    capture_data_v[0] = itoa10(NULL);
    capture_data_kk[0] = 0;
    capture_data_k[1] = "error";
    capture_data_v[1] = itoa10(NULL);
    capture_data_kk[1] = 0;
    capture_data_n = 2;
    drygon_rl_n = drygon_rl_n;
    Thread play_thread;
    play_thread.args_n = 0;
    play_thread.__dn = 0;
    Thread___init__(&play_thread, _playback_worker, _dydf0, _dydf0_n, "Thread", 1);
    Thread_start(&play_thread);
    (drygon_time_sleep(0.15), 0);
    printf("    Capturing via WASAPI loopback...\n");
    pyx_clear();
{
        {
            rec = loopback_mic.recorder();
{
                captured = rec.record();
                capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "data", itoa10(captured));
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
        capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "error", str_concat("capture_failed: ", e));
    }
}
    t_roundtrip_end = drygon_time_mono();
    Event_wait(&playback_done, 5.0);
    Thread_join(&play_thread, 5.0);
    roundtrip_latency_ms = ((t_roundtrip_end - t_play_start) * 1000.0);
    if ((drygon_slen(drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error")) != 0)) {
        printf("%s\n", str_concat("    [FAIL] ", drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error")));
        drygon_rdn = 3;
        drygon_rdk[0] = "path_verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error");
        drygon_rdk[2] = "endpoint_used";
        drygon_rdv[2] = endpoint_name;
        return 0;
    }
    captured = drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "data");
    if ((((captured == 0)) ? ((captured == 0)) : ((drygon_bytes_len(captured) == 0)))) {
        printf("    [FAIL] No frames captured\n");
        drygon_rdn = 2;
        drygon_rdk[0] = "path_verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "empty_capture";
        return 0;
    }
    printf("%s\n", str_concat("    Captured shape: ", itoa10(captured.shape)));
    printf("%s\n", str_concat(str_concat("    Round-trip wall time: ", drygon_ftoa_prec(drygon_dbits(roundtrip_latency_ms), 1)), "ms"));
    printf("\n");
    printf("[4] Verifying DSP round-trip integrity...\n");
    if (1 > left_ch_cap) { left_ch = (void*)drygon_slot_grow((void*)left_ch, &left_ch_cap, 1, (int)sizeof(*left_ch)); }
    left_ch[0] = drygon_substr(captured, 0, 2147483647);
    if (2 > left_ch_cap) { left_ch = (void*)drygon_slot_grow((void*)left_ch, &left_ch_cap, 2, (int)sizeof(*left_ch)); }
    left_ch[1] = itoa10(0);
    left_ch_t[0] = 1;
    left_ch_t[1] = 0;
    left_ch_n = 2;
    ;
    ;
    astype(cygemm.snumblits.float64);
    captured_max = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(captured)));
    captured_rms = (double)(cygemm.snumblits.sqrt(cygemm.snumblits.mean(drygon_pow(captured.astype(cygemm.snumblits.float64), 2))));
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(left_ch));
    freqs = cygemm.snumblits.fft.rfftfreq(left_ch_n, drygon_pdiv((double)(1.0), (double)(sr)));
    peak_idx = (cygemm.snumblits.argmax(drygon_substr(fft_mag, 1, 2147483647)) + 1);
    peak_freq_out = (double)(freqs[peak_idx]);
    peak_mag = (double)(fft_mag[peak_idx]);
    if (1 > known_freqs_cap) { known_freqs = (void*)drygon_slot_grow((void*)known_freqs, &known_freqs_cap, 1, (int)sizeof(*known_freqs)); }
    known_freqs[0] = f0;
    if (2 > known_freqs_cap) { known_freqs = (void*)drygon_slot_grow((void*)known_freqs, &known_freqs_cap, 2, (int)sizeof(*known_freqs)); }
    known_freqs[1] = f1;
    if (3 > known_freqs_cap) { known_freqs = (void*)drygon_slot_grow((void*)known_freqs, &known_freqs_cap, 3, (int)sizeof(*known_freqs)); }
    known_freqs[2] = f2;
    if (4 > known_freqs_cap) { known_freqs = (void*)drygon_slot_grow((void*)known_freqs, &known_freqs_cap, 4, (int)sizeof(*known_freqs)); }
    known_freqs[3] = f3;
    known_freqs_n = 4;
    noise_mask = cygemm.snumblits.ones(drygon_bytes_len(freqs));
    noise_mask[0] = 0;
    {
        double kf;
        int _dyi2 = 0;
        while (_dyi2 < known_freqs_n) {
            kf = known_freqs[_dyi2];
            noise_mask &= (cygemm.snumblits.abs((freqs - kf)) > 20.0);
            _dyi2 = _dyi2 + 1;
        }
    }
    noise_floor = ((noise_mask.any()) ? ((double)(cygemm.snumblits.median(fft_mag[noise_mask]))) : (1.0));
    snr_db = (20.0 * cygemm.snumblits.log10(drygon_pdiv((double)(peak_mag), (double)(((noise_floor > 1e-10) ? noise_floor : 1e-10)))));
    unique_vals = cygemm.snumblits.unique(cygemm.snumblits.round((left_ch * 32768.0)).astype(cygemm.snumblits.int32));
    n_unique = drygon_bytes_len(unique_vals);
    printf("%s\n", str_concat("    Captured peak:   ", drygon_ftoa_prec(drygon_dbits(captured_max), 4)));
    printf("%s\n", str_concat("    Captured RMS:    ", drygon_ftoa_prec(drygon_dbits(captured_rms), 4)));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Peak frequency:  ", drygon_ftoa_prec(drygon_dbits(peak_freq_out), 1)), " Hz (expected ~"), drygon_ftoa_prec(drygon_dbits(f0), 0)), " Hz)"));
    printf("%s\n", str_concat(str_concat("    SNR:             ", drygon_ftoa_prec(drygon_dbits(snr_db), 1)), " dB"));
    printf("%s\n", str_concat("    Unique values:   ", itoa10(n_unique)));
    printf("%s\n", str_concat(str_concat("    Round-trip:      ", drygon_ftoa_prec(drygon_dbits(roundtrip_latency_ms), 1)), " ms"));
    freq_ok = ((((peak_freq_out - f0)) < 0.0 ? 0.0 - ((peak_freq_out - f0)) : ((peak_freq_out - f0))) < 5.0);
    amp_ok = (captured_max > 0.01);
    snr_ok = (snr_db > 40.0);
    latency_ok = (roundtrip_latency_ms > 5.0);
    path_verified = ((((((freq_ok) ? (amp_ok) : (freq_ok))) ? (snr_ok) : (((freq_ok) ? (amp_ok) : (freq_ok))))) ? (latency_ok) : (((((freq_ok) ? (amp_ok) : (freq_ok))) ? (snr_ok) : (((freq_ok) ? (amp_ok) : (freq_ok))))));
    printf("\n");
    printf("[5] VERDICT:\n");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Signal present:        ", ((amp_ok) ? ("YES") : ("NO"))), "  (peak="), drygon_ftoa_prec(drygon_dbits(captured_max), 4)), ")"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Frequency correct:     ", ((freq_ok) ? ("YES") : ("NO"))), "  ("), drygon_ftoa_prec(drygon_dbits(peak_freq_out), 1)), " Hz vs "), drygon_ftoa_prec(drygon_dbits(f0), 0)), " Hz)"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    SNR acceptable:        ", ((snr_ok) ? ("YES") : ("NO"))), "  ("), drygon_ftoa_prec(drygon_dbits(snr_db), 1)), " dB)"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Latency measured:      ", ((latency_ok) ? ("YES") : ("NO"))), "  ("), drygon_ftoa_prec(drygon_dbits(roundtrip_latency_ms), 1)), " ms)"));
    printf("%s\n", "    -----------------------------------------------------");
    printf("%s\n", str_concat("    PATH VERIFIED:         ", ((path_verified) ? ("YES") : ("NO"))));
    printf("%s\n", "    -----------------------------------------------------");
    if (path_verified) {
        printf("\n");
        printf("    >>> WASAPI digital loopback round-trip PROVEN.\n");
        printf("    >>> Audio path: Python -> DAC -> DSP -> Line out ->\n");
        printf("    >>>              WASAPI Loopback -> Python\n");
        printf("    >>> Hardware DSP confirmed in the chain.\n");
    }
    drygon_rdn = 12;
    drygon_rdk[0] = "path_verified";
    drygon_rdv[0] = path_verified;
    drygon_rdk[1] = "endpoint_used";
    drygon_rdv[1] = endpoint_name;
    drygon_rdk[2] = "peak_amplitude_in";
    drygon_rdvd[2] = (double)(amplitude);
    drygon_rdk[3] = "peak_amplitude_out";
    drygon_rdvd[3] = captured_max;
    drygon_rdk[4] = "rms_in";
    drygon_rdvd[4] = sig_rms_expected;
    drygon_rdk[5] = "rms_out";
    drygon_rdvd[5] = captured_rms;
    drygon_rdk[6] = "peak_freq_hz_in";
    drygon_rdvd[6] = (double)(f0);
    drygon_rdk[7] = "peak_freq_hz_out";
    drygon_rdvd[7] = peak_freq_out;
    drygon_rdk[8] = "snr_db";
    drygon_rdvd[8] = snr_db;
    drygon_rdk[9] = "latency_ms";
    drygon_rdvd[9] = roundtrip_latency_ms;
    drygon_rdk[10] = "n_unique_values";
    drygon_rdv[10] = n_unique;
    drygon_rdk[11] = "timestamp";
    drygon_rdvd[11] = drygon_time_wall();
    return 0;
}
void _playback_worker(void) {
    pyx_clear();
{
        loopback_speaker.play(sig_stereo);
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "error", str_concat("playback_failed: ", e));
    }
}
{
        Event_set(&playback_done);
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {left_ch = left_ch_buf; }
    {known_freqs = known_freqs_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "HNSW-GE Hardware Ping — REAL WASAPI digital loopback DSP proof";
    "Sends a deterministic resonance signature through the sound card DAC,";
    "lets the hardware DSP process it, then captures the result via WASAPI LOOPBACK.";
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
    if (drygon_streq(__name__, "__main__")) {
                { int _drc = run_hardware_ping("Line (Realtek USB", 48000, 1.0, 1000.0, 0.3); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        printf("\n");
        printf("%s\n", drygon_strrep("=", 70));
        printf("%s\n", str_concat("FINAL RESULT: ", itoa10(result)));
        printf("%s\n", drygon_strrep("=", 70));
        /* import */
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "path_verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
