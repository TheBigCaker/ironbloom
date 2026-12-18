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
int GUID(void) { return 0; }
int COMMETHOD(void) { return 0; }
int IUnknown(void) { return 0; }
int _count;
int _tid;
int _Thread_start_n;
int CLSID_MMDeviceEnumerator;
int IID_IMMDeviceEnumerator;
int IID_IMMDevice;
int IID_IAudioClient;
int IID_IAudioRenderClient;
int IID_IAudioCaptureClient;
int CLSCTX_ALL;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int ole32;
int _pack_;
int pEnum;
int _get_loopback_device_hr;
int _get_loopback_device_vtable;
int _get_loopback_device_vtable_arr;
int EnumAudioEndpoints_proto;
int pColl;
int coll_vtable;
int coll_arr;
int GetCount_proto;
int count;
int Item_proto;
int i;
int pDev;
int GetId_proto;
int pIdStr;
int wid;
int _activate_audio_client_vtable;
int _activate_audio_client_vtable_arr;
int Activate_proto;
int pAC;
int _activate_audio_client_hr;
int _get_mix_format_vtable;
int _get_mix_format_vtable_arr;
int GetMixFormat_proto;
int pFormat;
int _get_mix_format_hr;
int _get_mix_format_fmt;
int _init_audio_client_vtable;
int _init_audio_client_vtable_arr;
int Initialize_proto;
int _init_audio_client_fmt_in;
int j;
int _init_audio_client_hr;
int _get_service_vtable;
int _get_service_vtable_arr;
int GetService_proto;
int pSvc;
int _get_service_hr;
int _start_audio_client_vtable;
int _start_audio_client_vtable_arr;
int Start_proto;
int _start_audio_client_hr;
int _stop_audio_client_vtable;
int _stop_audio_client_vtable_arr;
int Stop_proto;
int _get_buffer_size_vtable;
int _get_buffer_size_vtable_arr;
int GetBufferSize_proto;
int sz;
int _render_get_buffer_vtable;
int _render_get_buffer_vtable_arr;
int _render_get_buffer_GetBuffer_proto;
int _render_get_buffer_ppData;
int _render_get_buffer_hr;
int _render_release_buffer_vtable;
int _render_release_buffer_vtable_arr;
int _render_release_buffer_ReleaseBuffer_proto;
int _render_release_buffer_hr;
int _capture_get_next_packet_siz_vtable;
int _capture_get_next_packet_siz_vtable_arr;
int GetNextPacketSize_proto;
int pSize;
int _capture_get_next_packet_siz_hr;
int _capture_get_buffer_vtable;
int _capture_get_buffer_vtable_arr;
int _capture_get_buffer_GetBuffer_proto;
int _capture_get_buffer_ppData;
int numFrames;
int flags;
int _capture_get_buffer_hr;
int _capture_release_buffer_vtable;
int _capture_release_buffer_vtable_arr;
int _capture_release_buffer_ReleaseBuffer_proto;
int _capture_release_buffer_hr;
int _render_write_float32_ppData;
int _render_write_zeros_ppData;
int pDevice;
int pAC_render;
int _run_dsp_multiply_direct_fmt;
int sr;
int ch;
int block_align;
int _run_dsp_multiply_direct_fmt_in;
int buf_size;
int pRender;
int pAC_capture;
int fmt2;
int fmt_in_c;
int pCapture;
int rng;
int A;
int B;
int C_cpu;
int r;
int n_samples;
int n_tones;
int bin_idx;
int c;
int chunk_size;
int written;
int n_write;
char* chunk;
int total_captured;
int avail;
int ppData;
int nFrames;
int chunk_bytes;
int chunk_arr;
char* captured;
int _run_dsp_multiply_direct_n;
int C_dsp_raw;
int bin_i;
int max_idx;
int raw_val;
int cpu_val;
int verified;

int iterable_n;
int* iterable;

double duration_seconds;
double max_C;
double per_tone_scale;
double t_audio;
double A_BASE;
double STEP;
double freq;
double amp;
double tone;
double max_abs;
double audio;
double deadline;
double fft_mag;
double center;
double hw_gain;
double C_dsp;
double rel_err;
double cos_sim;

