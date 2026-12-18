/* drygemm primitives â€” already in drygon monolith, no external include */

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

int ole32;
int _DigitalWASAPILoopback_open_hr;
int mmdeviceapi;
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int IID_IAudioClient;
int IID_IAudioRenderClient;
int IID_IAudioCaptureClient;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int g;
int ptr;
int vtable;
int vtable_arr;
int GetDefaultAudioEndpoint;
int device_ptr;
int dev_vtable;
int dev_vtable_arr;
int Activate;
int render_ac_ptr;
int capture_ac_ptr;
int mix_format;
int rac_vtable;
int rac_vtable_arr;
int GetMixFormat;
int Initialize;
char* cac_vtable;
int cac_vtable_arr;
int Initialize2;
int render_buf;
int capture_buf;
int GetBufferSize;
int render_svc_ptr;
int GetService;
int capture_svc_ptr;
int GetService2;
int Start;
int Start2;
int _DigitalWASAPILoopback_write_n_frames;
int _DigitalWASAPILoopback_write_buffer_ptr;
int _DigitalWASAPILoopback_write_num_frames_available;
int _DigitalWASAPILoopback_write_GetBuffer;
int _DigitalWASAPILoopback_write_hr;
int _DigitalWASAPILoopback_write_ReleaseBuffer;
int _DigitalWASAPILoopback_read__buffer_ptr;
int _DigitalWASAPILoopback_read__num_frames_available;
int flags;
int dev_pos;
int qpc_pos;
int _DigitalWASAPILoopback_read__GetBuffer;
int _DigitalWASAPILoopback_read__hr;
int frames_to_read;
int audio;
int _DigitalWASAPILoopback_read__ReleaseBuffer;
int bridge;
int sample_rate;
int _prove_dsp_digital_direct_n_frames;
int t;
int test_signal;
int written;
int captured;
int success;
char* msg;

int iterable_n;
int* iterable;

double duration;
double diff;
double energy_in;
double energy_out;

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
int test_signal_k[DRYGON_SLOT_CAP];
double test_signal_v[DRYGON_SLOT_CAP];
int test_signal_n;
int test_signal_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
int _dylit1[2];

