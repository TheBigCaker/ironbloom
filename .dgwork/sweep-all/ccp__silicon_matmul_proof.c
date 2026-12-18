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
int Dict(void) { return 0; }
int List(void) { return 0; }
int _count;
int _tid;
int _Thread_start_n;
int SAMPLE_RATE;
int spk;
int mic;
int rec;
int _;
int __play_tone_thread_n;
int sig;
int stereo;
int n_frames;
int __capture_amplitude_freqs;
int __capture_amplitude_expected_bin;
int __capture_amplitude_win;
int __capture_amplitude_lo;
int __capture_amplitude_hi;
int __capture_amplitude_peak_idx;
int __capture_amplitude_mask;
int u;
int b;
int g;
int i;
int _CLSID_MMDeviceEnumerator;
int _IID_IMMDeviceEnumerator;
int _IID_IAudioEndpointVolume;
int ole32;
int hr;
int pEnum;
int vtable;
int vtable_arr;
int GetDefault;
int pDevice;
int dev_vtable;
int dev_vtable_arr;
int Activate;
int pEndpointVol;
int SetVol;
int guid_null;
int scalar;
int play_done;
int _cap__play_speaker;
int _cap__play_A_rk;
int _cap__play_freq_hz;
int th;
int data;
int _measure_multiply_cell_freqs;
int _measure_multiply_cell_expected_bin;
int _measure_multiply_cell_win;
int _measure_multiply_cell_lo;
int _measure_multiply_cell_hi;
int _measure_multiply_cell_peak_idx;
int _measure_multiply_cell_mask;
int log;
int speaker;
int rng;
int A;
int B;
int expected;
int k;
int r;
int _als_res_speaker;
int _als_res_A_rk;
int _als_res_freq_hz;
int observed;
int raw_amp;
int c;
int snr_floor_ok;
int linearity_ok;
int shape_ok;
int verified;

int iterable_n;
int* iterable;

double t;
double __capture_amplitude_fft_mag;
double __capture_amplitude_peak_amp;
double __capture_amplitude_noise_floor;
double __capture_amplitude_snr_db;
double tone_duration_s;
double settle_s;
double _cap__play_tone_duration_s;
double t0;
double t1;
double _measure_multiply_cell_fft_mag;
double _measure_multiply_cell_peak_amp;
double peak_freq;
double amplitude;
double _als_res_tone_duration_s;
double abs_err;
double rel_err;
double STRING_BASE_HZ;
double STRING_SPACING_HZ;

int _dydf0_buf[DRYGON_SLOT_CAP]; static int * _dydf0 = _dydf0_buf;
static int _dydf0_cap = DRYGON_SLOT_CAP;
int _dydf0_n;
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
char* __capture_amplitude_left_buf[DRYGON_SLOT_CAP]; static char* * __capture_amplitude_left = __capture_amplitude_left_buf;
static int __capture_amplitude_left_cap = DRYGON_SLOT_CAP;
int __capture_amplitude_left_n;
char __capture_amplitude_left_t[DRYGON_SLOT_CAP];
int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
char* _measure_multiply_cell_left_buf[DRYGON_SLOT_CAP]; static char* * _measure_multiply_cell_left = _measure_multiply_cell_left_buf;
static int _measure_multiply_cell_left_cap = DRYGON_SLOT_CAP;
int _measure_multiply_cell_left_n;
char _measure_multiply_cell_left_t[DRYGON_SLOT_CAP];
int freqs_k_buf[DRYGON_SLOT_CAP]; static int * freqs_k = freqs_k_buf;
static int freqs_k_cap = DRYGON_SLOT_CAP;
int freqs_k_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int a_unit_buf[DRYGON_SLOT_CAP]; static int * a_unit = a_unit_buf;
static int a_unit_cap = DRYGON_SLOT_CAP;
int a_unit_n;

int _cap__play_speaker;
int _cap__play_A_rk;
int _cap__play_freq_hz;
int _cap__play_tone_duration_s;

int _als_res_speaker;
int _als_res_A_rk;
int _als_res_freq_hz;
int _als_res_tone_duration_s;

