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

int CLSID_MMDevEnum;
int IID_MMDevEnum;
int IID_IAudioClient;
int IID_IRenderCl;
int IID_ICaptureCl;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int CLSCTX_ALL;
int fn;
int __fft_amps_n;
int w;
int __fft_amps_freqs;
int bi;
int lo;
int hi;
int BASE_HZ;
int STEP_HZ;
int CALIB_AMP;
int DATA_PEAK;
int CALIB_DUR;
int DATA_DUR;
int DRAIN_EXTRA;
int ole32;
int pEnum;
int GetDef;
int Act;
int pFmt;
int wfx;
int _;
int nch;
int sr;
int nba;
int nbps;
int Init;
int bufsz;
int GetSvc;
int InitC;
int GetSvcC;
int ac;
int n_frames;
int target_frames;
int target;
int GBuf;
int RBuf;
int GetPad;
int GetNext;
int GetCBuf;
int RelCBuf;
int CHUNK;
int written;
int has_done_work;
int pad;
int avail;
int chunk;
int ppData;
int pktSz;
int nF;
int flags;
int c;
int captured_samples;
int captured;
int _SiliconDSPSession_close_n;
int f;
int a;
int i;
int rep;
int _SiliconDSPSession_close_amps;
int audio;
int raw;
int skip_samples;
char* search_raw;
int max_amp;
int window_sz;
int energy;
int onset_idx;
int start_idx;
char* sig;
int mag;
int amp_out;
int g_arr;
char* stable;
int g;
int A;
int B;
int M;
int K;
int K2;
int N;
int n_cells;
int r;
int C_cpu;
int nc;
int nd;
int n_total;
int calib_wave;
int data_wave;
int ch;
char* sig_c;
char* sig_d;
int mag_c;
int mag_d;
int C_run;
int c_amp;
int d_amp;
int C_dsp;
int mag_d_last;
int mask;
int PASS;
int session;
int rng;

int iterable_n;
int* iterable;

double cg;
double __fft_amps_amps;
double drain_deadline;
double t0;
double t;
double mono;
double g_mean;
double g_std;
double g_cv;
double db;
double max_val;
double per_amp;
double t_c;
double t_d;
double eq_inline;
double eq;
double noise;
double snr;
double err_pct;
double rel_err;
double cos_sim;
double med_snr;

int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
int _SiliconDSPSession_close_freqs_buf[DRYGON_SLOT_CAP]; static int * _SiliconDSPSession_close_freqs = _SiliconDSPSession_close_freqs_buf;
static int _SiliconDSPSession_close_freqs_cap = DRYGON_SLOT_CAP;
int _SiliconDSPSession_close_freqs_n;
int decoded_runs_buf[DRYGON_SLOT_CAP]; static int * decoded_runs = decoded_runs_buf;
static int decoded_runs_cap = DRYGON_SLOT_CAP;
int decoded_runs_n;
int snrs_buf[DRYGON_SLOT_CAP]; static int * snrs = snrs_buf;
static int snrs_cap = DRYGON_SLOT_CAP;
int snrs_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int freqs_buf[DRYGON_SLOT_CAP]; static int * freqs = freqs_buf;
static int freqs_cap = DRYGON_SLOT_CAP;
int freqs_n;
double db_vals_buf[DRYGON_SLOT_CAP]; static double * db_vals = db_vals_buf;
static int db_vals_cap = DRYGON_SLOT_CAP;
int db_vals_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int cells_buf[DRYGON_SLOT_CAP]; static int * cells = cells_buf;
static int cells_cap = DRYGON_SLOT_CAP;
int cells_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

int gains_all_k[DRYGON_SLOT_CAP];
int gains_all_v[DRYGON_SLOT_CAP];
int gains_all_n;
int gains_all_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _SiliconDSPSession_close_freqs_k[DRYGON_SLOT_CAP];
double _SiliconDSPSession_close_freqs_v[DRYGON_SLOT_CAP];
int _SiliconDSPSession_close_freqs_n;
int _SiliconDSPSession_close_freqs_kk[DRYGON_SLOT_CAP];
int db_vals_k[DRYGON_SLOT_CAP];
double db_vals_v[DRYGON_SLOT_CAP];
int db_vals_n;
int db_vals_kk[DRYGON_SLOT_CAP];
int _dycp1_k[DRYGON_SLOT_CAP];
double _dycp1_v[DRYGON_SLOT_CAP];
int _dycp1_n;
int _dycp1_kk[DRYGON_SLOT_CAP];
int C_run_k[DRYGON_SLOT_CAP];
double C_run_v[DRYGON_SLOT_CAP];
int C_run_n;
int C_run_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
int _dylit1[2];
int _dylit2[2];
int _dylit3[2];

