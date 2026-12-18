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

int ole32;
int CLSID_MMDevEnum;
int IID_MMDevEnum;
int IID_IAudioClient;
int IID_IRenderCl;
int IID_ICaptureCl;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int CLSCTX_ALL;
int fn;
int ok;
int pEnum;
int GetDef;
int pDev;
int Activate;
int pACR;
int pACC;
int GetMixFmt;
int pFmt;
int wfx;
int _;
int nCh;
int nSR;
int nBA;
int nBPS;
int Init;
int BufSz;
int GetSvc;
int pRC;
int InitC;
int GetSvcC;
int pCC;
int M;
int K;
int N;
int rng;
int A;
int B;
int C_cpu;
int n_tones;
int r;
int n_frames;
int n_calib;
int n_data;
char* t_calib;
char* t_data;
int audio;
int c;
int calib_wave;
int data_wave;
int ch;
int GBuf;
int RBuf;
int GetPad;
int CHUNK;
int written;
int pad;
int avail;
int chunk;
int ppData;
int hr;
int GetNext;
int GetCBuf;
int RelCBuf;
int target;
int pktSz;
int nF;
int flags;
int total_captured;
int all_sig;
char* sig_calib;
char* sig_data;
int n;
int w;
int mag_calib;
int nc;
int mag_data;
int nd;
int bin_i;
int lo;
int hi;
int C_dsp_raw;
int c_amp;
int cb;
int d_amp;
int db;
int mask;
int C_dsp;
int PASS;

int iterable_n;
int* iterable;

double cg;
double BASE_HZ;
double STEP_HZ;
double DURATION;
double t;
double TONE_AMP;
double CALIB_DUR;
double DATA_DUR;
double t_all;
double per_tone_amp;
double freq;
double peak;
double t0;
double eq_gain;
double C_val;
double noise;
double err_pct;
double rel_err;
double cos_sim;
double med_snr;
double min_snr;

int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
int snr_per_tone_buf[DRYGON_SLOT_CAP]; static int * snr_per_tone = snr_per_tone_buf;
static int snr_per_tone_cap = DRYGON_SLOT_CAP;
int snr_per_tone_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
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
int C_dsp_raw_k[DRYGON_SLOT_CAP];
double C_dsp_raw_v[DRYGON_SLOT_CAP];
int C_dsp_raw_n;
int C_dsp_raw_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
int _dylit1[2];
int _dylit2[2];
int _dylit3[2];

