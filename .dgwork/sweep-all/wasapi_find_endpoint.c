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

int ole32;
char* CLSID_MMDeviceEnumerator;
char* IID_IMMDeviceEnumerator;
char* IID_IMMDeviceCollection;
char* IID_IMMDevice;
char* IID_IAudioClient;
char* IID_IMMEndpoint;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int EDataFlow_eRender;
int DEVICE_STATE_ACTIVE;
int data1;
int data2;
int data3;
int data4;
int CLSID_bytes;
int IID_enum_bytes;
int IID_coll_bytes;
int IID_dev_bytes;
int IID_ac_bytes;
int IID_endpoint_bytes;
int vtable_ptr;
int vtable;
int _call_vtable_func;
int functype;
int restype;
int _call_method_func;
int _com_release_func;
int enum_ptr;
int hr;
int coll_ptr;
int count;
int _pack_;
int vtable_coll;
int vtable_coll_arr;
int Item_fn;
int GetId_proto;
int i;
int device;
int vtable_dev;
int vtable_dev_arr;
int id_ptr;
int GetId;
int device_id;
int render_ac;
int Activate;
int mix_fmt_ptr;
int vtable_ac;
int vtable_ac_arr;
int GetMixFormat;
int fmt;
int capture_ac;
int mix_fmt;
int vtable_cac;
int vtable_cac_arr;
int Init_cap;
int supports_loopback;
int Stop_proto;
int ep;

int iterable_n;
int* iterable;

char* parts_buf[DRYGON_SLOT_CAP]; static char* * parts = parts_buf;
static int parts_cap = DRYGON_SLOT_CAP;
int parts_n;
int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
int working_endpoints_buf[DRYGON_SLOT_CAP]; static int * working_endpoints = working_endpoints_buf;
static int working_endpoints_cap = DRYGON_SLOT_CAP;
int working_endpoints_n;
int working_endpoints_k0[DRYGON_SLOT_CAP];
int working_endpoints_k1[DRYGON_SLOT_CAP];
char* working_endpoints_s0[DRYGON_SLOT_CAP];
char* working_endpoints_s1[DRYGON_SLOT_CAP];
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


int _dylit0[3];
int _dylit1[1];
int _dylit2[4];