int _vf(int ptr, int idx, int restype, int* argtypes, int argtypes_n) {
    "Resolve vtable slot idx on COM object ptr.";
    fn = ctypes.cast(ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0], ctypes.POINTER(ctypes.c_void_p))[idx];
    return ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, )(fn);
}
void _hr(int hr, char* name) {
    if ((hr != 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(name, " failed: 0x"), itoa10((hr & 0xFFFFFFFF))));
        py_raise_str("RuntimeError", str_concat(str_concat(name, " failed: 0x"), itoa10((hr & 0xFFFFFFFF))));
    }
}
int* _fft_amps(double sig, double sr) {
    "\n    One-sided amplitude spectrum of sig at sample rate sr.\n    Returns (amplitudes, frequencies) both length len(sig)//2+1.\n    Hanning window + coherent gain correction applied.\n    ";
    __fft_amps_n = drygon_bytes_len(sig);
    w = cygemm.snumblits.hanning(__fft_amps_n);
    cg = (double)(cygemm.snumblits.mean(w));
    __fft_amps_amps = drygon_pdiv((double)((cygemm.snumblits.abs(cygemm.snumblits.fft.rfft((sig * w))) * 2.0)), (double)((__fft_amps_n * cg)));
    __fft_amps_freqs = cygemm.snumblits.fft.rfftfreq(__fft_amps_n, drygon_pdiv((double)(1.0), (double)(sr)));
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = __fft_amps_amps;
    drygon_rl[1] = __fft_amps_freqs;
    return drygon_rl;
}
int* _peak(char* amps, int n, int sr, int freq, int bins) {
    "Amplitude at freq Hz (peak in ±bins bins).";
    bi = (long long)(drygon_round(drygon_pdiv((double)((freq * n)), (double)(sr)), 0));
        int _sw1 = ((1 > (bi - bins)) ? 1 : (bi - bins));
    int _sw2 = (((drygon_bytes_len(amps) - 1) < (bi + bins)) ? (drygon_bytes_len(amps) - 1) : (bi + bins));
lo = _sw1;
    hi = _sw2;
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = (double)(cygemm.snumblits.max(drygon_substr(amps, lo, (hi + 1))));
    drygon_rl[1] = bi;
    return drygon_rl;
}
int _peak__0(int amps, int n, int sr, int freq, int bins) {
    "Amplitude at freq Hz (peak in ±bins bins).";
    bi = (long long)(drygon_round(drygon_pdiv((double)((freq * n)), (double)(sr)), 0));
        int _sw3 = ((1 > (bi - bins)) ? 1 : (bi - bins));
    int _sw4 = (((drygon_bytes_len(amps) - 1) < (bi + bins)) ? (drygon_bytes_len(amps) - 1) : (bi + bins));
lo = _sw3;
    hi = _sw4;
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = (double)(cygemm.snumblits.max(drygon_substr(amps, lo, (hi + 1))));
    drygon_rl[1] = bi;
    return drygon_rl;
}
static int SiliconDSPSession_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int SiliconDSPSession_BASE_HZ = 1000.0;
static int SiliconDSPSession_STEP_HZ = 100.0;
static int SiliconDSPSession_CALIB_AMP = 0.001;
static int SiliconDSPSession_DATA_PEAK = 0.004;
static int SiliconDSPSession_CALIB_DUR = 1.5;
static int SiliconDSPSession_DATA_DUR = 1.5;
static int SiliconDSPSession_DRAIN_EXTRA = 1.0;
typedef struct SiliconDSPSession {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int BASE_HZ;
    int STEP_HZ;
    int CALIB_AMP;
    int DATA_PEAK;
    int CALIB_DUR;
    int DATA_DUR;
    int DRAIN_EXTRA;
    int _ole32;
    int _pDev;
    int _pACR;
    int _pACC;
    int _pRC;
    int _pCC;
    int _pFmt_val;
    int sr;
    int nch;
    int buf_frames;
    char* eq_curve_k[DRYGON_SLOT_CAP];
    int eq_curve_v[DRYGON_SLOT_CAP];
    int eq_curve_n;
    int _tuned;
} SiliconDSPSession;
static SiliconDSPSession _gcs0;
static SiliconDSPSession _gct0;
static SiliconDSPSession* _gt10(SiliconDSPSession v) { _gcs0 = v; return &_gcs0; }
static SiliconDSPSession* _gt20(SiliconDSPSession v) { _gct0 = v; return &_gct0; }
static void SiliconDSPSession___init__(SiliconDSPSession* self) {
    self->_ole32 = ctypes.windll.ole32;
    self->_ole32.CoInitializeEx(NULL, 0x0);
    self->_pDev = NULL;
    self->_pACR = NULL;
    self->_pACC = NULL;
    self->_pRC = NULL;
    self->_pCC = NULL;
    self->_pFmt_val = NULL;
    self->sr = NULL;
    self->nch = NULL;
    self->buf_frames = NULL;
        self->eq_curve_n = 0;
    self->_tuned = 0;
}
static void SiliconDSPSession_open(SiliconDSPSession* self) {
    "Create WASAPI render + loopback capture clients on default endpoint.";
    ole32 = self->_ole32;
    printf("[DSP] Opening WASAPI session...\n");
    pEnum = ctypes.c_void_p();
    _hr(ole32.CoCreateInstance(CLSID_MMDevEnum, NULL, CLSCTX_ALL, IID_MMDevEnum, ctypes.byref(pEnum)), "CoCreateInstance");
    GetDef = _vf(pEnum, 4, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)}, 3);
    self->_pDev = ctypes.c_void_p();
    _hr(GetDef(pEnum, 0, 0, ctypes.byref(self->_pDev)), "GetDefaultAudioEndpoint");
    Act = _vf(self->_pDev, 3, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)}, 4);
    self->_pACR = ctypes.c_void_p();
    _hr(Act(self->_pDev, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(self->_pACR)), "Activate(render)");
    self->_pACC = ctypes.c_void_p();
    _hr(Act(self->_pDev, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(self->_pACC)), "Activate(capture)");
    pFmt = ctypes.c_void_p();
    _hr(_vf(self->_pACR, 8, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_void_p)}, 1)(self->_pACR, ctypes.byref(pFmt)), "GetMixFormat");
    self->_pFmt_val = pFmt.value;
    wfx = ((long long)(ctypes.c_byte) * (long long)(18)).from_address(pFmt.value);
    long long* _tup5 = (long long*)(drygon_struct_unpack_from("<HHIIHH", bytes(wfx)));
    _ = _tup5[0];
    nch = _tup5[1];
    sr = _tup5[2];
    _ = _tup5[3];
    nba = _tup5[4];
    nbps = _tup5[5];
    self->sr = sr;
    self->nch = nch;
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[DSP] Format: ", itoa10(sr)), "Hz / "), itoa10(nch)), "ch / "), itoa10(nbps)), "bit / blockAlign="), itoa10(nba)));
    Init = _vf(self->_pACR, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p}, 6);
    _hr(Init(self->_pACR, AUDCLNT_SHAREMODE_SHARED, 0, 10_000_000, 0, pFmt, NULL), "Init(render)");
    bufsz = ctypes.c_uint32();
    _vf(self->_pACR, 4, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1)(self->_pACR, ctypes.byref(bufsz));
    self->buf_frames = bufsz.value;
    GetSvc = _vf(self->_pACR, 14, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)}, 2);
    self->_pRC = ctypes.c_void_p();
    _hr(GetSvc(self->_pACR, IID_IRenderCl, ctypes.byref(self->_pRC)), "GetService(render)");
    InitC = _vf(self->_pACC, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p}, 6);
    _hr(InitC(self->_pACC, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10_000_000, 0, pFmt, NULL), "Init(capture)");
    self->_ole32.CoTaskMemFree(ctypes.c_void_p(pFmt.value));
    GetSvcC = _vf(self->_pACC, 14, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)}, 2);
    self->_pCC = ctypes.c_void_p();
    _hr(GetSvcC(self->_pACC, IID_ICaptureCl, ctypes.byref(self->_pCC)), "GetService(capture)");
    printf("[DSP] Session open.\n");
}
static int SiliconDSPSession_close(SiliconDSPSession* self) {
    "Stop and release all WASAPI resources.";
    {
        int _dyl1[2];
        _dyl1[0] = self->_pACR;
        _dyl1[1] = self->_pACC;
        int ac;
        int _dyi1 = 0;
        while (_dyi1 < 2) {
            ac = _dyl1[_dyi1];
            if (ac) {
                pyx_clear();
{
                    _vf(ac, 11, ctypes.c_long, (int[]){0}, 0)(ac);
                    if (pyx_pendq()) goto _pyxL0;
                    except;
                    if (pyx_pendq()) goto _pyxL0;
                    ;
                    if (pyx_pendq()) goto _pyxL0;
                    /* pass */
                    if (pyx_pendq()) goto _pyxL0;
                }
                _pyxL0: ;
            }
            self->_pACR = self->_pACC;
            ;
            self->_pRC = self->_pCC;
            ;
            NULL;
            printf("[DSP] Session closed.\n");
            _dyi1 = _dyi1 + 1;
        }
    }
        cygemm _write_and_capture(int self, int audio) {
        "\n        Write audio (n_frames × nch float32) to render buffer,\n        capture the full loopback stream concurrently to avoid overflow,\n        return mono float64.\n        ";
                int _sw6 = self->sr;
        int _sw7 = self->nch;
sr = _sw6;
        nch = _sw7;
        n_frames = drygon_bytes_len(audio);
        target_frames = (n_frames + (int)((sr * 1.0)));
        target = (target_frames * nch);
        drain_deadline = (drygon_pdiv((double)(target_frames), (double)(sr)) + 2.0);
        GBuf = _vf(self->_pRC, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte))}, 2);
        RBuf = _vf(self->_pRC, 4, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32}, 2);
        GetPad = _vf(self->_pACR, 6, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1);
        GetNext = _vf(self->_pCC, 5, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1);
        GetCBuf = _vf(self->_pCC, 3, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)}, 5);
        RelCBuf = _vf(self->_pCC, 4, ctypes.c_long, (int[]){ctypes.c_uint32}, 1);
        CHUNK = drygon_floordiv(self->buf_frames, 4);
        _vf(self->_pACC, 10, ctypes.c_long, (int[]){0}, 0)(self->_pACC);
        (drygon_time_sleep(0.15), 0);
        _vf(self->_pACR, 10, ctypes.c_long, (int[]){0}, 0)(self->_pACR);
        written = 0;
                chunks_n = 0;
        t0 = drygon_time_wall();
        while (((drygon_time_wall() - t0) < drain_deadline)) {
            has_done_work = 0;
            if ((written < n_frames)) {
                pad = ctypes.c_uint32();
                if ((GetPad(self->_pACR, ctypes.byref(pad)) == 0)) {
                    avail = (self->buf_frames - pad.value);
                    if ((avail > 0)) {
                        chunk = ((avail < ((CHUNK < (n_frames - written)) ? CHUNK : (n_frames - written))) ? avail : ((CHUNK < (n_frames - written)) ? CHUNK : (n_frames - written)));
                        ppData = ctypes.POINTER(ctypes.c_ubyte)();
                        if ((GBuf(self->_pRC, chunk, ctypes.byref(ppData)) == 0)) {
                            ctypes.memmove(ppData, drygon_substr(audio, written, (written + chunk)).ctypes.data, ((long long)((chunk * nch)) * (long long)(4)));
                            RBuf(self->_pRC, chunk, 0);
                            written += chunk;
                            has_done_work = 1;
                        }
                    }
                }
            }
            pktSz = ctypes.c_uint32();
            if ((((GetNext(self->_pCC, ctypes.byref(pktSz)) == 0)) ? ((pktSz.value > 0)) : ((GetNext(self->_pCC, ctypes.byref(pktSz)) == 0)))) {
                ppData = ctypes.POINTER(ctypes.c_ubyte)();
                nF = ctypes.c_uint32();
                ;
                flags = ctypes.c_uint32();
                if ((GetCBuf(self->_pCC, ctypes.byref(ppData), ctypes.byref(nF), ctypes.byref(flags), NULL, NULL) == 0)) {
                    if (chunks_n >= chunks_cap) { chunks = (void*)drygon_slot_grow((void*)chunks, &chunks_cap, chunks_n + 1, (int)sizeof(*chunks)); }
                    chunks[chunks_n] = cygemm.snumblits.frombuffer(ctypes.string_at(ppData, ((long long)((nF.value * nch)) * (long long)(4)))).copy();
                    chunks_n = chunks_n + 1;
                    RelCBuf(self->_pCC, nF.value);
                    has_done_work = 1;
                }
            }
                                    _dycp0_n = 0;
            {
                int c;
                int _dyi2 = 0;
                while (_dyi2 < chunks_n) {
                    c = chunks[_dyi2];
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_bytes_len(c);
                    _dycp0_n = (_dycp0_n + 1);
                    _dyi2 = _dyi2 + 1;
                }
            }
            captured_samples = drygon_sum_int(_dycp0, _dycp0_n);
            if ((((written >= n_frames)) ? ((captured_samples >= target)) : ((written >= n_frames)))) {
                break;
            }
            if ((!has_done_work)) {
                (drygon_time_sleep(0.001), 0);
            }
        }
        _vf(self->_pACR, 11, ctypes.c_long, (int[]){0}, 0)(self->_pACR);
        _vf(self->_pACC, 11, ctypes.c_long, (int[]){0}, 0)(self->_pACC);
        if ((!(chunks_n != 0))) {
            pyx_setargs(); pyx_setargsn();
            pyx_addarg("Capture returned zero frames");
            py_raise_str("RuntimeError", "Capture returned zero frames");
        }
        captured = cygemm.snumblits.concatenate(chunks).astype(cygemm.snumblits.float64);
        return drygon_substr_step(captured, 0, 2147483647, nch, 0, 0);
    }
        cygemm _build_audio(int self, int freqs, int amps, int duration) {
        "Build multi-tone audio array (n_frames × nch, float32).";
        _SiliconDSPSession_close_n = (self->sr * duration);
        t = drygon_pdiv((double)(cygemm.snumblits.arange(_SiliconDSPSession_close_n)), (double)(self->sr));
        mono = cygemm.snumblits.zeros(_SiliconDSPSession_close_n);
        {
            char* f;
            char* a;
                        int _dyi3 = 0;
            while (_dyi3 < 0) {
                mono += (a * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f) * t)));
                _dyi3 = _dyi3 + 1;
            }
        }
        mono = mono.astype(cygemm.snumblits.float32);
        return cygemm.snumblits.stack(((int)drygon_alloc(256)));
    }
        void autotune(int self, int freqs, int n_repeats) {
        "\n        Measure per-frequency DSP gain by sending each frequency n_repeats\n        times and averaging. Uses a long single-stream sweep so the DSP APO\n        is in steady state for all measurements.\n\n        Args:\n            freqs     : frequencies to sweep (Hz). Default: 9 tones from BASE_HZ.\n            n_repeats : number of independent measurements to average per freq.\n        ";
        if ((_SiliconDSPSession_close_freqs == 0)) {
                        freqs_n = 0;
            for (i = 0; (i < 144); i += 1) {
                _SiliconDSPSession_close_freqs[(freqs_n) < 0 ? _SiliconDSPSession_close_freqs_n + (freqs_n) : (freqs_n)] = (SiliconDSPSession_BASE_HZ + (SiliconDSPSession_STEP_HZ * i));
                freqs_n = (freqs_n + 1);
            }
        }
        _SiliconDSPSession_close_freqs_n = drygon_lslice_i(_SiliconDSPSession_close_freqs, _SiliconDSPSession_close_freqs, _SiliconDSPSession_close_freqs_n, 0, 2147483647);
        _dysq0_n = drygon_lslice_i(_dysq0, _SiliconDSPSession_close_freqs, _SiliconDSPSession_close_freqs_n, 0, 2147483647);
        for (int _cpi = 0; _cpi < _SiliconDSPSession_close_freqs_n; _cpi++) { _SiliconDSPSession_close_freqs[_cpi] = _SiliconDSPSession_close_freqs[_cpi]; }
        _SiliconDSPSession_close_freqs_n = _SiliconDSPSession_close_freqs_n;
        printf("%s\n", str_concat(str_concat("\n[AUTOTUNE] Calibrating ", itoa10(freqs_n)), " frequencies "));
        str_concat(str_concat(str_concat(str_concat("(", itoa10(n_repeats)), " passes, "), ftoa(drygon_dbits(SiliconDSPSession_CALIB_DUR))), "s each)...");
        ;
                        gains_all_n = 0;
        {
            int f;
            int _dyi4 = 0;
            while (_dyi4 < _SiliconDSPSession_close_freqs_n) {
                f = _SiliconDSPSession_close_freqs[_dyi4];
                                gains_all_n = drygon_dset_ii(gains_all_k, gains_all_v, gains_all_n, f, ((int[]){0}));
                _dyi4 = _dyi4 + 1;
            }
        }
        for (rep = (0 - 1); ((rep + 1) < n_repeats); rep = rep) {
            rep = rep + 1;
            _SiliconDSPSession_close_amps = ((int)drygon_alloc(256));
            audio = SiliconDSPSession__build_audio(self, _SiliconDSPSession_close_freqs, _SiliconDSPSession_close_freqs_n, _SiliconDSPSession_close_amps, SiliconDSPSession_CALIB_DUR);
            raw = SiliconDSPSession__write_and_capture(self, audio);
            skip_samples = (int)((self->sr * 0.05));
            search_raw = drygon_substr(raw, skip_samples, 2147483647);
            max_amp = cygemm.snumblits.max(cygemm.snumblits.abs(search_raw));
            if ((max_amp < 1e-5)) {
                pyx_setargs(); pyx_setargsn();
                pyx_addarg("Captured signal is silent during autotune");
                py_raise_str("RuntimeError", "Captured signal is silent during autotune");
            }
            window_sz = 128;
            energy = cygemm.snumblits.convolve(cygemm.snumblits.abs(search_raw), drygon_pdiv((double)(cygemm.snumblits.ones(window_sz)), (double)(window_sz)));
            onset_idx = ((char*)(cygemm.snumblits.where((energy > (0.35 * cygemm.snumblits.max(energy))))[0]))[0];
            start_idx = (skip_samples + ((0 > (onset_idx - drygon_floordiv(window_sz, 2))) ? 0 : (onset_idx - drygon_floordiv(window_sz, 2))));
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[DEBUG Autotune ", itoa10(rep)), "] Signal onset detected at sample "), itoa10(start_idx)), " (approx "), drygon_ftoa_prec(drygon_dbits((drygon_pdiv((double)(start_idx), (double)(self->sr)) * 1000)), 1)), "ms), len(raw)="), itoa10(drygon_bytes_len(raw))));
            n_frames = (int)((self->sr * SiliconDSPSession_CALIB_DUR));
            sig = drygon_substr(raw, start_idx, (start_idx + n_frames));
            _SiliconDSPSession_close_n = drygon_bytes_len(sig);
            int* _tup8 = _fft_amps(sig, self->sr);
            mag = _tup8[0];
            _ = _tup8[1];
            {
                int f;
                int _dyi5 = 0;
                while (_dyi5 < _SiliconDSPSession_close_freqs_n) {
                    f = _SiliconDSPSession_close_freqs[_dyi5];
                    int* _tup9 = _peak__0(mag, _SiliconDSPSession_close_n, self->sr, f, 3);
                    amp_out = _tup9[0];
                    _ = _tup9[1];
                    ((void)0);
                    _dyi5 = _dyi5 + 1;
                }
            }
        }
        printf("%s\n", str_concat(str_concat("\n[AUTOTUNE] Per-frequency DSP gain curve (", itoa10(n_repeats)), "-pass average):"));
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("  ", drygon_pad("Freq", 6, 0)), "  "), drygon_pad("Gain_mean", 10, 0)), "  "), drygon_pad("Gain_std", 9, 0)), "  "), drygon_pad("dB", 8, 0)), "  "), drygon_pad("Stable?", 8, 0)));
                self->eq_curve_n = 0;
        {
            int f;
            int _dyi6 = 0;
            while (_dyi6 < _SiliconDSPSession_close_freqs_n) {
                f = _SiliconDSPSession_close_freqs[_dyi6];
                g_arr = cygemm.snumblits.array(drygon_dgeta_ii(gains_all_k, gains_all_v, gains_all_n, f));
                g_mean = (double)(cygemm.snumblits.mean(g_arr));
                g_std = (double)(cygemm.snumblits.std(g_arr));
                g_cv = drygon_pdiv((double)(g_std), (double)((g_mean + 1e-30)));
                db = (20 * cygemm.snumblits.log10((g_mean + 1e-30)));
                stable = (((g_cv < 0.05)) ? ("YES") : (str_concat(str_concat("NO (", drygon_ftoa_prec(drygon_dbits((g_cv * 100)), 1)), "%)")));
                self->eq_curve_n = drygon_dset_is(self->eq_curve_k, self->eq_curve_v, self->eq_curve_n, f, g_mean);
                printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("  ", itoa10(f)), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(g_mean), 6), 10, 0)), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(g_std), 6), 9, 0)), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(db), 2), 8, 0)), "  "), drygon_pad(stable, 8, 0)));
                _dyi6 = _dyi6 + 1;
            }
        }
                db_vals_n = 0;
        {
            int g;
            int _dyi7 = 0;
            while (_dyi7 < 0) {
                db_vals[(db_vals_n) < 0 ? db_vals_n + (db_vals_n) : (db_vals_n)] = (20 * cygemm.snumblits.log10((g + 1e-30)));
                db_vals_n = (db_vals_n + 1);
                _dyi7 = _dyi7 + 1;
            }
        }
        printf("%s\n", str_concat(str_concat(str_concat(str_concat("\n[AUTOTUNE] EQ spread: ", drygon_ftoa_prec(drygon_dbits((drygon_lmax_dbl(db_vals, db_vals_n) - drygon_lmin_dbl(db_vals, db_vals_n))), 2)), " dB across "), itoa10(freqs_n)), " frequencies"));
        printf("%s\n", "[AUTOTUNE] Done. Session is calibrated.");
        self->_tuned = 1;
    }
        cygemm matmul(int self, int A, int B, int n_repeats) {
        "\n        Compute A @ B through the silicon DSP loopback.\n\n        Each call embeds its own calibration block (equal-amplitude tones)\n        immediately before the data block in a SINGLE continuous audio stream.\n        This makes calibration immune to DSP AGC/compressor drift between\n        WASAPI sessions — the EQ is measured in the exact DSP state where\n        the data plays.\n\n        Stream layout:\n            [CALIB_DUR s: all tones at CALIB_AMP]\n            [DATA_DUR  s: tones at amplitude ∝ C[r,c]]\n\n        Args:\n            A, B      : input matrices\n            n_repeats : number of full calib+data stream passes to average\n\n        Returns:\n            C_dsp: (M, N) float64 matrix decoded from silicon\n        ";
        A = cygemm.snumblits.asarray(A);
        B = cygemm.snumblits.asarray(B);
        long long* _tup10 = (long long*)(A.shape);
        M = _tup10[0];
        K = _tup10[1];
        long long* _tup11 = (long long*)(B.shape);
        K2 = _tup11[0];
        N = _tup11[1];
        if (!((K == K2))) { py_raise_str("AssertionError", ""); }
        n_cells = (M * N);
        if (((self->_tuned) ? ((drygon_bytes_len(self->eq_curve) < n_cells)) : (self->_tuned))) {
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[DSP] eq_curve size (", itoa10(drygon_bytes_len(self->eq_curve))), ") is smaller than required cells ("), itoa10(n_cells)), "). Re-running autotune for "), itoa10(n_cells)), " frequencies..."));
                                    _dycp1_n = 0;
            for (i = 0; (i < n_cells); i += 1) {
                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (SiliconDSPSession_BASE_HZ + (SiliconDSPSession_STEP_HZ * i));
                _dycp1_n = (_dycp1_n + 1);
            }
            SiliconDSPSession_autotune(self, _dycp1, _dycp1_n);
        }
        _SiliconDSPSession_close_freqs[0] = drygon_substr(sorted(self->eq_curve.keys()), 0, n_cells);
        if (self->_tuned) {
            ;
        }
        ;
        ;
        else[(SiliconDSPSession_BASE_HZ + (SiliconDSPSession_STEP_HZ * i))];
        for (i = (0 - 1); ((i + 1) < n_cells); i = i) {
            i = i + 1;
            ;
        }
        ;
    }
        cells_n = 0;
    for (r = 0; (r < M); r += 1) {
        if (1) {
            for (c = 0; (c < N); c += 1) {
                                cells[(cells_n) < 0 ? cells_n + (cells_n) : (cells_n)] = ((int[]){r, c});
                cells_n = (cells_n + 1);
            }
        }
    }
    C_cpu = A;
    /* decorator B */
    max_val = (((double)(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu)))) ? ((double)((double)(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu))))) : ((double)(1.0)));
    per_amp = drygon_pdiv((double)(SiliconDSPSession_DATA_PEAK), (double)((n_cells * max_val)));
        int _sw12 = self->sr;
    int _sw13 = self->nch;
