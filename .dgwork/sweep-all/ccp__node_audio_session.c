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

char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int c_void_p(void) { return 0; }
int c_uint32(void) { return 0; }
int c_int(void) { return 0; }
int c_ubyte(void) { return 0; }
int c_wchar_p(void) { return 0; }
int c_uint64(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int c_long(void) { return 0; }
int WINFUNCTYPE(void) { return 0; }
int GUID(void) { return 0; }
int IUnknown(void) { return 0; }
int COMMETHOD(void) { return 0; }
int CoCreateInstance(void) { return 0; }
int _count;
int _tid;
int n;
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int IID_IAudioSessionManager;
int IID_IAudioSessionManager2;
int IID_ISimpleAudioVolume;
int CLSCTX_ALL;
int _NodeAudioSession_open_ole32;
int pEnum;
int enum_vt;
int enum_arr;
int EnumAudio;
int pColl;
int cv;
int ca;
int GetCount;
int count;
int Item;
int GetId;
int i;
int pDev;
int dev_vt;
int dev_arr;
int pIdStr;
int GetId_method;
int wid;
int Activate;
int pSessionMgr;
int _NodeAudioSession_open_hr;
int sm_vt;
int sm_arr;
int GetSimpleAudioVolume;
int pSimpleVol;
int _NodeAudioSession_open_guid_null;
int level;
int _NodeAudioSession_set_volume_vtable;
int _NodeAudioSession_set_volume_vtable_arr;
int SetMasterVolume;
int _NodeAudioSession_set_volume_guid_null;
int _NodeAudioSession_set_volume_hr;
int _NodeAudioSession_get_volume_vtable;
int _NodeAudioSession_get_volume_vtable_arr;
int GetMasterVolume;
int _NodeAudioSession_get_volume_level;
int _NodeAudioSession_get_volume_hr;
int spk;
int ole32_local;
int _NodeSessionBridge_open_sess_sess;
int _NodeSessionBridge_set_node__sess;
int _NodeSessionBridge_get_node__sess;
int _NodeSessionBridge_close_all_sess;
int ole32;
int sess;
int actual;
int bridge;
char* node_id;

int iterable_n;
int* iterable;

double target_vol;

int _dydf0_buf[DRYGON_SLOT_CAP]; static int * _dydf0 = _dydf0_buf;
static int _dydf0_cap = DRYGON_SLOT_CAP;
int _dydf0_n;
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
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
static int NodeAudioSession_clsid = 109;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct NodeAudioSession {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* node_id;
    int pDeviceEnum;
    int pDevice;
    int pSessionMgr;
    int pSimpleVol;
    char* endpoint_id;
    int endpoint_name;
    double _volume;
    int _playing;
    Thread* _play_thread;
    Event* _stop_event;
} NodeAudioSession;
static NodeAudioSession _gcs9;
static NodeAudioSession _gct9;
static NodeAudioSession* _gt19(NodeAudioSession v) { _gcs9 = v; return &_gcs9; }
static NodeAudioSession* _gt29(NodeAudioSession v) { _gct9 = v; return &_gct9; }
static void NodeAudioSession___init__(NodeAudioSession* self, char* node_id) {
    self->node_id = node_id;
    self->pDeviceEnum = 0;
    self->pDevice = 0;
    self->pSessionMgr = 0;
    self->pSimpleVol = 0;
    self->endpoint_id = NULL;
    self->endpoint_name = NULL;
    self->_volume = 1.0;
    self->_playing = 0;
    self->_play_thread = NULL;
        _gcs3.__dn = 0;
    Event___init__(&_gcs3);
    self->_stop_event = &_gcs3;
}
static void NodeAudioSession_open(NodeAudioSession* self, char* target_substring) {
    "Open the audio session manager for the default render endpoint.";
    /* import */
    _NodeAudioSession_open_ole32 = ctypes.windll.ole32;
    if ((((_NodeAudioSession_open_ole32.CoInitializeEx(NULL, 0x2) != 0)) ? ((_NodeAudioSession_open_ole32.CoInitializeEx(NULL, 0x2) != 1)) : ((_NodeAudioSession_open_ole32.CoInitializeEx(NULL, 0x2) != 0)))) {
        /* pass */
    }
    pEnum = CoCreateInstance(CLSID_MMDeviceEnumerator);
    enum_vt = ctypes.cast(pEnum, POINTER(c_void_p))[0];
    enum_arr = ctypes.cast(enum_vt, POINTER(c_void_p));
    EnumAudio = WINFUNCTYPE(c_long, c_void_p, c_int, c_uint32, POINTER(c_void_p))(enum_arr[3]);
    pColl = c_void_p();
    EnumAudio(pEnum, 0, 1, byref(pColl));
    cv = ctypes.cast(pColl, POINTER(c_void_p))[0];
    ca = ctypes.cast(cv, POINTER(c_void_p));
    GetCount = WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(ca[3]);
    count = c_uint32();
    GetCount(pColl, byref(count));
    Item = WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(c_void_p))(ca[4]);
    GetId = WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p));
    for (i = (0 - 1); ((i + 1) < count.value); i = i) {
        i = i + 1;
        pDev = c_void_p();
        Item(pColl, i, byref(pDev));
        if ((!pDev.value)) {
            continue;
        }
        dev_vt = ctypes.cast(pDev, POINTER(c_void_p))[0];
        dev_arr = ctypes.cast(dev_vt, POINTER(c_void_p));
        pIdStr = c_void_p();
        GetId_method = WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(dev_arr[5]);
        GetId_method(pDev, byref(pIdStr));
        if (pIdStr.value) {
            wid = ctypes.wstring_at(pIdStr.value);
            if (drygon_instr(wid.lower(), target_substring.lower())) {
                self->endpoint_id = itoa10(wid);
                self->endpoint_name = wid;
                self->pDevice = pDev.value;
                _NodeAudioSession_open_ole32.CoTaskMemFree(pIdStr);
                break;
            }
            _NodeAudioSession_open_ole32.CoTaskMemFree(pIdStr);
        }
    }
    if ((!self->pDevice)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("No render endpoint matching ", itoa10(target_substring)));
        py_raise_str("RuntimeError", str_concat("No render endpoint matching ", itoa10(target_substring)));
    }
    Activate = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p))(((((drygon_slen(ctypes.cast(self->pDevice, POINTER(c_void_p))[0]) != 0) ? (ctypes.cast(self->pDevice, POINTER(c_void_p))[0]) : (ctypes.cast(self->pDevice, POINTER(c_void_p))[0]))) ? (0) : (((drygon_slen(ctypes.cast(self->pDevice, POINTER(c_void_p))[0]) != 0) ? (ctypes.cast(self->pDevice, POINTER(c_void_p))[0]) : (ctypes.cast(self->pDevice, POINTER(c_void_p))[0])))));
    dev_vt = ctypes.cast(self->pDevice, POINTER(c_void_p))[0];
    dev_arr = ctypes.cast(dev_vt, POINTER(c_void_p));
    Activate = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p))(dev_arr[3]);
    pSessionMgr = c_void_p();
    _NodeAudioSession_open_hr = Activate(self->pDevice, byref(IID_IAudioSessionManager2), CLSCTX_ALL, NULL, byref(pSessionMgr));
    if ((((_NodeAudioSession_open_hr != 0)) ? ((_NodeAudioSession_open_hr != 0)) : ((!pSessionMgr.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Activate(IAudioSessionManager2) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Activate(IAudioSessionManager2) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    self->pSessionMgr = pSessionMgr.value;
    sm_vt = ctypes.cast(self->pSessionMgr, POINTER(c_void_p))[0];
    sm_arr = ctypes.cast(sm_vt, POINTER(c_void_p));
    GetSimpleAudioVolume = WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_ulong, POINTER(c_void_p))(sm_arr[4]);
    pSimpleVol = c_void_p();
    _NodeAudioSession_open_guid_null = GUID();
    _NodeAudioSession_open_hr = GetSimpleAudioVolume(self->pSessionMgr, byref(_NodeAudioSession_open_guid_null), 0, byref(pSimpleVol));
    if ((((_NodeAudioSession_open_hr != 0)) ? ((_NodeAudioSession_open_hr != 0)) : ((!pSimpleVol.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetSimpleAudioVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetSimpleAudioVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    self->pSimpleVol = pSimpleVol.value;
    return 1;
}
static void NodeAudioSession_set_volume(NodeAudioSession* self, double level) {
    "Set session master volume (0.0 to 1.0).";
    if ((!self->pSimpleVol)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg("Session not open");
        py_raise_str("RuntimeError", "Session not open");
    }
    level = ((0.0 > ((1.0 < (double)(level)) ? 1.0 : (double)(level))) ? 0.0 : ((1.0 < (double)(level)) ? 1.0 : (double)(level)));
    _NodeAudioSession_set_volume_vtable = ctypes.cast(self->pSimpleVol, POINTER(c_void_p))[0];
    _NodeAudioSession_set_volume_vtable_arr = ctypes.cast(_NodeAudioSession_set_volume_vtable, POINTER(c_void_p));
    SetMasterVolume = WINFUNCTYPE(c_long, c_void_p, c_float, POINTER(GUID))(_NodeAudioSession_set_volume_vtable_arr[3]);
    _NodeAudioSession_set_volume_guid_null = GUID();
    _NodeAudioSession_set_volume_hr = SetMasterVolume(self->pSimpleVol, c_float(level), byref(_NodeAudioSession_set_volume_guid_null));
    if ((_NodeAudioSession_set_volume_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("SetMasterVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("SetMasterVolume failed: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    self->_volume = level;
}
static double NodeAudioSession_get_volume(NodeAudioSession* self) {
    "Get current session volume.";
    if ((!self->pSimpleVol)) {
        return 0.0;
    }
    _NodeAudioSession_get_volume_vtable = ctypes.cast(self->pSimpleVol, POINTER(c_void_p))[0];
    _NodeAudioSession_get_volume_vtable_arr = ctypes.cast(_NodeAudioSession_get_volume_vtable, POINTER(c_void_p));
    GetMasterVolume = WINFUNCTYPE(c_long, c_void_p, POINTER(c_float))(_NodeAudioSession_get_volume_vtable_arr[4]);
    _NodeAudioSession_get_volume_level = c_float();
    _NodeAudioSession_get_volume_hr = GetMasterVolume(self->pSimpleVol, byref(_NodeAudioSession_get_volume_level));
    return (((_NodeAudioSession_get_volume_hr == 0)) ? ((double)(_NodeAudioSession_get_volume_level.value)) : (0.0));
}
static void NodeAudioSession_play(NodeAudioSession* self, int audio_data, int sample_rate) {
    "Play audio through this session (uses soundcard library which creates a new session).";
    py_raise_str("ImportError", "No module named 'soundcard'");
    spk = sc.default_speaker();
    Event_clear(self->_stop_event);
        void _play(void) {
        ole32_local = ctypes.windll.ole32;
        ole32_local.CoInitialize(NULL);
        pyx_clear();
{
            self->_playing = 1;
            if (pyx_pendq()) goto _pyxL0;
            spk.play(audio_data.astype(cygemm.snumblits.float32));
            if (pyx_pendq()) goto _pyxL0;
            self->_playing = 0;
            if (pyx_pendq()) goto _pyxL0;
        }
        _pyxL0: ;
if (pyx_pendq()) {
pyx_clear();
{
            self->_playing = 0;
        }
}
{
            ole32_local.CoUninitialize();
        }
    }
        _gcs0.args_n = 0;
    _gcs0.__dn = 0;
    Thread___init__(&_gcs0, _play, _dydf0, _dydf0_n, "Thread", 1);
    self->_play_thread = &_gcs0;
    Thread_start(self->_play_thread);
}
static void NodeAudioSession_stop(NodeAudioSession* self) {
    Event_set(self->_stop_event);
    if (self->_play_thread) {
        Thread_join(self->_play_thread, timeout);
    }
}
static int NodeSessionBridge_clsid = 110;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct NodeSessionBridge {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* target_substring;
    char* sessions_k[DRYGON_SLOT_CAP];
    int sessions_v[DRYGON_SLOT_CAP];
    int sessions_n;
} NodeSessionBridge;
static NodeSessionBridge _gcs10;
static NodeSessionBridge _gct10;
static NodeSessionBridge* _gt110(NodeSessionBridge v) { _gcs10 = v; return &_gcs10; }
static NodeSessionBridge* _gt210(NodeSessionBridge v) { _gct10 = v; return &_gct10; }
static void NodeSessionBridge___init__(NodeSessionBridge* self, char* target_substring) {
    self->target_substring = target_substring;
        self->sessions_n = 0;
}
static int NodeSessionBridge_open_session(NodeSessionBridge* self, char* node_id) {
    "Open (or return existing) audio session for a node.";
    if (0) {
        return drygon_dget_is(self->sessions_k, self->sessions_v, self->sessions_n, node_id);
    }
    NodeAudioSession _NodeSessionBridge_open_sess_sess;
    _NodeSessionBridge_open_sess_sess.__dn = 0;
    NodeAudioSession___init__(&_NodeSessionBridge_open_sess_sess, node_id);
    _NodeSessionBridge_open_sess_sess.open(self->target_substring);
    self->sessions_n = drygon_dset_is(self->sessions_k, self->sessions_v, self->sessions_n, node_id, _NodeSessionBridge_open_sess_sess);
    return _NodeSessionBridge_open_sess_sess;
}
static void NodeSessionBridge_set_node_volume(NodeSessionBridge* self, char* node_id, double volume) {
    _NodeSessionBridge_set_node__sess = self->sessions.get(node_id);
    if (_NodeSessionBridge_set_node__sess) {
        _NodeSessionBridge_set_node__sess.set_volume(volume);
    }
}
static double NodeSessionBridge_get_node_volume(NodeSessionBridge* self, char* node_id) {
    _NodeSessionBridge_get_node__sess = self->sessions.get(node_id);
    if (_NodeSessionBridge_get_node__sess) {
        return _NodeSessionBridge_get_node__sess.get_volume();
    }
    return 0.0;
}
static void NodeSessionBridge_close_all(NodeSessionBridge* self) {
    {
        int _NodeSessionBridge_close_all_sess;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            _NodeSessionBridge_close_all_sess.stop();
            _dyi1 = _dyi1 + 1;
        }
    }
    self->sessions.clear();
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "Per-session audio bridge for HNSW-GE nodes.";
    "Each node gets its own Windows audio session via PlaySound/Media Foundation.";
    "Session volume = per-node scalar multiplier. Loopback captures post-mix.";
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
    IID_IAudioSessionManager = GUID("{BFA971F1-4D5E-40BB-935E-967039BFBEE4}");
    IID_IAudioSessionManager2 = GUID("{77AA99A0-1BD6-423F-B416-CBE9329DC550}");
    IID_ISimpleAudioVolume = GUID("{87CE5498-68D6-44E5-9215-6DA47CC8832D}");
    CLSCTX_ALL = 23;
    if (drygon_streq(__name__, "__main__")) {
        ole32 = ctypes.windll.ole32;
        ole32.CoInitializeEx(NULL, 0x2);
        pyx_clear();
{
            printf("%s\n", drygon_strrep("=", 70));
            if (pyx_pendq()) goto _pyxL1;
            printf("  PER-NODE AUDIO SESSION BRIDGE\n");
            if (pyx_pendq()) goto _pyxL1;
            printf("%s\n", drygon_strrep("=", 70));
            if (pyx_pendq()) goto _pyxL1;
            printf("\n");
            if (pyx_pendq()) goto _pyxL1;
            printf("[1] Opening session for node_alpha...\n");
            if (pyx_pendq()) goto _pyxL1;
            NodeAudioSession sess;
            sess.__dn = 0;
            NodeAudioSession___init__(&sess, "node_alpha");
            if (pyx_pendq()) goto _pyxL1;
            pyx_clear();
{
                NodeAudioSession_open(&sess, "Realtek");
                if (pyx_pendq()) goto _pyxL2;
                printf("%s\n", str_concat("    OK: endpoint=", itoa10(sess.endpoint_name)));
                if (pyx_pendq()) goto _pyxL2;
                printf("%s\n", str_concat("    Initial volume: ", itoa10(NodeAudioSession_get_volume(&sess))));
                if (pyx_pendq()) goto _pyxL2;
            }
            _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
            char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
            char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                printf("%s\n", str_concat("    FAIL: ", e));
                py_exc_reraise();
            }
}
            if (pyx_pendq()) goto _pyxL1;
            printf("\n");
            if (pyx_pendq()) goto _pyxL1;
            printf("[2] Testing volume modulation...\n");
            if (pyx_pendq()) goto _pyxL1;
            {
                double _dyl2[6];
                _dyl2[0] = 1.0;
                _dyl2[1] = 0.5;
                _dyl2[2] = 0.25;
                _dyl2[3] = 0.0;
                _dyl2[4] = 0.75;
                _dyl2[5] = 1.0;
                double target_vol;
                int _dyi2 = 0;
                while (_dyi2 < 6) {
                    target_vol = _dyl2[_dyi2];
                    NodeAudioSession_set_volume(&sess, target_vol);
                    actual = NodeAudioSession_get_volume(&sess);
                    printf("%s\n", str_concat(str_concat(str_concat("    Set ", drygon_ftoa_prec(drygon_dbits(target_vol), 2)), ", read back: "), itoa10(actual)));
                    if (((((actual - target_vol)) < 0.0 ? 0.0 - ((actual - target_vol)) : ((actual - target_vol))) > 0.05)) {
                        printf("%s\n", "    [WARN] Significant difference");
                    }
                    _dyi2 = _dyi2 + 1;
                }
            }
            if (pyx_pendq()) goto _pyxL1;
            NodeAudioSession_set_volume(&sess, 1.0);
            if (pyx_pendq()) goto _pyxL1;
            printf("\n");
            if (pyx_pendq()) goto _pyxL1;
            printf("[3] Per-node volume control via the bridge...\n");
            if (pyx_pendq()) goto _pyxL1;
            NodeSessionBridge bridge;
            bridge.sessions_n = 0;
            bridge.__dn = 0;
            NodeSessionBridge___init__(&bridge, "Realtek");
            if (pyx_pendq()) goto _pyxL1;
            {
                char* _dyl3[3];
                _dyl3[0] = "alpha";
                _dyl3[1] = "bravo";
                _dyl3[2] = "charlie";
                char* node_id;
                int _dyi3 = 0;
                while (_dyi3 < 3) {
                    node_id = _dyl3[_dyi3];
                    NodeSessionBridge_open_session(&bridge, node_id);
                    NodeSessionBridge_set_node_volume(&bridge, node_id, 0.5);
                    _dyi3 = _dyi3 + 1;
                }
            }
            if (pyx_pendq()) goto _pyxL1;
            {
                char* _dyl4[3];
                _dyl4[0] = "alpha";
                _dyl4[1] = "bravo";
                _dyl4[2] = "charlie";
                char* node_id;
                int _dyi4 = 0;
                while (_dyi4 < 3) {
                    node_id = _dyl4[_dyi4];
                    printf("%s\n", str_concat(str_concat(str_concat("    ", node_id), ": volume="), itoa10(NodeSessionBridge_get_node_volume(&bridge, node_id))));
                    _dyi4 = _dyi4 + 1;
                }
            }
            if (pyx_pendq()) goto _pyxL1;
            NodeSessionBridge_close_all(&bridge);
            if (pyx_pendq()) goto _pyxL1;
            printf("\n");
            if (pyx_pendq()) goto _pyxL1;
            printf("SUCCESS: per-node session volume works\n");
            if (pyx_pendq()) goto _pyxL1;
        }
        _pyxL1: ;
{
            ole32.CoUninitialize();
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