int guid_to_bytes(char* guid_str) {
    parts_n = drygon_split(parts, drygon_replace(drygon_replace(guid_str, "{", ""), "}", ""), "-", 64);
    data1 = drygon_struct_pack("<I", drygon_atoi_base(parts[drygon_lidx(0, parts_n)], (int)(16)));
    data2 = drygon_struct_pack("<H", drygon_atoi_base(parts[drygon_lidx(1, parts_n)], (int)(16)));
    data3 = drygon_struct_pack("<H", drygon_atoi_base(parts[drygon_lidx(2, parts_n)], (int)(16)));
    data4 = drygon_fromhex(str_concat(parts[drygon_lidx(3, parts_n)], parts[drygon_lidx(4, parts_n)]));
    return (((data1 + data2) + data3) + data4);
}
int call_vtable(int obj, int idx, int restype, int* argtypes, int argtypes_n) {
    vtable_ptr = ctypes.cast(obj, ctypes.POINTER(ctypes.c_void_p))[0];
    vtable = ctypes.cast(vtable_ptr, ctypes.POINTER(ctypes.c_void_p));
    _call_vtable_func = vtable[idx];
    functype = ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, );
    return functype(_call_vtable_func);
}
int call_method(int obj, int idx, int* argtypes, int argtypes_n, int* args, int args_n) {
    restype = ctypes.c_long;
    _call_method_func = call_vtable(obj, idx, restype, (argtypes_n > 0 ? argtypes[0] : 0), (argtypes_n > 1 ? argtypes[1] : 0), (argtypes_n > 2 ? argtypes[2] : 0), argtypes + 3, (argtypes_n > 3 ? argtypes_n - 3 : 0));
    return func(obj);
}
void com_release(int ptr) {
    "Call IUnknown::Release via vtable.";
    if (ptr) {
        _com_release_func = call_vtable(ptr, 2, ctypes.c_ulong, (int[]){0}, 0);
        func(ptr);
    }
}
static int WAVEFORMATEX_clsid = 100;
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
    int wFormatTag;
    int nChannels;
    int nSamplesPerSec;
    int nAvgBytesPerSec;
    int nBlockAlign;
    int wBitsPerSample;
    int cbSize;
} WAVEFORMATEX;
static WAVEFORMATEX _gcs0;
static WAVEFORMATEX _gct0;
static WAVEFORMATEX* _gt10(WAVEFORMATEX v) { _gcs0 = v; return &_gcs0; }
static WAVEFORMATEX* _gt20(WAVEFORMATEX v) { _gct0 = v; return &_gct0; }

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {parts = parts_buf; }
    {_fields_ = _fields__buf; }
    {working_endpoints = working_endpoints_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nEnumerate all render endpoints and test which ones support WASAPI loopback.\nThen run the DSP proof on whichever one works.\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    ole32 = ctypes.windll.ole32;
    ole32.CoInitializeEx(NULL, 0x2);
    CLSID_MMDeviceEnumerator = "{BCDE0395-E52F-467C-8E3D-C4579291692E}";
    IID_IMMDeviceEnumerator = "{A95664D2-9614-4F35-A746-DE8DB63617E6}";
    IID_IMMDeviceCollection = "{0BD7A1BE-7A1A-44DB-8397-CC5392387B5E}";
    IID_IMMDevice = "{D666063F-1587-4E43-81F1-B948E807363F}";
    IID_IAudioClient = "{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}";
    IID_IMMEndpoint = "{1BE09788-6894-4089-8586-9A2A6C265AC5}";
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    EDataFlow_eRender = 0;
    DEVICE_STATE_ACTIVE = 0x00000001;
    CLSID_bytes = guid_to_bytes(CLSID_MMDeviceEnumerator);
    IID_enum_bytes = guid_to_bytes(IID_IMMDeviceEnumerator);
    IID_coll_bytes = guid_to_bytes(IID_IMMDeviceCollection);
    IID_dev_bytes = guid_to_bytes(IID_IMMDevice);
    IID_ac_bytes = guid_to_bytes(IID_IAudioClient);
    IID_endpoint_bytes = guid_to_bytes(IID_IMMEndpoint);
    enum_ptr = ctypes.c_void_p();
    hr = ole32.CoCreateInstance(CLSID_bytes, NULL, CLSCTX_ALL, IID_enum_bytes, ctypes.byref(enum_ptr));
    if ((hr != 0)) {
        printf("%s\n", str_concat("[FAIL] CoCreateInstance: 0x", itoa10((hr & 0xFFFFFFFF))));
        exit(1);
    }
    coll_ptr = ctypes.c_void_p();
    _dylit0[0] = ctypes.c_uint32;
    _dylit0[1] = ctypes.c_uint32;
    _dylit0[2] = ctypes.POINTER(ctypes.c_void_p);
    hr = call_method(enum_ptr, 3, ((int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)}), (int[]){EDataFlow_eRender, DEVICE_STATE_ACTIVE, ctypes.byref(coll_ptr)}, 3);
    if ((hr != 0)) {
        printf("%s\n", str_concat("[FAIL] EnumAudioEndpoints: 0x", itoa10((hr & 0xFFFFFFFF))));
        exit(1);
    }
    count = ctypes.c_uint32();
    _dylit1[0] = ctypes.POINTER(ctypes.c_uint32);
    hr = call_method(coll_ptr, 3, ((int[]){ctypes.POINTER(ctypes.c_uint32)}), (int[]){ctypes.byref(count)}, 1);
    printf("%s\n", str_concat(str_concat("Found ", itoa10(count.value)), " render endpoints"));
    printf("\n");
    printf("Testing each endpoint for loopback support:\n");
    printf("%s\n", drygon_strrep("-", 60));
    vtable_coll = ctypes.cast(coll_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
    vtable_coll_arr = ctypes.cast(vtable_coll, ctypes.POINTER(ctypes.c_void_p));
    Item_fn = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(vtable_coll_arr[4]);
    GetId_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_wchar_p));
        working_endpoints_n = 0;
    for (i = (0 - 1); ((i + 1) < count.value); i = i) {
        i = i + 1;
        device = ctypes.c_void_p();
        hr = Item_fn(coll_ptr, i, ctypes.byref(device));
        if ((((hr != 0)) ? ((hr != 0)) : ((!device.value)))) {
            continue;
        }
        vtable_dev = ctypes.cast(device, ctypes.POINTER(ctypes.c_void_p))[0];
        vtable_dev_arr = ctypes.cast(vtable_dev, ctypes.POINTER(ctypes.c_void_p));
        id_ptr = ctypes.c_wchar_p();
        GetId = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_wchar_p))(vtable_dev_arr[5]);
        hr = GetId(device, ctypes.byref(id_ptr));
        device_id = ((id_ptr.value) ? (id_ptr.value) : ("?"));
        ole32.CoTaskMemFree(id_ptr);
        render_ac = ctypes.c_void_p();
        vtable_dev_arr = ctypes.cast(vtable_dev, ctypes.POINTER(ctypes.c_void_p));
        Activate = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(vtable_dev_arr[3]);
        hr = Activate(device, IID_ac_bytes, CLSCTX_ALL, NULL, ctypes.byref(render_ac));
        if ((((hr != 0)) ? ((hr != 0)) : ((!render_ac.value)))) {
            com_release(device);
            continue;
        }
        mix_fmt_ptr = ctypes.POINTER(WAVEFORMATEX_clsid)();
        vtable_ac = ctypes.cast(render_ac, ctypes.POINTER(ctypes.c_void_p))[0];
        vtable_ac_arr = ctypes.cast(vtable_ac, ctypes.POINTER(ctypes.c_void_p));
        GetMixFormat = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(WAVEFORMATEX_clsid)))(vtable_ac_arr[8]);
        hr = GetMixFormat(render_ac, ctypes.byref(mix_fmt_ptr));
        if ((((hr != 0)) ? ((hr != 0)) : ((!mix_fmt_ptr)))) {
            com_release(render_ac);
            com_release(device);
            continue;
        }
        fmt = mix_fmt_ptr[0];
        ole32.CoTaskMemFree(mix_fmt_ptr);
        capture_ac = ctypes.c_void_p();
        hr = Activate(device, IID_ac_bytes, CLSCTX_ALL, NULL, ctypes.byref(capture_ac));
        if ((((hr != 0)) ? ((hr != 0)) : ((!capture_ac.value)))) {
            com_release(render_ac);
            com_release(device);
            continue;
        }
        WAVEFORMATEX mix_fmt;
        mix_fmt.__dn = 0;
        mix_fmt.__dn = 0;
        mix_fmt._pack_ = 1;
        mix_fmt._fields_ = ((int[]){((char*[]){"wFormatTag", ctypes.c_uint16}), ((char*[]){"nChannels", ctypes.c_uint16}), ((char*[]){"nSamplesPerSec", ctypes.c_uint32}), ((char*[]){"nAvgBytesPerSec", ctypes.c_uint32}), ((char*[]){"nBlockAlign", ctypes.c_uint16}), ((char*[]){"wBitsPerSample", ctypes.c_uint16}), ((char*[]){"cbSize", ctypes.c_uint16})});
        mix_fmt.wFormatTag = fmt.wFormatTag;
        mix_fmt.nChannels = fmt.nChannels;
        mix_fmt.nSamplesPerSec = fmt.nSamplesPerSec;
        mix_fmt.nAvgBytesPerSec = fmt.nAvgBytesPerSec;
        mix_fmt.nBlockAlign = fmt.nBlockAlign;
        mix_fmt.wBitsPerSample = fmt.wBitsPerSample;
        mix_fmt.cbSize = fmt.cbSize;
        vtable_cac = ctypes.cast(capture_ac, ctypes.POINTER(ctypes.c_void_p))[0];
        vtable_cac_arr = ctypes.cast(vtable_cac, ctypes.POINTER(ctypes.c_void_p));
        Init_cap = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX_clsid), ctypes.c_void_p)(vtable_cac_arr[3]);
        hr = Init_cap(capture_ac, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10000000, 0, ctypes.byref(mix_fmt), NULL);
        supports_loopback = (hr == 0);
        if (supports_loopback) {
            Stop_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p);
            Stop_proto(vtable_ac_arr[10])(render_ac);
            Stop_proto(vtable_cac_arr[10])(capture_ac);
            _dylit2[0] = device_id;
            _dylit2[1] = fmt.nSamplesPerSec;
            _dylit2[2] = fmt.nChannels;
            _dylit2[3] = fmt.nBlockAlign;
            working_endpoints_k0[working_endpoints_n] = device_id;
            working_endpoints_k1[working_endpoints_n] = fmt.nSamplesPerSec;
            working_endpoints[working_endpoints_n] = 0;
            working_endpoints_n = working_endpoints_n + 1;
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("  [", itoa10(i)), "] "), drygon_substr(device_id, 0, 60)), "..."));
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("       Format: ", itoa10(fmt.nSamplesPerSec)), "Hz, "), itoa10(fmt.nChannels)), "ch, "), itoa10(fmt.wBitsPerSample)), "bit"));
            printf("%s\n", str_concat(str_concat("       LOOPBACK SUPPORTED (0x", itoa10((hr & 0xFFFFFFFF))), ")"));
        }
        else {
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("  [", itoa10(i)), "] "), drygon_substr(device_id, 0, 60)), "..."));
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("       Format: ", itoa10(fmt.nSamplesPerSec)), "Hz, "), itoa10(fmt.nChannels)), "ch"));
            printf("%s\n", str_concat(str_concat("       LOOPBACK NOT SUPPORTED (0x", itoa10((hr & 0xFFFFFFFF))), ")"));
        }
        com_release(render_ac);
        com_release(capture_ac);
        com_release(device);
    }
    com_release(coll_ptr);
    com_release(enum_ptr);
    printf("\n");
    printf("%s\n", drygon_strrep("=", 60));
    printf("%s\n", str_concat("Working endpoints (loopback supported): ", itoa10(working_endpoints_n)));
    {
        int ep;
        int _dyi1 = 0;
        while (_dyi1 < working_endpoints_n) {
            ep = working_endpoints[_dyi1];
            printf("%s\n", str_concat("  - ", itoa10(ep[0])));
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("    ", itoa10(ep[1])), "Hz, "), itoa10(ep[2])), "ch"));
            _dyi1 = _dyi1 + 1;
        }
    }
    ole32.CoUninitialize();
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