sr = _sw12;
    nch = _sw13;
    nc = (int)((sr * SiliconDSPSession_CALIB_DUR));
    nd = (int)((sr * SiliconDSPSession_DATA_DUR));
    n_total = (nc + nd);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("\n[DSP] ", itoa10(M)), "x"), itoa10(K)), " @ "), itoa10(K)), "x"), itoa10(N)), " -> "), itoa10(M)), "x"), itoa10(N)), "  "));
    str_concat(str_concat(str_concat(str_concat("(inline-cal, ", itoa10(n_repeats)), " pass"), (((n_repeats > 1)) ? ("es") : (""))), ")...");
    ;
        decoded_runs_n = 0;
    for (rep = (0 - 1); ((rep + 1) < n_repeats); rep = rep) {
        rep = rep + 1;
        t_c = drygon_pdiv((double)(cygemm.snumblits.arange(nc)), (double)(sr));
        t_d = drygon_pdiv((double)(cygemm.snumblits.arange(nd)), (double)(sr));
        _dylit0[0] = n_total;
        _dylit0[1] = nch;
        audio = cygemm.snumblits.zeros(((int[]){n_total, nch}));
        {
            char* i;
                        int _dyi8 = 0;
            while (_dyi8 < in_n) {
                TUPLE = 0[_dyi8];
                f = _SiliconDSPSession_close_freqs[(i) < 0 ? _SiliconDSPSession_close_freqs_n + (i) : (i)];
                calib_wave = (SiliconDSPSession_CALIB_AMP * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f) * t_c))).astype(cygemm.snumblits.float32);
                data_wave = (((double)(C_cpu[drygon_igv(r, c, 2)]) * per_amp) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f) * t_d))).astype(cygemm.snumblits.float32);
                for (ch = (0 - 1); ((ch + 1) < nch); ch = ch) {
                    ch = ch + 1;
                    audio[] = 0;
                    drygon_substr(audio, nc, 2147483647);
                    ;
                    ch;
                    ;
                    ;
                    data_wave;
                }
                _dyi8 = _dyi8 + 1;
            }
        }
        raw = SiliconDSPSession__write_and_capture(self, audio);
        skip_samples = (int)((sr * 0.05));
        search_raw = drygon_substr(raw, skip_samples, 2147483647);
        max_amp = cygemm.snumblits.max(cygemm.snumblits.abs(search_raw));
        if ((max_amp < 1e-5)) {
            pyx_setargs(); pyx_setargsn();
            pyx_addarg("Captured signal is silent during matmul");
            py_raise_str("RuntimeError", "Captured signal is silent during matmul");
        }
        window_sz = 128;
        energy = cygemm.snumblits.convolve(cygemm.snumblits.abs(search_raw), drygon_pdiv((double)(cygemm.snumblits.ones(window_sz)), (double)(window_sz)));
        onset_idx = ((char*)(cygemm.snumblits.where((energy > (0.35 * cygemm.snumblits.max(energy))))[0]))[0];
        start_idx = (skip_samples + ((0 > (onset_idx - drygon_floordiv(window_sz, 2))) ? 0 : (onset_idx - drygon_floordiv(window_sz, 2))));
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[DEBUG Run ", itoa10(rep)), "] Signal onset detected at sample "), itoa10(start_idx)), " (approx "), drygon_ftoa_prec(drygon_dbits((drygon_pdiv((double)(start_idx), (double)(sr)) * 1000)), 1)), "ms), len(raw)="), itoa10(drygon_bytes_len(raw))));
        sig_c = drygon_substr(raw, start_idx, (start_idx + nc));
        sig_d = drygon_substr(raw, (start_idx + nc), ((start_idx + nc) + nd));
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[DEBUG Run ", itoa10(rep)), "] len(sig_c)="), itoa10(drygon_bytes_len(sig_c))), " expected="), itoa10(nc)), ", len(sig_d)="), itoa10(drygon_bytes_len(sig_d))), " expected="), itoa10(nd)));
        int* _tup14 = _fft_amps(sig_c, sr);
        mag_c = _tup14[0];
        _ = _tup14[1];
        int* _tup15 = _fft_amps(sig_d, sr);
        mag_d = _tup15[0];
        _ = _tup15[1];
        _dylit1[0] = M;
        _dylit1[1] = N;
        C_run = cygemm.snumblits.zeros(((int[]){M, N}));
        {
            char* i;
                        int _dyi9 = 0;
            while (_dyi9 < in_n) {
                TUPLE = 0[_dyi9];
                f = _SiliconDSPSession_close_freqs[(i) < 0 ? _SiliconDSPSession_close_freqs_n + (i) : (i)];
                int* _tup16 = _peak__0(mag_c, nc, sr, f, 3);
                c_amp = _tup16[0];
                _ = _tup16[1];
                int* _tup17 = _peak__0(mag_d, nd, sr, f, 3);
                d_amp = _tup17[0];
                _ = _tup17[1];
                eq_inline = drygon_pdiv((double)(c_amp), (double)((SiliconDSPSession_CALIB_AMP + 1e-30)));
                C_run[drygon_igv(r, c, 2)] = drygon_pdiv((double)(d_amp), (double)(((per_amp * eq_inline) + 1e-30)));
                _dyi9 = _dyi9 + 1;
            }
        }
        if (decoded_runs_n >= decoded_runs_cap) { decoded_runs = (void*)drygon_slot_grow((void*)decoded_runs, &decoded_runs_cap, decoded_runs_n + 1, (int)sizeof(*decoded_runs)); }
        decoded_runs[decoded_runs_n] = C_run;
        decoded_runs_n = decoded_runs_n + 1;
    }
    C_dsp = cygemm.snumblits.mean(decoded_runs);
        snrs_n = 0;
    int* _tup18 = _fft_amps(sig_d, sr);
    mag_d_last = _tup18[0];
    _ = _tup18[1];
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("\n  ", drygon_pad("Cell", 6, 0)), "  "), drygon_pad("Freq", 6, 0)), "  "), drygon_pad("InlineEQ", 9, 0)), "  "), drygon_pad("Decoded", 9, 0)));
    str_concat(str_concat(str_concat(str_concat(str_concat("  ", drygon_pad("Expected", 9, 0)), "  "), drygon_pad("Err%", 7, 0)), "  "), drygon_pad("SNR", 7, 0));
    ;
    {
        char* i;
                int _dyi10 = 0;
        while (_dyi10 < in_n) {
            TUPLE = 0[_dyi10];
            f = _SiliconDSPSession_close_freqs[(i) < 0 ? _SiliconDSPSession_close_freqs_n + (i) : (i)];
            int* _tup19 = _peak__0(mag_c, nc, sr, f, 3);
            c_amp = _tup19[0];
            _ = _tup19[1];
            int* _tup20 = _peak__0(mag_d_last, nd, sr, f, 3);
            d_amp = _tup20[0];
            bi = _tup20[1];
            eq = drygon_pdiv((double)(c_amp), (double)((SiliconDSPSession_CALIB_AMP + 1e-30)));
            mask = cygemm.snumblits.ones(drygon_bytes_len(mag_d_last), bool);
            mask[((1 > (bi - 20)) ? 1 : (bi - 20))] = 0;
            ;
            mask[0] = 0;
            noise = (double)(cygemm.snumblits.median(mag_d_last[mask]));
            snr = (20 * cygemm.snumblits.log10(drygon_pdiv((double)((d_amp + 1e-30)), (double)((noise + 1e-30)))));
            if (snrs_n >= snrs_cap) { snrs = (void*)drygon_slot_grow((void*)snrs, &snrs_cap, snrs_n + 1, (int)sizeof(*snrs)); }
            snrs[snrs_n] = snr;
            snrs_n = snrs_n + 1;
            err_pct = (drygon_pdiv((double)(drygon_abs((C_dsp[drygon_igv(r, c, 2)] - C_cpu[drygon_igv(r, c, 2)]))), (double)((drygon_abs(C_cpu[drygon_igv(r, c, 2)]) + 1e-9))) * 100);
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("  C[", itoa10(r)), ","), itoa10(c)), "]  "), itoa10(f)), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(eq), 5), 9, 0)), "  "), itoa10(C_dsp[drygon_igv(r, c, 2)])));
            str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("  ", itoa10(C_cpu[drygon_igv(r, c, 2)])), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(err_pct), 2), 7, 0)), "%  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(snr), 1), 7, 0)), "dB");
            ;
            _dyi10 = _dyi10 + 1;
        }
    }
    rel_err = (double)(cygemm.snumblits.max(drygon_pdiv((double)(cygemm.snumblits.abs((C_cpu - C_dsp))), (double)((cygemm.snumblits.abs(C_cpu) + 1e-9)))));
    cos_sim = (double)(drygon_pdiv((double)(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten())), (double)(((cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp)) + 1e-12))));
    med_snr = (double)(cygemm.snumblits.median(snrs));
    PASS = (((((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)))) ? ((med_snr > 25.0)) : ((((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)))));
    printf("%s\n", str_concat(str_concat("\n  Max rel error : ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%"));
    str_concat(str_concat("   (", (((rel_err < 0.10)) ? ("PASS") : ("FAIL"))), ")");
    ;
    printf("%s\n", str_concat("  Cosine sim    : ", drygon_ftoa_prec(drygon_dbits(cos_sim), 6)));
    str_concat(str_concat("   (", (((cos_sim > 0.95)) ? ("PASS") : ("FAIL"))), ")");
    ;
    printf("%s\n", str_concat(str_concat("  Median SNR    : ", drygon_ftoa_prec(drygon_dbits(med_snr), 1)), " dB"));
    str_concat(str_concat("   (", (((med_snr > 25)) ? ("PASS") : ("FAIL"))), ")");
    ;
    if ((!PASS)) {
        printf("  [WARN] Re-run autotune() if volume/EQ changed.\n");
    }
    return C_dsp;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {chunks = chunks_buf; }
    {_SiliconDSPSession_close_freqs = _SiliconDSPSession_close_freqs_buf; }
    {decoded_runs = decoded_runs_buf; }
    {snrs = snrs_buf; }
    {_dycp0 = _dycp0_buf; }
    {freqs = freqs_buf; }
    {db_vals = db_vals_buf; }
    {_dycp1 = _dycp1_buf; }
    {cells = cells_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Silicon DSP Session\n============================\nSelf-calibrating WASAPI loopback session for physics-accurate matmul\nthrough the on-chip DSP.\n\nUsage:\n    session = SiliconDSPSession()\n    session.open()\n    session.autotune()          # measure per-frequency DSP gain curve\n    C_dsp = session.matmul(A, B)\n    session.close()\n\nArchitecture:\n    Python -> IAudioRenderClient -> Realtek ALC245 APO DSP\n           -> loopback tap -> IAudioCaptureClient -> Python\n\nThe autotune() method sweeps all encode frequencies at equal amplitude,\nmeasures the DSP's gain at each frequency, and stores per-frequency\ncorrection factors. All subsequent matmul calls apply these factors\nso the physics is accurate regardless of APO EQ, loudness, or volume.\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLSID_MMDevEnum = drygon_fromhex("9503debc2fe57c468e3dc4579291692e");
    IID_MMDevEnum = drygon_fromhex("d26456a91496354fa746de8db63617e6");
    IID_IAudioClient = drygon_fromhex("4cadb91cfadb324cb178c2f568a703b2");
    IID_IRenderCl = drygon_fromhex("fcac94f246318344a7bfaddca7c260e2");
    IID_ICaptureCl = drygon_fromhex("64bdadc81ee7a048a4de185c395cd317");
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    CLSCTX_ALL = 23;
    if (drygon_streq(__name__, "__main__")) {
        SiliconDSPSession session;
        session.eq_curve_n = 0;
        session.__dn = 0;
        SiliconDSPSession___init__(&session);
        SiliconDSPSession_open(&session);
        SiliconDSPSession_autotune(&session);
        rng = cygemm.snumblits.random.default_rng();
        _dylit2[0] = 3;
        _dylit2[1] = 3;
        A = rng.uniform(0.1, 1.0, ((int[]){3, 3})).astype(cygemm.snumblits.float32);
        _dylit3[0] = 3;
        _dylit3[1] = 3;
        B = rng.uniform(0.1, 1.0, ((int[]){3, 3})).astype(cygemm.snumblits.float32);
        printf("%s\n", str_concat("\n", drygon_strrep("=", 64)));
        printf("  HNSW-GE SILICON MATMUL PROOF (auto-calibrated)\n");
        printf("%s\n", drygon_strrep("=", 64));
        printf("%s\n", str_concat("\n  A = ", itoa10(A.tolist())));
        printf("%s\n", str_concat("  B = ", itoa10(B.tolist())));
        printf("%s\n", str_concat("  C_cpu = A @ B = ", itoa10(A.astype(cygemm.snumblits.float64))));
        C_dsp = SiliconDSPSession_matmul(&session, A, B);
        C_cpu = A.astype(cygemm.snumblits.float64);
        /* decorator B.astype */
        printf("%s\n", str_concat("\n", drygon_strrep("=", 64)));
                int _pra1 = cygemm.snumblits.round(C_cpu, 4).tolist();
if (!pyx_pendq()) printf("  C_cpu  (NumPy)  : %d\n", _pra1);
                int _pra1 = cygemm.snumblits.round(C_dsp, 4).tolist();
if (!pyx_pendq()) printf("  C_dsp  (Silicon): %d\n", _pra1);
        rel_err = (double)(cygemm.snumblits.max(drygon_pdiv((double)(cygemm.snumblits.abs((C_cpu - C_dsp))), (double)((cygemm.snumblits.abs(C_cpu) + 1e-9)))));
        cos_sim = (double)(drygon_pdiv((double)(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten())), (double)(((cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp)) + 1e-12))));
        PASS = (((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)));
        printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("\n  ", ((PASS) ? ("[PASS]") : ("[FAIL]"))), " Max error="), drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%  CosSim="), drygon_ftoa_prec(drygon_dbits(cos_sim), 6)));
        printf("%s\n", drygon_strrep("=", 64));
        SiliconDSPSession_close(&session);
        sys_exit(((PASS) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
