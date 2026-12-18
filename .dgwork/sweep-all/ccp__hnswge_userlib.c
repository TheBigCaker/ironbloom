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

int annotations(void) { return 0; }
int c_void_p(void) { return 0; }
int c_ubyte(void) { return 0; }
int c_uint32(void) { return 0; }
int c_uint8(void) { return 0; }
int c_float(void) { return 0; }
int c_long(void) { return 0; }
int c_int(void) { return 0; }
int c_size_t(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int Structure(void) { return 0; }
int sizeof(void) { return 0; }
int create_string_buffer(void) { return 0; }
int WinDLL(void) { return 0; }
int get_last_error(void) { return 0; }
int FormatError(void) { return 0; }
int Optional(void) { return 0; }
int Tuple(void) { return 0; }
int Dict(void) { return 0; }
int List(void) { return 0; }
int IOCTL_HNSWGE_REGISTER_SESSION;
int IOCTL_HNSWGE_DEREGISTER_SESSION;
int IOCTL_HNSWGE_PUSH_SAMPLES;
int IOCTL_HNSWGE_SET_VOLUME;
int IOCTL_HNSWGE_PULL_SAMPLES;
int IOCTL_HNSWGE_DSP_CONFIGURE;
int IOCTL_HNSWGE_GET_STATE;
int _kernel32;
int __check_nonzero_err;
int __check_bool_err;
int _CreateFileW;
int _DeviceIoControl;
int _CloseHandle;
int GENERIC_READ_WRITE;
int OPEN_EXISTING;
int handle;
int h;
int _HnswGeDriver_close_sid;
int cfg;
int _HnswGeDriver_register_sessi_br;
int _HnswGeDriver_register_sessi_sess;
int _HnswGeDriver_deregister_ses_sid;
int _HnswGeDriver_deregister_ses_br;
int _HnswGeDriver_get_state_state;
int _HnswGeDriver_get_state_br;
int v;
int req;
int _Session_set_volume_br;
int audio;
int num_frames;
int _Session_push_hdr;
int _Session_push_n_bytes;
int combined;
int _Session_push_br;
int _Session_pull_hdr;
int _Session_pull_n_bytes;
int out;
int _Session_pull_br;
int arr;
int drv;
int _self_test_sess;
int sr;
int tone;
int stereo;
int pulled;
int pulled2;
int _self_test_state;

int iterable_n;
int* iterable;

double t;
double peak;
double peak2;

int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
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


int _dylit0[2];

static int HNSWGE_SESSION_CONFIG_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int HNSWGE_SESSION_CONFIG__fields_ = 0;
typedef struct HNSWGE_SESSION_CONFIG {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} HNSWGE_SESSION_CONFIG;
static HNSWGE_SESSION_CONFIG _gcs0;
static HNSWGE_SESSION_CONFIG _gct0;
static HNSWGE_SESSION_CONFIG* _gt10(HNSWGE_SESSION_CONFIG v) { _gcs0 = v; return &_gcs0; }
static HNSWGE_SESSION_CONFIG* _gt20(HNSWGE_SESSION_CONFIG v) { _gct0 = v; return &_gct0; }
static int HNSWGE_VOLUME_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int HNSWGE_VOLUME__fields_ = 0;
typedef struct HNSWGE_VOLUME {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} HNSWGE_VOLUME;
static HNSWGE_VOLUME _gcs1;
static HNSWGE_VOLUME _gct1;
static HNSWGE_VOLUME* _gt11(HNSWGE_VOLUME v) { _gcs1 = v; return &_gcs1; }
static HNSWGE_VOLUME* _gt21(HNSWGE_VOLUME v) { _gct1 = v; return &_gct1; }
static int HNSWGE_XFER_HEADER_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int HNSWGE_XFER_HEADER__fields_ = 0;
typedef struct HNSWGE_XFER_HEADER {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} HNSWGE_XFER_HEADER;
static HNSWGE_XFER_HEADER _gcs2;
static HNSWGE_XFER_HEADER _gct2;
static HNSWGE_XFER_HEADER* _gt12(HNSWGE_XFER_HEADER v) { _gcs2 = v; return &_gcs2; }
static HNSWGE_XFER_HEADER* _gt22(HNSWGE_XFER_HEADER v) { _gct2 = v; return &_gct2; }
static int HNSWGE_DRIVER_STATE_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int HNSWGE_DRIVER_STATE__fields_ = 0;
typedef struct HNSWGE_DRIVER_STATE {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} HNSWGE_DRIVER_STATE;
static HNSWGE_DRIVER_STATE _gcs3;
static HNSWGE_DRIVER_STATE _gct3;
static HNSWGE_DRIVER_STATE* _gt13(HNSWGE_DRIVER_STATE v) { _gcs3 = v; return &_gcs3; }
static HNSWGE_DRIVER_STATE* _gt23(HNSWGE_DRIVER_STATE v) { _gct3 = v; return &_gct3; }
int _check_nonzero(int result, int func, int args) {
    if ((((result == 0)) ? ((result == 0)) : ((result == 0)))) {
        __check_nonzero_err = get_last_error();
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat(str_concat(drygon_class_name(func), " failed: err="), itoa10(__check_nonzero_err)), " "), itoa10(FormatError(err))));
        py_raise_str("OSError", str_concat(str_concat(str_concat(str_concat(drygon_class_name(func), " failed: err="), itoa10(__check_nonzero_err)), " "), itoa10(FormatError(err))));
    }
    return result;
}
int _check_bool(int result, int func, int args) {
    if ((!result)) {
        __check_bool_err = get_last_error();
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat(str_concat(drygon_class_name(func), " failed: err="), itoa10(__check_bool_err)), " "), itoa10(FormatError(err))));
        py_raise_str("OSError", str_concat(str_concat(str_concat(str_concat(drygon_class_name(func), " failed: err="), itoa10(__check_bool_err)), " "), itoa10(FormatError(err))));
    }
    return result;
}
int open_device(void) {
    GENERIC_READ_WRITE = 0xC0000000;
    OPEN_EXISTING = 3;
    handle = _CreateFileW("\\\\.\\HnswGeAudio", GENERIC_READ_WRITE, 0, NULL, OPEN_EXISTING, 0x80, NULL);
    return handle;
}
static int HnswGeDriver_clsid = 104;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct HnswGeDriver {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int handle;
    char* sessions_k[DRYGON_SLOT_CAP];
    int sessions_v[DRYGON_SLOT_CAP];
    int sessions_n;
} HnswGeDriver;
static HnswGeDriver _gcs4;
static HnswGeDriver _gct4;
static HnswGeDriver* _gt14(HnswGeDriver v) { _gcs4 = v; return &_gcs4; }
static HnswGeDriver* _gt24(HnswGeDriver v) { _gct4 = v; return &_gct4; }
static void HnswGeDriver___init__(HnswGeDriver* self, int handle) {
    self->handle = handle;
        self->sessions_n = 0;
}
static int HnswGeDriver_open() {
    h = open_device();
    return cls(h);
}
static void HnswGeDriver_close(HnswGeDriver* self) {
    {
        int _HnswGeDriver_close_sid;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            pyx_clear();
{
                HnswGeDriver_deregister_session(self, _HnswGeDriver_close_sid);
                if (pyx_pendq()) goto _pyxL0;
            }
            _pyxL0: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
pyx_clear();
{
                /* pass */
            }
}
            _dyi1 = _dyi1 + 1;
        }
    }
    if (self->handle) {
        _CloseHandle(c_void_p(self->handle));
        self->handle = 0;
    }
}
static int HnswGeDriver___enter__(HnswGeDriver* self) {
    return self;
}
static int HnswGeDriver___exit__(HnswGeDriver* self, char* et, char* ev, char* tb) {
    HnswGeDriver_close(self);
    return 0;
}
static int HnswGeDriver_register_session(HnswGeDriver* self, int sample_rate, int num_channels, int buffer_frames) {
    HNSWGE_SESSION_CONFIG cfg;
    cfg.__dn = 0;
    cfg.__dn = 0;
    cfg._fields_ = ((int[]){((char*[]){"SampleRate", c_uint32}), ((char*[]){"NumChannels", c_uint32}), ((char*[]){"BufferFrames", c_uint32}), ((char*[]){"Flags", c_uint32}), ((char*[]){"SessionId", c_uint32}), ((char*[]){"Reserved", c_uint32})});
    _HnswGeDriver_register_sessi_br = c_uint32(0);
    _DeviceIoControl(c_void_p(self->handle), IOCTL_HNSWGE_REGISTER_SESSION, byref(cfg), sizeof(cfg), byref(cfg), sizeof(cfg), byref(_HnswGeDriver_register_sessi_br), NULL);
    _HnswGeDriver_register_sessi_sess = Session(self, cfg.SessionId, sample_rate, num_channels, cfg.BufferFrames);
    self->sessions_n = drygon_dset_is(self->sessions_k, self->sessions_v, self->sessions_n, cfg.SessionId, _HnswGeDriver_register_sessi_sess);
    return _HnswGeDriver_register_sessi_sess;
}
static void HnswGeDriver_deregister_session(HnswGeDriver* self, int session_id) {
    _HnswGeDriver_deregister_ses_sid = c_uint32(session_id);
    _HnswGeDriver_deregister_ses_br = c_uint32(0);
    _DeviceIoControl(c_void_p(self->handle), IOCTL_HNSWGE_DEREGISTER_SESSION, byref(_HnswGeDriver_deregister_ses_sid), sizeof(_HnswGeDriver_deregister_ses_sid), NULL, 0, byref(_HnswGeDriver_deregister_ses_br), NULL);
    self->sessions.pop(session_id, NULL);
}
static int HnswGeDriver_get_state(HnswGeDriver* self) {
    HNSWGE_DRIVER_STATE _HnswGeDriver_get_state_state;
    _HnswGeDriver_get_state_state.__dn = 0;
    _HnswGeDriver_get_state_state.__dn = 0;
    _HnswGeDriver_get_state_state._fields_ = ((int[]){((char*[]){"ActiveSessions", c_uint32}), ((char*[]){"TotalPushFrames", c_uint32}), ((char*[]){"TotalPullFrames", c_uint32}), ((char*[]){"OverflowCount", c_uint32}), ((char*[]){"UnderflowCount", c_uint32}), ((char*[]){"LastErrorCode", c_uint32}), ((char*[]){"Reserved", ((long long)(c_uint32) * (long long)(2))})});
    _HnswGeDriver_get_state_br = c_uint32(0);
    _DeviceIoControl(c_void_p(self->handle), IOCTL_HNSWGE_GET_STATE, NULL, 0, byref(_HnswGeDriver_get_state_state), sizeof(_HnswGeDriver_get_state_state), byref(_HnswGeDriver_get_state_br), NULL);
    return _HnswGeDriver_get_state_state;
}
static int Session_clsid = 105;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Session {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int driver;
    int session_id;
    int sample_rate;
    int num_channels;
    int buffer_frames;
    double _volume;
} Session;
static Session _gcs5;
static Session _gct5;
static Session* _gt15(Session v) { _gcs5 = v; return &_gcs5; }
static Session* _gt25(Session v) { _gct5 = v; return &_gct5; }
static void Session___init__(Session* self, int driver, int session_id, int sample_rate, int num_channels, int buffer_frames) {
    self->driver = driver;
    self->session_id = session_id;
    self->sample_rate = sample_rate;
    self->num_channels = num_channels;
    self->buffer_frames = buffer_frames;
    self->_volume = 1.0;
}
static void Session_set_volume(Session* self, int volume) {
    v = ((0.0 > ((1.0 < (double)(volume)) ? 1.0 : (double)(volume))) ? 0.0 : ((1.0 < (double)(volume)) ? 1.0 : (double)(volume)));
    HNSWGE_VOLUME req;
    req.__dn = 0;
    req.__dn = 0;
    req._fields_ = ((int[]){((char*[]){"SessionId", c_uint32}), ((char*[]){"Volume", c_float})});
    _Session_set_volume_br = c_uint32(0);
    _DeviceIoControl(c_void_p(self->driver.handle), IOCTL_HNSWGE_SET_VOLUME, byref(req), sizeof(req), NULL, 0, byref(_Session_set_volume_br), NULL);
    self->_volume = v;
}
static double Session_get_volume(Session* self) {
    return self->_volume;
}
static int Session_push(Session* self, long audio) {
    if ((audio.dtype != cygemm.snumblits.float32)) {
        audio = audio.astype(cygemm.snumblits.float32);
    }
    if ((audio.ndim == 1)) {
        audio = audio.reshape((- 1), self->num_channels);
    }
    num_frames = audio.shape[0];
    HNSWGE_XFER_HEADER _Session_push_hdr;
    _Session_push_hdr.__dn = 0;
    _Session_push_hdr.__dn = 0;
    _Session_push_hdr._fields_ = ((int[]){((char*[]){"SessionId", c_uint32}), ((char*[]){"NumFrames", c_uint32}), ((char*[]){"NumChannels", c_uint32}), ((char*[]){"Reserved", c_uint32})});
    _Session_push_n_bytes = ((num_frames * self->num_channels) * sizeof(c_float));
    combined = cygemm.snumblits.zeros((sizeof(HNSWGE_XFER_HEADER_clsid) + _Session_push_n_bytes));
    ctypes.memmove(combined.ctypes.data, byref(_Session_push_hdr), sizeof(_Session_push_hdr));
    ctypes.memmove((combined.ctypes.data + sizeof(_Session_push_hdr)), audio.ctypes.data, _Session_push_n_bytes);
    _Session_push_br = c_uint32(0);
    _DeviceIoControl(c_void_p(self->driver.handle), IOCTL_HNSWGE_PUSH_SAMPLES, combined.ctypes.data, 12, NULL, 0, byref(_Session_push_br), NULL);
    return _Session_push_br.value;
}
static int Session_pull(Session* self, int num_frames) {
    HNSWGE_XFER_HEADER _Session_pull_hdr;
    _Session_pull_hdr.__dn = 0;
    _Session_pull_hdr.__dn = 0;
    _Session_pull_hdr._fields_ = ((int[]){((char*[]){"SessionId", c_uint32}), ((char*[]){"NumFrames", c_uint32}), ((char*[]){"NumChannels", c_uint32}), ((char*[]){"Reserved", c_uint32})});
    _Session_pull_n_bytes = ((num_frames * self->num_channels) * sizeof(c_float));
    out = create_string_buffer(_Session_pull_n_bytes);
    _Session_pull_br = c_uint32(0);
    _DeviceIoControl(c_void_p(self->driver.handle), IOCTL_HNSWGE_PULL_SAMPLES, byref(_Session_pull_hdr), sizeof(_Session_pull_hdr), out, _Session_pull_n_bytes, byref(_Session_pull_br), NULL);
    arr = cygemm.snumblits.frombuffer(out.raw);
    return arr.reshape(num_frames, self->num_channels);
}
double self_test(void) {
    printf("=== HNSW-GE driver self-test ===\n");
    pyx_clear();
{
        HnswGeDriver drv;
        drv = HnswGeDriver_open();
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("  Cannot open device: ", e));
        printf("  Driver not loaded. Run as Administrator:\n");
        printf("    copy C:\HNSW-GE\ccp\driver_build\hnswge_driver.sys C:\Windows\System32\drivers\\n");
        printf("    sc create HnswGeAudio type=kernel binPath=C:\Windows\System32\drivers\hnswge_driver.sys\n");
        printf("    sc start HnswGeAudio\n");
                return 0;
    }
}
    pyx_clear();
{
        printf("%s\n", str_concat("  Driver opened: handle=0x", drygon_itox((long)(drv.handle), 0)));
        if (pyx_pendq()) goto _pyxL2;
        _self_test_sess = HnswGeDriver_register_session(&drv, 48000, 2, 0);
        if (pyx_pendq()) goto _pyxL2;
        printf("%s\n", str_concat("  Registered session: id=", itoa10(_self_test_sess.session_id)));
        if (pyx_pendq()) goto _pyxL2;
        sr = _self_test_sess.sample_rate;
        if (pyx_pendq()) goto _pyxL2;
        t = drygon_pdiv((double)(cygemm.snumblits.arange(sr)), (double)(sr));
        if (pyx_pendq()) goto _pyxL2;
        tone = (0.5 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(440)) * t))).astype(cygemm.snumblits.float32);
        if (pyx_pendq()) goto _pyxL2;
        _dylit0[0] = tone;
        _dylit0[1] = tone;
        stereo = cygemm.snumblits.stack(((int[]){tone, tone}));
        if (pyx_pendq()) goto _pyxL2;
        _self_test_sess.push(stereo);
        if (pyx_pendq()) goto _pyxL2;
        printf("%s\n", str_concat(str_concat("  Pushed ", itoa10(sr)), " stereo frames"));
        if (pyx_pendq()) goto _pyxL2;
        (drygon_time_sleep(0.05), 0);
        if (pyx_pendq()) goto _pyxL2;
        pulled = _self_test_sess.pull(sr);
        if (pyx_pendq()) goto _pyxL2;
        peak = ((pulled.size) ? ((double)(cygemm.snumblits.max(cygemm.snumblits.abs(pulled)))) : (0.0));
        if (pyx_pendq()) goto _pyxL2;
        printf("%s\n", str_concat(str_concat(str_concat("  Pulled ", itoa10(pulled.shape[0])), " frames, peak="), drygon_ftoa_prec(drygon_dbits(peak), 4)));
        if (pyx_pendq()) goto _pyxL2;
        _self_test_sess.set_volume(0.25);
        if (pyx_pendq()) goto _pyxL2;
        _self_test_sess.push(stereo);
        if (pyx_pendq()) goto _pyxL2;
        (drygon_time_sleep(0.05), 0);
        if (pyx_pendq()) goto _pyxL2;
        pulled2 = _self_test_sess.pull(sr);
        if (pyx_pendq()) goto _pyxL2;
        peak2 = ((pulled2.size) ? ((double)(cygemm.snumblits.max(cygemm.snumblits.abs(pulled2)))) : (0.0));
        if (pyx_pendq()) goto _pyxL2;
        printf("%s\n", str_concat("  After volume=0.25: peak=", drygon_ftoa_prec(drygon_dbits(peak2), 4)));
        if (pyx_pendq()) goto _pyxL2;
        _self_test_state = HnswGeDriver_get_state(&drv);
        if (pyx_pendq()) goto _pyxL2;
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("  State: Active=", itoa10(_self_test_state.ActiveSessions)), " Push="), itoa10(_self_test_state.TotalPushFrames)), " Pull="), itoa10(_self_test_state.TotalPullFrames)));
        if (pyx_pendq()) goto _pyxL2;
        HnswGeDriver_deregister_session(&drv, _self_test_sess.session_id);
        if (pyx_pendq()) goto _pyxL2;
        printf("\n");
        if (pyx_pendq()) goto _pyxL2;
        printf("  === DRIVER SELF-TEST PASSED ===\n");
        if (pyx_pendq()) goto _pyxL2;
                int _ryv = 1;
        if (pyx_pendq()) goto _pyxL2;
{
            HnswGeDriver_close(&drv);
        }
                return _ryv;
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
{
        HnswGeDriver_close(&drv);
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_fields_ = _fields__buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE User-Space Driver Library\n=================================\nPython ctypes wrapper around the kernel-mode driver at\nC:\\HNSW-GE\\ccp\\driver_build\\hnswge_driver.sys (loaded as service \"HnswGeAudio\").\n\nOpens the device at \\\\.\\HnswGeAudio and drives it via IOCTLs.\n";
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    IOCTL_HNSWGE_REGISTER_SESSION = 0x00222000;
    IOCTL_HNSWGE_DEREGISTER_SESSION = 0x00222004;
    IOCTL_HNSWGE_PUSH_SAMPLES = 0x00222008;
    IOCTL_HNSWGE_SET_VOLUME = 0x0022200C;
    IOCTL_HNSWGE_PULL_SAMPLES = 0x00222010;
    IOCTL_HNSWGE_DSP_CONFIGURE = 0x00222014;
    IOCTL_HNSWGE_GET_STATE = 0x00222018;
    _kernel32 = WinDLL("kernel32");
    _CreateFileW = _kernel32.CreateFileW;
    _CreateFileW.restype = c_void_p;
    _CreateFileW.argtypes = ((int[]){c_void_p, c_uint32, c_uint32, c_void_p, c_uint32, c_uint32, c_void_p});
    _CreateFileW.errcheck = _check_nonzero;
    _DeviceIoControl = _kernel32.DeviceIoControl;
    _DeviceIoControl.restype = c_int;
    _DeviceIoControl.argtypes = ((int[]){c_void_p, c_uint32, c_void_p, c_uint32, c_void_p, c_uint32, POINTER(c_uint32), c_void_p});
    _DeviceIoControl.errcheck = _check_bool;
    _CloseHandle = _kernel32.CloseHandle;
    _CloseHandle.restype = c_int;
    _CloseHandle.argtypes = ((int[]){c_void_p});
    _CloseHandle.errcheck = _check_bool;
    if (drygon_streq(__name__, "__main__")) {
        self_test();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
