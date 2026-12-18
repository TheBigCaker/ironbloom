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

int c_void_p(void) { return 0; }
int c_float(void) { return 0; }
int c_ulong(void) { return 0; }
int c_int(void) { return 0; }
int c_uint32(void) { return 0; }
int c_uint64(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int c_long(void) { return 0; }
int GUID(void) { return 0; }
int COMMETHOD(void) { return 0; }
int IUnknown(void) { return 0; }
int _count;
int _tid;
int _Thread_start_n;
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int IID_IAudioSessionManager;
int IID_ISimpleAudioVolume;
int CLSCTX_ALL;
int ole32;
int _iid_;
int pEnum;
int _get_default_render_device_hr;
int _get_default_render_device_vtable;
int _get_default_render_device_vtable_arr;
int GetDefaultAudioEndpoint_proto;
int _get_default_render_device_pDevice;
int dev_vtable;
int dev_vtable_arr;
int GetId_proto;
int pIdStr;
int wid;
int _get_session_volume_interfac_vtable;
int _get_session_volume_interfac_vtable_arr;
int Activate_proto;
int pSessionMgr;
int _get_session_volume_interfac_hr;
int sm_vtable;
int sm_vtable_arr;
int GetSimpleAudioVolume_proto;
int _get_session_volume_interfac_guid_null;
int _get_session_volume_interfac_pSimpleVol;
int _set_session_volume_vtable;
int _set_session_volume_vtable_arr;
int SetMasterVolume_proto;
int _set_session_volume_guid_null;
int _set_session_volume_hr;
int _get_session_volume_vtable;
int _get_session_volume_vtable_arr;
int GetMasterVolume_proto;
int level;
int _get_session_volume_hr;
int n_samples;
int _decode_amplitude_n;
int bin_i;
int _run_session_volume_proof_pDevice;
int _run_session_volume_proof_pSimpleVol;
int loop_speaker;
int loop_mic;
int spk;
int m;
int actual_vol;
int ole32_local;
int pt;
int rec;
int captured;
int exps;
int meas;
int verified;

int iterable_n;
int* iterable;

double freq_hz;
double duration_seconds;
double amplitude;
double t;
double _encode_constant_tone_sig;
double fft_mag;
double freq;
double audio;
double vol;
double expected_amp;
double measured_amp;
double ratio;
double slope;
double predicted;
double ss_res;
double ss_tot;
double r_squared;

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
char* _decode_amplitude_sig_buf[DRYGON_SLOT_CAP]; static char* * _decode_amplitude_sig = _decode_amplitude_sig_buf;
static int _decode_amplitude_sig_cap = DRYGON_SLOT_CAP;
int _decode_amplitude_sig_n;
char _decode_amplitude_sig_t[DRYGON_SLOT_CAP];
double volume_levels_buf[DRYGON_SLOT_CAP]; static double * volume_levels = volume_levels_buf;
static int volume_levels_cap = DRYGON_SLOT_CAP;
int volume_levels_n;
void* results_buf[DRYGON_SLOT_CAP]; static void* * results = results_buf;
static int results_cap = DRYGON_SLOT_CAP;
int results_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* capture_k[DRYGON_SLOT_CAP];
char* capture_v[DRYGON_SLOT_CAP];
int capture_n;
int capture_kk[DRYGON_SLOT_CAP];
char* r_k[DRYGON_SLOT_CAP];
int r_v[DRYGON_SLOT_CAP];
int r_n;
int r_kk[DRYGON_SLOT_CAP];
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


double _dylit0[2];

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
static int IMMDeviceEnumerator_clsid = 109;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IMMDeviceEnumerator__iid_ = 0;
typedef struct IMMDeviceEnumerator {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IMMDeviceEnumerator;
static IMMDeviceEnumerator _gcs9;
static IMMDeviceEnumerator _gct9;
static IMMDeviceEnumerator* _gt19(IMMDeviceEnumerator v) { _gcs9 = v; return &_gcs9; }
static IMMDeviceEnumerator* _gt29(IMMDeviceEnumerator v) { _gct9 = v; return &_gct9; }
int get_default_render_device(void) {
    "Get the IMMDevice interface for the default render endpoint.";
    pEnum = c_void_p();
    _get_default_render_device_hr = ole32.CoCreateInstance(byref(CLSID_MMDeviceEnumerator), NULL, CLSCTX_ALL, byref(IID_IMMDeviceEnumerator), byref(pEnum));
    if ((((_get_default_render_device_hr != 0)) ? ((_get_default_render_device_hr != 0)) : ((!pEnum.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("CoCreateInstance failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("CoCreateInstance failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    _get_default_render_device_vtable = ctypes.cast(pEnum, POINTER(c_void_p))[0];
    _get_default_render_device_vtable_arr = ctypes.cast(_get_default_render_device_vtable, POINTER(c_void_p));
    GetDefaultAudioEndpoint_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_int, c_int, POINTER(c_void_p))(_get_default_render_device_vtable_arr[4]);
    _get_default_render_device_pDevice = c_void_p();
    _get_default_render_device_hr = GetDefaultAudioEndpoint_proto(pEnum, 0, 0, byref(_get_default_render_device_pDevice));
    if ((((_get_default_render_device_hr != 0)) ? ((_get_default_render_device_hr != 0)) : ((!_get_default_render_device_pDevice.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetDefaultAudioEndpoint failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetDefaultAudioEndpoint failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    dev_vtable = ctypes.cast(_get_default_render_device_pDevice, POINTER(c_void_p))[0];
    dev_vtable_arr = ctypes.cast(dev_vtable, POINTER(c_void_p));
    GetId_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(dev_vtable_arr[5]);
    pIdStr = c_void_p();
    _get_default_render_device_hr = GetId_proto(_get_default_render_device_pDevice, byref(pIdStr));
    if ((((_get_default_render_device_hr == 0)) ? (pIdStr.value) : ((_get_default_render_device_hr == 0)))) {
        pyx_clear();
{
            wid = ctypes.wstring_at(pIdStr.value);
            if (pyx_pendq()) goto _pyxL0;
            printf("%s\n", str_concat("    Default device ID: ", itoa10(wid)));
            if (pyx_pendq()) goto _pyxL0;
        }
        _pyxL0: ;
if (pyx_pendq()) {
char* e = pyx_repr();
        char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
        char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
            printf("%s\n", str_concat("    Device ID ptr: ", itoa10(pIdStr.value)));
        }
}
        ole32.CoTaskMemFree(pIdStr);
    }
    return _get_default_render_device_pDevice;
}
int get_session_volume_interface(int pDevice) {
    "Activate IAudioSessionManager on the device, then GetSimpleAudioVolume for current process.";
    _get_session_volume_interfac_vtable = ctypes.cast(pDevice, POINTER(c_void_p))[0];
    _get_session_volume_interfac_vtable_arr = ctypes.cast(_get_session_volume_interfac_vtable, POINTER(c_void_p));
    Activate_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p))(_get_session_volume_interfac_vtable_arr[3]);
    pSessionMgr = c_void_p();
    _get_session_volume_interfac_hr = Activate_proto(pDevice, byref(IID_IAudioSessionManager), CLSCTX_ALL, NULL, byref(pSessionMgr));
    if ((((_get_session_volume_interfac_hr != 0)) ? ((_get_session_volume_interfac_hr != 0)) : ((!pSessionMgr.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("IMMDevice::Activate(IAudioSessionManager) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("IMMDevice::Activate(IAudioSessionManager) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    sm_vtable = ctypes.cast(pSessionMgr, POINTER(c_void_p))[0];
    sm_vtable_arr = ctypes.cast(sm_vtable, POINTER(c_void_p));
    GetSimpleAudioVolume_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_ulong, POINTER(c_void_p))(sm_vtable_arr[4]);
    _get_session_volume_interfac_guid_null = GUID();
    _get_session_volume_interfac_pSimpleVol = c_void_p();
    _get_session_volume_interfac_hr = GetSimpleAudioVolume_proto(pSessionMgr, byref(_get_session_volume_interfac_guid_null), 0, byref(_get_session_volume_interfac_pSimpleVol));
    if ((((_get_session_volume_interfac_hr != 0)) ? ((_get_session_volume_interfac_hr != 0)) : ((!_get_session_volume_interfac_pSimpleVol.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetSimpleAudioVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetSimpleAudioVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    return _get_session_volume_interfac_pSimpleVol;
}
void set_session_volume(int pSimpleVol, int level) {
    "Set master volume to level (0.0 to 1.0).";
    _set_session_volume_vtable = ctypes.cast(pSimpleVol, POINTER(c_void_p))[0];
    _set_session_volume_vtable_arr = ctypes.cast(_set_session_volume_vtable, POINTER(c_void_p));
    SetMasterVolume_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_float, POINTER(GUID))(_set_session_volume_vtable_arr[3]);
    _set_session_volume_guid_null = GUID();
    _set_session_volume_hr = SetMasterVolume_proto(pSimpleVol, c_float(level), byref(_set_session_volume_guid_null));
    if ((_set_session_volume_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("SetMasterVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("SetMasterVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
void set_session_volume__0_2(int pSimpleVol, double level) {
    "Set master volume to level (0.0 to 1.0).";
    _set_session_volume_vtable = ctypes.cast(pSimpleVol, POINTER(c_void_p))[0];
    _set_session_volume_vtable_arr = ctypes.cast(_set_session_volume_vtable, POINTER(c_void_p));
    SetMasterVolume_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_float, POINTER(GUID))(_set_session_volume_vtable_arr[3]);
    _set_session_volume_guid_null = GUID();
    _set_session_volume_hr = SetMasterVolume_proto(pSimpleVol, c_float(level), byref(_set_session_volume_guid_null));
    if ((_set_session_volume_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("SetMasterVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("SetMasterVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
float get_session_volume(int pSimpleVol) {
    _get_session_volume_vtable = ctypes.cast(pSimpleVol, POINTER(c_void_p))[0];
    _get_session_volume_vtable_arr = ctypes.cast(_get_session_volume_vtable, POINTER(c_void_p));
    GetMasterVolume_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_float))(_get_session_volume_vtable_arr[4]);
    level = c_float();
    _get_session_volume_hr = GetMasterVolume_proto(pSimpleVol, byref(level));
    return (double)(level.value);
}
double encode_constant_tone(double freq_hz, double sample_rate, double duration_seconds, double amplitude) {
    "Generate a constant tone that will be multiplied by session volume.";
    n_samples = (int)((sample_rate * duration_seconds));
    t = drygon_pdiv((double)(cygemm.snumblits.arange(n_samples)), (double)(sample_rate));
    _encode_constant_tone_sig = (amplitude * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq_hz) * t)));
    _dylit0[0] = _encode_constant_tone_sig;
    _dylit0[1] = _encode_constant_tone_sig;
    return cygemm.snumblits.stack(((int[]){_encode_constant_tone_sig, _encode_constant_tone_sig})).astype(cygemm.snumblits.float32);
}
double decode_amplitude(char* audio, double freq_hz, double sample_rate) {
    "Decode the captured amplitude at the given frequency.";
    if (1 > _decode_amplitude_sig_cap) { _decode_amplitude_sig = (void*)drygon_slot_grow((void*)_decode_amplitude_sig, &_decode_amplitude_sig_cap, 1, (int)sizeof(*_decode_amplitude_sig)); }
    _decode_amplitude_sig[0] = drygon_substr(audio, 0, 2147483647);
    if (2 > _decode_amplitude_sig_cap) { _decode_amplitude_sig = (void*)drygon_slot_grow((void*)_decode_amplitude_sig, &_decode_amplitude_sig_cap, 2, (int)sizeof(*_decode_amplitude_sig)); }
    _decode_amplitude_sig[1] = itoa10(0);
    _decode_amplitude_sig_t[0] = 1;
    _decode_amplitude_sig_t[1] = 0;
    _decode_amplitude_sig_n = 2;
    ;
    ;
    (((audio.ndim == 2)) ? (astype(cygemm.snumblits.float64)) : (audio.astype(cygemm.snumblits.float64)));
    _decode_amplitude_n = _decode_amplitude_sig_n;
    if ((_decode_amplitude_n == 0)) {
        return 0.0;
    }
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(_decode_amplitude_sig));
    bin_i = (long long)(drygon_round(drygon_pdiv((double)((freq_hz * _decode_amplitude_n)), (double)(sample_rate)), 0));
    if ((((0 <= bin_i)) ? ((bin_i < drygon_bytes_len(fft_mag))) : ((0 <= bin_i)))) {
        return drygon_pdiv((double)(((double)(fft_mag[bin_i]) * 2.0)), (double)(_decode_amplitude_n));
    }
    return 0.0;
}
double decode_amplitude__0(double audio, double freq_hz, double sample_rate) {
    "Decode the captured amplitude at the given frequency.";
    if (1 > _decode_amplitude_sig_cap) { _decode_amplitude_sig = (void*)drygon_slot_grow((void*)_decode_amplitude_sig, &_decode_amplitude_sig_cap, 1, (int)sizeof(*_decode_amplitude_sig)); }
    _decode_amplitude_sig[0] = drygon_substr(audio, 0, 2147483647);
    if (2 > _decode_amplitude_sig_cap) { _decode_amplitude_sig = (void*)drygon_slot_grow((void*)_decode_amplitude_sig, &_decode_amplitude_sig_cap, 2, (int)sizeof(*_decode_amplitude_sig)); }
    _decode_amplitude_sig[1] = itoa10(0);
    _decode_amplitude_sig_t[0] = 1;
    _decode_amplitude_sig_t[1] = 0;
    _decode_amplitude_sig_n = 2;
    ;
    ;
    (((audio.ndim == 2)) ? (astype(cygemm.snumblits.float64)) : (audio.astype(cygemm.snumblits.float64)));
    _decode_amplitude_n = _decode_amplitude_sig_n;
    if ((_decode_amplitude_n == 0)) {
        return 0.0;
    }
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(_decode_amplitude_sig));
    bin_i = (long long)(drygon_round(drygon_pdiv((double)((freq_hz * _decode_amplitude_n)), (double)(sample_rate)), 0));
    if ((((0 <= bin_i)) ? ((bin_i < drygon_bytes_len(fft_mag))) : ((0 <= bin_i)))) {
        return drygon_pdiv((double)(((double)(fft_mag[bin_i]) * 2.0)), (double)(_decode_amplitude_n));
    }
    return 0.0;
}
double run_session_volume_proof(void) {
    "Verify that per-session volume linearly modulates captured amplitude.";
    py_raise_str("ImportError", "No module named 'soundcard'");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE SESSION-VOLUME SILICON-MULTIPLY\n");
    printf("  Real-time volume control IS silicon multiplication\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("[1] Getting default render device...\n");
    _run_session_volume_proof_pDevice = get_default_render_device();
    printf("%s\n", str_concat("    Got IMMDevice: ", itoa10(_run_session_volume_proof_pDevice.value)));
    printf("[2] Getting session volume interface...\n");
    _run_session_volume_proof_pSimpleVol = get_session_volume_interface(_run_session_volume_proof_pDevice);
    printf("%s\n", str_concat("    Got ISimpleAudioVolume: ", itoa10(_run_session_volume_proof_pSimpleVol.value)));
    printf("[3] Discovering render endpoint with WASAPI loopback...\n");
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
                    if (pyx_pendq()) goto _pyxL1;
                    loop_speaker = spk;
                    if (pyx_pendq()) goto _pyxL1;
                    loop_mic = m;
                    if (pyx_pendq()) goto _pyxL1;
                    break;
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
    printf("[4] Encoding constant 1kHz tone...\n");
    freq = 1000.0;
    audio = encode_constant_tone(freq, 48000, 1.0, 0.5);
    printf("%s\n", str_concat("    Audio peak: ", drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))), 4)));
    if (1 > volume_levels_cap) { volume_levels = (void*)drygon_slot_grow((void*)volume_levels, &volume_levels_cap, 1, (int)sizeof(*volume_levels)); }
    volume_levels[0] = 0.0;
    if (2 > volume_levels_cap) { volume_levels = (void*)drygon_slot_grow((void*)volume_levels, &volume_levels_cap, 2, (int)sizeof(*volume_levels)); }
    volume_levels[1] = 0.25;
    if (3 > volume_levels_cap) { volume_levels = (void*)drygon_slot_grow((void*)volume_levels, &volume_levels_cap, 3, (int)sizeof(*volume_levels)); }
    volume_levels[2] = 0.5;
    if (4 > volume_levels_cap) { volume_levels = (void*)drygon_slot_grow((void*)volume_levels, &volume_levels_cap, 4, (int)sizeof(*volume_levels)); }
    volume_levels[3] = 0.75;
    if (5 > volume_levels_cap) { volume_levels = (void*)drygon_slot_grow((void*)volume_levels, &volume_levels_cap, 5, (int)sizeof(*volume_levels)); }
    volume_levels[4] = 1.0;
    volume_levels_n = 5;
        results_n = 0;
    printf("\n");
    printf("[5] Testing volume -> amplitude linearity...\n");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    ", drygon_pad("volume", 8, 1)), " "), drygon_pad("expected_amp", 14, 1)), " "), drygon_pad("measured_amp", 14, 1)), " "), drygon_pad("ratio", 8, 1)));
    {
        double vol;
        int _dyi2 = 0;
        while (_dyi2 < volume_levels_n) {
            vol = volume_levels[_dyi2];
            set_session_volume(_run_session_volume_proof_pSimpleVol, vol);
            actual_vol = get_session_volume(_run_session_volume_proof_pSimpleVol);
            expected_amp = (0.5 * actual_vol);
            capture_k[0] = "data";
            capture_v[0] = itoa10(NULL);
            capture_kk[0] = 0;
            capture_k[1] = "err";
            capture_v[1] = itoa10(NULL);
            capture_kk[1] = 0;
            capture_n = 2;
                        void _play(void) {
                ole32_local = ctypes.windll.ole32;
                ole32_local.CoInitialize(NULL);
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
                    ole32_local.CoUninitialize();
                }
            }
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
                if (pyx_pendq()) goto _pyxL3;
            }
            _pyxL3: ;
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
            if ((drygon_slen(drygon_dgeta_ss(capture_k, capture_v, capture_n, "err")) != 0)) {
                printf("%s\n", str_concat(str_concat(str_concat("    ", drygon_pad(drygon_ftoa_prec(drygon_dbits(vol), 2), 8, 1)), " ERROR: "), drygon_dgeta_ss(capture_k, capture_v, capture_n, "err")));
                continue;
            }
            measured_amp = decode_amplitude__0(drygon_dgeta_ss(capture_k, capture_v, capture_n, "data"), freq, 48000);
            ratio = (((expected_amp > 1e-9)) ? (drygon_pdiv((double)(measured_amp), (double)(expected_amp))) : (0.0));
            if (results_n >= results_cap) { results = (void*)drygon_slot_grow((void*)results, &results_cap, results_n + 1, (int)sizeof(*results)); }
            results[results_n] = drygon_dd_make(4);
            drygon_dd_setk((char*)results[results_n], 0, "volume");
            drygon_dd_setv((char*)results[results_n], 0, ftoa(drygon_dbits(vol)));
            drygon_dd_setk((char*)results[results_n], 1, "expected_amp");
            drygon_dd_setv((char*)results[results_n], 1, ftoa(drygon_dbits(expected_amp)));
            drygon_dd_setk((char*)results[results_n], 2, "measured_amp");
            drygon_dd_setv((char*)results[results_n], 2, ftoa(drygon_dbits(measured_amp)));
            drygon_dd_setk((char*)results[results_n], 3, "ratio");
            drygon_dd_setv((char*)results[results_n], 3, ftoa(drygon_dbits(ratio)));
            results_n = results_n + 1;
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    ", drygon_pad(drygon_ftoa_prec(drygon_dbits(vol), 2), 8, 1)), " "), drygon_pad(drygon_ftoa_prec(drygon_dbits(expected_amp), 4), 14, 1)), " "), drygon_pad(drygon_ftoa_prec(drygon_dbits(measured_amp), 4), 14, 1)), " "), drygon_pad(drygon_ftoa_prec(drygon_dbits(ratio), 3), 8, 1)));
            _dyi2 = _dyi2 + 1;
        }
    }
    set_session_volume__0_2(_run_session_volume_proof_pSimpleVol, 1.0);
    printf("\n");
    printf("[6] Linearity analysis:\n");
    if ((results_n >= 3)) {
                        _dycp0_n = 0;
        {
            int r;
            int _dyi3 = 0;
            while (_dyi3 < results_n) {
                r = results[_dyi3];
                _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_dgeta_is(r_k, r_v, r_n, "expected_amp");
                _dycp0_n = (_dycp0_n + 1);
                _dyi3 = _dyi3 + 1;
            }
        }
        exps = cygemm.snumblits.array(_dycp0);
                        _dycp1_n = 0;
        {
            int r;
            int _dyi4 = 0;
            while (_dyi4 < results_n) {
                r = results[_dyi4];
                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_dgeta_is(r_k, r_v, r_n, "measured_amp");
                _dycp1_n = (_dycp1_n + 1);
                _dyi4 = _dyi4 + 1;
            }
        }
        meas = cygemm.snumblits.array(_dycp1);
        slope = (double)(drygon_pdiv((double)(cygemm.snumblits.sum((meas * exps))), (double)(((cygemm.snumblits.sum(drygon_pow(exps, 2)) > 1e-12) ? cygemm.snumblits.sum(drygon_pow(exps, 2)) : 1e-12))));
        if ((slope > 0)) {
            predicted = (slope * exps);
            ss_res = (double)(cygemm.snumblits.sum(drygon_powf((meas - predicted), 2)));
            ss_tot = (double)(cygemm.snumblits.sum(drygon_pow((meas - cygemm.snumblits.mean(meas)), 2)));
            r_squared = (((ss_tot > 1e-12)) ? ((1.0 - drygon_pdiv((double)(ss_res), (double)(ss_tot)))) : (0.0));
        }
        else {
            r_squared = 0.0;
        }
        printf("%s\n", str_concat(str_concat("    Linear slope:  ", drygon_ftoa_prec(drygon_dbits(slope), 4)), "  (1.0 = perfect)"));
        printf("%s\n", str_concat(str_concat("    R-squared:     ", drygon_ftoa_prec(drygon_dbits(r_squared), 4)), "  (1.0 = perfect linear)"));
        verified = (((r_squared > 0.90)) ? ((((0.5 < slope)) ? ((slope < 1.5)) : ((0.5 < slope)))) : ((r_squared > 0.90)));
    }
    else {
        verified = 0;
    }
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  VERDICT\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat("    Volume -> amplitude linearity: R^2 = ", drygon_ftoa_prec(drygon_dbits(r_squared), 4)));
    printf("%s\n", str_concat("    Linear slope: ", drygon_ftoa_prec(drygon_dbits(slope), 4)));
    printf("%s\n", "    ------------------------------------------------------------------");
    printf("%s\n", "    SESSION-VOLUME SILICON-MULTIPLY:  ");
    ((verified) ? ("VERIFIED") : ("FAILED"));
    ;
    printf("%s\n", "    ------------------------------------------------------------------");
    if (verified) {
        printf("\n");
        printf("    >>> Per-session volume control linearly modulates\n");
        printf("    >>> the captured signal amplitude. The Windows audio\n");
        printf("    >>> engine (silicon + driver) is performing the multiply\n");
        printf("    >>> A * V in real-time as audio plays through the DSP.\n");
        printf("    >>>\n");
        printf("    >>> This IS true silicon multiply, just for scalars.\n");
        printf("    >>> To multiply matrices: drive volume with B[k,c] while\n");
        printf("    >>> playing row-k of A. Capture result = A*B(k,c).\n");
    }
    drygon_rdn = 4;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = verified;
    drygon_rdk[1] = "slope";
    drygon_rdvd[1] = slope;
    drygon_rdk[2] = "r_squared";
    drygon_rdvd[2] = r_squared;
    drygon_rdk[3] = "results";
    drygon_rdv[3] = results;
    return 0;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {_methods_ = _methods__buf; }
    {_decode_amplitude_sig = _decode_amplitude_sig_buf; }
    {volume_levels = volume_levels_buf; }
    {results = results_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "Full silicon-multiply: drive per-session volume via WASAPI IAudioSessionManager.";
    "A constant signal plays while volume is modulated by B[k] in real-time.";
    "The audio engine applies volume as a multiplication on the playback signal.";
    /* import */
    "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
    _count = 0;
    _tid = 0;
        _targets_n = 0;
        _args_n = 0;
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLSID_MMDeviceEnumerator = GUID("{BCDE0395-E52F-467C-8E3D-C4579291692E}");
    IID_IMMDeviceEnumerator = GUID("{A95664D2-9614-4F35-A746-DE8DB63617E6}");
    IID_IMMDevice = GUID("{D666063F-1587-4E43-81F1-B948E807363F}");
    IID_IAudioSessionManager = GUID("{BFA971F1-4D5E-40BB-935E-967039BFBEE4}");
    IID_ISimpleAudioVolume = GUID("{87CE5498-68D6-44E5-9215-6DA47CC8832D}");
    CLSCTX_ALL = 23;
    ole32 = ctypes.windll.ole32;
    ole32.CoInitialize(NULL);
    if (drygon_streq(__name__, "__main__")) {
                { int _drc = run_session_volume_proof(); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        printf("\n");
        printf("%s\n", str_concat("FINAL: ", itoa10(result)));
        /* import */
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
