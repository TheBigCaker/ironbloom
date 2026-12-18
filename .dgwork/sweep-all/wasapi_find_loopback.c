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

int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDeviceCollection;
int IID_IMMDevice;
int IID_IAudioClient;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int _com_release_vtbl;
int _com_release_vtbl_arr;
int Release;
int ole32;
int enum_ptr;
int vtbl;
int vtbl_arr;
int EnumEndpoints;
int coll_ptr;
int coll_vtbl;
int coll_vtbl_arr;
int GetCount;
int count;
int Item;
int GetId;
int i;
int device_ptr;
int hr;
char* device_id;
int dev_vtbl;
int dev_vtbl_arr;
int Activate;
int render_ac;
int capture_ac;
int ac_vtbl;
int ac_vtbl_arr;
int GetMixFormat;
int mix_fmt_ptr;
int sr;
int ch;
int bits;
int ba;
int abs_sr;
int fmt_tag;
int Initialize;
int cac_vtbl;
int cac_vtbl_arr;
int Init_cap;
int hr_loop;
int supports_loopback;
char* status;
int Stop;
char* ep_id;
int _;

int iterable_n;
int* iterable;

int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
int working_buf[DRYGON_SLOT_CAP]; static int * working = working_buf;
static int working_cap = DRYGON_SLOT_CAP;
int working_n;
int working_k0[DRYGON_SLOT_CAP];
int working_k1[DRYGON_SLOT_CAP];
char* working_s0[DRYGON_SLOT_CAP];
char* working_s1[DRYGON_SLOT_CAP];
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _dylit5_buf[DRYGON_SLOT_CAP]; static char* * _dylit5 = _dylit5_buf;
static int _dylit5_cap = DRYGON_SLOT_CAP;
int _dylit5_n;
char _dylit5_t[DRYGON_SLOT_CAP];

char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


double _dylit0[16];
double _dylit1[16];
double _dylit2[16];
double _dylit3[16];
int _dylit4[16];

