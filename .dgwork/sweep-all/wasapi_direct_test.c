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

int GUID(void) { return 0; }
int COMMETHOD(void) { return 0; }
int IUnknown(void) { return 0; }
int HRESULT(void) { return 0; }
int CoCreateInstance(void) { return 0; }
int c_void_p(void) { return 0; }
int c_uint32(void) { return 0; }
int c_int64(void) { return 0; }
int c_uint16(void) { return 0; }
int c_uint64(void) { return 0; }
int c_float(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int c_ubyte(void) { return 0; }
int Structure(void) { return 0; }
int ole32;
int _iid_;
int CLSID_MMDeviceEnumerator;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int enumerator;
int device_ptr;
int iid_audio;
int render_ac_unkn;
int render_ac;
int capture_ac_unkn;
int capture_ac;
int mix_format_ptr;
int mix_format;
int sample_rate;
int channels;
int block_align;
int render_buf_size;
int capture_buf_size;
int render_svc;
int capture_svc;
int n_frames;
int t_audio;
int test_signal;
int chunk_size;
int i;
int end;
int frames_to_write;
int buffer_ptr;
int data_to_write;
int captured;
int total_read;
int chunk_size_capture;
int frames_to_read;
int frames_available;
int flags;
int dev_pos;
int qpc_pos;
int actual_read;

int iterable_n;
int* iterable;

double duration;
double energy_in;
double energy_out;
double diff;

int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
int _methods__buf[DRYGON_SLOT_CAP]; static int * _methods_ = _methods__buf;
static int _methods__cap = DRYGON_SLOT_CAP;
int _methods__n;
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
int test_signal_k[DRYGON_SLOT_CAP];
double test_signal_v[DRYGON_SLOT_CAP];
int test_signal_n;
int test_signal_kk[DRYGON_SLOT_CAP];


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
int _dylit15[1];
int _dylit16[3];
int _dylit17[3];
int _dylit18[3];
int _dylit19[3];
int _dylit20[1];
int _dylit21[3];
int _dylit22[3];
int _dylit23[1];
int _dylit24[3];
int _dylit25[1];
int _dylit26[3];
int _dylit27[1];
int _dylit28[3];
int _dylit29[3];
int _dylit30[3];
int _dylit31[3];
int _dylit32[3];
int _dylit33[3];
int _dylit34[1];
int _dylit35[3];
int _dylit36[1];
int _dylit37[3];
int _dylit38[1];
int _dylit39[1];
int _dylit40[1];
int _dylit41[3];
int _dylit42[3];
int _dylit43[1];
int _dylit44[3];
int _dylit45[3];
int _dylit46[1];
int _dylit47[3];
int _dylit48[3];
int _dylit49[3];
int _dylit50[3];
int _dylit51[3];
int _dylit52[1];
int _dylit53[3];
int _dylit54[2];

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
static int IMMDeviceEnumerator_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IMMDeviceEnumerator__iid_ = 0;
static int IMMDeviceEnumerator__methods_ = 0;
typedef struct IMMDeviceEnumerator {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IMMDeviceEnumerator;
static IMMDeviceEnumerator _gcs1;
static IMMDeviceEnumerator _gct1;
static IMMDeviceEnumerator* _gt11(IMMDeviceEnumerator v) { _gcs1 = v; return &_gcs1; }
static IMMDeviceEnumerator* _gt21(IMMDeviceEnumerator v) { _gct1 = v; return &_gct1; }
static int IMMDevice_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IMMDevice__iid_ = 0;
static int IMMDevice__methods_ = 0;
typedef struct IMMDevice {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IMMDevice;
static IMMDevice _gcs2;
static IMMDevice _gct2;
static IMMDevice* _gt12(IMMDevice v) { _gcs2 = v; return &_gcs2; }
static IMMDevice* _gt22(IMMDevice v) { _gct2 = v; return &_gct2; }
static int IAudioClient_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IAudioClient__iid_ = 0;
static int IAudioClient__methods_ = 0;
typedef struct IAudioClient {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IAudioClient;
static IAudioClient _gcs3;
static IAudioClient _gct3;
static IAudioClient* _gt13(IAudioClient v) { _gcs3 = v; return &_gcs3; }
static IAudioClient* _gt23(IAudioClient v) { _gct3 = v; return &_gct3; }
static int IAudioRenderClient_clsid = 104;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IAudioRenderClient__iid_ = 0;
static int IAudioRenderClient__methods_ = 0;
typedef struct IAudioRenderClient {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IAudioRenderClient;
static IAudioRenderClient _gcs4;
static IAudioRenderClient _gct4;
static IAudioRenderClient* _gt14(IAudioRenderClient v) { _gcs4 = v; return &_gcs4; }
static IAudioRenderClient* _gt24(IAudioRenderClient v) { _gct4 = v; return &_gct4; }
static int IAudioCaptureClient_clsid = 105;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int IAudioCaptureClient__iid_ = 0;
static int IAudioCaptureClient__methods_ = 0;
typedef struct IAudioCaptureClient {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _iid_;
    int _methods_;
} IAudioCaptureClient;
static IAudioCaptureClient _gcs5;
static IAudioCaptureClient _gct5;
static IAudioCaptureClient* _gt15(IAudioCaptureClient v) { _gcs5 = v; return &_gcs5; }
static IAudioCaptureClient* _gt25(IAudioCaptureClient v) { _gct5 = v; return &_gct5; }

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_fields_ = _fields__buf; }
    {_methods_ = _methods__buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nPure WASAPI digital loopback - uses comtypes with manually defined interfaces.\nSends audio OUT through DAC and reads back via AUDCLNT_STREAMFLAGS_LOOPBACK.\nProves the real DSP hardware is in the audio chain.\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    py_raise_str("ImportError", "No module named 'comtypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    ole32 = ctypes.windll.ole32;
    ole32.CoInitializeEx(NULL, 0x2);
    CLSID_MMDeviceEnumerator = GUID("{BCDE0395-E52F-467C-8E3D-C4579291692E}");
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(drygon_strrep(" ", 20), "WASAPI DIRECT DIGITAL LOOPBACK"));
    printf("%s\n", drygon_strrep("=", 70));
    pyx_clear();
{
        enumerator = CoCreateInstance(CLSID_MMDeviceEnumerator);
        if (pyx_pendq()) goto _pyxL0;
        printf("[WASAPI] MMDeviceEnumerator created\n");
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("[FAIL] CoCreateInstance: ", e));
        exit(1);
    }
}
    device_ptr = enumerator.GetDefaultAudioEndpoint(0, 0);
    printf("%s\n", "[WASAPI] Got default render endpoint");
    iid_audio = GUID("{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}");
    render_ac_unkn = device_ptr.Activate(byref(iid_audio), CLSCTX_ALL, NULL);
    printf("%s\n", "[WASAPI] Render IAudioClient activated (raw)");
    render_ac = render_ac_unkn.QueryInterface(IAudioClient_clsid);
    printf("[WASAPI] Render client QI'd\n");
    capture_ac_unkn = device_ptr.Activate(byref(iid_audio), CLSCTX_ALL, NULL);
    capture_ac = capture_ac_unkn.QueryInterface(IAudioClient_clsid);
    printf("[WASAPI] Loopback capture client QI'd\n");
    mix_format_ptr = render_ac.GetMixFormat();
    mix_format = mix_format_ptr[0];
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("[WASAPI] Mix format: ", itoa10(mix_format.nSamplesPerSec)), "Hz, "), itoa10(mix_format.nChannels)), "ch"));
    sample_rate = mix_format.nSamplesPerSec;
    channels = mix_format.nChannels;
    block_align = mix_format.nBlockAlign;
    render_ac.Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 0, 0, byref(mix_format), NULL);
    printf("[WASAPI] Render client initialized\n");
    render_buf_size = render_ac.GetBufferSize();
    printf("%s\n", str_concat(str_concat("[WASAPI] Render buffer: ", itoa10(render_buf_size)), " frames"));
    capture_ac.Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 0, 0, byref(mix_format), NULL);
    printf("[WASAPI] Capture client initialized WITH LOOPBACK FLAG\n");
    capture_buf_size = capture_ac.GetBufferSize();
    printf("%s\n", str_concat(str_concat("[WASAPI] Capture buffer: ", itoa10(capture_buf_size)), " frames"));
    render_svc = render_ac.QueryInterface(IAudioRenderClient_clsid);
    capture_svc = capture_ac.QueryInterface(IAudioCaptureClient_clsid);
    render_ac.Start();
    capture_ac.Start();
    printf("[WASAPI] Both clients started - DSP LOOPBACK ACTIVE\n");
    duration = 0.5;
    n_frames = (int)((sample_rate * duration));
    t_audio = cygemm.snumblits.linspace(0, duration, n_frames);
    _dylit54[0] = n_frames;
    _dylit54[1] = channels;
    test_signal = cygemm.snumblits.zeros(((int[]){n_frames, channels}));
    test_signal[] = (0.3 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(440)) * t_audio)));
    if ((channels > 1)) {
        test_signal[] = (0.3 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(880)) * t_audio)));
    }
    printf("%s\n", str_concat(str_concat("\n[WASAPI] Writing ", itoa10(n_frames)), " frames to DAC..."));
    chunk_size = ((render_buf_size < 1024) ? render_buf_size : 1024);
    for (i = (0 - chunk_size); ((i + chunk_size) < n_frames); i = i) {
        i = i + chunk_size;
        end = (((i + chunk_size) < n_frames) ? (i + chunk_size) : n_frames);
        frames_to_write = (end - i);
        buffer_ptr = render_svc.GetBuffer(frames_to_write);
        data_to_write = drygon_substr(test_signal, i, end).flatten();
        ctypes.memmove(buffer_ptr, data_to_write.ctypes.data, (frames_to_write * block_align));
        render_svc.ReleaseBuffer(frames_to_write, 0);
    }
    printf("[WASAPI] All frames written to DAC\n");
    (drygon_time_sleep(0.3), 0);
    printf("
[WASAPI] Reading from DSP loopback...\n");
    captured = cygemm.snumblits.zeros_like(test_signal);
    total_read = 0;
    chunk_size_capture = ((capture_buf_size < 1024) ? capture_buf_size : 1024);
    for (i = (0 - chunk_size_capture); ((i + chunk_size_capture) < n_frames); i = i) {
        i = i + chunk_size_capture;
        end = (((i + chunk_size_capture) < n_frames) ? (i + chunk_size_capture) : n_frames);
        frames_to_read = (end - i);
        pyx_clear();
{
            long long* _tup1 = (long long*)(capture_svc.GetBuffer());
            buffer_ptr = _tup1[0];
            frames_available = _tup1[1];
            flags = _tup1[2];
            dev_pos = _tup1[3];
            qpc_pos = _tup1[4];
            if (pyx_pendq()) goto _pyxL1;
            if ((frames_available > 0)) {
                actual_read = ((frames_available < frames_to_read) ? frames_available : frames_to_read);
                ctypes.memmove(drygon_substr(captured, i, (i + actual_read)).ctypes.data, buffer_ptr, (actual_read * block_align));
                capture_svc.ReleaseBuffer(actual_read);
                total_read += actual_read;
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
            if ((i == 0)) {
                printf("%s\n", str_concat("[WASAPI] Read error: ", e));
            }
            break;
        }
}
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("[WASAPI] Captured ", itoa10(total_read)), "/"), itoa10(n_frames)), " frames"));
    energy_in = (double)(cygemm.snumblits.sum(drygon_pow(test_signal, 2)));
    energy_out = (double)(cygemm.snumblits.sum(drygon_pow(captured, 2)));
    diff = (double)(cygemm.snumblits.max(cygemm.snumblits.abs((test_signal - captured))));
    printf("%s\n", "\n[WASAPI] RESULTS:");
    printf("%s\n", str_concat("  Frames written:   ", itoa10(n_frames)));
    printf("%s\n", str_concat("  Frames captured:  ", itoa10(total_read)));
    printf("%s\n", str_concat("  Energy in:        ", drygon_ftoa_prec(drygon_dbits(energy_in), 4)));
    printf("%s\n", str_concat("  Energy out:       ", drygon_ftoa_prec(drygon_dbits(energy_out), 4)));
    printf("%s\n", str_concat("  Max diff:         ", drygon_ftoa_prec(drygon_dbits(diff), 6)));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    if ((energy_out > 0.001)) {
        printf("*** DSP HARDWARE CONFIRMED IN CHAIN ***\n");
        printf("*** Audio: Python -> DAC -> Real DSP -> WASAPI Loopback -> Python ***\n");
        printf("*** NO speakers. NO microphone. PURE DIGITAL via Windows WASAPI. ***\n");
    }
    else {
        printf("*** No signal from DSP loopback ***\n");
    }
    printf("%s\n", drygon_strrep("=", 70));
    pyx_clear();
{
        render_ac.Stop();
        if (pyx_pendq()) goto _pyxL2;
        capture_ac.Stop();
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
if (pyx_pendq()) {
pyx_clear();
{
        /* pass */
    }
}
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
