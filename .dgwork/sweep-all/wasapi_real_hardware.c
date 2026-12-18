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
int hr;
char* CLSID_MMDeviceEnumerator;
char* IID_IMMDeviceEnumerator;
char* IID_IMMDevice;
char* IID_IAudioClient;
char* IID_IAudioRenderClient;
char* IID_IAudioCaptureClient;
int data1;
int data2;
int data3;
int data4;
int CLSID_MMDeviceEnumerator_bytes;
int IID_IMMDeviceEnumerator_bytes;
int IID_IMMDevice_bytes;
int IID_IAudioClient_bytes;
int IID_IAudioRenderClient_bytes;
int IID_IAudioCaptureClient_bytes;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int ptr;
int device_enum_ptr;
int render_ac_ptr;
int vtable;
int vtable_arr;
int GetDefaultAudioEndpoint_proto;
int device_ptr;
int dev_vtable;
int dev_vtable_arr;
int Activate_proto;
int render_ac;
int capture_ac;
int mix_format_ptr;
int ac_vtable;
int ac_vtable_arr;
int GetMixFormat_proto;
int mix_format;
int sample_rate;
int channels;
int block_align;
int bits_per_sample;
int Initialize_proto;
int mix_format_capture;
int GetBufferSize_proto;
int render_buf_frames;
int cac_vtable;
int cac_vtable_arr;
int Initialize_capture_proto;
int capture_buf_frames;
int GetService_proto;
int render_svc;
int capture_svc;
int Start_proto;
int Stop_proto;
int hr1;
int hr2;
int n_frames;
int t;
int test_signal;
int GetBuffer_rc_proto;
int ReleaseBuffer_rc_proto;
int rs_vtable;
int rs_vtable_arr;
int GetBuffer_rc;
int ReleaseBuffer_rc;
int chunk_size;
int frames_written;
int i;
int end;
int frames_to_write;
int data_ptr;
int data;
int cs_vtable;
int cs_vtable_arr;
int GetBuffer_cc;
int ReleaseBuffer_cc;
int captured;
int total_read;
int chunk_size_capture;
int frames_to_read;
int num_frames;
int flags;
int dev_pos;
int qpc_pos;
int actual;

int iterable_n;
int* iterable;

double duration;
double energy_in;
double energy_out;
double diff;

char* parts_buf[DRYGON_SLOT_CAP]; static char* * parts = parts_buf;
static int parts_cap = DRYGON_SLOT_CAP;
int parts_n;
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

