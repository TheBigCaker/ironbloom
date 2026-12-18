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

int c_void_p(void) { return 0; }
int c_int(void) { return 0; }
int c_uint32(void) { return 0; }
int c_ubyte(void) { return 0; }
int c_uint16(void) { return 0; }
int c_uint64(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int c_long(void) { return 0; }
int c_wchar_p(void) { return 0; }
int c_int64(void) { return 0; }
int WINFUNCTYPE(void) { return 0; }
int Structure(void) { return 0; }
int c_uint8(void) { return 0; }
int c_uint(void) { return 0; }
int GUID(void) { return 0; }
int CoCreateInstance(void) { return 0; }
int _count;
int _tid;
int n;
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int IID_IAudioClient;
int IID_IAudioCaptureClient;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int _pack_;
int ole32;
int argtypes_;
char* call_args;
int _NativeWASAPILoopback__com_c_vtable;
int _NativeWASAPILoopback__com_c_vtable_arr;
int fn;
int _NativeWASAPILoopback_enumer_pEnum;
int _NativeWASAPILoopback_enumer_vtable;
int _NativeWASAPILoopback_enumer_vtable_arr;
int EnumAudio;
int pColl;
int cv;
int ca;
int GetCount;
int count;
int Item;
int i;
int _NativeWASAPILoopback_enumer_pDev;
int _NativeWASAPILoopback_enumer_dev_vt;
int _NativeWASAPILoopback_enumer_dev_arr;
int GetId;
int pStr;
int wid;
char* endpoint_id;
int _NativeWASAPILoopback_open_pEnum;
int enum_vtable;
int enum_arr;
int GetDevice;
int _NativeWASAPILoopback_open_pDev;
int _NativeWASAPILoopback_open_hr;
int _NativeWASAPILoopback_open_dev_vt;
int _NativeWASAPILoopback_open_dev_arr;
int Activate;
int pAC;
int _NativeWASAPILoopback_open_ac_vt;
int _NativeWASAPILoopback_open_ac_arr;
int GetMixFormat;
int pFmt;
int fmt;
int fmt_in;
int Initialize;
int GetService;
int pCap;
int GetBufferSize;
int _NativeWASAPILoopback_open_sz;
int Start;
int num_frames;
int cap_vt;
int cap_arr;
int GetNext;
int GetBuffer;
int ReleaseBuffer;
int total;
int _NativeWASAPILoopback_captur_sz;
int ppData;
int nFrames;
int flags;
int _NativeWASAPILoopback_captur_hr;
int n_bytes;
int raw;
int samples;
char* result;
char* _NativeWASAPILoopback_close_ac_vt;
int _NativeWASAPILoopback_close_ac_arr;
int Stop;
int _find_loopback_endpoint_lb;
int lb;
char* e;
char* cap;

int iterable_n;
int* iterable;

double deadline;

int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
char* _NativeWASAPILoopback_enumer_endpoints_buf[DRYGON_SLOT_CAP]; static char* * _NativeWASAPILoopback_enumer_endpoints = _NativeWASAPILoopback_enumer_endpoints_buf;
static int _NativeWASAPILoopback_enumer_endpoints_cap = DRYGON_SLOT_CAP;
int _NativeWASAPILoopback_enumer_endpoints_n;
char* _NativeWASAPILoopback_open_f_endpoints_buf[DRYGON_SLOT_CAP]; static char* * _NativeWASAPILoopback_open_f_endpoints = _NativeWASAPILoopback_open_f_endpoints_buf;
static int _NativeWASAPILoopback_open_f_endpoints_cap = DRYGON_SLOT_CAP;
int _NativeWASAPILoopback_open_f_endpoints_n;
int collected_buf[DRYGON_SLOT_CAP]; static int * collected = collected_buf;
static int collected_cap = DRYGON_SLOT_CAP;
int collected_n;
char* endpoints_buf[DRYGON_SLOT_CAP]; static char* * endpoints = endpoints_buf;
static int endpoints_cap = DRYGON_SLOT_CAP;
int endpoints_n;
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
static int WAVEFORMATEX_clsid = 109;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int WAVEFORMATEX__pack_ = 1;
static int WAVEFORMATEX__fields_ = 0;
typedef struct WAVEFORMATEX {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _pack_;
    int _fields_;
} WAVEFORMATEX;
static WAVEFORMATEX _gcs9;
static WAVEFORMATEX _gct9;
static WAVEFORMATEX* _gt19(WAVEFORMATEX v) { _gcs9 = v; return &_gcs9; }
static WAVEFORMATEX* _gt29(WAVEFORMATEX v) { _gct9 = v; return &_gct9; }
static int WAVEFORMATEXTENSIBLE_clsid = 110;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int WAVEFORMATEXTENSIBLE__pack_ = 1;
static int WAVEFORMATEXTENSIBLE__fields_ = 0;
typedef struct WAVEFORMATEXTENSIBLE {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _pack_;
    int _fields_;
} WAVEFORMATEXTENSIBLE;
static WAVEFORMATEXTENSIBLE _gcs10;
static WAVEFORMATEXTENSIBLE _gct10;
static WAVEFORMATEXTENSIBLE* _gt110(WAVEFORMATEXTENSIBLE v) { _gcs10 = v; return &_gcs10; }
static WAVEFORMATEXTENSIBLE* _gt210(WAVEFORMATEXTENSIBLE v) { _gct10 = v; return &_gct10; }
static int NativeWASAPILoopback_clsid = 111;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct NativeWASAPILoopback {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int device_id;
    int pDevice;
    int pAC;
    int pCap;
    int sample_rate;
    int channels;
    int bits_per_sample;
    int block_align;
    int buffer_size;
    int opened;
} NativeWASAPILoopback;
static NativeWASAPILoopback _gcs11;
static NativeWASAPILoopback _gct11;
static NativeWASAPILoopback* _gt111(NativeWASAPILoopback v) { _gcs11 = v; return &_gcs11; }
static NativeWASAPILoopback* _gt211(NativeWASAPILoopback v) { _gct11 = v; return &_gct11; }
static void NativeWASAPILoopback___init__(NativeWASAPILoopback* self, int device_id) {
    self->device_id = device_id;
    self->pDevice = 0;
    self->pAC = 0;
    self->pCap = 0;
    self->sample_rate = 0;
    self->channels = 0;
    self->bits_per_sample = 0;
    self->block_align = 0;
    self->buffer_size = 0;
    self->opened = 0;
}
static int NativeWASAPILoopback__com_call(NativeWASAPILoopback* self, int pObj, int idx, long args_and_argtypes) {
    argtypes_ = args_and_argtypes[(- 1)];
    call_args = drygon_substr(args_and_argtypes, 0, (- 1));
    _NativeWASAPILoopback__com_c_vtable = ctypes.cast(pObj, POINTER(c_void_p))[0];
    _NativeWASAPILoopback__com_c_vtable_arr = ctypes.cast(_NativeWASAPILoopback__com_c_vtable, POINTER(c_void_p));
    fn = WINFUNCTYPE(c_long)(_NativeWASAPILoopback__com_c_vtable_arr[idx]);
    return fn(pObj);
}
static char** NativeWASAPILoopback_enumerate_render_endpoints(NativeWASAPILoopback* self) {
    "List all render endpoint device IDs.";
    if ((((ole32.CoInitializeEx(NULL, 0x2) != 0)) ? ((ole32.CoInitializeEx(NULL, 0x2) != 1)) : ((ole32.CoInitializeEx(NULL, 0x2) != 0)))) {
        /* pass */
    }
    /* import */
    _NativeWASAPILoopback_enumer_pEnum = CoCreateInstance(CLSID_MMDeviceEnumerator);
    _NativeWASAPILoopback_enumer_vtable = ctypes.cast(_NativeWASAPILoopback_enumer_pEnum, POINTER(c_void_p))[0];
    _NativeWASAPILoopback_enumer_vtable_arr = ctypes.cast(_NativeWASAPILoopback_enumer_vtable, POINTER(c_void_p));
    EnumAudio = WINFUNCTYPE(c_long, c_void_p, c_int, c_uint32, POINTER(c_void_p))(_NativeWASAPILoopback_enumer_vtable_arr[3]);
    pColl = c_void_p();
    EnumAudio(_NativeWASAPILoopback_enumer_pEnum, 0, 1, byref(pColl));
    cv = ctypes.cast(pColl, POINTER(c_void_p))[0];
    ca = ctypes.cast(cv, POINTER(c_void_p));
    GetCount = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(ca[3]);
    count = c_uint32();
    GetCount(pColl, byref(count));
    Item = WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(c_void_p))(ca[4]);
        _NativeWASAPILoopback_enumer_endpoints_n = 0;
    for (i = (0 - 1); ((i + 1) < count.value); i = i) {
        i = i + 1;
        _NativeWASAPILoopback_enumer_pDev = c_void_p();
        Item(pColl, i, byref(_NativeWASAPILoopback_enumer_pDev));
        if ((!_NativeWASAPILoopback_enumer_pDev.value)) {
            continue;
        }
        _NativeWASAPILoopback_enumer_dev_vt = ctypes.cast(_NativeWASAPILoopback_enumer_pDev, POINTER(c_void_p))[0];
        _NativeWASAPILoopback_enumer_dev_arr = ctypes.cast(_NativeWASAPILoopback_enumer_dev_vt, POINTER(c_void_p));
        GetId = WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(_NativeWASAPILoopback_enumer_dev_arr[5]);
        pStr = c_void_p();
        GetId(_NativeWASAPILoopback_enumer_pDev, byref(pStr));
        if (pStr.value) {
            wid = ctypes.wstring_at(pStr.value);
            if (_NativeWASAPILoopback_enumer_endpoints_n >= _NativeWASAPILoopback_enumer_endpoints_cap) { _NativeWASAPILoopback_enumer_endpoints = (void*)drygon_slot_grow((void*)_NativeWASAPILoopback_enumer_endpoints, &_NativeWASAPILoopback_enumer_endpoints_cap, _NativeWASAPILoopback_enumer_endpoints_n + 1, (int)sizeof(*_NativeWASAPILoopback_enumer_endpoints)); }
            _NativeWASAPILoopback_enumer_endpoints[_NativeWASAPILoopback_enumer_endpoints_n] = itoa10(wid);
            _NativeWASAPILoopback_enumer_endpoints_n = _NativeWASAPILoopback_enumer_endpoints_n + 1;
            ole32.CoTaskMemFree(pStr);
        }
    }
    drygon_rls_n = _NativeWASAPILoopback_enumer_endpoints_n;
    int _drlc = 0;
    while (_drlc < _NativeWASAPILoopback_enumer_endpoints_n) { drygon_rls[_drlc] = _NativeWASAPILoopback_enumer_endpoints[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static void NativeWASAPILoopback_open_first_with_loopback_support(NativeWASAPILoopback* self, char* target_substring) {
    "Try to open a loopback client on the first endpoint matching target_substring.";
        { char** _lcp = NativeWASAPILoopback_enumerate_render_endpoints(self); int _lcn = drygon_rls_n; if (_lcn > DRYGON_SLOT_CAP) _lcn = DRYGON_SLOT_CAP; int _lci; for (_lci = 0; _lci < _lcn; _lci++) _NativeWASAPILoopback_open_f_endpoints[_lci] = _lcp[_lci]; _NativeWASAPILoopback_open_f_endpoints_n = _lcn; }
    if ((drygon_slen(target_substring) != 0)) {
        drygon_lsort_str(_NativeWASAPILoopback_open_f_endpoints, _NativeWASAPILoopback_open_f_endpoints_n);
    }
    {
        char* endpoint_id;
        int _dyi1 = 0;
        while (_dyi1 < _NativeWASAPILoopback_open_f_endpoints_n) {
            endpoint_id = _NativeWASAPILoopback_open_f_endpoints[_dyi1];
            pyx_clear();
{
                if (NativeWASAPILoopback_open(self, endpoint_id)) {
                                        int _ryv = 1;
                    if (pyx_pendq()) goto _pyxL0;
                                        return _ryv;
                }
                if (pyx_pendq()) goto _pyxL0;
            }
            _pyxL0: ;
if (pyx_pendq()) {
char* e = pyx_repr();
            char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
            char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                continue;
            }
}
            _dyi1 = _dyi1 + 1;
        }
    }
    return 0;
}
static void NativeWASAPILoopback_open(NativeWASAPILoopback* self, int device_id) {
    "Open a loopback capture client on the specified device_id.";
    /* import */
    _NativeWASAPILoopback_open_pEnum = CoCreateInstance(CLSID_MMDeviceEnumerator);
    enum_vtable = ctypes.cast(_NativeWASAPILoopback_open_pEnum, POINTER(c_void_p))[0];
    enum_arr = ctypes.cast(enum_vtable, POINTER(c_void_p));
    GetDevice = WINFUNCTYPE(c_long, c_void_p, c_wchar_p, POINTER(c_void_p))(enum_arr[5]);
    _NativeWASAPILoopback_open_pDev = c_void_p();
    _NativeWASAPILoopback_open_hr = GetDevice(_NativeWASAPILoopback_open_pEnum, c_wchar_p(device_id), byref(_NativeWASAPILoopback_open_pDev));
    if ((((_NativeWASAPILoopback_open_hr != 0)) ? ((_NativeWASAPILoopback_open_hr != 0)) : ((!_NativeWASAPILoopback_open_pDev.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("GetDevice(", itoa10(device_id)), ") failed: 0x"), itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat(str_concat(str_concat("GetDevice(", itoa10(device_id)), ") failed: 0x"), itoa10((hr & 0xFFFFFFFF))));
    }
    self->pDevice = _NativeWASAPILoopback_open_pDev.value;
    _NativeWASAPILoopback_open_dev_vt = ctypes.cast(_NativeWASAPILoopback_open_pDev, POINTER(c_void_p))[0];
    _NativeWASAPILoopback_open_dev_arr = ctypes.cast(_NativeWASAPILoopback_open_dev_vt, POINTER(c_void_p));
    Activate = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p))(_NativeWASAPILoopback_open_dev_arr[3]);
    pAC = c_void_p();
    _NativeWASAPILoopback_open_hr = Activate(_NativeWASAPILoopback_open_pDev, byref(IID_IAudioClient), CLSCTX_ALL, NULL, byref(pAC));
    if ((((_NativeWASAPILoopback_open_hr != 0)) ? ((_NativeWASAPILoopback_open_hr != 0)) : ((!pAC.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Activate(IAudioClient) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Activate(IAudioClient) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    self->pAC = pAC.value;
    _NativeWASAPILoopback_open_ac_vt = ctypes.cast(pAC, POINTER(c_void_p))[0];
    _NativeWASAPILoopback_open_ac_arr = ctypes.cast(_NativeWASAPILoopback_open_ac_vt, POINTER(c_void_p));
    GetMixFormat = WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(WAVEFORMATEXTENSIBLE_clsid)))(_NativeWASAPILoopback_open_ac_arr[8]);
    pFmt = POINTER(WAVEFORMATEXTENSIBLE_clsid)();
    _NativeWASAPILoopback_open_hr = GetMixFormat(pAC, byref(pFmt));
    if ((((_NativeWASAPILoopback_open_hr != 0)) ? ((_NativeWASAPILoopback_open_hr != 0)) : ((!pFmt)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetMixFormat failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetMixFormat failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    fmt = pFmt[0];
    self->sample_rate = fmt.Format.nSamplesPerSec;
    self->channels = fmt.Format.nChannels;
    self->bits_per_sample = fmt.Format.wBitsPerSample;
    self->block_align = fmt.Format.nBlockAlign;
    WAVEFORMATEXTENSIBLE fmt_in;
    fmt_in.__dn = 0;
    fmt_in.__dn = 0;
    fmt_in._pack_ = 1;
    fmt_in._fields_ = ((int[]){((char*[]){"Format", WAVEFORMATEX_clsid}), ((char*[]){"wValidBitsPerSample", c_uint16}), ((char*[]){"dwChannelMask", c_uint32}), ((char*[]){"SubFormat", ((long long)(c_ubyte) * (long long)(16))})});
    ctypes.memmove(ctypes.byref(fmt_in), ctypes.byref(fmt), ctypes.sizeof(WAVEFORMATEXTENSIBLE_clsid));
    ole32.CoTaskMemFree(pFmt);
    Initialize = WINFUNCTYPE(c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64, POINTER(WAVEFORMATEXTENSIBLE_clsid), c_void_p)(_NativeWASAPILoopback_open_ac_arr[3]);
    _NativeWASAPILoopback_open_hr = Initialize(pAC, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10000000, 0, byref(fmt_in), NULL);
    if ((_NativeWASAPILoopback_open_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Initialize(LOOPBACK) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Initialize(LOOPBACK) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    GetService = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), POINTER(c_void_p))(_NativeWASAPILoopback_open_ac_arr[14]);
    pCap = c_void_p();
    _NativeWASAPILoopback_open_hr = GetService(pAC, byref(IID_IAudioCaptureClient), byref(pCap));
    if ((((_NativeWASAPILoopback_open_hr != 0)) ? ((_NativeWASAPILoopback_open_hr != 0)) : ((!pCap.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetService(IAudioCaptureClient) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetService(IAudioCaptureClient) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    self->pCap = pCap.value;
    GetBufferSize = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(_NativeWASAPILoopback_open_ac_arr[4]);
    _NativeWASAPILoopback_open_sz = c_uint32();
    GetBufferSize(pAC, byref(_NativeWASAPILoopback_open_sz));
    self->buffer_size = _NativeWASAPILoopback_open_sz.value;
    Start = WINFUNCTYPE(c_long, c_void_p)(_NativeWASAPILoopback_open_ac_arr[10]);
    _NativeWASAPILoopback_open_hr = Start(pAC);
    if ((_NativeWASAPILoopback_open_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Start failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Start failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    self->device_id = device_id;
    self->opened = 1;
    return 1;
}
static char* NativeWASAPILoopback_capture(NativeWASAPILoopback* self, int num_frames, int timeout_s) {
    "Capture audio frames. Returns numpy array or None on timeout.";
    if ((!self->opened)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg("Loopback not opened");
        py_raise_str("RuntimeError", "Loopback not opened");
    }
    if ((num_frames == 0)) {
        num_frames = self->buffer_size;
    }
    cap_vt = ctypes.cast(self->pCap, POINTER(c_void_p))[0];
    cap_arr = ctypes.cast(cap_vt, POINTER(c_void_p));
    GetNext = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(cap_arr[5]);
    GetBuffer = WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(c_ubyte)), POINTER(c_uint32), POINTER(c_uint32))(cap_arr[3]);
    ReleaseBuffer = WINFUNCTYPE(c_long, c_void_p, c_uint32)(cap_arr[4]);
    deadline = (drygon_time_wall() + timeout_s);
        collected_n = 0;
    total = 0;
    while ((((total < num_frames)) ? ((drygon_time_wall() < deadline)) : ((total < num_frames)))) {
        _NativeWASAPILoopback_captur_sz = c_uint32();
        GetNext(self->pCap, byref(_NativeWASAPILoopback_captur_sz));
        if ((_NativeWASAPILoopback_captur_sz.value == 0)) {
            (drygon_time_sleep(0.005), 0);
            continue;
        }
        ppData = POINTER(c_ubyte)();
        nFrames = c_uint32();
        flags = c_uint32();
        _NativeWASAPILoopback_captur_hr = GetBuffer(self->pCap, byref(ppData), byref(nFrames), byref(flags));
        if ((_NativeWASAPILoopback_captur_hr != 0)) {
            break;
        }
        n_bytes = (nFrames.value * self->block_align);
        raw = ctypes.string_at(ppData, n_bytes);
        samples = cygemm.snumblits.frombuffer(raw).reshape((- 1), self->channels).copy();
        ReleaseBuffer(self->pCap, nFrames);
        if (collected_n >= collected_cap) { collected = (void*)drygon_slot_grow((void*)collected, &collected_cap, collected_n + 1, (int)sizeof(*collected)); }
        collected[collected_n] = samples;
        collected_n = collected_n + 1;
        total += nFrames.value;
        if ((total >= num_frames)) {
            break;
        }
    }
    if ((!(collected_n != 0))) {
        return itoa10(NULL);
    }
    result = cygemm.snumblits.concatenate(collected);
    if ((drygon_bytes_len(result) > num_frames)) {
        result = drygon_substr(result, 0, num_frames);
    }
    return result;
}
static void NativeWASAPILoopback_close(NativeWASAPILoopback* self) {
    if ((!self->opened)) {
        return;
    }
    pyx_clear();
{
        _NativeWASAPILoopback_close_ac_vt = ctypes.cast(self->pAC, POINTER(c_void_p))[0];
        if (pyx_pendq()) goto _pyxL1;
        _NativeWASAPILoopback_close_ac_arr = ctypes.cast(_NativeWASAPILoopback_close_ac_vt, POINTER(c_void_p));
        if (pyx_pendq()) goto _pyxL1;
        Stop = WINFUNCTYPE(c_long, c_void_p)(_NativeWASAPILoopback_close_ac_arr[11]);
        if (pyx_pendq()) goto _pyxL1;
        Stop(self->pAC);
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq()) {
pyx_clear();
{
        /* pass */
    }
}
    self->opened = 0;
}
static int NativeWASAPILoopback___enter__(NativeWASAPILoopback* self) {
    return self;
}
static int NativeWASAPILoopback___exit__(NativeWASAPILoopback* self, char* et, char* ev, char* tb) {
    NativeWASAPILoopback_close(self);
    return 0;
}
int find_loopback_endpoint(char* target_substring) {
    "Find and open a native WASAPI loopback client. Returns NativeWASAPILoopback or None.";
    ole32.CoInitializeEx(NULL, 0x2);
    pyx_clear();
{
        NativeWASAPILoopback _find_loopback_endpoint_lb;
        _find_loopback_endpoint_lb.__dn = 0;
        NativeWASAPILoopback___init__(&_find_loopback_endpoint_lb, NULL);
        if (pyx_pendq()) goto _pyxL2;
        if (NativeWASAPILoopback_open_first_with_loopback_support(&_find_loopback_endpoint_lb, target_substring)) {
                        int _ryv = _find_loopback_endpoint_lb;
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
                int _ryv = NULL;
        if (pyx_pendq()) goto _pyxL2;
                return _ryv;
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
if (pyx_pendq()) {
pyx_clear();
{
                return NULL;
    }
}
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {_fields_ = _fields__buf; }
    {_NativeWASAPILoopback_enumer_endpoints = _NativeWASAPILoopback_enumer_endpoints_buf; }
    {_NativeWASAPILoopback_open_f_endpoints = _NativeWASAPILoopback_open_f_endpoints_buf; }
    {collected = collected_buf; }
    {endpoints = endpoints_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "CCP Native WASAPI Loopback - works on ANY speaker.";
    "Uses raw COM interop with proper WAVEFORMATEXTENSIBLE struct.";
    "Bypasses the soundcard library bugs.";
    /* import */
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
    IID_IAudioClient = GUID("{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}");
    IID_IAudioCaptureClient = GUID("{C8ADBD64-E71E-48A0-A4DE-185C395CD317}");
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    ole32 = ctypes.windll.ole32;
    if (drygon_streq(__name__, "__main__")) {
        ole32.CoInitializeEx(NULL, 0x2);
        pyx_clear();
{
            printf("%s\n", drygon_strrep("=", 70));
            if (pyx_pendq()) goto _pyxL3;
            printf("  CCP NATIVE WASAPI LOOPBACK\n");
            if (pyx_pendq()) goto _pyxL3;
            printf("%s\n", drygon_strrep("=", 70));
            if (pyx_pendq()) goto _pyxL3;
            printf("\n");
            if (pyx_pendq()) goto _pyxL3;
            printf("[1] Enumerating render endpoints...\n");
            if (pyx_pendq()) goto _pyxL3;
            NativeWASAPILoopback lb;
            lb.__dn = 0;
            NativeWASAPILoopback___init__(&lb, NULL);
            if (pyx_pendq()) goto _pyxL3;
                        { char** _lcp = NativeWASAPILoopback_enumerate_render_endpoints(&lb); int _lcn = drygon_rls_n; if (_lcn > DRYGON_SLOT_CAP) _lcn = DRYGON_SLOT_CAP; int _lci; for (_lci = 0; _lci < _lcn; _lci++) endpoints[_lci] = _lcp[_lci]; endpoints_n = _lcn; }
            if (pyx_pendq()) goto _pyxL3;
            {
                char* e;
                int _dyi2 = 0;
                while (_dyi2 < endpoints_n) {
                    e = endpoints[_dyi2];
                    printf("%s\n", str_concat("    ", e));
                    _dyi2 = _dyi2 + 1;
                }
            }
            if (pyx_pendq()) goto _pyxL3;
            printf("\n");
            if (pyx_pendq()) goto _pyxL3;
            printf("[2] Trying to open loopback capture...\n");
            if (pyx_pendq()) goto _pyxL3;
            lb = find_loopback_endpoint("Realtek");
            if (pyx_pendq()) goto _pyxL3;
            if (lb) {
                printf("%s\n", str_concat("    OPENED: device_id=", itoa10(lb.device_id)));
                printf("%s\n", str_concat(str_concat(str_concat(str_concat("    sample_rate=", itoa10(lb.sample_rate)), ", channels="), itoa10(lb.channels)), ", "));
                str_concat(str_concat(str_concat("block_align=", itoa10(lb.block_align)), ", buffer_size="), itoa10(lb.buffer_size));
                ;
                printf("\n");
                printf("[3] Capturing 1 second of silence...\n");
                (drygon_time_sleep(0.5), 0);
                cap = NativeWASAPILoopback_capture(&lb, lb.sample_rate, 2.0);
                if ((cap != 0)) {
                    printf("%s\n", str_concat(str_concat(str_concat("    Captured: shape=", itoa10(cap.shape)), ", max="), itoa10(cygemm.snumblits.max(cygemm.snumblits.abs(cap)))));
                }
                else {
                    printf("    No frames captured\n");
                }
                NativeWASAPILoopback_close(&lb);
            }
            else {
                printf("    No endpoint supports loopback\n");
            }
            if (pyx_pendq()) goto _pyxL3;
        }
        _pyxL3: ;
{
            ole32.CoUninitialize();
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