static int DigitalWASAPILoopback_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct DigitalWASAPILoopback {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int sample_rate;
    int channels;
    int bits_per_sample;
    int initialized;
    int _impl;
    int _device_ptr;
    int _render_ac_ptr;
    int _capture_ac_ptr;
    int _block_align;
    int _bits_per_sample;
    int _mix_format;
    int _render_buffer_frames;
    int _capture_buffer_frames;
    int _render_svc_ptr;
    int _capture_svc_ptr;
    char* _rs_vtable;
    int _rs_vtable_arr[64];
    int _rs_vtable_arr_n;
    char* _cs_vtable;
    int _cs_vtable_arr[64];
    int _cs_vtable_arr_n;
} DigitalWASAPILoopback;
static DigitalWASAPILoopback _gcs0;
static DigitalWASAPILoopback _gct0;
static DigitalWASAPILoopback* _gt10(DigitalWASAPILoopback v) { _gcs0 = v; return &_gcs0; }
static DigitalWASAPILoopback* _gt20(DigitalWASAPILoopback v) { _gct0 = v; return &_gct0; }
static void DigitalWASAPILoopback___init__(DigitalWASAPILoopback* self, int sample_rate, int channels, int bits_per_sample) {
    self->sample_rate = sample_rate;
    self->channels = channels;
    self->bits_per_sample = bits_per_sample;
    self->initialized = 0;
    self->_impl = NULL;
}
static void DigitalWASAPILoopback_open(DigitalWASAPILoopback* self) {
    "Open the WASAPI loopback.";
    pyx_clear();
{
        py_raise_str("ImportError", "No module named 'ctypes'");
        if (pyx_pendq()) goto _pyxL0;
        ole32 = ctypes.windll.ole32;
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = ole32.CoInitializeEx(NULL, 0x2);
        if (pyx_pendq()) goto _pyxL0;
        mmdeviceapi = ctypes.windll.mmdeviceapi;
        if (pyx_pendq()) goto _pyxL0;
        CLSID_MMDeviceEnumerator = ((long long)(ctypes.c_ubyte) * (long long)(16)).from_buffer_copy("¼ÞAMnIMpŽô¶‹W");
        if (pyx_pendq()) goto _pyxL0;
        IID_IMMDeviceEnumerator = ((long long)(ctypes.c_ubyte) * (long long)(16)).from_buffer_copy("©e¼»pI¾!L‡îYÓ");
        if (pyx_pendq()) goto _pyxL0;
        IID_IMMDevice = ((long long)(ctypes.c_ubyte) * (long long)(16)).from_buffer_copy("ÖlmŒD±ö‹ÕMFí");
        if (pyx_pendq()) goto _pyxL0;
        IID_IAudioClient = ((long long)(ctypes.c_ubyte) * (long long)(16)).from_buffer_copy("LOM¬M•MÁÉÊWA/");
        if (pyx_pendq()) goto _pyxL0;
        IID_IAudioRenderClient = ((long long)(ctypes.c_ubyte) * (long long)(16)).from_buffer_copy("ží}œèHƒœkÁI‡.");
        if (pyx_pendq()) goto _pyxL0;
        IID_IAudioCaptureClient = ((long long)(ctypes.c_ubyte) * (long long)(16)).from_buffer_copy("‡,]‚O¦Oœ£\\öâeHF");
        if (pyx_pendq()) goto _pyxL0;
        CLSCTX_ALL = 23;
        if (pyx_pendq()) goto _pyxL0;
        AUDCLNT_SHAREMODE_SHARED = 0;
        if (pyx_pendq()) goto _pyxL0;
        AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
        if (pyx_pendq()) goto _pyxL0;
                static int GUID_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int GUID__fields_ = 0;
typedef struct GUID {
            char* __dk[64];
            char* __dv[64];
            int __dn;
            int _fields_;
        } GUID;
        if (pyx_pendq()) goto _pyxL0;
                int guid_from_bytes(int b) {
            GUID g;
            g.__dn = 0;
            g.__dn = 0;
            g._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
            g.Data1 = int.from_bytes(bytes(drygon_substr(b, 0, 4)), "little");
            g.Data2 = int.from_bytes(bytes(drygon_substr(b, 4, 6)), "little");
            g.Data3 = int.from_bytes(bytes(drygon_substr(b, 6, 8)), "little");
            g.Data4 = ((long long)(ctypes.c_ubyte) * (long long)(8)).from_buffer_copy(bytes(drygon_substr(b, 8, 16)));
                        int _ryv = g;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = ole32.CoCreateInstance(ctypes.byref(guid_from_bytes(CLSID_MMDeviceEnumerator)), NULL, CLSCTX_ALL, ctypes.byref(guid_from_bytes(IID_IMMDeviceEnumerator)), ctypes.byref(ptr));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_DigitalWASAPILoopback_open_hr != 0)) ? ((_DigitalWASAPILoopback_open_hr != 0)) : ((!ptr.value)))) {
            printf("%s\n", str_concat("[WASAPI] CoCreateInstance failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        vtable = ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
        vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p));
        if (pyx_pendq()) goto _pyxL0;
        GetDefaultAudioEndpoint = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(vtable_arr[3]);
        if (pyx_pendq()) goto _pyxL0;
        device_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = GetDefaultAudioEndpoint(ptr.value, 0, 0, ctypes.byref(device_ptr));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_DigitalWASAPILoopback_open_hr != 0)) ? ((_DigitalWASAPILoopback_open_hr != 0)) : ((!device_ptr.value)))) {
            printf("%s\n", str_concat("[WASAPI] GetDefaultAudioEndpoint failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->_device_ptr = device_ptr;
        if (pyx_pendq()) goto _pyxL0;
        dev_vtable = ctypes.cast(device_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
        dev_vtable_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p));
        if (pyx_pendq()) goto _pyxL0;
        Activate = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(GUID_clsid), ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(dev_vtable_arr[3]);
        if (pyx_pendq()) goto _pyxL0;
        render_ac_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = Activate(device_ptr.value, ctypes.byref(guid_from_bytes(IID_IAudioClient)), CLSCTX_ALL, NULL, ctypes.byref(render_ac_ptr));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_DigitalWASAPILoopback_open_hr != 0)) ? ((_DigitalWASAPILoopback_open_hr != 0)) : ((!render_ac_ptr.value)))) {
            printf("%s\n", str_concat("[WASAPI] Activate render failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->_render_ac_ptr = render_ac_ptr;
        if (pyx_pendq()) goto _pyxL0;
        capture_ac_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = Activate(device_ptr.value, ctypes.byref(guid_from_bytes(IID_IAudioClient)), CLSCTX_ALL, NULL, ctypes.byref(capture_ac_ptr));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_DigitalWASAPILoopback_open_hr != 0)) ? ((_DigitalWASAPILoopback_open_hr != 0)) : ((!capture_ac_ptr.value)))) {
            printf("%s\n", str_concat("[WASAPI] Activate capture failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->_capture_ac_ptr = capture_ac_ptr;
        if (pyx_pendq()) goto _pyxL0;
                static int WAVEFORMATEX_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int WAVEFORMATEX__fields_ = 0;
typedef struct WAVEFORMATEX {
            char* __dk[64];
            char* __dv[64];
            int __dn;
            int _fields_;
        } WAVEFORMATEX;
        if (pyx_pendq()) goto _pyxL0;
        WAVEFORMATEX mix_format;
        mix_format.__dn = 0;
        mix_format.__dn = 0;
        mix_format._fields_ = ((int[]){((char*[]){"wFormatTag", ctypes.c_ushort}), ((char*[]){"nChannels", ctypes.c_ushort}), ((char*[]){"nSamplesPerSec", ctypes.c_uint32}), ((char*[]){"nAvgBytesPerSec", ctypes.c_uint32}), ((char*[]){"nBlockAlign", ctypes.c_ushort}), ((char*[]){"wBitsPerSample", ctypes.c_ushort}), ((char*[]){"cbSize", ctypes.c_ushort})});
        if (pyx_pendq()) goto _pyxL0;
        rac_vtable = ctypes.cast(render_ac_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
        rac_vtable_arr = ctypes.cast(rac_vtable, ctypes.POINTER(ctypes.c_void_p));
        if (pyx_pendq()) goto _pyxL0;
        GetMixFormat = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(WAVEFORMATEX_clsid))(rac_vtable_arr[8]);
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = GetMixFormat(render_ac_ptr.value, ctypes.byref(mix_format));
        if (pyx_pendq()) goto _pyxL0;
        if ((_DigitalWASAPILoopback_open_hr != 0)) {
            printf("%s\n", str_concat("[WASAPI] GetMixFormat failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->sample_rate = mix_format.nSamplesPerSec;
        if (pyx_pendq()) goto _pyxL0;
        self->channels = mix_format.nChannels;
        if (pyx_pendq()) goto _pyxL0;
        self->_block_align = mix_format.nBlockAlign;
        if (pyx_pendq()) goto _pyxL0;
        self->_bits_per_sample = mix_format.wBitsPerSample;
        if (pyx_pendq()) goto _pyxL0;
        self->_mix_format = mix_format;
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[WASAPI] Mix format: ", itoa10(self->sample_rate)), "Hz, "), itoa10(self->channels)), "ch, "), itoa10(self->_bits_per_sample)), "bit"));
        if (pyx_pendq()) goto _pyxL0;
        Initialize = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX_clsid), ctypes.c_void_p)(rac_vtable_arr[3]);
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = Initialize(render_ac_ptr.value, AUDCLNT_SHAREMODE_SHARED, 0, 0, ctypes.byref(mix_format), NULL);
        if (pyx_pendq()) goto _pyxL0;
        if ((_DigitalWASAPILoopback_open_hr != 0)) {
            printf("%s\n", str_concat("[WASAPI] Init render failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        cac_vtable = ctypes.cast(capture_ac_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
        cac_vtable_arr = ctypes.cast(cac_vtable, ctypes.POINTER(ctypes.c_void_p));
        if (pyx_pendq()) goto _pyxL0;
        Initialize2 = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX_clsid), ctypes.c_void_p)(cac_vtable_arr[3]);
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = Initialize2(capture_ac_ptr.value, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 0, ctypes.byref(mix_format), NULL);
        if (pyx_pendq()) goto _pyxL0;
        if ((_DigitalWASAPILoopback_open_hr != 0)) {
            printf("%s\n", str_concat("[WASAPI] Init capture (loopback) failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        render_buf = ctypes.c_uint32();
        if (pyx_pendq()) goto _pyxL0;
        capture_buf = ctypes.c_uint32();
        if (pyx_pendq()) goto _pyxL0;
        GetBufferSize = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(rac_vtable_arr[4]);
        if (pyx_pendq()) goto _pyxL0;
        GetBufferSize(render_ac_ptr.value, ctypes.byref(render_buf));
        if (pyx_pendq()) goto _pyxL0;
        GetBufferSize(capture_ac_ptr.value, ctypes.byref(capture_buf));
        if (pyx_pendq()) goto _pyxL0;
        self->_render_buffer_frames = render_buf.value;
        if (pyx_pendq()) goto _pyxL0;
        self->_capture_buffer_frames = capture_buf.value;
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat(str_concat("[WASAPI] Render buffer: ", itoa10(render_buf.value)), " frames"));
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat(str_concat("[WASAPI] Capture buffer: ", itoa10(capture_buf.value)), " frames"));
        if (pyx_pendq()) goto _pyxL0;
        render_svc_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        GetService = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(GUID_clsid), ctypes.POINTER(ctypes.c_void_p))(rac_vtable_arr[10]);
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = GetService(render_ac_ptr.value, ctypes.byref(guid_from_bytes(IID_IAudioRenderClient)), ctypes.byref(render_svc_ptr));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_DigitalWASAPILoopback_open_hr != 0)) ? ((_DigitalWASAPILoopback_open_hr != 0)) : ((!render_svc_ptr.value)))) {
            printf("%s\n", str_concat("[WASAPI] GetService render failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->_render_svc_ptr = render_svc_ptr;
        if (pyx_pendq()) goto _pyxL0;
        capture_svc_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL0;
        GetService2 = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(GUID_clsid), ctypes.POINTER(ctypes.c_void_p))(cac_vtable_arr[10]);
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = GetService2(capture_ac_ptr.value, ctypes.byref(guid_from_bytes(IID_IAudioCaptureClient)), ctypes.byref(capture_svc_ptr));
        if (pyx_pendq()) goto _pyxL0;
        if ((((_DigitalWASAPILoopback_open_hr != 0)) ? ((_DigitalWASAPILoopback_open_hr != 0)) : ((!capture_svc_ptr.value)))) {
            printf("%s\n", str_concat("[WASAPI] GetService capture failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->_capture_svc_ptr = capture_svc_ptr;
        if (pyx_pendq()) goto _pyxL0;
        self->_rs_vtable = ctypes.cast(render_svc_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
                self->_rs_vtable_arr_n = 0;
        if (pyx_pendq()) goto _pyxL0;
        self->_cs_vtable = ctypes.cast(capture_svc_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
        if (pyx_pendq()) goto _pyxL0;
                self->_cs_vtable_arr_n = 0;
        if (pyx_pendq()) goto _pyxL0;
        Start = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(rac_vtable_arr[9]);
        if (pyx_pendq()) goto _pyxL0;
        Start2 = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(cac_vtable_arr[9]);
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = Start(render_ac_ptr.value);
        if (pyx_pendq()) goto _pyxL0;
        if ((_DigitalWASAPILoopback_open_hr != 0)) {
            printf("%s\n", str_concat("[WASAPI] Start render failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        _DigitalWASAPILoopback_open_hr = Start2(capture_ac_ptr.value);
        if (pyx_pendq()) goto _pyxL0;
        if ((_DigitalWASAPILoopback_open_hr != 0)) {
            printf("%s\n", str_concat("[WASAPI] Start capture failed: 0x", itoa10((hr & 0xFFFFFFFF))));
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        self->initialized = 1;
        if (pyx_pendq()) goto _pyxL0;
                int _ryv = 1;
        if (pyx_pendq()) goto _pyxL0;
                return _ryv;
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("[WASAPI] Exception: ", e));
                return 0;
    }
}
}
static void DigitalWASAPILoopback_write_audio(DigitalWASAPILoopback* self, int audio_data) {
    "Write audio frames to the DAC.";
    if ((!self->initialized)) {
        return 0;
    }
    py_raise_str("ImportError", "No module named 'ctypes'");
    _DigitalWASAPILoopback_write_n_frames = drygon_bytes_len(audio_data);
    pyx_clear();
{
        _DigitalWASAPILoopback_write_buffer_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL1;
        _DigitalWASAPILoopback_write_num_frames_available = ctypes.c_uint32();
        if (pyx_pendq()) goto _pyxL1;
        _DigitalWASAPILoopback_write_GetBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(self->_rs_vtable_arr[3]);
        if (pyx_pendq()) goto _pyxL1;
        _DigitalWASAPILoopback_write_hr = GetBuffer(self->_render_svc_ptr.value, _DigitalWASAPILoopback_write_n_frames, ctypes.byref(_DigitalWASAPILoopback_write_buffer_ptr));
        if (pyx_pendq()) goto _pyxL1;
        if ((((_DigitalWASAPILoopback_write_hr != 0)) ? ((_DigitalWASAPILoopback_write_hr != 0)) : ((!_DigitalWASAPILoopback_write_buffer_ptr.value)))) {
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL1;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL1;
        ctypes.memmove(_DigitalWASAPILoopback_write_buffer_ptr.value, audio_data.ctypes.data, (_DigitalWASAPILoopback_write_n_frames * self->_block_align));
        if (pyx_pendq()) goto _pyxL1;
        _DigitalWASAPILoopback_write_ReleaseBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32)(self->_rs_vtable_arr[4]);
        if (pyx_pendq()) goto _pyxL1;
        _DigitalWASAPILoopback_write_hr = ReleaseBuffer(self->_render_svc_ptr.value, _DigitalWASAPILoopback_write_n_frames, 0);
        if (pyx_pendq()) goto _pyxL1;
                int _ryv = (((_DigitalWASAPILoopback_write_hr == 0)) ? (_DigitalWASAPILoopback_write_n_frames) : (0));
        if (pyx_pendq()) goto _pyxL1;
                return _ryv;
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq()) {
pyx_clear();
{
                return 0;
    }
}
}
static void DigitalWASAPILoopback_read_audio(DigitalWASAPILoopback* self, int n_frames) {
    "Read DSP-processed frames from the loopback.";
    if ((!self->initialized)) {
        return NULL;
    }
    py_raise_str("ImportError", "No module named 'ctypes'");
    py_raise_str("ImportError", "No module named 'ccp'");
    pyx_clear();
{
        _DigitalWASAPILoopback_read__buffer_ptr = ctypes.c_void_p();
        if (pyx_pendq()) goto _pyxL2;
        _DigitalWASAPILoopback_read__num_frames_available = ctypes.c_uint32();
        if (pyx_pendq()) goto _pyxL2;
        flags = ctypes.c_uint32();
        if (pyx_pendq()) goto _pyxL2;
        dev_pos = ctypes.c_uint64();
        if (pyx_pendq()) goto _pyxL2;
        qpc_pos = ctypes.c_uint64();
        if (pyx_pendq()) goto _pyxL2;
        _DigitalWASAPILoopback_read__GetBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64))(self->_cs_vtable_arr[3]);
        if (pyx_pendq()) goto _pyxL2;
        _DigitalWASAPILoopback_read__hr = GetBuffer(self->_capture_svc_ptr.value, ctypes.byref(_DigitalWASAPILoopback_read__buffer_ptr), ctypes.byref(_DigitalWASAPILoopback_read__num_frames_available), ctypes.byref(flags), ctypes.byref(dev_pos), ctypes.byref(qpc_pos));
        if (pyx_pendq()) goto _pyxL2;
        if ((((((_DigitalWASAPILoopback_read__hr != 0)) ? ((_DigitalWASAPILoopback_read__hr != 0)) : ((!_DigitalWASAPILoopback_read__buffer_ptr.value)))) ? ((((_DigitalWASAPILoopback_read__hr != 0)) ? ((_DigitalWASAPILoopback_read__hr != 0)) : ((!_DigitalWASAPILoopback_read__buffer_ptr.value)))) : ((_DigitalWASAPILoopback_read__num_frames_available.value == 0)))) {
                        int _ryv = NULL;
            if (pyx_pendq()) goto _pyxL2;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL2;
        frames_to_read = ((n_frames < _DigitalWASAPILoopback_read__num_frames_available.value) ? n_frames : _DigitalWASAPILoopback_read__num_frames_available.value);
        if (pyx_pendq()) goto _pyxL2;
        _dylit0[0] = frames_to_read;
        _dylit0[1] = self->channels;
        audio = cygemm.snumblits.zeros(((int[]){frames_to_read, self->channels}));
        if (pyx_pendq()) goto _pyxL2;
        ctypes.memmove(audio.ctypes.data, _DigitalWASAPILoopback_read__buffer_ptr.value, (frames_to_read * self->_block_align));
        if (pyx_pendq()) goto _pyxL2;
        _DigitalWASAPILoopback_read__ReleaseBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32)(self->_cs_vtable_arr[4]);
        if (pyx_pendq()) goto _pyxL2;
        ReleaseBuffer(self->_capture_svc_ptr.value, frames_to_read);
        if (pyx_pendq()) goto _pyxL2;
                int _ryv = audio;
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
static void DigitalWASAPILoopback_close(DigitalWASAPILoopback* self) {
    self->initialized = 0;
}
int* prove_dsp_digital_direct(void) {
    " Prove DSP processes audio digitally via WASAPI loopback.";
    py_raise_str("ImportError", "No module named 'ccp'");
    /* import */
    printf("%s\n", drygon_strrep("=", 60));
    printf("WASAPI DIGITAL LOOPBACK DSP PROOF\n");
    printf("%s\n", drygon_strrep("=", 60));
    printf("\n");
    printf("Sends audio OUT through DAC, captures back IN digitally.\n");
    printf("DSP physically processes audio. No speakers, no mic.\n");
    printf("\n");
    DigitalWASAPILoopback bridge;
    bridge._rs_vtable_arr_n = 0;
    bridge._cs_vtable_arr_n = 0;
    bridge.__dn = 0;
    DigitalWASAPILoopback___init__(&bridge, 48000, 2, 32);
    if ((!DigitalWASAPILoopback_open(&bridge))) {
        printf("[FAIL] WASAPI loopback could not be opened\n");
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = "WASAPI unavailable";
        return drygon_rl;
    }
    sample_rate = bridge.sample_rate;
    duration = 0.3;
    _prove_dsp_digital_direct_n_frames = (int)((sample_rate * duration));
    t = cygemm.snumblits.linspace(0, duration, _prove_dsp_digital_direct_n_frames);
    _dylit1[0] = _prove_dsp_digital_direct_n_frames;
    _dylit1[1] = bridge.channels;
    test_signal = cygemm.snumblits.zeros(((int[]){_prove_dsp_digital_direct_n_frames, bridge.channels}));
    test_signal[] = (0.5 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(440)) * t)).astype(cygemm.snumblits.float32));
    if ((bridge.channels > 1)) {
        test_signal[] = (0.5 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(880)) * t)).astype(cygemm.snumblits.float32));
    }
    printf("%s\n", str_concat(str_concat("[WASAPI] Sending ", itoa10(_prove_dsp_digital_direct_n_frames)), " frames through DSP"));
    written = DigitalWASAPILoopback_write_audio(&bridge, test_signal);
    printf("%s\n", str_concat(str_concat("[WASAPI] Wrote ", itoa10(written)), " frames to DAC"));
    (drygon_time_sleep((duration + 0.1)), 0);
    captured = DigitalWASAPILoopback_read_audio(&bridge, _prove_dsp_digital_direct_n_frames);
    if ((captured == 0)) {
        printf("[WASAPI] No data captured\n");
        DigitalWASAPILoopback_close(&bridge);
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = "Capture failed";
        return drygon_rl;
    }
    printf("%s\n", str_concat(str_concat("[WASAPI] Captured ", itoa10(drygon_bytes_len(captured))), " frames from DSP loopback"));
    diff = (double)(cygemm.snumblits.max(cygemm.snumblits.abs((test_signal - captured))));
    energy_in = (double)(cygemm.snumblits.sum(drygon_pow(test_signal, 2)));
    energy_out = (double)(cygemm.snumblits.sum(drygon_pow(captured, 2)));
    printf("%s\n", str_concat("[WASAPI] Max diff:     ", drygon_ftoa_prec(drygon_dbits(diff), 6)));
    printf("%s\n", str_concat("[WASAPI] Energy in:   ", drygon_ftoa_prec(drygon_dbits(energy_in), 2)));
    printf("%s\n", str_concat("[WASAPI] Energy out:  ", drygon_ftoa_prec(drygon_dbits(energy_out), 2)));
    printf("\n");
    success = (energy_out > 0.001);
    msg = ((success) ? ("DSP PROCESSED") : ("DSP did not return signal"));
    if (success) {
        printf("%s\n", "[WASAPI] SUCCESS: Real DSP is in the audio chain");
        printf("%s\n", "          Audio went: Python -> DAC -> DSP -> ADC -> Python");
    }
    else {
        printf("%s\n", "[WASAPI] FAIL: No signal returned from DSP loopback");
    }
    DigitalWASAPILoopback_close(&bridge);
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = success;
    drygon_rl[1] = msg;
    return drygon_rl;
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
    if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
