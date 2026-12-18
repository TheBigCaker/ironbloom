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
int c_long(void) { return 0; }
int c_uint32(void) { return 0; }
int c_uint16(void) { return 0; }
int c_int64(void) { return 0; }
int c_ubyte(void) { return 0; }
int c_wchar_p(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int WINFUNCTYPE(void) { return 0; }
int GUID(void) { return 0; }
int _count;
int _tid;
int n;
int IID_IAudioClient;
int IID_IActivateAudioInterfaceCompletionHandler;
int IID_IUnknown;
int IID_IAgileObject;
int IID_IActivateAudioInterfaceAsyncOperation;
int AUDCLNT_SHAREMODE_SHARED;
char* VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK;
int AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
int PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
int _pack_;
int _iid_;
int riid_bytes;
int target_handler;
int target_agile;
int target_iunk;
int op_ptr;
int op_vtable;
int op_arr;
int QI_proto;
int pAC;
int _AgileCompletionHandler_Acti_hr;
int QI_fn;
int AddRef_fn;
int Release_fn;
int ActivateCompleted_fn;
int vtable;
int _activate_process_loopback_ole32;
int params;
int handler;
int ActivateAudioInterfaceAsync;
int pOp;
int vtable_ptr;
int obj_memory;
int obj_ptr;
int _activate_process_loopback_hr;
int Initialize;
int _init_audio_client_ac_vtable;
int _init_audio_client_ac_arr;
int fmt_in;
int j;
int _init_audio_client_hr;
int _get_mix_format_ac_vtable;
int _get_mix_format_ac_arr;
int GetMixFormat;
int pFmt;
int _get_mix_format_hr;
int fmt;
int pid;
int _test_process_loopback_hr;
int ole32;
int hr;
int success;
int h;

int iterable_n;
int* iterable;

int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
int _build_handler_vtable_handler_holder_buf[DRYGON_SLOT_CAP]; static int * _build_handler_vtable_handler_holder = _build_handler_vtable_handler_holder_buf;
static int _build_handler_vtable_handler_holder_cap = DRYGON_SLOT_CAP;
int _build_handler_vtable_handler_holder_n;
int _activate_process_loopback_handler_holder_buf[DRYGON_SLOT_CAP]; static int * _activate_process_loopback_handler_holder = _activate_process_loopback_handler_holder_buf;
static int _activate_process_loopback_handler_holder_cap = DRYGON_SLOT_CAP;
int _activate_process_loopback_handler_holder_n;
int holder_buf[DRYGON_SLOT_CAP]; static int * holder = holder_buf;
static int holder_cap = DRYGON_SLOT_CAP;
int holder_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

int handler_dict_k[DRYGON_SLOT_CAP];
int handler_dict_v[DRYGON_SLOT_CAP];
int handler_dict_n;
int handler_dict_kk[DRYGON_SLOT_CAP];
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
static int AUDIOCLIENT_ACTIVATION_PARAMS_clsid = 111;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int AUDIOCLIENT_ACTIVATION_PARAMS__fields_ = 0;
typedef struct AUDIOCLIENT_ACTIVATION_PARAMS {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} AUDIOCLIENT_ACTIVATION_PARAMS;
static AUDIOCLIENT_ACTIVATION_PARAMS _gcs11;
static AUDIOCLIENT_ACTIVATION_PARAMS _gct11;
static AUDIOCLIENT_ACTIVATION_PARAMS* _gt111(AUDIOCLIENT_ACTIVATION_PARAMS v) { _gcs11 = v; return &_gcs11; }
static AUDIOCLIENT_ACTIVATION_PARAMS* _gt211(AUDIOCLIENT_ACTIVATION_PARAMS v) { _gct11 = v; return &_gct11; }
static int AgileCompletionHandler_clsid = 112;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int AgileCompletionHandler__iid_ = 0;
typedef struct AgileCompletionHandler {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _refcount;
    Event* _event;
    int _pAC;
    int _hr;
    int _captured_op;
} AgileCompletionHandler;
static AgileCompletionHandler _gcs12;
static AgileCompletionHandler _gct12;
static AgileCompletionHandler* _gt112(AgileCompletionHandler v) { _gcs12 = v; return &_gcs12; }
static AgileCompletionHandler* _gt212(AgileCompletionHandler v) { _gct12 = v; return &_gct12; }
static void AgileCompletionHandler___init__(AgileCompletionHandler* self) {
    self->_refcount = 1;
        _gcs3.__dn = 0;
    Event___init__(&_gcs3);
    self->_event = &_gcs3;
    self->_pAC = NULL;
    self->_hr = NULL;
    self->_captured_op = NULL;
}
static int AgileCompletionHandler_IUnknown_QueryInterface(AgileCompletionHandler* self, int riid_ptr, int ppv_ptr) {
    riid_bytes = bytes(((long long)(c_ubyte) * (long long)(16)).from_address(riid_ptr));
    target_handler = bytes(IID_IActivateAudioInterfaceCompletionHandler);
    target_agile = bytes(IID_IAgileObject);
    target_iunk = bytes(IID_IUnknown);
    if (((riid_bytes == target_handler) || (riid_bytes == target_agile) || (riid_bytes == target_iunk))) {
        ppv_ptr[0] = ctypes.cast(ctypes.pointer(ctypes.c_void_p(id(self))), POINTER(c_void_p))[0];
        return 0;
    }
    ppv_ptr[0] = c_void_p(0);
    return 0x80004002;
}
static int AgileCompletionHandler_IUnknown_AddRef(AgileCompletionHandler* self) {
    self->_refcount += 1;
    return self->_refcount;
}
static int AgileCompletionHandler_IUnknown_Release(AgileCompletionHandler* self) {
    self->_refcount -= 1;
    return self->_refcount;
}
static int AgileCompletionHandler_ActivateCompleted(AgileCompletionHandler* self, int activateOperation) {
    if ((!activateOperation)) {
        self->_hr = (- 1);
        Event_set(self->_event);
        return 0;
    }
    pyx_clear();
{
        op_ptr = ctypes.cast(activateOperation, POINTER(c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
        op_vtable = ctypes.cast(op_ptr, POINTER(c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
        op_arr = ctypes.cast(op_vtable, POINTER(c_void_p));
        if (pyx_pendq()) goto _pyxL0;
        QI_proto = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), POINTER(c_void_p))(op_arr[0]);
        if (pyx_pendq()) goto _pyxL0;
        pAC = c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        _AgileCompletionHandler_Acti_hr = QI_proto(activateOperation, byref(IID_IAudioClient), byref(pAC));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_AgileCompletionHandler_Acti_hr == 0)) ? (pAC.value) : ((_AgileCompletionHandler_Acti_hr == 0)))) {
            self->_pAC = pAC.value;
            self->_hr = 0;
        }
        else {
            self->_hr = _AgileCompletionHandler_Acti_hr;
            self->_pAC = NULL;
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
        self->_hr = (- 1);
        self->_pAC = NULL;
    }
}
    Event_set(self->_event);
    return 0;
}
int* build_handler_vtable(void) {
    "Build a raw vtable that calls our AgileCompletionHandler methods.";
    if (1 > _build_handler_vtable_handler_holder_cap) { _build_handler_vtable_handler_holder = (void*)drygon_slot_grow((void*)_build_handler_vtable_handler_holder, &_build_handler_vtable_handler_holder_cap, 1, (int)sizeof(*_build_handler_vtable_handler_holder)); }
    _build_handler_vtable_handler_holder[0] = NULL;
    _build_handler_vtable_handler_holder_n = 1;
    drygon_rl_n = drygon_rl_n;
    drygon_rl_n = drygon_rl_n;
    drygon_rl_n = drygon_rl_n;
    drygon_rl_n = drygon_rl_n;
    QI_fn = WINFUNCTYPE(c_long, c_void_p, c_void_p, POINTER(c_void_p))(QI);
    AddRef_fn = WINFUNCTYPE(c_uint32, c_void_p)(AddRef);
    Release_fn = WINFUNCTYPE(c_uint32, c_void_p)(Release);
    ActivateCompleted_fn = WINFUNCTYPE(c_long, c_void_p, c_void_p)(build_handler_vtable_ActivateCompleted);
    vtable = ((long long)(c_void_p) * (long long)(4))(ctypes.cast(QI_fn, c_void_p), ctypes.cast(AddRef_fn, c_void_p), ctypes.cast(Release_fn, c_void_p), ctypes.cast(ActivateCompleted_fn, c_void_p));
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = vtable;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = _build_handler_vtable_handler_holder_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < _build_handler_vtable_handler_holder_n) { drygon_rlX[drygon_rlXn + _drlj1] = _build_handler_vtable_handler_holder[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + _build_handler_vtable_handler_holder_n;
    drygon_rl[1] = 0;
    return drygon_rl;
}
int* activate_process_loopback(int target_pid) {
    "\n    Activate a process-loopback IAudioClient for target_pid.\n    Returns (pAC_value, hr) or raises on failure.\n    ";
    _activate_process_loopback_ole32 = ctypes.windll.ole32;
    AUDIOCLIENT_ACTIVATION_PARAMS params;
    params.__dn = 0;
    params.__dn = 0;
    params._fields_ = ((int[]){((char*[]){"ActivationType", ctypes.c_int}), ((char*[]){"TargetProcessId", ctypes.c_uint32}), ((char*[]){"ProcessLoopbackMode", ctypes.c_int})});
    params.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
    params.TargetProcessId = ctypes.c_uint32(target_pid);
    params.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
    AgileCompletionHandler handler;
    handler.__dn = 0;
    AgileCompletionHandler___init__(&handler);
    int* _tup2 = build_handler_vtable();
    vtable = _tup2[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { holder[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    holder_n = drygon_rlL[1];
    holder[drygon_lidx(0, holder_n)] = handler;
    handler_dict_k[0] = id(handler);
    handler_dict_v[0] = handler;
    handler_dict_kk[0] = 0;
    handler_dict_n = 1;
    if (1 > _activate_process_loopback_handler_holder_cap) { _activate_process_loopback_handler_holder = (void*)drygon_slot_grow((void*)_activate_process_loopback_handler_holder, &_activate_process_loopback_handler_holder_cap, 1, (int)sizeof(*_activate_process_loopback_handler_holder)); }
    _activate_process_loopback_handler_holder[0] = handler;
    if (2 > _activate_process_loopback_handler_holder_cap) { _activate_process_loopback_handler_holder = (void*)drygon_slot_grow((void*)_activate_process_loopback_handler_holder, &_activate_process_loopback_handler_holder_cap, 2, (int)sizeof(*_activate_process_loopback_handler_holder)); }
    _activate_process_loopback_handler_holder[1] = handler_dict;
    _activate_process_loopback_handler_holder_n = 2;
    pyx_clear();
{
        ActivateAudioInterfaceAsync = ctypes.windll.mmdevapi.ActivateAudioInterfaceAsync;
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq() && (pyx_is("AttributeError"))) {
pyx_clear();
{
        ctypes.windll.LoadLibrary("mmdevapi.dll");
        ActivateAudioInterfaceAsync = ctypes.windll.mmdevapi.ActivateAudioInterfaceAsync;
    }
}
    pOp = c_void_p();
    ActivateAudioInterfaceAsync.argtypes = ((int[]){c_wchar_p, POINTER(GUID), c_void_p, c_void_p, POINTER(POINTER(c_void_p))});
    ActivateAudioInterfaceAsync.restype = c_long;
    vtable_ptr = ctypes.cast(vtable, c_void_p);
    obj_memory = ((long long)(c_void_p) * (long long)(2))(vtable_ptr, id(handler));
    obj_ptr = ctypes.cast(obj_memory, c_void_p);
    _activate_process_loopback_hr = ActivateAudioInterfaceAsync(c_wchar_p(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK), byref(IID_IAudioClient), c_void_p(0), obj_ptr, byref(pOp));
    if ((_activate_process_loopback_hr != 0)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = NULL;
        drygon_rl[1] = _activate_process_loopback_hr;
        return drygon_rl;
    }
    if ((!Event_wait(handler._event, timeout))) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = NULL;
        drygon_rl[1] = (- 2);
        return drygon_rl;
    }
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = handler._pAC;
    drygon_rl[1] = handler._hr;
    return drygon_rl;
}
int init_audio_client(int pAC, int fmt) {
    "Initialize an audio client with the mix format.";
    Initialize = WINFUNCTYPE(c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64, POINTER(WAVEFORMATEXTENSIBLE_clsid), c_void_p)(((0) ? (ctypes.cast(pAC, POINTER(c_void_p))[0]) : (0)));
    _init_audio_client_ac_vtable = ctypes.cast(pAC, POINTER(c_void_p))[0];
    _init_audio_client_ac_arr = ctypes.cast(_init_audio_client_ac_vtable, POINTER(c_void_p));
    Initialize = WINFUNCTYPE(c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64, POINTER(WAVEFORMATEXTENSIBLE_clsid), c_void_p)(_init_audio_client_ac_arr[3]);
    WAVEFORMATEXTENSIBLE fmt_in;
    fmt_in.__dn = 0;
    fmt_in.__dn = 0;
    fmt_in._pack_ = 1;
    fmt_in._fields_ = ((int[]){((char*[]){"Format", WAVEFORMATEX_clsid}), ((char*[]){"wValidBitsPerSample", c_uint16}), ((char*[]){"dwChannelMask", c_uint32}), ((char*[]){"SubFormat", ((long long)(c_ubyte) * (long long)(16))})});
    fmt_in.Format.wFormatTag = fmt.Format.wFormatTag;
    fmt_in.Format.nChannels = fmt.Format.nChannels;
    fmt_in.Format.nSamplesPerSec = fmt.Format.nSamplesPerSec;
    fmt_in.Format.nAvgBytesPerSec = fmt.Format.nAvgBytesPerSec;
    fmt_in.Format.nBlockAlign = fmt.Format.nBlockAlign;
    fmt_in.Format.wBitsPerSample = fmt.Format.wBitsPerSample;
    fmt_in.Format.cbSize = fmt.Format.cbSize;
    fmt_in.wValidBitsPerSample = fmt.wValidBitsPerSample;
    fmt_in.dwChannelMask = fmt.dwChannelMask;
    for (j = (0 - 1); ((j + 1) < 16); j = j) {
        j = j + 1;
        fmt_in.SubFormat[j] = fmt.SubFormat[j];
    }
    _init_audio_client_hr = Initialize(pAC, AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, byref(fmt_in), NULL);
    return _init_audio_client_hr;
}
int* get_mix_format(int pAC) {
    "Get the mix format from an audio client.";
    _get_mix_format_ac_vtable = ctypes.cast(pAC, POINTER(c_void_p))[0];
    _get_mix_format_ac_arr = ctypes.cast(_get_mix_format_ac_vtable, POINTER(c_void_p));
    GetMixFormat = WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(WAVEFORMATEXTENSIBLE_clsid)))(_get_mix_format_ac_arr[8]);
    pFmt = POINTER(WAVEFORMATEXTENSIBLE_clsid)();
    _get_mix_format_hr = GetMixFormat(pAC, byref(pFmt));
    if ((_get_mix_format_hr != 0)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = NULL;
        drygon_rl[1] = _get_mix_format_hr;
        return drygon_rl;
    }
    fmt = pFmt[0];
    ctypes.windll.ole32.CoTaskMemFree(pFmt);
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = fmt;
    drygon_rl[1] = 0;
    return drygon_rl;
}
int test_process_loopback(void) {
    /* import */
    pid = dg_os_getpid();
    printf("%s\n", str_concat("My PID: ", itoa10(pid)));
    printf("\n");
    printf("[1] ActivateAudioInterfaceAsync (process loopback)...\n");
    int* _tup3 = activate_process_loopback(pid);
    pAC = _tup3[0];
    _test_process_loopback_hr = _tup3[1];
    printf("%s\n", str_concat(str_concat(str_concat("    Result: pAC=", itoa10(pAC)), ", hr=0x"), itoa10((hr & 0xFFFFFFFF))));
    if ((pAC == 0)) {
        return 0;
    }
    printf("\n");
    printf("[2] GetMixFormat on loopback client...\n");
    int* _tup4 = get_mix_format(pAC);
    fmt = _tup4[0];
    _test_process_loopback_hr = _tup4[1];
    if ((fmt == 0)) {
        printf("%s\n", str_concat("    GetMixFormat failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        return 0;
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Format: ", itoa10(fmt.Format.nSamplesPerSec)), "Hz "), itoa10(fmt.Format.nChannels)), "ch "));
    str_concat(str_concat(itoa10(fmt.Format.wBitsPerSample), "bit blockAlign="), itoa10(fmt.Format.nBlockAlign));
    ;
    printf("\n");
    printf("[3] Initialize loopback client...\n");
    _test_process_loopback_hr = init_audio_client(pAC, fmt);
    printf("%s\n", str_concat("    Initialize: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((_test_process_loopback_hr != 0)) {
        return 0;
    }
    printf("\n");
    printf("SUCCESS: Process-loopback capture is ready.\n");
    printf("%s\n", str_concat(str_concat("         Sample rate: ", itoa10(fmt.Format.nSamplesPerSec)), " Hz"));
    printf("%s\n", str_concat("         Channels: ", itoa10(fmt.Format.nChannels)));
    return 1;
}
int QI(int self_ptr, int riid_ptr, int ppv_ptr) {
    h = _build_handler_vtable_handler_holder[drygon_lidx(0, _build_handler_vtable_handler_holder_n)];
    return h.IUnknown_QueryInterface(riid_ptr, ppv_ptr);
}
int AddRef(int self_ptr) {
    h = _build_handler_vtable_handler_holder[drygon_lidx(0, _build_handler_vtable_handler_holder_n)];
    return h.IUnknown_AddRef();
}
int Release(int self_ptr) {
    h = _build_handler_vtable_handler_holder[drygon_lidx(0, _build_handler_vtable_handler_holder_n)];
    return h.IUnknown_Release();
}
int build_handler_vtable_ActivateCompleted(int self_ptr, int activateOperation) {
    h = _build_handler_vtable_handler_holder[drygon_lidx(0, _build_handler_vtable_handler_holder_n)];
    return h.ActivateCompleted(activateOperation);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {_fields_ = _fields__buf; }
    {_build_handler_vtable_handler_holder = _build_handler_vtable_handler_holder_buf; }
    {_activate_process_loopback_handler_holder = _activate_process_loopback_handler_holder_buf; }
    {holder = holder_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Native CCP loopback using ActivateAudioInterfaceAsync with VAD\\Process_Loopback.";
    "Works on ANY speaker, including the laptop built-in Realtek audio.";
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
    IID_IAudioClient = GUID("{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}");
    IID_IActivateAudioInterfaceCompletionHandler = GUID("{41D1B649-3C9F-4E5E-B6D6-8CE5A0A7B9E8}");
    IID_IUnknown = GUID("{00000000-0000-0000-C000-000000000046}");
    IID_IAgileObject = GUID("{94EA2B94-E9CC-49E0-C0FF-EE64CA8E5BCC}");
    IID_IActivateAudioInterfaceAsyncOperation = GUID("{72E22E18-4DD0-4E45-93AE-89AE94E5B1F2}");
    AUDCLNT_SHAREMODE_SHARED = 0;
    VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK = "VAD\\Process_Loopback";
    AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK = 1;
    PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE = 0;
    if (drygon_streq(__name__, "__main__")) {
        /* import */
        ole32 = ctypes.windll.ole32;
        hr = ole32.CoInitializeEx(NULL, 0x2);
        printf("%s\n", str_concat("CoInitializeEx(STA): 0x", itoa10((hr & 0xFFFFFFFF))));
        printf("\n");
        printf("%s\n", drygon_strrep("=", 70));
        printf("  CCP NATIVE PROCESS-LOOPBACK TEST\n");
        printf("%s\n", drygon_strrep("=", 70));
        printf("\n");
        pyx_clear();
{
            success = test_process_loopback();
            if (pyx_pendq()) goto _pyxL2;
            printf("\n");
            if (pyx_pendq()) goto _pyxL2;
            if (success) {
                printf("Process-loopback activation works on this speaker!\n");
            }
            else {
                printf("Process-loopback activation failed.\n");
            }
            if (pyx_pendq()) goto _pyxL2;
        }
        _pyxL2: ;
{
            ole32.CoUninitialize();
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