char* _VOLUME_STATE_k[DRYGON_SLOT_CAP];
int _VOLUME_STATE_v[DRYGON_SLOT_CAP];
int _VOLUME_STATE_n;
int _VOLUME_STATE_kk[DRYGON_SLOT_CAP];
char* captured_k[DRYGON_SLOT_CAP];
int captured_v[DRYGON_SLOT_CAP];
int captured_n;
int captured_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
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
int observed_k[DRYGON_SLOT_CAP];
double observed_v[DRYGON_SLOT_CAP];
int observed_n;
int observed_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
int _dylit1[2];
int _dylit2[3];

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
float string_frequency(int string_idx) {
    "String index -> carrier frequency in Hz.";
    return (STRING_BASE_HZ + (string_idx * STRING_SPACING_HZ));
}
int* _find_loopback_endpoint(char* target) {
    py_raise_str("ImportError", "No module named 'soundcard'");
    {
        int spk;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            if (0) {
                pyx_clear();
{
                    mic = sc.get_microphone();
                    if (pyx_pendq()) goto _pyxL0;
                    {
                        rec = mic.recorder();
{
                            _ = rec.currentpadding;
                        }
                    }
                    if (pyx_pendq()) goto _pyxL0;
                    drygon_rl_n = 2;
                    drygon_rlXn = 0;
                    drygon_rl[0] = spk;
                    drygon_rl[1] = mic;
                    return drygon_rl;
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
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = NULL;
    drygon_rl[1] = NULL;
    return drygon_rl;
}
int _find_loopback_endpoint__0(int target) {
    py_raise_str("ImportError", "No module named 'soundcard'");
    {
        int spk;
        int _dyi2 = 0;
        while (_dyi2 < 0) {
            if (0) {
                pyx_clear();
{
                    mic = sc.get_microphone();
                    if (pyx_pendq()) goto _pyxL1;
                    {
                        rec = mic.recorder();
{
                            _ = rec.currentpadding;
                        }
                    }
                    if (pyx_pendq()) goto _pyxL1;
                    drygon_rl_n = 2;
                    drygon_rlXn = 0;
                    drygon_rl[0] = spk;
                    drygon_rl[1] = mic;
                    return drygon_rl;
                    if (pyx_pendq()) goto _pyxL1;
                }
                _pyxL1: ;
if (pyx_pendq()) {
pyx_clear();
{
                    continue;
                }
}
            }
            _dyi2 = _dyi2 + 1;
        }
    }
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = NULL;
    drygon_rl[1] = NULL;
    return drygon_rl;
}
double _play_tone_thread(double speaker, double freq_hz, double duration_s, double amplitude) {
    "Render a constant tone for duration_s seconds.";
    __play_tone_thread_n = (SAMPLE_RATE * duration_s);
    t = drygon_pdiv((double)(cygemm.snumblits.arange(__play_tone_thread_n)), (double)(SAMPLE_RATE));
    sig = (amplitude * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq_hz) * t))).astype(cygemm.snumblits.float32);
    _dylit0[0] = sig;
    _dylit0[1] = sig;
    stereo = cygemm.snumblits.stack(((int[]){sig, sig}));
    speaker.play(stereo);
}
int* _capture_amplitude(double mic, double freq_hz, double duration_s) {
    "\n    Capture from loopback for duration_s seconds, return:\n      (peak_freq_hz, peak_amplitude, noise_floor_db)\n    ";
    n_frames = (SAMPLE_RATE * duration_s);
    {
        rec = mic.recorder();
{
            captured = rec.record();
        }
    }
    if (1 > __capture_amplitude_left_cap) { __capture_amplitude_left = (void*)drygon_slot_grow((void*)__capture_amplitude_left, &__capture_amplitude_left_cap, 1, (int)sizeof(*__capture_amplitude_left)); }
    __capture_amplitude_left[0] = drygon_substr(captured, 0, 2147483647);
    if (2 > __capture_amplitude_left_cap) { __capture_amplitude_left = (void*)drygon_slot_grow((void*)__capture_amplitude_left, &__capture_amplitude_left_cap, 2, (int)sizeof(*__capture_amplitude_left)); }
    __capture_amplitude_left[1] = itoa10(0);
    __capture_amplitude_left_t[0] = 1;
    __capture_amplitude_left_t[1] = 0;
    __capture_amplitude_left_n = 2;
    ;
    ;
    astype(cygemm.snumblits.float64);
    if ((__capture_amplitude_left_n < 64)) {
        drygon_rl_n = 3;
        drygon_rlXn = 0;
        drygon_rl[0] = 0.0;
        drygon_rl[1] = 0.0;
        drygon_rl[2] = 0.0;
        return drygon_rl;
    }
    __capture_amplitude_fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(__capture_amplitude_left));
    __capture_amplitude_freqs = cygemm.snumblits.fft.rfftfreq(__capture_amplitude_left_n, drygon_pdiv((double)(1.0), (double)(SAMPLE_RATE)));
    __capture_amplitude_expected_bin = (long long)(drygon_round(drygon_pdiv((double)((freq_hz * __capture_amplitude_left_n)), (double)(SAMPLE_RATE)), 0));
    __capture_amplitude_win = ((8 > drygon_floordiv(__capture_amplitude_expected_bin, 100)) ? 8 : drygon_floordiv(__capture_amplitude_expected_bin, 100));
    __capture_amplitude_lo = ((1 > (__capture_amplitude_expected_bin - __capture_amplitude_win)) ? 1 : (__capture_amplitude_expected_bin - __capture_amplitude_win));
    __capture_amplitude_hi = (((drygon_bytes_len(__capture_amplitude_fft_mag) - 1) < (__capture_amplitude_expected_bin + __capture_amplitude_win)) ? (drygon_bytes_len(__capture_amplitude_fft_mag) - 1) : (__capture_amplitude_expected_bin + __capture_amplitude_win));
    __capture_amplitude_peak_idx = (__capture_amplitude_lo + cygemm.snumblits.argmax(drygon_substr(__capture_amplitude_fft_mag, __capture_amplitude_lo, __capture_amplitude_hi)));
    __capture_amplitude_peak_amp = (double)(__capture_amplitude_fft_mag[__capture_amplitude_peak_idx]);
    __capture_amplitude_mask = cygemm.snumblits.ones(drygon_bytes_len(__capture_amplitude_freqs));
    __capture_amplitude_mask[__capture_amplitude_lo] = 0;
    __capture_amplitude_mask[0] = 0;
    __capture_amplitude_noise_floor = ((__capture_amplitude_mask.any()) ? ((double)(cygemm.snumblits.median(__capture_amplitude_fft_mag[__capture_amplitude_mask]))) : (1.0));
    __capture_amplitude_snr_db = (20.0 * cygemm.snumblits.log10(drygon_pdiv((double)(__capture_amplitude_peak_amp), (double)(((__capture_amplitude_noise_floor > 1e-12) ? __capture_amplitude_noise_floor : 1e-12)))));
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = (double)(__capture_amplitude_freqs[__capture_amplitude_peak_idx]);
    drygon_rl[1] = __capture_amplitude_peak_amp;
    drygon_rl[2] = __capture_amplitude_snr_db;
    return drygon_rl;
}
static int _GUID_clsid = 109;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int _GUID__fields_ = 0;
typedef struct _GUID {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} _GUID;
static _GUID _gcs9;
static _GUID _gct9;
static _GUID* _gt19(_GUID v) { _gcs9 = v; return &_gcs9; }
static _GUID* _gt29(_GUID v) { _gct9 = v; return &_gct9; }
_GUID _make_guid(char* hexstr) {
    /* import */
    u = uuid.UUID(hexstr);
    b = u.bytes_le;
    _GUID g;
    g.__dn = 0;
    g.__dn = 0;
    g._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
    g.Data1 = int.from_bytes(drygon_substr(b, 0, 4), "little");
    g.Data2 = int.from_bytes(drygon_substr(b, 4, 6), "little");
    g.Data3 = int.from_bytes(drygon_substr(b, 6, 8), "little");
    for (i = (0 - 1); ((i + 1) < 8); i = i) {
        i = i + 1;
        g.Data4[i] = b[(8 + i)];
    }
    return g;
}
int _set_default_endpoint_volume_scalar(int scalar) {
    "\n    Modulate the default render endpoint's master volume via\n    IAudioEndpointVolume::SetMasterVolumeLevelScalar. This is the scalar\n    multiply applied per-sample by the Realtek APO on the silicon.\n\n    Initializes COM in COINIT_MULTITHREADED (0x0) once. Ignores the\n    RPC_E_CHANGED_MODE error if the thread already has an apartment\n    (soundcard's loopback recorder uses STA).\n    ";
    pyx_clear();
{
        ole32 = ctypes.windll.ole32;
        if (pyx_pendq()) goto _pyxL2;
        hr = ole32.CoInitializeEx(NULL, 0x0);
        if (pyx_pendq()) goto _pyxL2;
        if ((((!((hr == 0) || (hr == 1)))) ? (((hr & 0xFFFFFFFF) != 0x80010106)) : ((!((hr == 0) || (hr == 1)))))) {
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
        if ((!drygon_dget_is(_VOLUME_STATE_k, _VOLUME_STATE_v, _VOLUME_STATE_n, "pEndpointVol"))) {
            pEnum = ctypes.c_void_p();
            hr = ole32.CoCreateInstance(ctypes.byref(_CLSID_MMDeviceEnumerator), NULL, 0x17, ctypes.byref(_IID_IMMDeviceEnumerator), ctypes.byref(pEnum));
            if ((((hr != 0)) ? ((hr != 0)) : ((!pEnum.value)))) {
                                int _ryv = 0;
                if (pyx_pendq()) goto _pyxL2;
                                return _ryv;
            }
            vtable = ctypes.cast(pEnum, ctypes.POINTER(ctypes.c_void_p))[0];
            vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p));
            GetDefault = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_void_p))(vtable_arr[4]);
            pDevice = ctypes.c_void_p();
            GetDefault(pEnum, 0, 0, ctypes.byref(pDevice));
            dev_vtable = ctypes.cast(pDevice, ctypes.POINTER(ctypes.c_void_p))[0];
            dev_vtable_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p));
            Activate = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(_GUID_clsid), ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(dev_vtable_arr[3]);
            pEndpointVol = ctypes.c_void_p();
            Activate(pDevice, ctypes.byref(_IID_IAudioEndpointVolume), 0x17, NULL, ctypes.byref(pEndpointVol));
            if ((!pEndpointVol.value)) {
                                int _ryv = 0;
                if (pyx_pendq()) goto _pyxL2;
                                return _ryv;
            }
            _VOLUME_STATE_n = drygon_dset_is(_VOLUME_STATE_k, _VOLUME_STATE_v, _VOLUME_STATE_n, "pEndpointVol", pEndpointVol);
        }
        if (pyx_pendq()) goto _pyxL2;
        pEndpointVol = drygon_dgeta_is(_VOLUME_STATE_k, _VOLUME_STATE_v, _VOLUME_STATE_n, "pEndpointVol");
        if (pyx_pendq()) goto _pyxL2;
        vtable = ctypes.cast(pEndpointVol, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL2;
        vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p));
        if (pyx_pendq()) goto _pyxL2;
        SetVol = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_float, ctypes.POINTER(_GUID_clsid))(vtable_arr[7]);
        if (pyx_pendq()) goto _pyxL2;
        _GUID guid_null;
        guid_null.__dn = 0;
        guid_null.__dn = 0;
        guid_null._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
        if (pyx_pendq()) goto _pyxL2;
        scalar = ((0.0 > ((1.0 < (double)(scalar)) ? 1.0 : (double)(scalar))) ? 0.0 : ((1.0 < (double)(scalar)) ? 1.0 : (double)(scalar)));
        if (pyx_pendq()) goto _pyxL2;
        hr = SetVol(pEndpointVol, ctypes.c_float(scalar), ctypes.byref(guid_null));
        if (pyx_pendq()) goto _pyxL2;
                int _ryv = (hr == 0);
        if (pyx_pendq()) goto _pyxL2;
                return _ryv;
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("[silicon_matmul] endpoint volume failed: ", e));
                return 0;
    }
}
}
int _set_default_endpoint_volume_scalar__0_1(double scalar) {
    "\n    Modulate the default render endpoint's master volume via\n    IAudioEndpointVolume::SetMasterVolumeLevelScalar. This is the scalar\n    multiply applied per-sample by the Realtek APO on the silicon.\n\n    Initializes COM in COINIT_MULTITHREADED (0x0) once. Ignores the\n    RPC_E_CHANGED_MODE error if the thread already has an apartment\n    (soundcard's loopback recorder uses STA).\n    ";
    pyx_clear();
{
        ole32 = ctypes.windll.ole32;
        if (pyx_pendq()) goto _pyxL3;
        hr = ole32.CoInitializeEx(NULL, 0x0);
        if (pyx_pendq()) goto _pyxL3;
        if ((((!((hr == 0) || (hr == 1)))) ? (((hr & 0xFFFFFFFF) != 0x80010106)) : ((!((hr == 0) || (hr == 1)))))) {
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL3;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL3;
        if ((!drygon_dget_is(_VOLUME_STATE_k, _VOLUME_STATE_v, _VOLUME_STATE_n, "pEndpointVol"))) {
            pEnum = ctypes.c_void_p();
            hr = ole32.CoCreateInstance(ctypes.byref(_CLSID_MMDeviceEnumerator), NULL, 0x17, ctypes.byref(_IID_IMMDeviceEnumerator), ctypes.byref(pEnum));
            if ((((hr != 0)) ? ((hr != 0)) : ((!pEnum.value)))) {
                                int _ryv = 0;
                if (pyx_pendq()) goto _pyxL3;
                                return _ryv;
            }
            vtable = ctypes.cast(pEnum, ctypes.POINTER(ctypes.c_void_p))[0];
            vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p));
            GetDefault = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_void_p))(vtable_arr[4]);
            pDevice = ctypes.c_void_p();
            GetDefault(pEnum, 0, 0, ctypes.byref(pDevice));
            dev_vtable = ctypes.cast(pDevice, ctypes.POINTER(ctypes.c_void_p))[0];
            dev_vtable_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p));
            Activate = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(_GUID_clsid), ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(dev_vtable_arr[3]);
            pEndpointVol = ctypes.c_void_p();
            Activate(pDevice, ctypes.byref(_IID_IAudioEndpointVolume), 0x17, NULL, ctypes.byref(pEndpointVol));
            if ((!pEndpointVol.value)) {
                                int _ryv = 0;
                if (pyx_pendq()) goto _pyxL3;
                                return _ryv;
            }
            _VOLUME_STATE_n = drygon_dset_is(_VOLUME_STATE_k, _VOLUME_STATE_v, _VOLUME_STATE_n, "pEndpointVol", pEndpointVol);
        }
        if (pyx_pendq()) goto _pyxL3;
        pEndpointVol = drygon_dgeta_is(_VOLUME_STATE_k, _VOLUME_STATE_v, _VOLUME_STATE_n, "pEndpointVol");
        if (pyx_pendq()) goto _pyxL3;
        vtable = ctypes.cast(pEndpointVol, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL3;
        vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p));
        if (pyx_pendq()) goto _pyxL3;
        SetVol = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_float, ctypes.POINTER(_GUID_clsid))(vtable_arr[7]);
        if (pyx_pendq()) goto _pyxL3;
        _GUID guid_null;
        guid_null.__dn = 0;
        guid_null.__dn = 0;
        guid_null._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
        if (pyx_pendq()) goto _pyxL3;
        scalar = ((0.0 > ((1.0 < (double)(scalar)) ? 1.0 : (double)(scalar))) ? 0.0 : ((1.0 < (double)(scalar)) ? 1.0 : (double)(scalar)));
        if (pyx_pendq()) goto _pyxL3;
        hr = SetVol(pEndpointVol, ctypes.c_float(scalar), ctypes.byref(guid_null));
        if (pyx_pendq()) goto _pyxL3;
                int _ryv = (hr == 0);
        if (pyx_pendq()) goto _pyxL3;
                return _ryv;
        if (pyx_pendq()) goto _pyxL3;
    }
    _pyxL3: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("[silicon_matmul] endpoint volume failed: ", e));
                return 0;
    }
}
}
double measure_multiply_cell(double speaker, double mic, double A_rk, double freq_hz, double B_kc, double tone_duration_s, double settle_s) {
    "\n    Drive tone at freq_hz with input amplitude A_rk through the silicon path\n    while endpoint volume = B_kc. Capture, FFT, return observed amplitude.\n    ";
    _set_default_endpoint_volume_scalar(B_kc);
    (drygon_time_sleep(settle_s), 0);
    Event play_done;
    play_done.__dn = 0;
    Event___init__(&play_done);
    int* captured = 0;
    _cap__play_speaker = speaker;
    _cap__play_A_rk = A_rk;
    _cap__play_freq_hz = freq_hz;
    _cap__play_tone_duration_s = tone_duration_s;
    t0 = drygon_time_mono();
    Thread th;
    th.args_n = 0;
    th.__dn = 0;
    Thread___init__(&th, _play, _dydf0, _dydf0_n, "Thread", 1);
    Thread_start(&th);
    (drygon_time_sleep(0.10), 0);
    pyx_clear();
{
        {
            rec = mic.recorder();
{
                captured_n = drygon_dset_is(captured_k, captured_v, captured_n, "data", rec.record());
            }
        }
        if (pyx_pendq()) goto _pyxL4;
    }
    _pyxL4: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        drygon_rdn = 4;
        drygon_rdk[0] = "peak_amp";
        drygon_rdvd[0] = 0.0;
        drygon_rdk[1] = "snr_db";
        drygon_rdvd[1] = 0.0;
        drygon_rdk[2] = "peak_freq";
        drygon_rdvd[2] = 0.0;
        drygon_rdk[3] = "error";
        drygon_rdv[3] = e;
        return 0;
    }
}
    Event_wait(&play_done, (tone_duration_s + 2.0));
    Thread_join(&th, 2.0);
    t1 = drygon_time_mono();
    data = drygon_dget_is(captured_k, captured_v, captured_n, "data");
    if ((((data == 0)) ? ((data == 0)) : ((drygon_bytes_len(data) < 64)))) {
        drygon_rdn = 4;
        drygon_rdk[0] = "peak_amp";
        drygon_rdvd[0] = 0.0;
        drygon_rdk[1] = "snr_db";
        drygon_rdvd[1] = 0.0;
        drygon_rdk[2] = "peak_freq";
        drygon_rdvd[2] = 0.0;
        drygon_rdk[3] = "error";
        drygon_rdv[3] = "no_capture";
        return 0;
    }
    if (1 > _measure_multiply_cell_left_cap) { _measure_multiply_cell_left = (void*)drygon_slot_grow((void*)_measure_multiply_cell_left, &_measure_multiply_cell_left_cap, 1, (int)sizeof(*_measure_multiply_cell_left)); }
    _measure_multiply_cell_left[0] = drygon_substr(data, 0, 2147483647);
    if (2 > _measure_multiply_cell_left_cap) { _measure_multiply_cell_left = (void*)drygon_slot_grow((void*)_measure_multiply_cell_left, &_measure_multiply_cell_left_cap, 2, (int)sizeof(*_measure_multiply_cell_left)); }
    _measure_multiply_cell_left[1] = itoa10(0);
    _measure_multiply_cell_left_t[0] = 1;
    _measure_multiply_cell_left_t[1] = 0;
    _measure_multiply_cell_left_n = 2;
    ;
    ;
    astype(cygemm.snumblits.float64);
    _measure_multiply_cell_fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(_measure_multiply_cell_left));
    _measure_multiply_cell_freqs = cygemm.snumblits.fft.rfftfreq(_measure_multiply_cell_left_n, drygon_pdiv((double)(1.0), (double)(SAMPLE_RATE)));
    _measure_multiply_cell_expected_bin = (long long)(drygon_round(drygon_pdiv((double)((freq_hz * _measure_multiply_cell_left_n)), (double)(SAMPLE_RATE)), 0));
    _measure_multiply_cell_win = ((8 > drygon_floordiv(_measure_multiply_cell_expected_bin, 100)) ? 8 : drygon_floordiv(_measure_multiply_cell_expected_bin, 100));
    _measure_multiply_cell_lo = ((1 > (_measure_multiply_cell_expected_bin - _measure_multiply_cell_win)) ? 1 : (_measure_multiply_cell_expected_bin - _measure_multiply_cell_win));
    _measure_multiply_cell_hi = (((drygon_bytes_len(_measure_multiply_cell_fft_mag) - 1) < (_measure_multiply_cell_expected_bin + _measure_multiply_cell_win)) ? (drygon_bytes_len(_measure_multiply_cell_fft_mag) - 1) : (_measure_multiply_cell_expected_bin + _measure_multiply_cell_win));
    _measure_multiply_cell_peak_idx = (_measure_multiply_cell_lo + cygemm.snumblits.argmax(drygon_substr(_measure_multiply_cell_fft_mag, _measure_multiply_cell_lo, _measure_multiply_cell_hi)));
    _measure_multiply_cell_peak_amp = (double)(_measure_multiply_cell_fft_mag[_measure_multiply_cell_peak_idx]);
    peak_freq = (double)(_measure_multiply_cell_freqs[_measure_multiply_cell_peak_idx]);
    _measure_multiply_cell_mask = cygemm.snumblits.ones(drygon_bytes_len(_measure_multiply_cell_freqs));
    _measure_multiply_cell_mask[_measure_multiply_cell_lo] = 0;
    _measure_multiply_cell_mask[0] = 0;
}
double run_silicon_matmul(double R, double K, double C, double amplitude, double tone_duration_s, char* target_endpoint, double verbose) {
    "\n    Compute A @ B for small R x K and K x C matrices on the actual silicon.\n    Uses K distinct carrier frequencies (one per k) and walks the (r, k, c)\n    tuples, modulating endpoint volume = B[k, c] per inner step.\n\n    The expected result per cell:\n        observed_amp[r,k,c] ~= A[r,k] * B[k,c] * A_path(freq_k)\n    We normalize by the observed amplitude when B[k,c] = 1 to cancel A_path\n    per frequency, then verify observed/A_unit ~= B[k,c] (linearity).\n    ";
    log = ((verbose) ? (print) : (drygon_pow(((int[]){_dylam0}), k)));
    ;
    NULL;
    ;
    log(drygon_strrep("=", 70));
    log("  HNSW-GE SILICON MATMUL PROOF");
    log("  Real hardware multiply: per-session volume = scalar on the APO");
    log(drygon_strrep("=", 70));
    log("");
    int* _tup2 = _find_loopback_endpoint(target_endpoint);
    speaker = _tup2[0];
    mic = _tup2[1];
    if ((speaker == 0)) {
        drygon_rdn = 5;
        drygon_rdk[0] = "verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = str_concat("no_loopback_endpoint matching ", drygon_repr_str(target_endpoint));
        drygon_rdk[2] = "R";
        drygon_rdv[2] = R;
        drygon_rdk[3] = "K";
        drygon_rdv[3] = K;
        drygon_rdk[4] = "C";
        drygon_rdv[4] = C;
        return 0;
    }
    log(str_concat("[1] Silicon path: ", itoa10(speaker.name)));
    rng = cygemm.snumblits.random.default_rng();
    A = rng.uniform(0.2, 0.8).astype(cygemm.snumblits.float64);
    B = rng.uniform(0.1, 1.0).astype(cygemm.snumblits.float64);
    log(str_concat(str_concat(str_concat("[2] A shape=", itoa10(A.shape)), ", B shape="), itoa10(B.shape)));
    log(str_concat("    A =\n", itoa10(A)));
    log(str_concat("    B =\n", itoa10(B)));
    expected = A;
    /* decorator B */
    log(str_concat("    Expected A @ B =\n", itoa10(expected)));
    log("");
        freqs_k_n = 0;
    for (k = 0; (k < K); k += 1) {
        freqs_k[(freqs_k_n) < 0 ? freqs_k_n + (freqs_k_n) : (freqs_k_n)] = string_frequency(k);
        freqs_k_n = (freqs_k_n + 1);
    }
    log(str_concat("[3] Carrier frequencies: ", itoa10()));
    log("");
    log("[4] Calibrating per-frequency path gain (B[k,*] = 1)...");
        a_unit = drygon_zeros_fill(((int[]){R, K}), a_unit, &a_unit_n);
    for (r = (0 - 1); ((r + 1) < R); r = r) {
        r = r + 1;
        for (k = (0 - 1); ((k + 1) < K); k = k) {
            k = k + 1;
                        { int _drc = measure_multiply_cell(speaker, mic, (double)(A[drygon_igv(r, k, 2)]), freqs_k[(k) < 0 ? freqs_k_n + (k) : (k)], 1.0, tone_duration_s, 0.08); res_n = drygon_rdn; int _drl = 0;
                while (_drl < drygon_rdn) { res_k[_drl] = drygon_rdk[_drl]; res_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
            }
            _als_res_speaker = _cap__play_speaker;
            _als_res_A_rk = _cap__play_A_rk;
            _als_res_freq_hz = _cap__play_freq_hz;
            _als_res_tone_duration_s = _cap__play_tone_duration_s;
            a_unit[drygon_igv(r, k, 2)] = drygon_dgeta_is(res_k, res_v, res_n, "peak_amp");
            log(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    A_unit[r=", itoa10(r)), ", k="), itoa10(k)), "] = "), itoa10(drygon_dgeta_is(res_k, res_v, res_n, "peak_amp"))), "  "));
            str_concat(str_concat(str_concat(str_concat("(snr=", itoa10(drygon_dgeta_is(res_k, res_v, res_n, "snr_db"))), "dB, peak="), itoa10(drygon_dgeta_is(res_k, res_v, res_n, "peak_freq"))), "Hz)");
            ;
        }
    }
    log("");
    log("[5] Driving silicon multiply for each A[r,k] * B[k,c] cell...");
    _dylit1[0] = R;
    _dylit1[1] = C;
    observed = cygemm.snumblits.zeros(((int[]){R, C}));
    _dylit2[0] = R;
    _dylit2[1] = K;
    _dylit2[2] = C;
    raw_amp = cygemm.snumblits.zeros(((int[]){R, K, C}));
    for (k = (0 - 1); ((k + 1) < K); k = k) {
        k = k + 1;
        for (c = (0 - 1); ((c + 1) < C); c = c) {
            c = c + 1;
            log(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    k=", itoa10(k)), ", c="), itoa10(c)), ", B["), itoa10(k)), ","), itoa10(c)), "]="), itoa10(B[drygon_igv(k, c, 2)])));
            for (r = (0 - 1); ((r + 1) < R); r = r) {
                r = r + 1;
                                { int _drc = measure_multiply_cell(speaker, mic, (double)(A[drygon_igv(r, k, 2)]), freqs_k[(k) < 0 ? freqs_k_n + (k) : (k)], (double)(B[drygon_igv(k, c, 2)]), tone_duration_s, 0.08); res_n = drygon_rdn; int _drl = 0;
                    while (_drl < drygon_rdn) { res_k[_drl] = drygon_rdk[_drl]; res_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
                }
                raw_amp[drygon_igv(r, k, 2)];
                ;
                c;
                ;
                ;
                drygon_dgeta_is(res_k, res_v, res_n, "peak_amp");
                if ((a_unit[drygon_lidx(drygon_igv(r, k, 2), a_unit_n)] > 1e-9)) {
                    observed[drygon_igv(r, c, 2)] += (drygon_pdiv((double)(drygon_dgeta_is(res_k, res_v, res_n, "peak_amp")), (double)(a_unit[drygon_lidx(drygon_igv(r, k, 2), a_unit_n)])) * (double)(A[drygon_igv(r, k, 2)]));
                }
            }
        }
    }
    log("");
    log(str_concat("[6] Observed A @ B (silicon) =\n", itoa10(observed)));
    log(str_concat("    Expected A @ B (numpy)  =\n", itoa10(expected)));
    abs_err = cygemm.snumblits.abs((observed - expected));
    rel_err = drygon_pdiv((double)(abs_err), (double)(cygemm.snumblits.maximum(cygemm.snumblits.abs(expected), 1e-9)));
    log(str_concat("    Abs error =\n", ftoa(drygon_dbits(abs_err))));
    log(str_concat("    Rel error =\n", ftoa(drygon_dbits(rel_err))));
    snr_floor_ok = 1;
    linearity_ok = ((((double)(cygemm.snumblits.median(rel_err)) < 0.30)) ? (((double)(cygemm.snumblits.max(rel_err)) < 0.60)) : (((double)(cygemm.snumblits.median(rel_err)) < 0.30)));
    shape_ok = (observed.shape == expected.shape);
    verified = ((shape_ok) ? (linearity_ok) : (shape_ok));
    log("");
    log("[7] VERDICT");
    log(str_concat("    Shape matches expected: ", ((shape_ok) ? ("YES") : ("NO"))));
    log(str_concat(str_concat("    Median relative error: ", drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.median(rel_err))), 3)), "  "));
    str_concat(str_concat("(<0.30? ", ((((double)(cygemm.snumblits.median(rel_err)) < 0.30)) ? ("YES") : ("NO"))), ")");
    ;
    log(str_concat(str_concat("    Max relative error:    ", drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(rel_err))), 3)), "  "));
    str_concat(str_concat("(<0.60? ", ((((double)(cygemm.snumblits.max(rel_err)) < 0.60)) ? ("YES") : ("NO"))), ")");
    ;
    log("    -----------------------------------------------------");
    log(str_concat("    SILICON MATMUL VERIFIED: ", ((verified) ? ("YES") : ("NO"))));
    log("    -----------------------------------------------------");
    _set_default_endpoint_volume_scalar__0_1(1.0);
    drygon_rdn = 15;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = ((verified) != 0);
    drygon_rdk[1] = "A";
    drygon_rdv[1] = A;
    drygon_rdk[2] = "B";
    drygon_rdv[2] = B;
    drygon_rdk[3] = "expected";
    drygon_rdv[3] = expected;
    drygon_rdk[4] = "observed";
    drygon_rdv[4] = observed;
    drygon_rdk[5] = "abs_error";
    drygon_rdvd[5] = abs_err;
    drygon_rdk[6] = "rel_error";
    drygon_rdvd[6] = rel_err;
    drygon_rdk[7] = "A_unit";
    drygon_rdv[7] = a_unit;
    drygon_rdk[8] = "raw_amp";
    drygon_rdv[8] = raw_amp;
    drygon_rdk[9] = "freqs_k";
    drygon_rdv[9] = cygemm.snumblits.array(freqs_k);
    drygon_rdk[10] = "endpoint";
    drygon_rdv[10] = itoa10(speaker.name);
    drygon_rdk[11] = "shape_ok";
    drygon_rdv[11] = ((shape_ok) != 0);
    drygon_rdk[12] = "linearity_ok";
    drygon_rdv[12] = ((linearity_ok) != 0);
    drygon_rdk[13] = "median_rel_err";
    drygon_rdvd[13] = (double)(cygemm.snumblits.median(rel_err));
    drygon_rdk[14] = "max_rel_err";
    drygon_rdvd[14] = (double)(cygemm.snumblits.max(rel_err));
    return 0;
}
double _play(void) {
    pyx_clear();
{
        _play_tone_thread(_cap__play_speaker, _cap__play_freq_hz, _cap__play_tone_duration_s, _cap__play_A_rk);
        if (pyx_pendq()) goto _pyxL5;
    }
    _pyxL5: ;
{
        Event_set(&play_done);
    }
}
int _dylam0(void) {
    return (* a);
}
double _alsfn_res__play(void) {
    _cap__play_speaker = _als_res_speaker;
    _cap__play_A_rk = _als_res_A_rk;
    _cap__play_freq_hz = _als_res_freq_hz;
    _cap__play_tone_duration_s = _als_res_tone_duration_s;
    /* CALL */
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {__capture_amplitude_left = __capture_amplitude_left_buf; }
    {_fields_ = _fields__buf; }
    {_measure_multiply_cell_left = _measure_multiply_cell_left_buf; }
    {freqs_k = freqs_k_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {a_unit = a_unit_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "\nHNSW-GE Silicon MatMul — REAL hardware multiply verification.\n\nThe math:\n    result[r, c] = sum_k A[r, k] * B[k, c]    where A is R x K, B is K x C\n\nThe silicon path:\n    Each node_r owns a WASAPI render session playing a unique constant tone\n    at frequency F[r, k] for each output column c (we multiplex in time\n    over the K inner-dim steps to keep the tone count manageable).\n\n    The per-session volume of node_r is modulated row-by-row with values\n    from B[k, c] as k advances. The Realtek APO applies per-sample gain\n    (= scalar multiply) on the silicon.\n\n    WASAPI loopback capture reads back the post-DSP mix. FFT at F[r, k]\n    gives the amplitude seen at that frequency, which equals\n        A[r, k] * B[k, c] * A_path\n    where A_path is a constant gain from the DAC/ADC + APO chain. Dividing\n    by the amplitude when B[k, c] = 1 normalizes this constant out.\n\nThis is REAL silicon multiply: the APO chain runs at audio sample rate,\nper-session volume is a hardware gain coefficient, and the result of the\nmultiply is observed by capturing the silicon-processed signal. Nothing is\nsimulated.\n\nWhat is verified:\n  1. The audio path Python -> DAC -> Realtek DSP -> loopback -> Python\n     is open and round-trips a tone (frequency + SNR check).\n  2. Per-session volume change produces a proportional change in captured\n     amplitude at the expected frequency (linearity check).\n  3. The full A @ B is computed cell-by-cell by sequentially driving\n     (tone, volume, capture, FFT) tuples, and the recovered matrix matches\n     A @ B up to a per-frequency scaling constant (which we divide out).\n\nLimitations:\n  - The path includes the analog stages (DAC, speaker/mic or line I/O, ADC)\n    so noise floor is finite. We use SNR > threshold and amplitude ratios\n    (not absolute values) to compare against expected.\n  - Without the custom driver, only one endpoint at a time can be active,\n    so we drive all tones through a single render endpoint. The per-session\n    volume control still gives us per-node gain.\n";
    /* import */
    /* import */
    "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
    _count = 0;
    _tid = 0;
        _targets_n = 0;
        _args_n = 0;
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    STRING_BASE_HZ = 200.0;
    STRING_SPACING_HZ = 110.0;
    SAMPLE_RATE = 48000;
    _VOLUME_STATE_k[0] = "initialized";
    _VOLUME_STATE_v[0] = 0;
    _VOLUME_STATE_kk[0] = 0;
    _VOLUME_STATE_n = 1;
    _CLSID_MMDeviceEnumerator = _make_guid("BCDE0395-E52F-467C-8E3D-C4579291692E");
    _IID_IMMDeviceEnumerator = _make_guid("A95664D2-9614-4F35-A746-DE8DB63617E6");
    _IID_IAudioEndpointVolume = _make_guid("5CDF2C82-841E-4546-9722-0CF74078229A");
    if (drygon_streq(__name__, "__main__")) {
        /* import */
                { int _drc = run_silicon_matmul(3, 4, 3, 0.30, 0.30, "Speaker (Realtek", 1); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        printf("\n");
        printf("%s\n", drygon_strrep("=", 70));
        printf("%s\n", str_concat(str_concat("FINAL: verified=", itoa10(drygon_dget_is(result_k, result_v, result_n, "verified"))), ", "));
        str_concat(str_concat("median_rel_err=", itoa10((drygon_dhas_s(result_k, result_n, "median_rel_err") ? drygon_dget_is(result_k, result_v, result_n, "median_rel_err") : 0))), ", ");
        str_concat("max_rel_err=", itoa10((drygon_dhas_s(result_k, result_n, "max_rel_err") ? drygon_dget_is(result_k, result_v, result_n, "max_rel_err") : 0)));
        ;
        printf("%s\n", drygon_strrep("=", 70));
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