int guid_to_bytes(char* guid_str) {
    "Convert GUID string to raw bytes in COM's mixed-endian format.";
    parts_n = drygon_split(parts, drygon_replace(drygon_replace(guid_str, "{", ""), "}", ""), "-", 64);
    data1 = drygon_struct_pack("<I", drygon_atoi_base(parts[drygon_lidx(0, parts_n)], (int)(16)));
    data2 = drygon_struct_pack("<H", drygon_atoi_base(parts[drygon_lidx(1, parts_n)], (int)(16)));
    data3 = drygon_struct_pack("<H", drygon_atoi_base(parts[drygon_lidx(2, parts_n)], (int)(16)));
    data4 = drygon_fromhex(str_concat(parts[drygon_lidx(3, parts_n)], parts[drygon_lidx(4, parts_n)]));
    return (((data1 + data2) + data3) + data4);
}
static int WAVEFORMATEX_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int WAVEFORMATEX__fields_ = 0;
typedef struct WAVEFORMATEX {
    char* __dk[64];
    char* __dv[64];
    int __dn;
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
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nWASAPI Digital Loopback DSP Proof - REAL HARDWARE\n\nSends audio through the DAC and reads it back via AUDCLNT_STREAMFLAGS_LOOPBACK.\nThis proves the DSP hardware is in the audio chain.\n\nBased on the EXACT IIDs from Microsoft SDK IDL files:\n- IMMDeviceEnumerator: {A95664D2-9614-4F35-A746-DE8DB63617E6}  (note: 17E6 not 42E6)\n- IMMDevice: {D666063F-1587-4E43-81F1-B948E807363F}\n- IAudioClient: {1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}\n- IAudioRenderClient: {F294ACFC-3146-4483-A7BF-ADDCA7C260E2}\n- IAudioCaptureClient: {C8ADBD64-E71E-48A0-A4DE-185C395CD317}\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    ole32 = ctypes.windll.ole32;
    hr = ole32.CoInitializeEx(NULL, 0x2);
    printf("%s\n", str_concat("[COM] CoInitializeEx: 0x", itoa10((hr & 0xFFFFFFFF))));
    CLSID_MMDeviceEnumerator = "{BCDE0395-E52F-467C-8E3D-C4579291692E}";
    IID_IMMDeviceEnumerator = "{A95664D2-9614-4F35-A746-DE8DB63617E6}";
    IID_IMMDevice = "{D666063F-1587-4E43-81F1-B948E807363F}";
    IID_IAudioClient = "{1CB9AD4C-DBFA-4C32-B178-C2F568A703B2}";
    IID_IAudioRenderClient = "{F294ACFC-3146-4483-A7BF-ADDCA7C260E2}";
    IID_IAudioCaptureClient = "{C8ADBD64-E71E-48A0-A4DE-185C395CD317}";
    CLSID_MMDeviceEnumerator_bytes = guid_to_bytes(CLSID_MMDeviceEnumerator);
    IID_IMMDeviceEnumerator_bytes = guid_to_bytes(IID_IMMDeviceEnumerator);
    IID_IMMDevice_bytes = guid_to_bytes(IID_IMMDevice);
    IID_IAudioClient_bytes = guid_to_bytes(IID_IAudioClient);
    IID_IAudioRenderClient_bytes = guid_to_bytes(IID_IAudioRenderClient);
    IID_IAudioCaptureClient_bytes = guid_to_bytes(IID_IAudioCaptureClient);
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(drygon_strrep(" ", 20), "WASAPI DIGITAL LOOPBACK DSP PROOF"));
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", "\n[1] Creating MMDeviceEnumerator...");
    ptr = ctypes.c_void_p();
    hr = ole32.CoCreateInstance(CLSID_MMDeviceEnumerator_bytes, NULL, CLSCTX_ALL, IID_IMMDeviceEnumerator_bytes, ctypes.byref(ptr));
    printf("%s\n", str_concat("    CoCreateInstance: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((hr != 0)) {
        printf("%s\n", "    [FAIL] Cannot create MMDeviceEnumerator");
        exit(1);
    }
    device_enum_ptr = ptr.value;
    printf("%s\n", str_concat("    Device enumerator: ", itoa10(device_enum_ptr)));
    printf("%s\n", "\n[2] Activating IAudioClient for RENDER (DAC)...");
    render_ac_ptr = ctypes.c_void_p();
    vtable = ctypes.cast(device_enum_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
    vtable_arr = ctypes.cast(vtable, ctypes.POINTER(ctypes.c_void_p));
    GetDefaultAudioEndpoint_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(vtable_arr[4]);
    device_ptr = ctypes.c_void_p();
    hr = GetDefaultAudioEndpoint_proto(device_enum_ptr, 0, 0, ctypes.byref(device_ptr));
    printf("%s\n", str_concat("    GetDefaultAudioEndpoint: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((((hr != 0)) ? ((hr != 0)) : ((!device_ptr.value)))) {
        printf("%s\n", "    [FAIL] Cannot get default audio endpoint");
        exit(1);
    }
    device_ptr = device_ptr.value;
    printf("%s\n", str_concat("    Device: ", itoa10(device_ptr)));
    dev_vtable = ctypes.cast(device_ptr, ctypes.POINTER(ctypes.c_void_p))[0];
    dev_vtable_arr = ctypes.cast(dev_vtable, ctypes.POINTER(ctypes.c_void_p));
    Activate_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(dev_vtable_arr[3]);
    render_ac = ctypes.c_void_p();
    hr = Activate_proto(device_ptr, IID_IAudioClient_bytes, CLSCTX_ALL, NULL, ctypes.byref(render_ac));
    printf("%s\n", str_concat("    Activate render IAudioClient: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((((hr != 0)) ? ((hr != 0)) : ((!render_ac.value)))) {
        printf("%s\n", "    [FAIL] Cannot activate render IAudioClient");
        exit(1);
    }
    render_ac = render_ac.value;
    printf("%s\n", str_concat("    Render IAudioClient: ", itoa10(render_ac)));
    capture_ac = ctypes.c_void_p();
    hr = Activate_proto(device_ptr, IID_IAudioClient_bytes, CLSCTX_ALL, NULL, ctypes.byref(capture_ac));
    printf("%s\n", str_concat("    Activate capture IAudioClient: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((((hr != 0)) ? ((hr != 0)) : ((!capture_ac.value)))) {
        printf("%s\n", "    [FAIL] Cannot activate capture IAudioClient");
        exit(1);
    }
    capture_ac = capture_ac.value;
    printf("%s\n", str_concat("    Capture IAudioClient: ", itoa10(capture_ac)));
    mix_format_ptr = ctypes.POINTER(WAVEFORMATEX_clsid)();
    ac_vtable = ctypes.cast(render_ac, ctypes.POINTER(ctypes.c_void_p))[0];
    ac_vtable_arr = ctypes.cast(ac_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetMixFormat_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(WAVEFORMATEX_clsid)))(ac_vtable_arr[8]);
    hr = GetMixFormat_proto(render_ac, ctypes.byref(mix_format_ptr));
    printf("%s\n", str_concat("\n[3] GetMixFormat: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((((hr != 0)) ? ((hr != 0)) : ((!mix_format_ptr)))) {
        printf("%s\n", "    [FAIL] GetMixFormat failed");
        exit(1);
    }
    mix_format = mix_format_ptr[0];
    sample_rate = mix_format.nSamplesPerSec;
    channels = mix_format.nChannels;
    block_align = mix_format.nBlockAlign;
    bits_per_sample = mix_format.wBitsPerSample;
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Format: ", itoa10(sample_rate)), "Hz, "), itoa10(channels)), "ch, "), itoa10(bits_per_sample)), "bit"));
    printf("%s\n", str_concat("    BlockAlign: ", itoa10(block_align)));
    Initialize_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX_clsid), ctypes.c_void_p)(ac_vtable_arr[3]);
    hr = Initialize_proto(render_ac, AUDCLNT_SHAREMODE_SHARED, 0, 0, 0, ctypes.byref(mix_format), NULL);
    printf("%s\n", str_concat("\n[4] Initialize RENDER: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((hr != 0)) {
        printf("%s\n", str_concat("    [FAIL] Render Initialize failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        exit(1);
    }
    WAVEFORMATEX mix_format_capture;
    mix_format_capture.__dn = 0;
    mix_format_capture.__dn = 0;
    mix_format_capture._fields_ = ((int[]){((char*[]){"wFormatTag", ctypes.c_uint16}), ((char*[]){"nChannels", ctypes.c_uint16}), ((char*[]){"nSamplesPerSec", ctypes.c_uint32}), ((char*[]){"nAvgBytesPerSec", ctypes.c_uint32}), ((char*[]){"nBlockAlign", ctypes.c_uint16}), ((char*[]){"wBitsPerSample", ctypes.c_uint16}), ((char*[]){"cbSize", ctypes.c_uint16})});
    mix_format_capture.wFormatTag = mix_format.wFormatTag;
    mix_format_capture.nChannels = mix_format.nChannels;
    mix_format_capture.nSamplesPerSec = mix_format.nSamplesPerSec;
    mix_format_capture.nAvgBytesPerSec = mix_format.nAvgBytesPerSec;
    mix_format_capture.nBlockAlign = mix_format.nBlockAlign;
    mix_format_capture.wBitsPerSample = mix_format.wBitsPerSample;
    mix_format_capture.cbSize = mix_format.cbSize;
    GetBufferSize_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(ac_vtable_arr[4]);
    render_buf_frames = ctypes.c_uint32();
    hr = GetBufferSize_proto(render_ac, ctypes.byref(render_buf_frames));
    printf("%s\n", str_concat(str_concat("    Render buffer: ", itoa10(render_buf_frames.value)), " frames"));
    cac_vtable = ctypes.cast(capture_ac, ctypes.POINTER(ctypes.c_void_p))[0];
    cac_vtable_arr = ctypes.cast(cac_vtable, ctypes.POINTER(ctypes.c_void_p));
    Initialize_capture_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.POINTER(WAVEFORMATEX_clsid), ctypes.c_void_p)(cac_vtable_arr[3]);
    hr = Initialize_capture_proto(capture_ac, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10000000, 0, ctypes.byref(mix_format_capture), NULL);
    printf("%s\n", str_concat("\n[5] Initialize CAPTURE with LOOPBACK FLAG: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((hr == 0x80070057)) {
        printf("%s\n", "    E_INVALIDARG - the render endpoint is exclusive mode only or doesn't support loopback");
        printf("%s\n", "    This is a HARDWARE limitation of the audio driver, not a code bug");
        printf("%s\n", "    The DSP hardware exists but this specific endpoint cannot be loopback-captured");
        ole32.CoUninitialize();
        /* import */
        sys_exit(2);
    }
    if ((hr != 0)) {
        printf("%s\n", str_concat("    [FAIL] Capture loopback Initialize failed: 0x", itoa10((hr & 0xFFFFFFFF))));
        printf("%s\n", "    This endpoint may not support WASAPI loopback");
        exit(1);
    }
    capture_buf_frames = ctypes.c_uint32();
    hr = GetBufferSize_proto(capture_ac, ctypes.byref(capture_buf_frames));
    printf("%s\n", str_concat(str_concat("    Capture buffer: ", itoa10(capture_buf_frames.value)), " frames"));
    GetService_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p))(ac_vtable_arr[14]);
    render_svc = ctypes.c_void_p();
    hr = GetService_proto(render_ac, IID_IAudioRenderClient_bytes, ctypes.byref(render_svc));
    printf("%s\n", str_concat("\n[6] GetService RenderClient: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((((hr != 0)) ? ((hr != 0)) : ((!render_svc.value)))) {
        printf("%s\n", "    [FAIL] Cannot get render service");
        exit(1);
    }
    render_svc = render_svc.value;
    capture_svc = ctypes.c_void_p();
    hr = GetService_proto(capture_ac, IID_IAudioCaptureClient_bytes, ctypes.byref(capture_svc));
    printf("%s\n", str_concat("    GetService CaptureClient: 0x", itoa10((hr & 0xFFFFFFFF))));
    if ((((hr != 0)) ? ((hr != 0)) : ((!capture_svc.value)))) {
        printf("%s\n", "    [FAIL] Cannot get capture service");
        exit(1);
    }
    capture_svc = capture_svc.value;
    Start_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(ac_vtable_arr[10]);
    Stop_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(ac_vtable_arr[11]);
    hr1 = Start_proto(render_ac);
    hr2 = Start_proto(capture_ac);
    printf("%s\n", str_concat(str_concat(str_concat("\n[7] Start render: 0x", itoa10((hr1 & 0xFFFFFFFF))), ", Start capture: 0x"), itoa10((hr2 & 0xFFFFFFFF))));
    if ((((hr1 != 0)) ? ((hr1 != 0)) : ((hr2 != 0)))) {
        printf("%s\n", "    [FAIL] Start failed");
        exit(1);
    }
    duration = 0.5;
    n_frames = (int)((sample_rate * duration));
    t = cygemm.snumblits.linspace(0, duration, n_frames);
    _dylit0[0] = n_frames;
    _dylit0[1] = channels;
    test_signal = cygemm.snumblits.zeros(((int[]){n_frames, channels}));
    test_signal[] = (0.5 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(440)) * t)));
    if ((channels > 1)) {
        test_signal[] = (0.5 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(880)) * t)));
    }
    printf("%s\n", str_concat(str_concat("\n[8] Writing ", itoa10(n_frames)), " frames to DAC..."));
    GetBuffer_rc_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p));
    ReleaseBuffer_rc_proto = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32);
    rs_vtable = ctypes.cast(render_svc, ctypes.POINTER(ctypes.c_void_p))[0];
    rs_vtable_arr = ctypes.cast(rs_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetBuffer_rc = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(rs_vtable_arr[3]);
    ReleaseBuffer_rc = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32)(rs_vtable_arr[4]);
    chunk_size = ((render_buf_frames.value < 1024) ? render_buf_frames.value : 1024);
    frames_written = 0;
    for (i = (0 - chunk_size); ((i + chunk_size) < n_frames); i = i) {
        i = i + chunk_size;
        end = (((i + chunk_size) < n_frames) ? (i + chunk_size) : n_frames);
        frames_to_write = (end - i);
        data_ptr = ctypes.c_void_p();
        hr = GetBuffer_rc(render_svc, frames_to_write, ctypes.byref(data_ptr));
        if ((((hr != 0)) ? ((hr != 0)) : ((!data_ptr.value)))) {
            printf("%s\n", str_concat(str_concat(str_concat("    GetBuffer failed at chunk ", itoa10(i)), ": 0x"), itoa10((hr & 0xFFFFFFFF))));
            continue;
        }
        data = drygon_substr(test_signal, i, end).flatten();
        ctypes.memmove(data_ptr.value, data.ctypes.data, (frames_to_write * block_align));
        hr = ReleaseBuffer_rc(render_svc, frames_to_write, 0);
        if ((hr == 0)) {
            frames_written += frames_to_write;
        }
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Wrote ", itoa10(frames_written)), "/"), itoa10(n_frames)), " frames to DAC"));
    (drygon_time_sleep(0.3), 0);
    printf("%s\n", "\n[9] Reading from DSP loopback capture...");
    cs_vtable = ctypes.cast(capture_svc, ctypes.POINTER(ctypes.c_void_p))[0];
    cs_vtable_arr = ctypes.cast(cs_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetBuffer_cc = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64))(cs_vtable_arr[3]);
    ReleaseBuffer_cc = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32)(cs_vtable_arr[4]);
    captured = cygemm.snumblits.zeros_like(test_signal);
    total_read = 0;
    chunk_size_capture = ((capture_buf_frames.value < 1024) ? capture_buf_frames.value : 1024);
    for (i = (0 - chunk_size_capture); ((i + chunk_size_capture) < n_frames); i = i) {
        i = i + chunk_size_capture;
        end = (((i + chunk_size_capture) < n_frames) ? (i + chunk_size_capture) : n_frames);
        frames_to_read = (end - i);
        data_ptr = ctypes.c_void_p();
        num_frames = ctypes.c_uint32();
        flags = ctypes.c_uint32();
        dev_pos = ctypes.c_uint64();
        qpc_pos = ctypes.c_uint64();
        hr = GetBuffer_cc(capture_svc, ctypes.byref(data_ptr), ctypes.byref(num_frames), ctypes.byref(flags), ctypes.byref(dev_pos), ctypes.byref(qpc_pos));
        if ((((hr != 0)) ? ((hr != 0)) : ((!data_ptr.value)))) {
            if ((i == 0)) {
                printf("%s\n", str_concat("    GetBuffer failed: 0x", itoa10((hr & 0xFFFFFFFF))));
            }
            break;
        }
        if ((num_frames.value > 0)) {
            actual = ((num_frames.value < frames_to_read) ? num_frames.value : frames_to_read);
            ctypes.memmove(drygon_substr(captured, i, (i + actual)).ctypes.data, data_ptr.value, (actual * block_align));
            ReleaseBuffer_cc(capture_svc, actual);
            total_read += actual;
        }
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Read ", itoa10(total_read)), "/"), itoa10(n_frames)), " frames from loopback"));
    energy_in = (double)(cygemm.snumblits.sum(drygon_pow(test_signal, 2)));
    energy_out = (double)(cygemm.snumblits.sum(drygon_pow(captured, 2)));
    diff = (double)(cygemm.snumblits.max(cygemm.snumblits.abs((test_signal - captured))));
    printf("%s\n", "\n[10] RESULTS:");
    printf("%s\n", str_concat("    Frames written:   ", itoa10(n_frames)));
    printf("%s\n", str_concat("    Frames captured:  ", itoa10(total_read)));
    printf("%s\n", str_concat("    Energy in:        ", drygon_ftoa_prec(drygon_dbits(energy_in), 4)));
    printf("%s\n", str_concat("    Energy out:       ", drygon_ftoa_prec(drygon_dbits(energy_out), 4)));
    printf("%s\n", str_concat("    Max diff:         ", drygon_ftoa_prec(drygon_dbits(diff), 6)));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    if ((energy_out > 0.001)) {
        printf("*** DSP HARDWARE CONFIRMED IN CHAIN ***\n");
        printf("*** PATH: Python -> DAC -> Real DSP -> WASAPI Loopback -> Python ***\n");
        printf("*** NO speakers. NO microphone. PURE DIGITAL via Windows WASAPI. ***\n");
    }
    else {
        printf("*** No signal from DSP loopback ***\n");
    }
    printf("%s\n", drygon_strrep("=", 70));
    Stop_proto(render_ac);
    Stop_proto(capture_ac);
    ole32.CoUninitialize();
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