static int WAVEFORMATEX_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int WAVEFORMATEX__fields_ = 0;
typedef struct WAVEFORMATEX {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} WAVEFORMATEX;
static WAVEFORMATEX _gcs0;
static WAVEFORMATEX _gct0;
static WAVEFORMATEX* _gt10(WAVEFORMATEX v) { _gcs0 = v; return &_gcs0; }
static WAVEFORMATEX* _gt20(WAVEFORMATEX v) { _gct0 = v; return &_gct0; }
void com_release(int ptr) {
    "Release COM object.";
    if (ptr) {
        _com_release_vtbl = ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        _com_release_vtbl_arr = ctypes.cast(_com_release_vtbl, ctypes.POINTER(ctypes.c_void_p));
        Release = ctypes.WINFUNCTYPE(ctypes.c_ulong, ctypes.c_void_p)(_com_release_vtbl_arr[2]);
        Release(ptr);
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_fields_ = _fields__buf; }
    {working = working_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nEnumerate ALL render endpoints and find one that supports WASAPI loopback.\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    _dylit0[0] = 0x95;
    _dylit0[1] = 0x03;
    _dylit0[2] = 0xDE;
    _dylit0[3] = 0xBC;
    _dylit0[4] = 0x2F;
    _dylit0[5] = 0xE5;
    _dylit0[6] = 0x7C;
    _dylit0[7] = 0x46;
    _dylit0[8] = 0x8E;
    _dylit0[9] = 0x3D;
    _dylit0[10] = 0xC4;
    _dylit0[11] = 0x57;
    _dylit0[12] = 0x92;
    _dylit0[13] = 0x91;
    _dylit0[14] = 0x69;
    _dylit0[15] = 0x2E;
    CLSID_MMDeviceEnumerator = bytes(((int[]){0x95, 0x03, 0xDE, 0xBC, 0x2F, 0xE5, 0x7C, 0x46, 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}));
    _dylit1[0] = 0xD2;
    _dylit1[1] = 0x64;
    _dylit1[2] = 0x56;
    _dylit1[3] = 0xA9;
    _dylit1[4] = 0x14;
    _dylit1[5] = 0x96;
    _dylit1[6] = 0x35;
    _dylit1[7] = 0x4F;
    _dylit1[8] = 0xA7;
    _dylit1[9] = 0x46;
    _dylit1[10] = 0xDE;
    _dylit1[11] = 0x8D;
    _dylit1[12] = 0xB6;
    _dylit1[13] = 0x36;
    _dylit1[14] = 0x17;
    _dylit1[15] = 0xE6;
    IID_IMMDeviceEnumerator = bytes(((int[]){0xD2, 0x64, 0x56, 0xA9, 0x14, 0x96, 0x35, 0x4F, 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}));
    _dylit2[0] = 0x0B;
    _dylit2[1] = 0xD7;
    _dylit2[2] = 0xA1;
    _dylit2[3] = 0xBE;
    _dylit2[4] = 0x7A;
    _dylit2[5] = 0x1A;
    _dylit2[6] = 0x44;
    _dylit2[7] = 0xDB;
    _dylit2[8] = 0x83;
    _dylit2[9] = 0x97;
    _dylit2[10] = 0xCC;
    _dylit2[11] = 0x53;
    _dylit2[12] = 0x92;
    _dylit2[13] = 0x38;
    _dylit2[14] = 0x7B;
    _dylit2[15] = 0x5E;
    IID_IMMDeviceCollection = bytes(((int[]){0x0B, 0xD7, 0xA1, 0xBE, 0x7A, 0x1A, 0x44, 0xDB, 0x83, 0x97, 0xCC, 0x53, 0x92, 0x38, 0x7B, 0x5E}));
    _dylit3[0] = 0x3F;
    _dylit3[1] = 0x06;
    _dylit3[2] = 0x66;
    _dylit3[3] = 0xD6;
    _dylit3[4] = 0x87;
    _dylit3[5] = 0x15;
    _dylit3[6] = 0x43;
    _dylit3[7] = 0x4E;
    _dylit3[8] = 0x81;
    _dylit3[9] = 0xF1;
    _dylit3[10] = 0xB9;
    _dylit3[11] = 0x48;
    _dylit3[12] = 0xE8;
    _dylit3[13] = 0x07;
    _dylit3[14] = 0x36;
    _dylit3[15] = 0x3F;
    IID_IMMDevice = bytes(((int[]){0x3F, 0x06, 0x66, 0xD6, 0x87, 0x15, 0x43, 0x4E, 0x81, 0xF1, 0xB9, 0x48, 0xE8, 0x07, 0x36, 0x3F}));
    _dylit4[0] = 0x4C;
    _dylit4[1] = 0xAD;
    _dylit4[2] = 0xB9;
    _dylit4[3] = 0x1C;
    _dylit4[4] = 0xFA;
    _dylit4[5] = 0xDB;
    _dylit4[6] = 0x32;
    _dylit4[7] = 0x4C;
    _dylit4[8] = 0xB1;
    _dylit4[9] = 0x78;
    _dylit4[10] = 0xC2;
    _dylit4[11] = 0xF5;
    _dylit4[12] = 0x68;
    _dylit4[13] = 0xA7;
    _dylit4[14] = 0x03;
    _dylit4[15] = 0xB2;
    IID_IAudioClient = bytes(((int[]){0x4C, 0xAD, 0xB9, 0x1C, 0xFA, 0xDB, 0x32, 0x4C, 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}));
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    ole32 = ctypes.windll.ole32;
    ole32.CoInitializeEx(NULL, 0x2);
    enum_ptr = ctypes.c_void_p();
    ole32.CoCreateInstance(CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, IID_IMMDeviceEnumerator, ctypes.byref(enum_ptr));
    vtbl = ctypes.cast(enum_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
    vtbl_arr = ctypes.cast(vtbl, ctypes.POINTER(ctypes.c_void_p));
    EnumEndpoints = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(vtbl_arr[3]);
    coll_ptr = ctypes.c_void_p();
    EnumEndpoints(enum_ptr, 0, 1, ctypes.byref(coll_ptr));
    coll_vtbl = ctypes.cast(coll_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
    coll_vtbl_arr = ctypes.cast(coll_vtbl, ctypes.POINTER(ctypes.c_void_p));
    GetCount = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(coll_vtbl_arr[3]);
    count = ctypes.c_uint32();
    GetCount(coll_ptr, ctypes.byref(count));
    printf("%s\n", str_concat(str_concat("Found ", itoa10(count.value)), " render endpoints\n"));
    Item = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(((0) ? (c_void_p) : (ctypes.c_void_p))))(coll_vtbl_arr[4]);
    GetId = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_wchar_p));
    printf("Testing each render endpoint for WASAPI LOOPBACK support:\n");
    printf("%s\n", drygon_strrep("=", 70));
        working_n = 0;
    for (i = (0 - 1); ((i + 1) < count.value); i = i) {
        i = i + 1;
        device_ptr = ctypes.c_void_p();
        printf("%s\n", str_concat(str_concat("  Calling Item(", itoa10(i)), ")..."));
        hr = Item(coll_ptr, i, ctypes.byref(device_ptr));
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("  Item(", itoa10(i)), ") returned: 0x"), itoa10((hr & 0xFFFFFFFF))), ", ptr="), itoa10(device_ptr.value)));
        if ((((hr != 0)) ? ((hr != 0)) : ((!device_ptr.value)))) {
            printf("%s\n", str_concat("  Skipping ", itoa10(i)));
            continue;
        }
        device_id = str_concat("endpoint_", itoa10(i));
        printf("%s\n", str_concat("    Device ptr: ", itoa10(device_ptr.value)));
        printf("%s\n", "    Activating render IAudioClient...");
        dev_vtbl = ctypes.cast(device_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        dev_vtbl_arr = ctypes.cast(dev_vtbl, ctypes.POINTER(ctypes.c_void_p));
        Activate = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(dev_vtbl_arr[3]);
        render_ac = ctypes.c_void_p();
        hr = Activate(device_ptr, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(render_ac));
        printf("%s\n", str_concat(str_concat(str_concat("    Activate render: 0x", itoa10((hr & 0xFFFFFFFF))), ", ptr="), itoa10(((render_ac) ? (render_ac.value) : (NULL)))));
        if ((((hr != 0)) ? ((hr != 0)) : ((!render_ac.value)))) {
            com_release(device_ptr);
            continue;
        }
        printf("%s\n", "    Activating capture IAudioClient...");
        capture_ac = ctypes.c_void_p();
        hr = Activate(device_ptr, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(capture_ac));
        printf("%s\n", str_concat(str_concat(str_concat("    Activate capture: 0x", itoa10((hr & 0xFFFFFFFF))), ", ptr="), itoa10(((capture_ac) ? (capture_ac.value) : (NULL)))));
        if ((((hr != 0)) ? ((hr != 0)) : ((!capture_ac.value)))) {
            com_release(render_ac);
            com_release(device_ptr);
            continue;
        }
        ac_vtbl = ctypes.cast(render_ac, ctypes.POINTER(ctypes.c_void_p))[0];
        ac_vtbl_arr = ctypes.cast(ac_vtbl, ctypes.POINTER(ctypes.c_void_p));
        GetMixFormat = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(WAVEFORMATEX_clsid)))(ac_vtbl_arr[8]);
        mix_fmt_ptr = ctypes.POINTER(WAVEFORMATEX_clsid)();
        hr = GetMixFormat(render_ac, ctypes.byref(mix_fmt_ptr));
        printf("%s\n", str_concat(str_concat(str_concat("    GetMixFormat: 0x", itoa10((hr & 0xFFFFFFFF))), ", ptr="), itoa10(mix_fmt_ptr)));
        if ((((hr != 0)) ? ((hr != 0)) : ((!mix_fmt_ptr)))) {
            com_release(render_ac);
            com_release(capture_ac);
            com_release(device_ptr);
            continue;
        }
        sr = mix_fmt_ptr[0].nSamplesPerSec;
        ch = mix_fmt_ptr[0].nChannels;
        bits = mix_fmt_ptr[0].wBitsPerSample;
        ba = mix_fmt_ptr[0].nBlockAlign;
        abs_sr = mix_fmt_ptr[0].nAvgBytesPerSec;
        fmt_tag = mix_fmt_ptr[0].wFormatTag;
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Format: ", itoa10(sr)), "Hz, "), itoa10(ch)), "ch, "), itoa10(bits)), "bit"));
        if ((((sr == 0)) ? ((sr == 0)) : ((ch == 0)))) {
            printf("%s\n", "    Invalid format, skipping");
            ole32.CoTaskMemFree(mix_fmt_ptr);
            com_release(render_ac);
            com_release(capture_ac);
            com_release(device_ptr);
            continue;
        }
        Initialize = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p)(ac_vtbl_arr[3]);
        hr = Initialize(render_ac, AUDCLNT_SHAREMODE_SHARED, 0, 10000000, 0, mix_fmt_ptr, NULL);
        if ((hr == 0)) {
            cac_vtbl = ctypes.cast(capture_ac, ctypes.POINTER(ctypes.c_void_p))[0];
            cac_vtbl_arr = ctypes.cast(cac_vtbl, ctypes.POINTER(ctypes.c_void_p));
            Init_cap = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p)(cac_vtbl_arr[3]);
            hr_loop = Init_cap(capture_ac, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10000000, 0, mix_fmt_ptr, NULL);
        }
        else {
            hr_loop = hr;
        }
        ole32.CoTaskMemFree(mix_fmt_ptr);
        supports_loopback = (hr_loop == 0);
        status = ((supports_loopback) ? ("LOOPBACK SUPPORTED") : (str_concat("FAIL 0x", itoa10((hr_loop & 0xFFFFFFFF)))));
        printf("%s\n", str_concat(str_concat(str_concat("[", itoa10(i)), "] "), drygon_substr(device_id, 0, 80)));
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    ", itoa10(sr)), "Hz, "), itoa10(ch)), "ch, "), itoa10(bits)), "bit"));
        printf("%s\n", str_concat("    ", status));
        printf("\n");
        if (supports_loopback) {
            _dylit5[0] = device_id;
            _dylit5_t[0] = 1;
            _dylit5[1] = itoa10(render_ac);
            _dylit5_t[1] = 0;
            _dylit5[2] = itoa10(capture_ac);
            _dylit5_t[2] = 0;
            _dylit5[3] = itoa10(device_ptr);
            _dylit5_t[3] = 0;
            _dylit5[4] = itoa10(NULL);
            _dylit5_t[4] = 0;
            working_s0[working_n] = device_id;
            working_k1[working_n] = render_ac;
            working[working_n] = 0;
            working_n = working_n + 1;
        }
        if ((hr == 0)) {
            Stop = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p);
            Stop(ac_vtbl_arr[11])(render_ac);
        }
        com_release(render_ac);
        com_release(capture_ac);
        com_release(device_ptr);
    }
    com_release(coll_ptr);
    com_release(enum_ptr);
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat("Working endpoints (loopback supported): ", itoa10(working_n)));
    {
        char* ep_id = 0;
        int _ = 0;
        char* ep_id;
        char* _;
        char* _;
        char* _;
        char* _;
                int _dyi1 = 0;
        while (_dyi1 < working_n) {
            ep_id = working_s0[_dyi1];
            _ = working_k1[_dyi1];
            printf("%s\n", str_concat("  - ", ep_id));
            _dyi1 = _dyi1 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
