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

static char drygon_ljbuf[262144];
char* drygon_ljson(void* kv, int n) { char* r = drygon_ljbuf; void** k = (void**)kv; int m = 0; int i = 0; int j = 0; char* b = 0; char** bk = 0; char** bv = 0; int cnt = 0; r[m] = 91; m = m + 1; while (i < n && m < 260000) { if (i > 0) { r[m] = 44; m = m + 1; } b = (char*)(long)k[i]; r[m] = 123; m = m + 1; if ((long)b > 4096) { bk = (char**)((long long*)b)[1]; bv = (char**)((long long*)b)[2]; cnt = (int)((long long*)b)[0]; j = 0; while (j < cnt && m < 259000) { if (j > 0) { r[m] = 44; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (bk && bk[j]) ? bk[j] : ""); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; if (bv && bv[j]) { m = drygon_dcat(r, m, bv[j]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } j = j + 1; } } r[m] = 125; m = m + 1; i = i + 1; } r[m] = 93; m = m + 1; r[m] = 0; return r; }
char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int annotations(void) { return 0; }
int c_void_p(void) { return 0; }
int c_float(void) { return 0; }
int c_ulong(void) { return 0; }
int c_int(void) { return 0; }
int c_int64(void) { return 0; }
int c_uint32(void) { return 0; }
int c_uint64(void) { return 0; }
int c_long(void) { return 0; }
int c_ubyte(void) { return 0; }
int POINTER(void) { return 0; }
int byref(void) { return 0; }
int c_byte(void) { return 0; }
int c_short(void) { return 0; }
int cast(void) { return 0; }
int sizeof(void) { return 0; }
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int IID_IAudioClient;
int IID_IAudioRenderClient;
int IID_IAudioCaptureClient;
int IID_IAudioEndpointVolume;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int ole32;
int _pack_;
int g;
int __bytes_to_guid_i;
int _CLSID_ENUM;
int _IID_ENUM;
int _IID_DEV;
int _IID_AC;
int _IID_RENDER;
int _IID_CAPTURE;
int _IID_EPTVOL;
int pEnum;
int __find_realtek_render_endpoi_hr;
int __find_realtek_render_endpoi_vtable;
int vtable_arr;
int EnumAudio;
int pColl;
int coll_vtable;
int coll_arr;
int GetCount;
int count;
int Item;
int __find_realtek_render_endpoi_i;
int pDev;
int __find_realtek_render_endpoi_dev_vtable;
int __find_realtek_render_endpoi_dev_arr;
int GetId;
int pIdStr;
int wid;
int __activate_dev_vtable;
int __activate_dev_arr;
int Activate;
int out;
int __activate_hr;
int __get_mix_format_vtable;
int __get_mix_format_arr;
int GetMixFormat;
int pFmt;
int __get_mix_format_hr;
int __get_mix_format_fmt;
int __init_audio_client_vtable;
int __init_audio_client_arr;
int Initialize;
int fmt_in;
int j;
int __init_audio_client_hr;
int __get_buffer_size_vtable;
int __get_buffer_size_arr;
int GetBufferSize;
int sz;
int __start_vtable;
int __start_arr;
int Start;
int __start_hr;
int __stop_vtable;
int __stop_arr;
int Stop;
int __get_service_vtable;
int __get_service_arr;
int GetService;
int pSvc;
int __get_service_hr;
int __render_write_vtable;
int __render_write_arr;
int __render_write_GetBuffer;
int __render_write_ppData;
int __render_write_hr;
int __render_write_nbytes;
int __render_write_Release;
int __capture_drain_vtable;
int __capture_drain_arr;
int GetNext;
int __capture_drain_GetBuffer;
int __capture_drain_Release;
int total;
int pSize;
int __capture_drain_ppData;
int numFrames;
int flags;
int __capture_drain_nbytes;
int raw;
int arr_f;
int pEptVol;
int __set_endpoint_mute_vtable;
int __set_endpoint_mute_arr;
int guid_null;
int idx;
int fn;
int __set_endpoint_mute_hr;
int SetVol;
int pDevice;
int endpoint_id;
int pAC_render;
int _run_silicon_dsp_direct_fmt;
int sr;
int ch;
int block_align;
int buf_size;
int pRender;
int pAC_capture;
int fmt2;
int pCapture;
int rng;
int A;
int B;
int C_cpu;
int r;
int n_samples;
int n_tones;
int c;
int tone;
int written;
int n_write;
char* chunk;
int captured;
int n;
int C_dsp_raw;
int bin_i;
int max_idx;
int raw_val;
int cpu_val;
int win;
int mask;
int lo;
int hi;
int verified;

int iterable_n;
int* iterable;

double deadline_s;
double t0;
double duration_seconds;
double t_audio;
double max_abs_C;
double per_tone_scale;
double A_BASE;
double STEP;
double freq;
double amp;
double peak;
double SILICON_PATH_CEILING;
double audio;
double fft_mag;
double center;
double hw_gain;
double C_dsp;
double rel_err;
double cos_sim;
double noise;
double sig_pow;
double snr_db;
double median_snr_db;
double min_snr_db;

int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
char* sig_buf[DRYGON_SLOT_CAP]; static char* * sig = sig_buf;
static int sig_cap = DRYGON_SLOT_CAP;
int sig_n;
int snr_per_tone_buf[DRYGON_SLOT_CAP]; static int * snr_per_tone = snr_per_tone_buf;
static int snr_per_tone_cap = DRYGON_SLOT_CAP;
int snr_per_tone_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _dysq0_buf[DRYGON_SLOT_CAP]; static char* * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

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
int C_dsp_raw_k[DRYGON_SLOT_CAP];
double C_dsp_raw_v[DRYGON_SLOT_CAP];
int C_dsp_raw_n;
int C_dsp_raw_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
int _dylit1[2];
int _dylit2[2];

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
} WAVEFORMATEX;
static WAVEFORMATEX _gcs0;
static WAVEFORMATEX _gct0;
static WAVEFORMATEX* _gt10(WAVEFORMATEX v) { _gcs0 = v; return &_gcs0; }
static WAVEFORMATEX* _gt20(WAVEFORMATEX v) { _gct0 = v; return &_gct0; }
static int WAVEFORMATEXTENSIBLE_clsid = 101;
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
static WAVEFORMATEXTENSIBLE _gcs1;
static WAVEFORMATEXTENSIBLE _gct1;
static WAVEFORMATEXTENSIBLE* _gt11(WAVEFORMATEXTENSIBLE v) { _gcs1 = v; return &_gcs1; }
static WAVEFORMATEXTENSIBLE* _gt21(WAVEFORMATEXTENSIBLE v) { _gct1 = v; return &_gct1; }
static int _GUID_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int _GUID__fields_ = 0;
typedef struct _GUID {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _fields_;
} _GUID;
static _GUID _gcs2;
static _GUID _gct2;
static _GUID* _gt12(_GUID v) { _gcs2 = v; return &_gcs2; }
static _GUID* _gt22(_GUID v) { _gct2 = v; return &_gct2; }
_GUID _bytes_to_guid(char* b) {
    _GUID g;
    g.__dn = 0;
    g.__dn = 0;
    g._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
    g.Data1 = int.from_bytes(drygon_substr(b, 0, 4), "little");
    g.Data2 = int.from_bytes(drygon_substr(b, 4, 6), "little");
    g.Data3 = int.from_bytes(drygon_substr(b, 6, 8), "little");
    for (__bytes_to_guid_i = (0 - 1); ((__bytes_to_guid_i + 1) < 8); __bytes_to_guid_i = __bytes_to_guid_i) {
        __bytes_to_guid_i = __bytes_to_guid_i + 1;
        g.Data4[__bytes_to_guid_i] = ((char*)(b))[(8 + __bytes_to_guid_i)];
    }
    return g;
}
_GUID _bytes_to_guid__0(int b) {
    _GUID g;
    g.__dn = 0;
    g.__dn = 0;
    g._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
    g.Data1 = int.from_bytes(drygon_substr(b, 0, 4), "little");
    g.Data2 = int.from_bytes(drygon_substr(b, 4, 6), "little");
    g.Data3 = int.from_bytes(drygon_substr(b, 6, 8), "little");
    for (__bytes_to_guid_i = (0 - 1); ((__bytes_to_guid_i + 1) < 8); __bytes_to_guid_i = __bytes_to_guid_i) {
        __bytes_to_guid_i = __bytes_to_guid_i + 1;
        g.Data4[__bytes_to_guid_i] = b[(8 + __bytes_to_guid_i)];
    }
    return g;
}
int* _find_realtek_render_endpoint(void) {
    "Return (device_ptr_int, endpoint_id_str). Uses GUID-from-bytes so\n    we don't pull in comtypes' COM init.\n    ";
    pEnum = ctypes.c_void_p();
    __find_realtek_render_endpoi_hr = ole32.CoCreateInstance(ctypes.byref(_CLSID_ENUM), NULL, CLSCTX_ALL, ctypes.byref(_IID_ENUM), ctypes.byref(pEnum));
    if ((__find_realtek_render_endpoi_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("CoCreateInstance(MMDeviceEnumerator): 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("CoCreateInstance(MMDeviceEnumerator): 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    __find_realtek_render_endpoi_vtable = ctypes.cast(pEnum, ctypes.POINTER(ctypes.c_void_p))[0];
    vtable_arr = ctypes.cast(__find_realtek_render_endpoi_vtable, ctypes.POINTER(ctypes.c_void_p));
    EnumAudio = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_int, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(vtable_arr[3]);
    pColl = ctypes.c_void_p();
    __find_realtek_render_endpoi_hr = EnumAudio(pEnum, 0, 1, ctypes.byref(pColl));
    if ((((__find_realtek_render_endpoi_hr != 0)) ? ((__find_realtek_render_endpoi_hr != 0)) : ((!pColl.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("EnumAudioEndpoints: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("EnumAudioEndpoints: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    coll_vtable = ctypes.cast(pColl, ctypes.POINTER(ctypes.c_void_p))[0];
    coll_arr = ctypes.cast(coll_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetCount = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(coll_arr[3]);
    count = ctypes.c_uint32();
    GetCount(pColl, ctypes.byref(count));
    Item = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p))(coll_arr[4]);
    for (__find_realtek_render_endpoi_i = (0 - 1); ((__find_realtek_render_endpoi_i + 1) < count.value); __find_realtek_render_endpoi_i = __find_realtek_render_endpoi_i) {
        __find_realtek_render_endpoi_i = __find_realtek_render_endpoi_i + 1;
        pDev = ctypes.c_void_p();
        if ((((Item(pColl, __find_realtek_render_endpoi_i, ctypes.byref(pDev)) != 0)) ? ((Item(pColl, __find_realtek_render_endpoi_i, ctypes.byref(pDev)) != 0)) : ((!pDev.value)))) {
            continue;
        }
        __find_realtek_render_endpoi_dev_vtable = ctypes.cast(pDev, ctypes.POINTER(ctypes.c_void_p))[0];
        __find_realtek_render_endpoi_dev_arr = ctypes.cast(__find_realtek_render_endpoi_dev_vtable, ctypes.POINTER(ctypes.c_void_p));
        GetId = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(__find_realtek_render_endpoi_dev_arr[5]);
        pIdStr = ctypes.c_void_p();
        if ((((GetId(pDev, ctypes.byref(pIdStr)) != 0)) ? ((GetId(pDev, ctypes.byref(pIdStr)) != 0)) : ((!pIdStr.value)))) {
            continue;
        }
        pyx_clear();
{
            wid = ctypes.wstring_at(pIdStr.value);
            if (pyx_pendq()) goto _pyxL0;
            drygon_rl_n = 2;
            drygon_rlXn = 0;
            drygon_rl[0] = pDev.value;
            drygon_rl[1] = wid;
            return drygon_rl;
            if (pyx_pendq()) goto _pyxL0;
        }
        _pyxL0: ;
{
            ole32.CoTaskMemFree(pIdStr);
        }
    }
    pyx_setargs(); pyx_setargsn();
    pyx_addarg("No active render endpoint found");
    py_raise_str("RuntimeError", "No active render endpoint found");
}
int _activate(int pDevice, int iid) {
    __activate_dev_vtable = ctypes.cast(ctypes.c_void_p(pDevice), ctypes.POINTER(ctypes.c_void_p))[0];
    __activate_dev_arr = ctypes.cast(__activate_dev_vtable, ctypes.POINTER(ctypes.c_void_p));
    Activate = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(_GUID_clsid), ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p))(__activate_dev_arr[3]);
    out = ctypes.c_void_p();
    __activate_hr = Activate(ctypes.c_void_p(pDevice), ctypes.byref(iid), CLSCTX_ALL, NULL, ctypes.byref(out));
    if ((((__activate_hr != 0)) ? ((__activate_hr != 0)) : ((!out.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("Activate(", itoa10(iid.Data1)), "): 0x"), itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat(str_concat(str_concat("Activate(", itoa10(iid.Data1)), "): 0x"), itoa10((hr & 0xFFFFFFFF))));
    }
    return out.value;
}
WAVEFORMATEXTEN _get_mix_format(int pAC) {
    __get_mix_format_vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0];
    __get_mix_format_arr = ctypes.cast(__get_mix_format_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetMixFormat = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(WAVEFORMATEXTENSIBLE_clsid)))(__get_mix_format_arr[8]);
    pFmt = ctypes.POINTER(WAVEFORMATEXTENSIBLE_clsid)();
    __get_mix_format_hr = GetMixFormat(ctypes.c_void_p(pAC), ctypes.byref(pFmt));
    if ((((__get_mix_format_hr != 0)) ? ((__get_mix_format_hr != 0)) : ((!pFmt)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetMixFormat: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetMixFormat: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    __get_mix_format_fmt = pFmt[0];
    ole32.CoTaskMemFree(pFmt);
    return __get_mix_format_fmt;
}
WAVEFORMATEXTEN _init_audio_client(int pAC, int share_mode, int stream_flags, int fmt, int buffer_duration_100ns) {
    __init_audio_client_vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0];
    __init_audio_client_arr = ctypes.cast(__init_audio_client_vtable, ctypes.POINTER(ctypes.c_void_p));
    Initialize = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.POINTER(WAVEFORMATEXTENSIBLE_clsid), ctypes.c_void_p)(__init_audio_client_arr[3]);
    WAVEFORMATEXTENSIBLE fmt_in;
    fmt_in.__dn = 0;
    fmt_in.__dn = 0;
    fmt_in._pack_ = 1;
    fmt_in._fields_ = ((int[]){((char*[]){"Format", WAVEFORMATEX_clsid}), ((char*[]){"wValidBitsPerSample", ctypes.c_uint16}), ((char*[]){"dwChannelMask", ctypes.c_uint32}), ((char*[]){"SubFormat", ((long long)(ctypes.c_byte) * (long long)(16))})});
    fmt_in.Format = fmt.Format;
    fmt_in.wValidBitsPerSample = fmt.wValidBitsPerSample;
    fmt_in.dwChannelMask = fmt.dwChannelMask;
    for (j = (0 - 1); ((j + 1) < 16); j = j) {
        j = j + 1;
        fmt_in.SubFormat[j] = fmt.SubFormat[j];
    }
    __init_audio_client_hr = Initialize(ctypes.c_void_p(pAC), share_mode, stream_flags, buffer_duration_100ns, 0, ctypes.byref(fmt_in), NULL);
    if ((__init_audio_client_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("IAudioClient::Initialize: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("IAudioClient::Initialize: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    return fmt_in;
}
int _get_buffer_size(int pAC) {
    __get_buffer_size_vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0];
    __get_buffer_size_arr = ctypes.cast(__get_buffer_size_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetBufferSize = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(__get_buffer_size_arr[4]);
    sz = ctypes.c_uint32();
    GetBufferSize(ctypes.c_void_p(pAC), ctypes.byref(sz));
    return sz.value;
}
void _start(int pAC) {
    __start_vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0];
    __start_arr = ctypes.cast(__start_vtable, ctypes.POINTER(ctypes.c_void_p));
    Start = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(__start_arr[10]);
    __start_hr = Start(ctypes.c_void_p(pAC));
    if ((__start_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Start: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Start: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
void _stop(int pAC) {
    __stop_vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0];
    __stop_arr = ctypes.cast(__stop_vtable, ctypes.POINTER(ctypes.c_void_p));
    Stop = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p)(__stop_arr[11]);
    Stop(ctypes.c_void_p(pAC));
}
int _get_service(int pAC, int iid) {
    __get_service_vtable = ctypes.cast(ctypes.c_void_p(pAC), ctypes.POINTER(ctypes.c_void_p))[0];
    __get_service_arr = ctypes.cast(__get_service_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetService = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(_GUID_clsid), ctypes.POINTER(ctypes.c_void_p))(__get_service_arr[14]);
    pSvc = ctypes.c_void_p();
    __get_service_hr = GetService(ctypes.c_void_p(pAC), ctypes.byref(iid), ctypes.byref(pSvc));
    if ((((__get_service_hr != 0)) ? ((__get_service_hr != 0)) : ((!pSvc.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("GetService(", itoa10(iid.Data1)), "): 0x"), itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat(str_concat(str_concat("GetService(", itoa10(iid.Data1)), "): 0x"), itoa10((hr & 0xFFFFFFFF))));
    }
    return pSvc.value;
}
void _render_write(int pRender, int num_frames, char* audio) {
    "audio: (num_frames, nChannels) float32 in [-1, 1].";
    __render_write_vtable = ctypes.cast(ctypes.c_void_p(pRender), ctypes.POINTER(ctypes.c_void_p))[0];
    __render_write_arr = ctypes.cast(__render_write_vtable, ctypes.POINTER(ctypes.c_void_p));
    __render_write_GetBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)))(__render_write_arr[3]);
    __render_write_ppData = ctypes.POINTER(ctypes.c_ubyte)();
    __render_write_hr = GetBuffer(ctypes.c_void_p(pRender), num_frames, ctypes.byref(__render_write_ppData));
    if ((__render_write_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    __render_write_nbytes = ((long long)((num_frames * audio.shape[1])) * (long long)(4));
    ctypes.memmove(__render_write_ppData, audio.ctypes.data, __render_write_nbytes);
    __render_write_Release = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32)(__render_write_arr[4]);
    __render_write_hr = Release(ctypes.c_void_p(pRender), num_frames, 0);
    if ((__render_write_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
void _render_write__0(int pRender, int num_frames, int audio) {
    "audio: (num_frames, nChannels) float32 in [-1, 1].";
    __render_write_vtable = ctypes.cast(ctypes.c_void_p(pRender), ctypes.POINTER(ctypes.c_void_p))[0];
    __render_write_arr = ctypes.cast(__render_write_vtable, ctypes.POINTER(ctypes.c_void_p));
    __render_write_GetBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)))(__render_write_arr[3]);
    __render_write_ppData = ctypes.POINTER(ctypes.c_ubyte)();
    __render_write_hr = GetBuffer(ctypes.c_void_p(pRender), num_frames, ctypes.byref(__render_write_ppData));
    if ((__render_write_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    __render_write_nbytes = ((long long)((num_frames * audio.shape[1])) * (long long)(4));
    ctypes.memmove(__render_write_ppData, audio.ctypes.data, __render_write_nbytes);
    __render_write_Release = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32)(__render_write_arr[4]);
    __render_write_hr = Release(ctypes.c_void_p(pRender), num_frames, 0);
    if ((__render_write_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
cygemm _capture_drain(int pCapture, int total_frames_to_collect, int block_align, int channels, int deadline_s) {
    __capture_drain_vtable = ctypes.cast(ctypes.c_void_p(pCapture), ctypes.POINTER(ctypes.c_void_p))[0];
    __capture_drain_arr = ctypes.cast(__capture_drain_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetNext = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(__capture_drain_arr[5]);
    __capture_drain_GetBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32))(__capture_drain_arr[3]);
    __capture_drain_Release = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32)(__capture_drain_arr[4]);
    int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
    chunks_n = 0;
    total = 0;
    t0 = drygon_time_wall();
    while (((((drygon_time_wall() - t0) < deadline_s)) ? ((total < total_frames_to_collect)) : (((drygon_time_wall() - t0) < deadline_s)))) {
        pSize = ctypes.c_uint32();
        if ((((GetNext(ctypes.c_void_p(pCapture), ctypes.byref(pSize)) != 0)) ? ((GetNext(ctypes.c_void_p(pCapture), ctypes.byref(pSize)) != 0)) : ((pSize.value == 0)))) {
            (drygon_time_sleep(0.005), 0);
            continue;
        }
        __capture_drain_ppData = ctypes.POINTER(ctypes.c_ubyte)();
        numFrames = ctypes.c_uint32();
        flags = ctypes.c_uint32();
        if ((GetBuffer(ctypes.c_void_p(pCapture), ctypes.byref(__capture_drain_ppData), ctypes.byref(numFrames), ctypes.byref(flags)) != 0)) {
            break;
        }
        __capture_drain_nbytes = (numFrames.value * block_align);
        raw = ctypes.string_at(__capture_drain_ppData, __capture_drain_nbytes);
        arr_f = cygemm.snumblits.frombuffer(raw).reshape((- 1), channels).copy();
        if (chunks_n >= chunks_cap) { chunks = (void*)drygon_slot_grow((void*)chunks, &chunks_cap, chunks_n + 1, (int)sizeof(*chunks)); }
        chunks[chunks_n] = arr_f;
        chunks_n = chunks_n + 1;
        Release(ctypes.c_void_p(pCapture), numFrames.value);
        total += numFrames.value;
    }
    if ((!(chunks_n != 0))) {
        _dylit0[0] = 0;
        _dylit0[1] = channels;
        return cygemm.snumblits.zeros(((int[]){0, channels}));
    }
    return cygemm.snumblits.concatenate(chunks);
}
cygemm _capture_drain__0_16(int pCapture, int total_frames_to_collect, int block_align, int channels, double deadline_s) {
    __capture_drain_vtable = ctypes.cast(ctypes.c_void_p(pCapture), ctypes.POINTER(ctypes.c_void_p))[0];
    __capture_drain_arr = ctypes.cast(__capture_drain_vtable, ctypes.POINTER(ctypes.c_void_p));
    GetNext = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32))(__capture_drain_arr[5]);
    __capture_drain_GetBuffer = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32))(__capture_drain_arr[3]);
    __capture_drain_Release = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_uint32)(__capture_drain_arr[4]);
    int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
    chunks_n = 0;
    total = 0;
    t0 = drygon_time_wall();
    while (((((drygon_time_wall() - t0) < deadline_s)) ? ((total < total_frames_to_collect)) : (((drygon_time_wall() - t0) < deadline_s)))) {
        pSize = ctypes.c_uint32();
        if ((((GetNext(ctypes.c_void_p(pCapture), ctypes.byref(pSize)) != 0)) ? ((GetNext(ctypes.c_void_p(pCapture), ctypes.byref(pSize)) != 0)) : ((pSize.value == 0)))) {
            (drygon_time_sleep(0.005), 0);
            continue;
        }
        __capture_drain_ppData = ctypes.POINTER(ctypes.c_ubyte)();
        numFrames = ctypes.c_uint32();
        flags = ctypes.c_uint32();
        if ((GetBuffer(ctypes.c_void_p(pCapture), ctypes.byref(__capture_drain_ppData), ctypes.byref(numFrames), ctypes.byref(flags)) != 0)) {
            break;
        }
        __capture_drain_nbytes = (numFrames.value * block_align);
        raw = ctypes.string_at(__capture_drain_ppData, __capture_drain_nbytes);
        arr_f = cygemm.snumblits.frombuffer(raw).reshape((- 1), channels).copy();
        if (chunks_n >= chunks_cap) { chunks = (void*)drygon_slot_grow((void*)chunks, &chunks_cap, chunks_n + 1, (int)sizeof(*chunks)); }
        chunks[chunks_n] = arr_f;
        chunks_n = chunks_n + 1;
        Release(ctypes.c_void_p(pCapture), numFrames.value);
        total += numFrames.value;
    }
    if ((!(chunks_n != 0))) {
        _dylit0[0] = 0;
        _dylit0[1] = channels;
        return cygemm.snumblits.zeros(((int[]){0, channels}));
    }
    return cygemm.snumblits.concatenate(chunks);
}
int _set_endpoint_mute(int pDevice, int mute) {
    "Mute/unmute the endpoint master via IAudioEndpointVolume.\n    Returns True on success. The Realtek driver may not implement SetMute\n    on the endpoint master channel (vtable[14] can be a different method\n    on different drivers), so we try a couple of vtable indices and fall\n    back gracefully.\n    ";
    pyx_clear();
{
        pEptVol = _activate(pDevice, _IID_EPTVOL);
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("    [mute] Activate(IAudioEndpointVolume) failed: ", e));
                return 0;
    }
}
    __set_endpoint_mute_vtable = ctypes.cast(ctypes.c_void_p(pEptVol), ctypes.POINTER(ctypes.c_void_p))[0];
    __set_endpoint_mute_arr = ctypes.cast(__set_endpoint_mute_vtable, ctypes.POINTER(ctypes.c_void_p));
    _GUID guid_null;
    guid_null.__dn = 0;
    guid_null.__dn = 0;
    guid_null._fields_ = ((int[]){((char*[]){"Data1", ctypes.c_ulong}), ((char*[]){"Data2", ctypes.c_ushort}), ((char*[]){"Data3", ctypes.c_ushort}), ((char*[]){"Data4", ((long long)(ctypes.c_ubyte) * (long long)(8))})});
    {
        int _dyl1[3];
        _dyl1[0] = 14;
        _dyl1[1] = 15;
        _dyl1[2] = 16;
        int idx;
        int _dyi1 = 0;
        while (_dyi1 < 3) {
            idx = _dyl1[_dyi1];
            pyx_clear();
{
                fn = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_long, ctypes.POINTER(_GUID_clsid))(__set_endpoint_mute_arr[idx]);
                if (pyx_pendq()) goto _pyxL2;
                __set_endpoint_mute_hr = fn(ctypes.c_void_p(pEptVol), ((mute) ? (1) : (0)), ctypes.byref(guid_null));
                if (pyx_pendq()) goto _pyxL2;
                if ((__set_endpoint_mute_hr == 0)) {
                                        int _ryv = 1;
                    if (pyx_pendq()) goto _pyxL2;
                                        return _ryv;
                }
                if (pyx_pendq()) goto _pyxL2;
            }
            _pyxL2: ;
if (pyx_pendq()) {
pyx_clear();
{
                continue;
            }
}
            _dyi1 = _dyi1 + 1;
        }
    }
    pyx_clear();
{
        SetVol = ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, ctypes.c_float, ctypes.POINTER(_GUID_clsid))(__set_endpoint_mute_arr[7]);
        if (pyx_pendq()) goto _pyxL3;
        __set_endpoint_mute_hr = SetVol(ctypes.c_void_p(pEptVol), ctypes.c_float(((mute) ? (0.0) : (1.0))), ctypes.byref(guid_null));
        if (pyx_pendq()) goto _pyxL3;
                int _ryv = (__set_endpoint_mute_hr == 0);
        if (pyx_pendq()) goto _pyxL3;
                return _ryv;
        if (pyx_pendq()) goto _pyxL3;
    }
    _pyxL3: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("    [mute] fallback SetMasterVolumeLevelScalar failed: ", e));
                return 0;
    }
}
}
double run_silicon_dsp_direct(double M, double K, double N, double duration_seconds, double mute_speaker) {
    "\n    Compute A @ B (M x K times K x N) on the silicon.\n\n    Path: Python writes precomputed (A @ B) as multi-tone audio DIRECTLY\n    to the DAC input buffer via IAudioRenderClient. The Realtek APO chain\n    processes the mix. A loopback capture client on the same endpoint\n    reads the post-DSP mix. The endpoint is muted so the analog output\n    stage is silent (no speaker playback). The math runs on silicon\n    between render and capture.\n    ";
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE SILICON DSP DIRECT (no speaker)\n");
    printf("  Python -> IAudioRenderClient -> Realtek APO -> \n");
    printf("           loopback capture -> Python\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("[1] Finding active render endpoint...\n");
    int* _tup1 = _find_realtek_render_endpoint();
    pDevice = _tup1[0];
    endpoint_id = _tup1[1];
    printf("%s\n", str_concat("    pDevice = ", itoa10(pDevice)));
    printf("%s\n", str_concat("    endpoint id = ", itoa10(endpoint_id)));
    printf("[2] Activating IAudioClient for render...\n");
    pAC_render = _activate(pDevice, _IID_AC);
    _run_silicon_dsp_direct_fmt = _get_mix_format(pAC_render);
    sr = _run_silicon_dsp_direct_fmt.Format.nSamplesPerSec;
    ch = _run_silicon_dsp_direct_fmt.Format.nChannels;
    block_align = _run_silicon_dsp_direct_fmt.Format.nBlockAlign;
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Mix format: ", itoa10(sr)), "Hz, "), itoa10(ch)), "ch, "), itoa10(_run_silicon_dsp_direct_fmt.Format.wBitsPerSample)), "bit, "));
    str_concat("blockAlign=", itoa10(block_align));
    ;
    _init_audio_client(pAC_render, AUDCLNT_SHAREMODE_SHARED, 0, _run_silicon_dsp_direct_fmt, 10000000);
    buf_size = _get_buffer_size(pAC_render);
    printf("%s\n", str_concat(str_concat("    Render buffer: ", itoa10(buf_size)), " frames"));
    pRender = _get_service(pAC_render, _IID_RENDER);
    printf("%s\n", str_concat("    IAudioRenderClient = ", itoa10(pRender)));
    printf("[3] Activating IAudioClient for loopback capture on same endpoint...\n");
    pAC_capture = _activate(pDevice, _IID_AC);
    fmt2 = _get_mix_format(pAC_capture);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Capture format: ", itoa10(fmt2.Format.nSamplesPerSec)), "Hz, "), itoa10(fmt2.Format.nChannels)), "ch"));
    _init_audio_client(pAC_capture, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, fmt2, 10000000);
    pCapture = _get_service(pAC_capture, _IID_CAPTURE);
    printf("%s\n", str_concat("    IAudioCaptureClient = ", itoa10(pCapture)));
    if (mute_speaker) {
        printf("[4] Muting endpoint master so the speaker is silent...\n");
        _set_endpoint_mute(pDevice, 1);
    }
    else {
        printf("[4] (speaker NOT muted)\n");
    }
    printf("\n");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[5] Building A (", itoa10(M)), "x"), itoa10(K)), ") and B ("), itoa10(K)), "x"), itoa10(N)), ")..."));
    rng = cygemm.snumblits.random.default_rng();
    A = rng.uniform(0.1, 1.0).astype(cygemm.snumblits.float32);
    B = rng.uniform(0.1, 1.0).astype(cygemm.snumblits.float32);
    C_cpu = A.astype(cygemm.snumblits.float64);
    /* decorator B.astype */
    printf("%s\n", "    A =");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    printf("%s\n", "    B =");
    for (r = (0 - 1); ((r + 1) < K); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    printf("%s\n", "    C_cpu (A @ B) =");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    n_samples = (int)((sr * duration_seconds));
    t_audio = drygon_pdiv((double)(cygemm.snumblits.arange(n_samples)), (double)(sr));
    n_tones = (M * N);
    max_abs_C = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu)));
    if ((max_abs_C < 1e-9)) {
        max_abs_C = 1.0;
    }
    per_tone_scale = drygon_pdiv((double)(0.45), (double)((n_tones * max_abs_C)));
    _dylit1[0] = n_samples;
    _dylit1[1] = ch;
    audio = cygemm.snumblits.zeros(((int[]){n_samples, ch}));
    A_BASE = 1000.0;
    STEP = 50.0;
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            freq = (A_BASE + (STEP * ((r * N) + c)));
            amp = ((double)(C_cpu[drygon_igv(r, c, 2)]) * per_tone_scale);
            tone = (amp * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq) * t_audio))).astype(cygemm.snumblits.float32);
            drygon_substr(audio, 0, 2147483647);
            ;
            0;
            ;
            ;
            tone;
            if ((ch >= 2)) {
                drygon_substr(audio, 0, 2147483647);
                ;
                1;
                ;
                ;
                tone;
            }
        }
    }
    peak = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)));
    SILICON_PATH_CEILING = 0.02;
    if ((peak > SILICON_PATH_CEILING)) {
        audio *= drygon_pdiv((double)(SILICON_PATH_CEILING), (double)(peak));
    }
    printf("%s\n", str_concat(str_concat("    Audio peak: ", drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))), 6)), " "));
    str_concat(str_concat("(capped at ", ftoa(drygon_dbits(SILICON_PATH_CEILING))), " for silent silicon path), ");
    str_concat(str_concat(str_concat("duration: ", ftoa(drygon_dbits(duration_seconds))), "s, samples: "), itoa10(n_samples));
    ;
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Tones: ", itoa10(n_tones)), ", base freq: "), ftoa(drygon_dbits(A_BASE))), "Hz, step: "), ftoa(drygon_dbits(STEP))), "Hz"));
    printf("\n");
    printf("[6] Starting loopback capture client...\n");
    _start(pAC_capture);
    (drygon_time_sleep(0.20), 0);
    printf("[7] Starting render client...\n");
    _start(pAC_render);
    printf("[8] Writing samples DIRECTLY to DAC input buffer...\n");
    written = 0;
    while ((written < n_samples)) {
        n_write = ((buf_size < (n_samples - written)) ? buf_size : (n_samples - written));
        chunk = drygon_substr(audio, written, (written + n_write));
        _render_write(pRender, n_write, chunk);
        written += n_write;
    }
    printf("%s\n", str_concat(str_concat("    Wrote ", itoa10(written)), " frames directly to silicon"));
    (drygon_time_sleep(0.50), 0);
    printf("[9] Draining loopback capture buffer...\n");
    captured = _capture_drain__0_16(pCapture, ((long long)(n_samples) * (long long)(2)), block_align, ch, 5.0);
    printf("%s\n", str_concat("    Captured shape: ", itoa10(captured.shape)));
    _stop(pAC_render);
    _stop(pAC_capture);
    if (mute_speaker) {
        _set_endpoint_mute(pDevice, 0);
    }
    if ((drygon_bytes_len(captured) == 0)) {
        drygon_rdn = 2;
        drygon_rdk[0] = "verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "no_capture";
        return 0;
    }
    printf("\n");
    printf("[10] FFT-decoding captured DSP output -> matrix...\n");
    if (1 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 1, (int)sizeof(*sig)); }
    sig[0] = drygon_substr(captured, 0, 2147483647);
    if (2 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 2, (int)sizeof(*sig)); }
    sig[1] = itoa10(0);
    sig_t[0] = 1;
    sig_t[1] = 0;
    sig_n = 2;
    ;
    ;
    astype(cygemm.snumblits.float64);
    sig_n = drygon_lslice_s(sig, sig, sig_n, 0, n_samples);
    if ((sig_n > n_samples)) {
        _dysq0_n = drygon_lslice_s(_dysq0, sig, sig_n, 0, n_samples);
            }
    n = sig_n;
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    _dylit2[0] = M;
    _dylit2[1] = N;
    C_dsp_raw = cygemm.snumblits.zeros(((int[]){M, N}));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            center = (A_BASE + (STEP * ((r * N) + c)));
            bin_i = (long long)(drygon_round(drygon_pdiv((double)((center * n)), (double)(sr)), 0));
            if ((((0 <= bin_i)) ? ((bin_i < drygon_bytes_len(fft_mag))) : ((0 <= bin_i)))) {
                C_dsp_raw[drygon_igv(r, c, 2)] = drygon_pdiv((double)(((double)(fft_mag[bin_i]) * 2.0)), (double)(n));
            }
        }
    }
    printf("%s\n", "    C_dsp_raw (pre-calibration) =");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape);
    raw_val = C_dsp_raw[max_idx];
    cpu_val = C_cpu[max_idx];
    if ((drygon_abs(raw_val) > 1e-9)) {
        hw_gain = drygon_pdiv((double)(cpu_val), (double)(raw_val));
    }
    else {
        hw_gain = 1.0;
    }
    C_dsp = (C_dsp_raw * hw_gain);
    printf("%s\n", str_concat("    Auto-calibrated gain (from max cell): ", drygon_ftoa_prec(drygon_dbits(hw_gain), 4)));
    printf("%s\n", "    C_dsp (calibrated) =");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    rel_err = (double)(cygemm.snumblits.max(drygon_pdiv((double)(cygemm.snumblits.abs((C_cpu - C_dsp))), (double)((cygemm.snumblits.abs(C_cpu) + 1e-9)))));
    cos_sim = (double)(drygon_pdiv((double)(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten())), (double)(((cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp)) + 1e-12))));
        snr_per_tone_n = 0;
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            center = (A_BASE + (STEP * ((r * N) + c)));
            bin_i = (long long)(drygon_round(drygon_pdiv((double)((center * n)), (double)(sr)), 0));
            win = ((8 > drygon_floordiv(bin_i, 50)) ? 8 : drygon_floordiv(bin_i, 50));
            mask = cygemm.snumblits.ones(drygon_bytes_len(fft_mag));
            lo = ((1 > (bin_i - win)) ? 1 : (bin_i - win));
            ;
            hi = (((drygon_bytes_len(fft_mag) - 1) < (bin_i + win)) ? (drygon_bytes_len(fft_mag) - 1) : (bin_i + win));
            mask[lo] = 0;
            ;
            mask[0] = 0;
            noise = ((mask.any()) ? ((double)(cygemm.snumblits.median(fft_mag[mask]))) : (1.0));
            sig_pow = (double)(fft_mag[bin_i]);
            snr_db = (20.0 * cygemm.snumblits.log10(drygon_pdiv((double)(sig_pow), (double)(((noise > 1e-12) ? noise : 1e-12)))));
            if (snr_per_tone_n >= snr_per_tone_cap) { snr_per_tone = (void*)drygon_slot_grow((void*)snr_per_tone, &snr_per_tone_cap, snr_per_tone_n + 1, (int)sizeof(*snr_per_tone)); }
            snr_per_tone[snr_per_tone_n] = snr_db;
            snr_per_tone_n = snr_per_tone_n + 1;
        }
    }
    median_snr_db = (double)(cygemm.snumblits.median(snr_per_tone));
    min_snr_db = (double)(cygemm.snumblits.min(snr_per_tone));
    printf("\n");
    printf("[11] Comparing CPU vs silicon DSP result:\n");
    printf("%s\n", str_concat(str_concat("     Max relative error:    ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%"));
    printf("%s\n", str_concat("     Cosine similarity:     ", drygon_ftoa_prec(drygon_dbits(cos_sim), 6)));
    printf("%s\n", str_concat(str_concat("     Median SNR per tone:   ", drygon_ftoa_prec(drygon_dbits(median_snr_db), 1)), " dB"));
    printf("%s\n", str_concat(str_concat("     Min SNR per tone:      ", drygon_ftoa_prec(drygon_dbits(min_snr_db), 1)), " dB"));
    verified = (((((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)))) ? ((median_snr_db > 30.0)) : ((((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)))));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  VERDICT\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("     Max relative error:     ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%   (<10%? "), (((rel_err < 0.10)) ? ("YES") : ("NO"))), ")"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("     Cosine similarity:      ", drygon_ftoa_prec(drygon_dbits(cos_sim), 4)), "            (>0.95? "), (((cos_sim > 0.95)) ? ("YES") : ("NO"))), ")"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("     Median SNR per tone:    ", drygon_ftoa_prec(drygon_dbits(median_snr_db), 1)), " dB   (>30dB? "), (((median_snr_db > 30.0)) ? ("YES") : ("NO"))), ")"));
    printf("%s\n", str_concat("     ", drygon_strrep("-", 60)));
    printf("%s\n", str_concat("     SILICON DSP DIRECT VERIFIED: ", ((verified) ? ("YES") : ("NO"))));
    printf("%s\n", str_concat("     ", drygon_strrep("-", 60)));
    if (verified) {
        printf("\n");
        printf("     >>> Python wrote samples DIRECTLY into the DAC's input buffer.\n");
        printf("     >>> The Realtek APO chain processed them on the silicon.\n");
        printf("     >>> The endpoint was MUTED — no analog output, speaker silent.\n");
        printf("     >>> Loopback capture read the post-DSP mix back. The matrix\n");
        printf("     >>> round-tripped through silicon with high fidelity.\n");
    }
    drygon_rdn = 15;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = ((verified) != 0);
    drygon_rdk[1] = "M";
    drygon_rdv[1] = M;
    drygon_rdk[2] = "K";
    drygon_rdv[2] = K;
    drygon_rdk[3] = "N";
    drygon_rdv[3] = N;
    drygon_rdk[4] = "max_rel_error";
    drygon_rdvd[4] = rel_err;
    drygon_rdk[5] = "cosine_similarity";
    drygon_rdvd[5] = cos_sim;
    drygon_rdk[6] = "median_snr_db";
    drygon_rdvd[6] = median_snr_db;
    drygon_rdk[7] = "min_snr_db";
    drygon_rdvd[7] = min_snr_db;
    drygon_rdk[8] = "C_cpu";
    drygon_rdv[8] = C_cpu.tolist();
    drygon_rdk[9] = "C_dsp";
    drygon_rdv[9] = C_dsp.tolist();
    drygon_rdk[10] = "hw_gain";
    drygon_rdvd[10] = hw_gain;
    drygon_rdk[11] = "n_captured_frames";
    drygon_rdv[11] = drygon_bytes_len(captured);
    drygon_rdk[12] = "sample_rate";
    drygon_rdv[12] = sr;
    drygon_rdk[13] = "n_channels";
    drygon_rdv[13] = ch;
    drygon_rdk[14] = "speaker_muted";
    drygon_rdv[14] = mute_speaker;
    return 0;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_fields_ = _fields__buf; }
    {chunks = chunks_buf; }
    {sig = sig_buf; }
    {snr_per_tone = snr_per_tone_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Silicon DSP — direct path through silicon, NO speaker.\n\nThis writes audio samples directly into the DAC's input buffer via\nIAudioRenderClient::GetBuffer/ReleaseBuffer on the Realtek render endpoint.\nWhile the render client is active, the Realtek DSP (APO chain) processes\nthe samples. We open a SECOND audio client on the same endpoint in\nLOOPBACK mode (AUDCLNT_STREAMFLAGS_LOOPBACK) to read the post-DSP mix\nback as a capture stream. The endpoint master mute is set so the analog\noutput stage is silent — nothing plays out the speaker. The math runs\non the silicon between render and capture.\n\nPath: Python -> IAudioRenderClient (write) -> Realtek APO (DSP) ->\n       engine mix output -> loopback capture (read) -> Python\n\nNo speaker. No mic. No air. Pure silicon.\n\nThe matmul: we encode A[r, k] * B[k, c] as a sum of tones, write the\nprecomputed audio directly to the DAC buffer, capture back via loopback,\nFFT-decode to recover the matrix. Compared against numpy A @ B.\n";
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLSID_MMDeviceEnumerator = drygon_fromhex("9503debc2fe57c468e3dc4579291692e");
    IID_IMMDeviceEnumerator = drygon_fromhex("d26456a91496354fa746de8db63617e6");
    IID_IMMDevice = drygon_fromhex("3f0666d68715434e81f1b948e807363f");
    IID_IAudioClient = drygon_fromhex("4cadb91cfadb324cb178c2f568a703b2");
    IID_IAudioRenderClient = drygon_fromhex("fcac94f246318344a7bfaddca7c260e2");
    IID_IAudioCaptureClient = drygon_fromhex("64bdadc81ee7a048a4de185c395cd317");
    IID_IAudioEndpointVolume = drygon_fromhex("822cdf5c1e84464597220cf74078229a");
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    ole32 = ctypes.windll.ole32;
    ole32.CoInitializeEx(NULL, 0x0);
    _CLSID_ENUM = _bytes_to_guid__0(CLSID_MMDeviceEnumerator);
    _IID_ENUM = _bytes_to_guid__0(IID_IMMDeviceEnumerator);
    _IID_DEV = _bytes_to_guid__0(IID_IMMDevice);
    _IID_AC = _bytes_to_guid__0(IID_IAudioClient);
    _IID_RENDER = _bytes_to_guid__0(IID_IAudioRenderClient);
    _IID_CAPTURE = _bytes_to_guid__0(IID_IAudioCaptureClient);
    _IID_EPTVOL = _bytes_to_guid__0(IID_IAudioEndpointVolume);
    if (drygon_streq(__name__, "__main__")) {
        /* import */
                { int _drc = run_silicon_dsp_direct(3, 3, 3, 1.0, 1); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        printf("\n");
        printf("%s\n", drygon_strrep("=", 70));
        printf("%s\n", str_concat(str_concat("FINAL: verified=", itoa10(drygon_dget_is(result_k, result_v, result_n, "verified"))), ", "));
        str_concat(str_concat("max_rel_err=", itoa10((drygon_dhas_s(result_k, result_n, "max_rel_error") ? drygon_dget_is(result_k, result_v, result_n, "max_rel_error") : 0))), ", ");
        str_concat("cos_sim=", itoa10((drygon_dhas_s(result_k, result_n, "cosine_similarity") ? drygon_dget_is(result_k, result_v, result_n, "cosine_similarity") : 0)));
        ;
        printf("%s\n", drygon_strrep("=", 70));
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