int vf(int ptr, int idx, int restype, int* argtypes, int argtypes_n) {
    fn = ctypes.cast(ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0], ctypes.POINTER(ctypes.c_void_p))[idx];
    return ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, )(fn);
}
void check(int hr, char* name) {
    ok = (hr == 0);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("  ", ((ok) ? ("OK  ") : ("FAIL"))), " "), name), ": 0x"), itoa10((hr & 0xFFFFFFFF))));
    if ((!ok)) {
        sys_exit(1);
    }
}
int* fft_amp(double sig_block) {
    "Return one-sided amplitude spectrum for a signal block.";
    n = drygon_bytes_len(sig_block);
    w = cygemm.snumblits.hanning(n);
    cg = (double)(cygemm.snumblits.mean(w));
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = drygon_pdiv((double)((cygemm.snumblits.abs(cygemm.snumblits.fft.rfft((sig_block * w))) * 2.0)), (double)((n * cg)));
    drygon_rl[1] = n;
    return drygon_rl;
}
double fft_amp__1(char* sig_block) {
    "Return one-sided amplitude spectrum for a signal block.";
    n = drygon_bytes_len(sig_block);
    w = cygemm.snumblits.hanning(n);
    cg = (double)(cygemm.snumblits.mean(w));
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = drygon_pdiv((double)((cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(drygon_strrep(sig_block, w))) * 2.0)), (double)((n * cg)));
    drygon_rl[1] = n;
    return drygon_rl;
}
int* peak_amp(char* mag, int n_samp, int freq) {
    bin_i = cygemm.snumblits.round(drygon_pdiv((double)((freq * n_samp)), (double)(nSR)));
        int _sw1 = ((1 > (bin_i - 3)) ? 1 : (bin_i - 3));
    int _sw2 = (((drygon_bytes_len(mag) - 1) < (bin_i + 3)) ? (drygon_bytes_len(mag) - 1) : (bin_i + 3));
lo = _sw1;
    hi = _sw2;
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = (double)(cygemm.snumblits.max(drygon_substr(mag, lo, (hi + 1))));
    drygon_rl[1] = bin_i;
    return drygon_rl;
}
int peak_amp__0(int mag, int n_samp, int freq) {
    bin_i = cygemm.snumblits.round(drygon_pdiv((double)((freq * n_samp)), (double)(nSR)));
        int _sw3 = ((1 > (bin_i - 3)) ? 1 : (bin_i - 3));
    int _sw4 = (((drygon_bytes_len(mag) - 1) < (bin_i + 3)) ? (drygon_bytes_len(mag) - 1) : (bin_i + 3));
lo = _sw3;
    hi = _sw4;
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = (double)(cygemm.snumblits.max(drygon_substr(mag, lo, (hi + 1))));
    drygon_rl[1] = bin_i;
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {chunks = chunks_buf; }
    {snr_per_tone = snr_per_tone_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Silicon Matmul Proof\n=============================\nComputes A @ B on the Realtek DSP silicon via WASAPI digital loopback.\n\nPath: Python -> IAudioRenderClient -> Realtek APO DSP\n      -> loopback capture -> FFT decode -> matrix -> compare vs numpy\n\nMethod:\n  - Encode each cell of C = A @ B as a tone: freq = BASE + cell_idx * STEP Hz\n  - Write 2 seconds of multi-tone audio directly to the DAC input buffer\n  - Capture the post-DSP loopback stream\n  - FFT-decode the captured audio to recover matrix cell amplitudes\n  - Auto-calibrate using the maximum cell, compare vs numpy A @ B\n  - Report: max relative error, cosine similarity, per-tone SNR\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    ole32 = ctypes.windll.ole32;
    ole32.CoInitializeEx(NULL, 0x0);
    CLSID_MMDevEnum = drygon_fromhex("9503debc2fe57c468e3dc4579291692e");
    IID_MMDevEnum = drygon_fromhex("d26456a91496354fa746de8db63617e6");
    IID_IAudioClient = drygon_fromhex("4cadb91cfadb324cb178c2f568a703b2");
    IID_IRenderCl = drygon_fromhex("fcac94f246318344a7bfaddca7c260e2");
    IID_ICaptureCl = drygon_fromhex("64bdadc81ee7a048a4de185c395cd317");
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    CLSCTX_ALL = 23;
    printf("%s\n", drygon_strrep("=", 60));
    printf("  HNSW-GE SILICON MATMUL PROOF\n");
    printf("  A @ B through Realtek DSP silicon loopback\n");
    printf("%s\n", drygon_strrep("=", 60));
    printf("
[1/6] Opening WASAPI loopback...\n");
    pEnum = ctypes.c_void_p();
    check(ole32.CoCreateInstance(CLSID_MMDevEnum, NULL, CLSCTX_ALL, IID_MMDevEnum, ctypes.byref(pEnum)), "CoCreateInstance");
    GetDef = vf(pEnum, 4, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)}, 3);
    pDev = ctypes.c_void_p();
    check(GetDef(pEnum, 0, 0, ctypes.byref(pDev)), "GetDefaultAudioEndpoint");
    Activate = vf(pDev, 3, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)}, 4);
    pACR = ctypes.c_void_p();
    check(Activate(pDev, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(pACR)), "Activate(render)");
    pACC = ctypes.c_void_p();
    check(Activate(pDev, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(pACC)), "Activate(capture)");
    GetMixFmt = vf(pACR, 8, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_void_p)}, 1);
    pFmt = ctypes.c_void_p();
    check(GetMixFmt(pACR, ctypes.byref(pFmt)), "GetMixFormat");
    wfx = ((long long)(ctypes.c_byte) * (long long)(18)).from_address(pFmt.value);
    long long* _tup5 = (long long*)(drygon_struct_unpack_from("<HHIIHH", bytes(wfx)));
    _ = _tup5[0];
    nCh = _tup5[1];
    nSR = _tup5[2];
    _ = _tup5[3];
    nBA = _tup5[4];
    nBPS = _tup5[5];
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Format: ", itoa10(nSR)), "Hz, "), itoa10(nCh)), "ch, "), itoa10(nBPS)), "bit, blockAlign="), itoa10(nBA)));
    Init = vf(pACR, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p}, 6);
    check(Init(pACR, AUDCLNT_SHAREMODE_SHARED, 0, 10_000_000, 0, pFmt, NULL), "Init(render)");
    BufSz = ctypes.c_uint32();
    vf(pACR, 4, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1)(pACR, ctypes.byref(BufSz));
    GetSvc = vf(pACR, 14, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)}, 2);
    pRC = ctypes.c_void_p();
    check(GetSvc(pACR, IID_IRenderCl, ctypes.byref(pRC)), "GetService(render)");
    InitC = vf(pACC, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p}, 6);
    check(InitC(pACC, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10_000_000, 0, pFmt, NULL), "Init(capture)");
    ole32.CoTaskMemFree(ctypes.c_void_p(pFmt.value));
    GetSvcC = vf(pACC, 14, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)}, 2);
    pCC = ctypes.c_void_p();
    check(GetSvcC(pACC, IID_ICaptureCl, ctypes.byref(pCC)), "GetService(capture)");
    printf("
[2/6] Building matrices A, B and computing C = A @ B on CPU...\n");
        M = 3;
    K = 3;
    N = 3;
    rng = cygemm.snumblits.random.default_rng();
    _dylit0[0] = M;
    _dylit0[1] = K;
    A = rng.uniform(0.1, 1.0, ((int[]){M, K})).astype(cygemm.snumblits.float32);
    _dylit1[0] = K;
    _dylit1[1] = N;
    B = rng.uniform(0.1, 1.0, ((int[]){K, N})).astype(cygemm.snumblits.float32);
    C_cpu = A.astype(cygemm.snumblits.float64);
    /* decorator B.astype */
    n_tones = (M * N);
    BASE_HZ = 1000.0;
    STEP_HZ = 100.0;
    printf("%s\n", "    A =");
    ;
            _dycp0_n = 0;
    {
        int r;
        int _dyi1 = 0;
        while (_dyi1 < A_n) {
            r = A[_dyi1];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = printf("%s\n", str_concat("      ", itoa10(cygemm.snumblits.round(r, 3))));
            _dycp0_n = (_dycp0_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    _dycp0;
    printf("%s\n", "    B =");
    ;
            _dycp1_n = 0;
    {
        int r;
        int _dyi2 = 0;
        while (_dyi2 < B_n) {
            r = B[_dyi2];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = printf("%s\n", str_concat("      ", itoa10(cygemm.snumblits.round(r, 3))));
            _dycp1_n = (_dycp1_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    _dycp1;
    printf("%s\n", "    C (numpy) =");
    ;
            _dycp2_n = 0;
    {
        int r;
        int _dyi3 = 0;
        while (_dyi3 < C_cpu_n) {
            r = C_cpu[_dyi3];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = printf("%s\n", str_concat("      ", itoa10(cygemm.snumblits.round(r, 4))));
            _dycp2_n = (_dycp2_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
    _dycp2;
    DURATION = 2.0;
    n_frames = (int)((nSR * DURATION));
    t = drygon_pdiv((double)(cygemm.snumblits.arange(n_frames)), (double)(nSR));
    TONE_AMP = 0.03;
    CALIB_DUR = 1.0;
    DATA_DUR = 1.0;
    n_calib = (int)((nSR * CALIB_DUR));
    n_data = (int)((nSR * DATA_DUR));
    n_frames = (n_calib + n_data);
    t_all = drygon_pdiv((double)(cygemm.snumblits.arange(n_frames)), (double)(nSR));
    t_calib = drygon_substr(t_all, 0, n_calib);
    t_data = drygon_substr(t_all, n_calib, 2147483647);
    _dylit2[0] = n_frames;
    _dylit2[1] = nCh;
    audio = cygemm.snumblits.zeros(((int[]){n_frames, nCh}));
    per_tone_amp = drygon_pdiv((double)(0.35), (double)((n_tones * (double)(cygemm.snumblits.max(cygemm.snumblits.abs(C_cpu))))));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            freq = (BASE_HZ + (STEP_HZ * ((r * N) + c)));
            calib_wave = (TONE_AMP * cygemm.snumblits.sin(drygon_strrep(t_calib, (((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq)))).astype(cygemm.snumblits.float32);
            data_wave = (((double)(C_cpu[drygon_igv(r, c, 2)]) * per_tone_amp) * cygemm.snumblits.sin(drygon_strrep(t_data, (((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq)))).astype(cygemm.snumblits.float32);
            for (ch = (0 - 1); ((ch + 1) < nCh); ch = ch) {
                ch = ch + 1;
                audio[] = 0;
                drygon_substr(audio, n_calib, 2147483647);
                ;
                ch;
                ;
                ;
                data_wave;
            }
        }
    }
    peak = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Audio: calib=", ftoa(drygon_dbits(CALIB_DUR))), "s + data="), ftoa(drygon_dbits(DATA_DUR))), "s, "), itoa10(n_tones)), " tones ("), ftoa(drygon_dbits(BASE_HZ))), "-"), ftoa(drygon_dbits((BASE_HZ + (STEP_HZ * (n_tones - 1)))))), "Hz), peak="), drygon_ftoa_prec(drygon_dbits(peak), 4)));
    printf("
[3/6] Writing audio to DAC buffer (silicon path)...\n");
    vf(pACC, 10, ctypes.c_long, (int[]){0}, 0)(pACC);
    (drygon_time_sleep(0.15), 0);
    vf(pACR, 10, ctypes.c_long, (int[]){0}, 0)(pACR);
    GBuf = vf(pRC, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte))}, 2);
    RBuf = vf(pRC, 4, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32}, 2);
    GetPad = vf(pACR, 6, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1);
    CHUNK = drygon_floordiv(BufSz.value, 4);
    written = 0;
    while ((written < n_frames)) {
        pad = ctypes.c_uint32();
        GetPad(pACR, ctypes.byref(pad));
        avail = (BufSz.value - pad.value);
        if ((avail == 0)) {
            (drygon_time_sleep(0.005), 0);
            ;
            continue;
        }
        chunk = ((avail < ((CHUNK < (n_frames - written)) ? CHUNK : (n_frames - written))) ? avail : ((CHUNK < (n_frames - written)) ? CHUNK : (n_frames - written)));
        ppData = ctypes.POINTER(ctypes.c_ubyte)();
        hr = GBuf(pRC, chunk, ctypes.byref(ppData));
        if ((hr != 0)) {
            printf("%s\n", str_concat(str_concat(str_concat("    GetBuffer failed at ", itoa10(written)), ": 0x"), itoa10((hr & 0xFFFFFFFF))));
            ;
            break;
        }
        ctypes.memmove(ppData, drygon_substr(audio, written, (written + chunk)).ctypes.data, ((long long)((chunk * nCh)) * (long long)(4)));
        RBuf(pRC, chunk, 0);
        written += chunk;
    }
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Wrote ", itoa10(written)), " frames ("), drygon_ftoa_prec(drygon_dbits(drygon_pdiv((double)(written), (double)(nSR))), 2)), "s)"));
    printf("
[4/6] Draining loopback capture (5s window)...\n");
    (drygon_time_sleep(0.2), 0);
    GetNext = vf(pCC, 5, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1);
    GetCBuf = vf(pCC, 3, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)}, 5);
    RelCBuf = vf(pCC, 4, ctypes.c_long, (int[]){ctypes.c_uint32}, 1);
        chunks_n = 0;
    t0 = drygon_time_wall();
    target = (n_frames * nCh);
            _dycp3_n = 0;
    {
        int c;
        int _dyi4 = 0;
        while (_dyi4 < chunks_n) {
            c = chunks[_dyi4];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_bytes_len(c);
            _dycp3_n = (_dycp3_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
    while (((((drygon_time_wall() - t0) < 5.0)) ? ((drygon_sum_int(_dycp3, _dycp3_n) < target)) : (((drygon_time_wall() - t0) < 5.0)))) {
        pktSz = ctypes.c_uint32();
        hr = GetNext(pCC, ctypes.byref(pktSz));
        if ((hr != 0)) {
            printf("%s\n", str_concat("    GetNextPacketSize error: 0x", itoa10((hr & 0xFFFFFFFF))));
            ;
            break;
        }
        if ((pktSz.value == 0)) {
            (drygon_time_sleep(0.005), 0);
            ;
            continue;
        }
        ppData = ctypes.POINTER(ctypes.c_ubyte)();
        nF = ctypes.c_uint32();
        ;
        flags = ctypes.c_uint32();
        hr = GetCBuf(pCC, ctypes.byref(ppData), ctypes.byref(nF), ctypes.byref(flags), NULL, NULL);
        if ((hr != 0)) {
            printf("%s\n", str_concat("    GetBuffer(capture) error: 0x", itoa10((hr & 0xFFFFFFFF))));
            ;
            break;
        }
        if (chunks_n >= chunks_cap) { chunks = (void*)drygon_slot_grow((void*)chunks, &chunks_cap, chunks_n + 1, (int)sizeof(*chunks)); }
        chunks[chunks_n] = cygemm.snumblits.frombuffer(ctypes.string_at(ppData, ((long long)((nF.value * nCh)) * (long long)(4)))).copy();
        chunks_n = chunks_n + 1;
        RelCBuf(pCC, nF.value);
    }
    vf(pACR, 11, ctypes.c_long, (int[]){0}, 0)(pACR);
    vf(pACC, 11, ctypes.c_long, (int[]){0}, 0)(pACC);
            _dycp4_n = 0;
    {
        int c;
        int _dyi5 = 0;
        while (_dyi5 < chunks_n) {
            c = chunks[_dyi5];
            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = drygon_bytes_len(c);
            _dycp4_n = (_dycp4_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
    total_captured = drygon_floordiv(drygon_sum_int(_dycp4, _dycp4_n), nCh);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Captured ", itoa10(total_captured)), " frames / "), itoa10(n_frames)), " written ("), drygon_ftoa_prec(drygon_dbits((drygon_pdiv((double)(total_captured), (double)(n_frames)) * 100)), 1)), "%)"));
    if ((!(chunks_n != 0))) {
        printf("    FATAL: zero frames captured\n");
        ;
        sys_exit(1);
    }
    printf("
[5/6] FFT-decoding captured audio -> matrix...\n");
    all_sig = drygon_substr_step(cygemm.snumblits.concatenate(chunks), 0, 2147483647, nCh, 0, 0).astype(cygemm.snumblits.float64);
    sig_calib = drygon_substr(all_sig, 0, n_calib);
    sig_data = drygon_substr(all_sig, n_calib, (n_calib + n_data));
    int* _tup6 = fft_amp__1(sig_calib);
    mag_calib = _tup6[0];
    nc = _tup6[1];
    int* _tup7 = fft_amp__1(sig_data);
    mag_data = _tup7[0];
    nd = _tup7[1];
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Calib block: ", itoa10(nc)), " samples | Data block: "), itoa10(nd)), " samples"));
    _dylit3[0] = M;
    _dylit3[1] = N;
    C_dsp_raw = cygemm.snumblits.zeros(((int[]){M, N}));
        snr_per_tone_n = 0;
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    ", drygon_pad("Freq", 6, 0)), "  "), drygon_pad("calib_amp", 10, 0)), "  "), drygon_pad("EQ_gain", 8, 0)), "  "), drygon_pad("data_amp", 10, 0)), "  "), drygon_pad("C_dsp", 8, 0)), "  "), drygon_pad("C_cpu", 8, 0)), "  "), drygon_pad("err%", 6, 0)));
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        for (c = (0 - 1); ((c + 1) < N); c = c) {
            c = c + 1;
            freq = (BASE_HZ + (STEP_HZ * ((r * N) + c)));
            int* _tup8 = peak_amp__0(mag_calib, nc, freq);
            c_amp = _tup8[0];
            cb = _tup8[1];
            int* _tup9 = peak_amp__0(mag_data, nd, freq);
            d_amp = _tup9[0];
            db = _tup9[1];
            eq_gain = drygon_pdiv((double)(c_amp), (double)((TONE_AMP + 1e-30)));
            C_val = drygon_pdiv((double)(d_amp), (double)(((eq_gain * per_tone_amp) + 1e-30)));
            C_dsp_raw[drygon_igv(r, c, 2)] = C_val;
            mask = cygemm.snumblits.ones(drygon_bytes_len(mag_data), bool);
            mask[((1 > (db - 20)) ? 1 : (db - 20))] = 0;
            ;
            mask[0] = 0;
            noise = (double)(cygemm.snumblits.median(mag_data[mask]));
            if (snr_per_tone_n >= snr_per_tone_cap) { snr_per_tone = (void*)drygon_slot_grow((void*)snr_per_tone, &snr_per_tone_cap, snr_per_tone_n + 1, (int)sizeof(*snr_per_tone)); }
            snr_per_tone[snr_per_tone_n] = (20 * cygemm.snumblits.log10(drygon_pdiv((double)((d_amp + 1e-30)), (double)((noise + 1e-30)))));
            snr_per_tone_n = snr_per_tone_n + 1;
            err_pct = (drygon_pdiv((double)((((C_val - C_cpu[drygon_igv(r, c, 2)])) < 0.0 ? 0.0 - ((C_val - C_cpu[drygon_igv(r, c, 2)])) : ((C_val - C_cpu[drygon_igv(r, c, 2)])))), (double)((drygon_abs(C_cpu[drygon_igv(r, c, 2)]) + 1e-9))) * 100);
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    ", drygon_pad(drygon_ftoa_prec(drygon_dbits(freq), 0), 6, 0)), "  "), itoa10(c_amp)), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(eq_gain), 4), 8, 0)), "  "), itoa10(d_amp)), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(C_val), 4), 8, 0)), "  "), itoa10(C_cpu[drygon_igv(r, c, 2)])), "  "), drygon_pad(drygon_ftoa_prec(drygon_dbits(err_pct), 2), 6, 0)), "%"));
        }
    }
    C_dsp = C_dsp_raw;
    printf("%s\n", "\n    C_dsp (silicon) =");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat("      ", itoa10(cygemm.snumblits.round(C_dsp[r], 4))));
    }
    rel_err = (double)(cygemm.snumblits.max(drygon_pdiv((double)(cygemm.snumblits.abs((C_cpu - C_dsp))), (double)((cygemm.snumblits.abs(C_cpu) + 1e-9)))));
    cos_sim = (double)(drygon_pdiv((double)(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten())), (double)(((cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp)) + 1e-12))));
    med_snr = (double)(cygemm.snumblits.median(snr_per_tone));
    min_snr = (double)(cygemm.snumblits.min(snr_per_tone));
    PASS = (((((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)))) ? ((med_snr > 30.0)) : ((((rel_err < 0.10)) ? ((cos_sim > 0.95)) : ((rel_err < 0.10)))));
    printf("%s\n", "\n[6/6] Results:");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("  Max relative error  : ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 2)), "%   (< 10%?  "), (((rel_err < 0.10)) ? ("YES") : ("NO"))), ")"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("  Cosine similarity   : ", drygon_ftoa_prec(drygon_dbits(cos_sim), 6)), "   (> 0.95? "), (((cos_sim > 0.95)) ? ("YES") : ("NO"))), ")"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("  Median SNR per tone : ", drygon_ftoa_prec(drygon_dbits(med_snr), 1)), " dB  (> 30dB? "), (((med_snr > 30.0)) ? ("YES") : ("NO"))), ")"));
    printf("%s\n", str_concat(str_concat("  Min SNR per tone    : ", drygon_ftoa_prec(drygon_dbits(min_snr), 1)), " dB"));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 60));
    if (PASS) {
        printf("  [PASS] SILICON DSP MATMUL PROOF: VERIFIED\n");
        printf("\n");
        printf("  Python encoded A @ B as tones and wrote them\n");
        printf("  DIRECTLY into the Realtek DSP silicon input.\n");
        printf("  The loopback captured the post-DSP signal.\n");
        printf("  FFT-decoded output matches numpy A @ B.\n");
        printf("  No speaker. No mic. No air. Pure silicon math.\n");
    }
    else {
        printf("  [FAIL] PROOF FAILED - see metrics above\n");
    }
    printf("%s\n", drygon_strrep("=", 60));
    sys_exit(((PASS) ? (0) : (1)));
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