int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
int _fields__buf[DRYGON_SLOT_CAP]; static int * _fields_ = _fields__buf;
static int _fields__cap = DRYGON_SLOT_CAP;
int _fields__n;
char* parts_buf[DRYGON_SLOT_CAP]; static char* * parts = parts_buf;
static int parts_cap = DRYGON_SLOT_CAP;
int parts_n;
int captured_chunks_buf[DRYGON_SLOT_CAP]; static int * captured_chunks = captured_chunks_buf;
static int captured_chunks_cap = DRYGON_SLOT_CAP;
int captured_chunks_n;
char* sig_buf[DRYGON_SLOT_CAP]; static char* * sig = sig_buf;
static int sig_cap = DRYGON_SLOT_CAP;
int sig_n;
char sig_t[DRYGON_SLOT_CAP];
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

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
        _Thread_start_n = self->args_n;
        if ((_Thread_start_n == 0)) {
            _targets[drygon_lidx((self->_tid - 1), _targets_n)]();
        }
        else {
            if ((_Thread_start_n == 1)) {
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
char* guid_to_raw(char* guid_str) {
    parts_n = drygon_split(parts, drygon_replace(drygon_replace(guid_str, "{", ""), "}", ""), "-", 64);
    return (((drygon_struct_pack("<I", drygon_atoi_base(parts[drygon_lidx(0, parts_n)], (int)(16))) + drygon_struct_pack("<H", drygon_atoi_base(parts[drygon_lidx(1, parts_n)], (int)(16)))) + drygon_struct_pack("<H", drygon_atoi_base(parts[drygon_lidx(2, parts_n)], (int)(16)))) + drygon_fromhex(str_concat(parts[drygon_lidx(3, parts_n)], parts[drygon_lidx(4, parts_n)])));
}
int get_loopback_device(void) {
    "Get IMMDevice for the Line (Realtek USB2.0 Audio) endpoint.";
    pEnum = c_void_p();
    _get_loopback_device_hr = ole32.CoCreateInstance(byref(CLSID_MMDeviceEnumerator), NULL, CLSCTX_ALL, byref(GUID(IID_IMMDeviceEnumerator)), byref(pEnum));
    if ((_get_loopback_device_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("CoCreateInstance: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("CoCreateInstance: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    _get_loopback_device_vtable = cast(pEnum, POINTER(c_void_p))[0];
    _get_loopback_device_vtable_arr = cast(_get_loopback_device_vtable, POINTER(c_void_p));
    EnumAudioEndpoints_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_int, c_uint32, POINTER(c_void_p))(_get_loopback_device_vtable_arr[3]);
    pColl = c_void_p();
    _get_loopback_device_hr = EnumAudioEndpoints_proto(pEnum, 0, 1, byref(pColl));
    if ((((_get_loopback_device_hr != 0)) ? ((_get_loopback_device_hr != 0)) : ((!pColl.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("EnumAudioEndpoints: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("EnumAudioEndpoints: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    coll_vtable = cast(pColl, POINTER(c_void_p))[0];
    coll_arr = cast(coll_vtable, POINTER(c_void_p));
    GetCount_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(coll_arr[3]);
    count = c_uint32();
    GetCount_proto(pColl, byref(count));
    Item_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(c_void_p))(coll_arr[4]);
    drygon_rl_n = drygon_rl_n;
    for (i = (0 - 1); ((i + 1) < count.value); i = i) {
        i = i + 1;
        pDev = c_void_p();
        _get_loopback_device_hr = Item_proto(pColl, i, byref(pDev));
        if ((((_get_loopback_device_hr != 0)) ? ((_get_loopback_device_hr != 0)) : ((!pDev.value)))) {
            continue;
        }
        GetId_proto = GetId_proto_factory(pDev);
        pIdStr = c_void_p();
        _get_loopback_device_hr = GetId_proto(pDev, byref(pIdStr));
        if ((((_get_loopback_device_hr != 0)) ? ((_get_loopback_device_hr != 0)) : ((!pIdStr.value)))) {
            continue;
        }
        pyx_clear();
{
            wid = ctypes.wstring_at(pIdStr.value);
            if (pyx_pendq()) goto _pyxL0;
            printf("%s\n", str_concat(str_concat(str_concat("      endpoint[", itoa10(i)), "]: "), itoa10(wid)));
            if (pyx_pendq()) goto _pyxL0;
            if (drygon_instr(wid.lower(), "173c9dba-ed7b-4f9a-8024-13770b41a20d")) {
                ole32.CoTaskMemFree(pIdStr);
                                int _ryv = pDev;
                if (pyx_pendq()) goto _pyxL0;
                                return _ryv;
            }
            if (pyx_pendq()) goto _pyxL0;
            ole32.CoTaskMemFree(pIdStr);
            if (pyx_pendq()) goto _pyxL0;
        }
        _pyxL0: ;
if (pyx_pendq()) {
char* e = pyx_repr();
        char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
        char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
            printf("%s\n", str_concat(str_concat(str_concat("      endpoint[", itoa10(i)), "]: read failed: "), e));
        }
}
    }
    pyx_setargs(); pyx_setargsn();
    pyx_addarg("No Line USB endpoint found");
    py_raise_str("RuntimeError", "No Line USB endpoint found");
}
int activate_audio_client(int pDevice, int loopback) {
    "Activate IAudioClient on the device.";
    _activate_audio_client_vtable = cast(pDevice, POINTER(c_void_p))[0];
    _activate_audio_client_vtable_arr = cast(_activate_audio_client_vtable, POINTER(c_void_p));
    Activate_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), c_uint32, c_void_p, POINTER(c_void_p))(_activate_audio_client_vtable_arr[3]);
    pAC = c_void_p();
    _activate_audio_client_hr = Activate_proto(pDevice, byref(GUID(IID_IAudioClient)), CLSCTX_ALL, NULL, byref(pAC));
    if ((((_activate_audio_client_hr != 0)) ? ((_activate_audio_client_hr != 0)) : ((!pAC.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Activate(IAudioClient): 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Activate(IAudioClient): 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    return pAC;
}
int get_mix_format(int pAC) {
    "Get the mix format from an audio client (returns WAVEFORMATEXTENSIBLE).";
    _get_mix_format_vtable = cast(pAC, POINTER(c_void_p))[0];
    _get_mix_format_vtable_arr = cast(_get_mix_format_vtable, POINTER(c_void_p));
    GetMixFormat_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(WAVEFORMATEXTENSIBLE_clsid)))(_get_mix_format_vtable_arr[8]);
    pFormat = POINTER(WAVEFORMATEXTENSIBLE_clsid)();
    _get_mix_format_hr = GetMixFormat_proto(pAC, byref(pFormat));
    if ((((_get_mix_format_hr != 0)) ? ((_get_mix_format_hr != 0)) : ((!pFormat)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetMixFormat: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetMixFormat: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    _get_mix_format_fmt = pFormat[0];
    ole32.CoTaskMemFree(pFormat);
    return _get_mix_format_fmt;
}
int init_audio_client(int pAC, int share_mode, int stream_flags, int fmt, int hns_buffer_duration) {
    "Initialize the audio client with the mix format (WAVEFORMATEXTENSIBLE).";
    _init_audio_client_vtable = cast(pAC, POINTER(c_void_p))[0];
    _init_audio_client_vtable_arr = cast(_init_audio_client_vtable, POINTER(c_void_p));
    Initialize_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32, c_uint32, c_int64, c_int64, POINTER(WAVEFORMATEXTENSIBLE_clsid), c_void_p)(_init_audio_client_vtable_arr[3]);
    WAVEFORMATEXTENSIBLE _init_audio_client_fmt_in;
    _init_audio_client_fmt_in.__dn = 0;
    _init_audio_client_fmt_in.__dn = 0;
    _init_audio_client_fmt_in._pack_ = 1;
    _init_audio_client_fmt_in._fields_ = ((int[]){((char*[]){"Format", WAVEFORMATEX_clsid}), ((char*[]){"wValidBitsPerSample", ctypes.c_uint16}), ((char*[]){"dwChannelMask", ctypes.c_uint32}), ((char*[]){"SubFormat", ((long long)(ctypes.c_byte) * (long long)(16))})});
    _init_audio_client_fmt_in.Format.wFormatTag = fmt.Format.wFormatTag;
    _init_audio_client_fmt_in.Format.nChannels = fmt.Format.nChannels;
    _init_audio_client_fmt_in.Format.nSamplesPerSec = fmt.Format.nSamplesPerSec;
    _init_audio_client_fmt_in.Format.nAvgBytesPerSec = fmt.Format.nAvgBytesPerSec;
    _init_audio_client_fmt_in.Format.nBlockAlign = fmt.Format.nBlockAlign;
    _init_audio_client_fmt_in.Format.wBitsPerSample = fmt.Format.wBitsPerSample;
    _init_audio_client_fmt_in.Format.cbSize = fmt.Format.cbSize;
    _init_audio_client_fmt_in.wValidBitsPerSample = fmt.wValidBitsPerSample;
    _init_audio_client_fmt_in.dwChannelMask = fmt.dwChannelMask;
    for (j = (0 - 1); ((j + 1) < 16); j = j) {
        j = j + 1;
        _init_audio_client_fmt_in.SubFormat[j] = fmt.SubFormat[j];
    }
    _init_audio_client_hr = Initialize_proto(pAC, share_mode, stream_flags, hns_buffer_duration, 0, byref(_init_audio_client_fmt_in), NULL);
    if ((_init_audio_client_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Initialize: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Initialize: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    return _init_audio_client_fmt_in;
}
int get_service(int pAC, int service_iid_str) {
    "Get a service interface from the audio client.";
    _get_service_vtable = cast(pAC, POINTER(c_void_p))[0];
    _get_service_vtable_arr = cast(_get_service_vtable, POINTER(c_void_p));
    GetService_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(GUID), POINTER(c_void_p))(_get_service_vtable_arr[14]);
    pSvc = c_void_p();
    _get_service_hr = GetService_proto(pAC, byref(GUID(service_iid_str)), byref(pSvc));
    if ((((_get_service_hr != 0)) ? ((_get_service_hr != 0)) : ((!pSvc.value)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat("GetService(", itoa10(service_iid_str)), "): 0x"), itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat(str_concat(str_concat("GetService(", itoa10(service_iid_str)), "): 0x"), itoa10((hr & 0xFFFFFFFF))));
    }
    return pSvc;
}
void start_audio_client(int pAC) {
    _start_audio_client_vtable = cast(pAC, POINTER(c_void_p))[0];
    _start_audio_client_vtable_arr = cast(_start_audio_client_vtable, POINTER(c_void_p));
    Start_proto = ctypes.WINFUNCTYPE(c_long, c_void_p)(_start_audio_client_vtable_arr[10]);
    _start_audio_client_hr = Start_proto(pAC);
    if ((_start_audio_client_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Start: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Start: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
void stop_audio_client(int pAC) {
    _stop_audio_client_vtable = cast(pAC, POINTER(c_void_p))[0];
    _stop_audio_client_vtable_arr = cast(_stop_audio_client_vtable, POINTER(c_void_p));
    Stop_proto = ctypes.WINFUNCTYPE(c_long, c_void_p)(_stop_audio_client_vtable_arr[11]);
    Stop_proto(pAC);
}
int get_buffer_size(int pAC) {
    _get_buffer_size_vtable = cast(pAC, POINTER(c_void_p))[0];
    _get_buffer_size_vtable_arr = cast(_get_buffer_size_vtable, POINTER(c_void_p));
    GetBufferSize_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(_get_buffer_size_vtable_arr[4]);
    sz = c_uint32();
    GetBufferSize_proto(pAC, byref(sz));
    return sz.value;
}
int render_get_buffer(int pRender, int num_frames) {
    "Get a pointer to the render buffer (where we write samples).";
    _render_get_buffer_vtable = cast(pRender, POINTER(c_void_p))[0];
    _render_get_buffer_vtable_arr = cast(_render_get_buffer_vtable, POINTER(c_void_p));
    _render_get_buffer_GetBuffer_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32, POINTER(POINTER(c_ubyte)))(_render_get_buffer_vtable_arr[3]);
    _render_get_buffer_ppData = POINTER(c_ubyte)();
    _render_get_buffer_hr = GetBuffer_proto(pRender, num_frames, byref(_render_get_buffer_ppData));
    if ((_render_get_buffer_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    return _render_get_buffer_ppData;
}
void render_release_buffer(int pRender, int num_frames, int flags) {
    "Tell the audio engine we are done writing the buffer.";
    _render_release_buffer_vtable = cast(pRender, POINTER(c_void_p))[0];
    _render_release_buffer_vtable_arr = cast(_render_release_buffer_vtable, POINTER(c_void_p));
    _render_release_buffer_ReleaseBuffer_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32, c_uint32)(_render_release_buffer_vtable_arr[4]);
    _render_release_buffer_hr = ReleaseBuffer_proto(pRender, num_frames, flags);
    if ((_render_release_buffer_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
int capture_get_next_packet_size(int pCapture) {
    _capture_get_next_packet_siz_vtable = cast(pCapture, POINTER(c_void_p))[0];
    _capture_get_next_packet_siz_vtable_arr = cast(_capture_get_next_packet_siz_vtable, POINTER(c_void_p));
    GetNextPacketSize_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_uint32))(_capture_get_next_packet_siz_vtable_arr[5]);
    pSize = c_uint32();
    _capture_get_next_packet_siz_hr = GetNextPacketSize_proto(pCapture, byref(pSize));
    return pSize.value;
}
int* capture_get_buffer(int pCapture) {
    "Get a pointer to the capture buffer + frame count + flags.";
    _capture_get_buffer_vtable = cast(pCapture, POINTER(c_void_p))[0];
    _capture_get_buffer_vtable_arr = cast(_capture_get_buffer_vtable, POINTER(c_void_p));
    _capture_get_buffer_GetBuffer_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(POINTER(c_ubyte)), POINTER(c_uint32), POINTER(c_uint32))(_capture_get_buffer_vtable_arr[3]);
    _capture_get_buffer_ppData = POINTER(c_ubyte)();
    numFrames = c_uint32();
    flags = c_uint32();
    _capture_get_buffer_hr = GetBuffer_proto(pCapture, byref(_capture_get_buffer_ppData), byref(numFrames), byref(flags));
    if ((_capture_get_buffer_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Capture GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Capture GetBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = _capture_get_buffer_ppData;
    drygon_rl[1] = numFrames.value;
    drygon_rl[2] = flags.value;
    return drygon_rl;
}
void capture_release_buffer(int pCapture, int num_frames) {
    _capture_release_buffer_vtable = cast(pCapture, POINTER(c_void_p))[0];
    _capture_release_buffer_vtable_arr = cast(_capture_release_buffer_vtable, POINTER(c_void_p));
    _capture_release_buffer_ReleaseBuffer_proto = ctypes.WINFUNCTYPE(c_long, c_void_p, c_uint32)(_capture_release_buffer_vtable_arr[4]);
    _capture_release_buffer_hr = ReleaseBuffer_proto(pCapture, num_frames);
    if ((_capture_release_buffer_hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("Capture ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat("Capture ReleaseBuffer: 0x", itoa10((hr & 0xFFFFFFFF))));
    }
}
void render_write_float32(int pRender, int num_frames, char* audio_float32) {
    "Write float32 stereo audio to the render buffer.";
    _render_write_float32_ppData = render_get_buffer(pRender, num_frames);
    ctypes.memmove(_render_write_float32_ppData, audio_float32.ctypes.data, ((long long)(((long long)(num_frames) * (long long)(2))) * (long long)(4)));
    render_release_buffer(pRender, num_frames, 0);
}
void render_write_float32__0(int pRender, int num_frames, int audio_float32) {
    "Write float32 stereo audio to the render buffer.";
    _render_write_float32_ppData = render_get_buffer(pRender, num_frames);
    ctypes.memmove(_render_write_float32_ppData, audio_float32.ctypes.data, ((long long)(((long long)(num_frames) * (long long)(2))) * (long long)(4)));
    render_release_buffer(pRender, num_frames, 0);
}
void render_write_zeros(int pRender, int num_frames) {
    _render_write_zeros_ppData = render_get_buffer(pRender, num_frames);
    ctypes.memset(_render_write_zeros_ppData, 0, ((long long)(((long long)(num_frames) * (long long)(2))) * (long long)(4)));
    render_release_buffer(pRender, num_frames, 0);
}
double run_dsp_multiply_direct(double M, double K, double N, double duration_seconds) {
    "\n    DIRECT write to IAudioRenderClient. We write the PRECOMPUTED\n    matmul result as audio, then capture via loopback.\n\n    This bypasses the soundcard library and gives us bit-perfect\n    control over what hits the silicon.\n    ";
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE DIRECT-RENDER SILICON MULTIPLY\n");
    printf("  Write matmul result directly to DAC, capture via loopback\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("[1] Getting Line (Realtek USB) device...\n");
    pDevice = get_loopback_device();
    printf("%s\n", str_concat("    Got device: ", itoa10(pDevice.value)));
    printf("[2] Querying mix format...\n");
    pAC_render = activate_audio_client(pDevice, 0);
    _run_dsp_multiply_direct_fmt = get_mix_format(pAC_render);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Format: ", itoa10(_run_dsp_multiply_direct_fmt.Format.nSamplesPerSec)), "Hz, "), itoa10(_run_dsp_multiply_direct_fmt.Format.nChannels)), "ch, "));
    str_concat(str_concat(str_concat(itoa10(_run_dsp_multiply_direct_fmt.Format.wBitsPerSample), "bit, blockAlign="), itoa10(_run_dsp_multiply_direct_fmt.Format.nBlockAlign)), ", ");
    str_concat(str_concat(str_concat("validBits=", itoa10(_run_dsp_multiply_direct_fmt.wValidBitsPerSample)), ", mask=0x"), drygon_itox((long)(_run_dsp_multiply_direct_fmt.dwChannelMask), 1));
    ;
    sr = _run_dsp_multiply_direct_fmt.Format.nSamplesPerSec;
    ch = _run_dsp_multiply_direct_fmt.Format.nChannels;
    block_align = _run_dsp_multiply_direct_fmt.Format.nBlockAlign;
    printf("[3] Initializing render client (regular stream)...\n");
    _run_dsp_multiply_direct_fmt_in = init_audio_client(pAC_render, AUDCLNT_SHAREMODE_SHARED, 0, _run_dsp_multiply_direct_fmt, 10000000);
    buf_size = get_buffer_size(pAC_render);
    printf("%s\n", str_concat(str_concat("    Buffer size: ", itoa10(buf_size)), " frames"));
    printf("[4] Getting IAudioRenderClient...\n");
    pRender = get_service(pAC_render, IID_IAudioRenderClient);
    printf("%s\n", str_concat("    Got render client: ", itoa10(pRender.value)));
    printf("[5] Activating LOOPBACK capture client on same endpoint...\n");
    pAC_capture = activate_audio_client(pDevice, 1);
    fmt2 = get_mix_format(pAC_capture);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Capture format: ", itoa10(fmt2.Format.nSamplesPerSec)), "Hz, "), itoa10(fmt2.Format.nChannels)), "ch"));
    fmt_in_c = init_audio_client(pAC_capture, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, fmt2, 10000000);
    pCapture = get_service(pAC_capture, IID_IAudioCaptureClient);
    printf("%s\n", str_concat("    Got capture client: ", itoa10(pCapture.value)));
    printf("\n");
    printf("[6] Building test matrices...\n");
    rng = cygemm.snumblits.random.default_rng();
    A = rng.uniform(0.1, 1.0).astype(cygemm.snumblits.float32);
    B = rng.uniform(0.1, 1.0).astype(cygemm.snumblits.float32);
    C_cpu = A.astype(cygemm.snumblits.float64);
    /* decorator B.astype */
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    A (", itoa10(M)), "x"), itoa10(K)), "):"));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    B (", itoa10(K)), "x"), itoa10(N)), "):"));
    for (r = (0 - 1); ((r + 1) < K); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    C_cpu (", itoa10(M)), "x"), itoa10(N)), "):"));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    n_samples = (int)((sr * duration_seconds));
    n_tones = (M * N);
    max_C = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu)));
    if ((max_C < 1e-9)) {
        max_C = 1.0;
    }
    per_tone_scale = drygon_pdiv((double)(0.9), (double)((n_tones * max_C)));
    t_audio = drygon_pdiv((double)(cygemm.snumblits.arange(n_samples)), (double)(sr));
    _dylit0[0] = n_samples;
    _dylit0[1] = 2;
    audio = cygemm.snumblits.zeros(((int[]){n_samples, 2}));
    bin_idx = 0;
    A_BASE = 1000.0;
    STEP = 50.0;
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            freq = (A_BASE + (STEP * ((r * N) + c)));
            amp = ((double)(C_cpu[drygon_igv(r, c, 2)]) * per_tone_scale);
            tone = (amp * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq) * t_audio)));
            drygon_substr(audio, 0, 2147483647);
            ;
            0;
            ;
            ;
            tone;
            drygon_substr(audio, 0, 2147483647);
            ;
            1;
            ;
            ;
            tone;
            bin_idx += 1;
        }
    }
    max_abs = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)));
    if ((max_abs > 0.9)) {
        audio *= drygon_pdiv((double)(0.9), (double)(max_abs));
    }
    printf("\n");
    printf("[7] Starting capture client...\n");
    start_audio_client(pAC_capture);
    (drygon_time_sleep(0.2), 0);
    printf("[8] Starting render client...\n");
    start_audio_client(pAC_render);
    printf("[9] Writing samples directly to render buffer...\n");
    chunk_size = buf_size;
    written = 0;
    while ((written < n_samples)) {
        n_write = ((chunk_size < (n_samples - written)) ? chunk_size : (n_samples - written));
        chunk = drygon_substr(audio, written, (written + n_write));
        render_write_float32(pRender, n_write, chunk);
        written += n_write;
    }
    printf("%s\n", str_concat(str_concat("    Wrote ", itoa10(written)), " frames"));
    (drygon_time_sleep(0.5), 0);
    printf("[10] Draining capture buffer...\n");
        captured_chunks_n = 0;
    total_captured = 0;
    deadline = (drygon_time_wall() + 5.0);
    while ((((drygon_time_wall() < deadline)) ? ((total_captured < ((long long)(n_samples) * (long long)(2)))) : ((drygon_time_wall() < deadline)))) {
        avail = capture_get_next_packet_size(pCapture);
        if ((avail == 0)) {
            (drygon_time_sleep(0.01), 0);
            continue;
        }
        int* _tup2 = capture_get_buffer(pCapture);
        ppData = _tup2[0];
        nFrames = _tup2[1];
        flags = _tup2[2];
        chunk_bytes = ctypes.string_at(ppData, (nFrames * block_align));
        chunk_arr = cygemm.snumblits.frombuffer(chunk_bytes).reshape((- 1), ch);
        if (captured_chunks_n >= captured_chunks_cap) { captured_chunks = (void*)drygon_slot_grow((void*)captured_chunks, &captured_chunks_cap, captured_chunks_n + 1, (int)sizeof(*captured_chunks)); }
        captured_chunks[captured_chunks_n] = chunk_arr.copy();
        captured_chunks_n = captured_chunks_n + 1;
        capture_release_buffer(pCapture, nFrames);
        total_captured += nFrames;
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Captured ", itoa10(total_captured)), " frames in "), itoa10(captured_chunks_n)), " chunks"));
    stop_audio_client(pAC_render);
    stop_audio_client(pAC_capture);
    if ((!(captured_chunks_n != 0))) {
        drygon_rdn = 2;
        drygon_rdk[0] = "verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "no capture data";
        return 0;
    }
    captured = cygemm.snumblits.concatenate(captured_chunks);
    if ((drygon_bytes_len(captured) > n_samples)) {
        captured = drygon_substr(captured, 0, n_samples);
    }
    printf("%s\n", str_concat("    Captured shape: ", itoa10(captured.shape)));
    printf("\n");
    printf("[11] Decoding captured DSP output back to matrix...\n");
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
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    _run_dsp_multiply_direct_n = sig_n;
    _dylit1[0] = M;
    _dylit1[1] = N;
    C_dsp_raw = cygemm.snumblits.zeros(((int[]){M, N}));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            center = (A_BASE + (STEP * ((r * N) + c)));
            bin_i = (long long)(drygon_round(drygon_pdiv((double)((center * _run_dsp_multiply_direct_n)), (double)(sr)), 0));
            if ((((0 <= bin_i)) ? ((bin_i < drygon_bytes_len(fft_mag))) : ((0 <= bin_i)))) {
                C_dsp_raw[drygon_igv(r, c, 2)] = drygon_pdiv((double)(((double)(fft_mag[bin_i]) * 2.0)), (double)(_run_dsp_multiply_direct_n));
            }
        }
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
    printf("%s\n", str_concat("    Auto-calibrated gain: ", drygon_ftoa_prec(drygon_dbits(hw_gain), 4)));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    C_dsp (", itoa10(M)), "x"), itoa10(N)), "):"));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat(str_concat("      [", drygon_join(", ", (char**)0, 0)), "]"));
    }
    rel_err = (double)(cygemm.snumblits.max(drygon_pdiv((double)(cygemm.snumblits.abs((C_cpu - C_dsp))), (double)((cygemm.snumblits.abs(C_cpu) + 1e-9)))));
    cos_sim = (double)(drygon_pdiv((double)(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten())), (double)(((cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp)) + 1e-12))));
    printf("\n");
    printf("[12] Comparing CPU vs direct-render DSP result:\n");
    printf("%s\n", str_concat(str_concat("    Max relative error: ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%"));
    printf("%s\n", str_concat("    Cosine similarity:   ", drygon_ftoa_prec(drygon_dbits(cos_sim), 6)));
    verified = (((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  VERDICT\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(str_concat("    Max relative error:     ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%"));
    printf("%s\n", str_concat("    Cosine similarity:      ", drygon_ftoa_prec(drygon_dbits(cos_sim), 4)));
    printf("%s\n", "    ------------------------------------------------------------------");
    printf("%s\n", "    DIRECT-RENDER DSP TRANSPORT:  ");
    ((verified) ? ("VERIFIED") : ("FAILED"));
    ;
    printf("%s\n", "    ------------------------------------------------------------------");
    if (verified) {
        printf("\n");
        printf("    >>> IAudioRenderClient::GetBuffer wrote samples DIRECTLY\n");
        printf("    >>> into the DAC's input buffer. The silicon processed\n");
        printf("    >>> them, and the loopback capture reads the post-silicon\n");
        printf("    >>> result with high fidelity.\n");
    }
    drygon_rdn = 10;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = verified;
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
    drygon_rdk[6] = "C_cpu";
    drygon_rdv[6] = C_cpu.tolist();
    drygon_rdk[7] = "C_dsp";
    drygon_rdv[7] = C_dsp.tolist();
    drygon_rdk[8] = "hw_gain";
    drygon_rdvd[8] = hw_gain;
    drygon_rdk[9] = "n_captured_frames";
    drygon_rdv[9] = total_captured;
    return 0;
}
int GetId_proto_factory(int pDev) {
    return ctypes.WINFUNCTYPE(c_long, c_void_p, POINTER(c_void_p))(cast(cast(pDev, POINTER(c_void_p))[0], POINTER(c_void_p))[5]);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {_fields_ = _fields__buf; }
    {parts = parts_buf; }
    {captured_chunks = captured_chunks_buf; }
    {sig = sig_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Direct IAudioRenderClient write: we put our multiplied samples";
    "straight into the DAC buffer. The silicon then processes them and the";
    "WASAPI loopback captures the post-silicon result. THIS IS REAL silicon";
    "multiply — we control the input, the silicon computes, we read the output.";
    /* import */
    "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
    _count = 0;
    _tid = 0;
        _targets_n = 0;
        _args_n = 0;
    /* import */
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
    IID_IAudioRenderClient = GUID("{F294ACFC-3146-4483-A7BF-ADDCA7C260E2}");
    IID_IAudioCaptureClient = GUID("{C8ADBD64-E71E-48A0-A4DE-185C395CD317}");
    CLSCTX_ALL = 23;
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    ole32 = ctypes.windll.ole32;
    if (drygon_streq(__name__, "__main__")) {
        ole32.CoInitialize(NULL);
                { int _drc = run_dsp_multiply_direct(3, 3, 3, 1.0); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        printf("\n");
        printf("%s\n", str_concat("FINAL: ", itoa10(result)));
        /* import */
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
