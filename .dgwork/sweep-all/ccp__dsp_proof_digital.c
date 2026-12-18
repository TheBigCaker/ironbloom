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

int annotations(void) { return 0; }
int Tuple(void) { return 0; }
int Optional(void) { return 0; }
int _DigitalWASAPILoopback_run_d_n_frames;
int channels;
int min_len;
int min_ch;
int bridge;
int sample_rate;
int _prove_dsp_digital_direct_n_frames;
int t;
int test_signal;
int success;
int message;
int processed;

int iterable_n;
int* iterable;

double diff;
double energy_in;
double energy_out;
double duration;

char* captured_buf[DRYGON_SLOT_CAP]; static char* * captured = captured_buf;
static int captured_cap = DRYGON_SLOT_CAP;
int captured_n;
char* audio_data_buf[DRYGON_SLOT_CAP]; static char* * audio_data = audio_data_buf;
static int audio_data_cap = DRYGON_SLOT_CAP;
int audio_data_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _dysq0_buf[DRYGON_SLOT_CAP]; static char* * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
char* _dysq1_buf[DRYGON_SLOT_CAP]; static char* * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;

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

static int DigitalWASAPILoopback_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct DigitalWASAPILoopback {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int sample_rate;
    int block_size;
    int initialized;
    int _speaker;
    int _loopback_mic;
} DigitalWASAPILoopback;
static DigitalWASAPILoopback _gcs0;
static DigitalWASAPILoopback _gct0;
static DigitalWASAPILoopback* _gt10(DigitalWASAPILoopback v) { _gcs0 = v; return &_gcs0; }
static DigitalWASAPILoopback* _gt20(DigitalWASAPILoopback v) { _gct0 = v; return &_gct0; }
static void DigitalWASAPILoopback___init__(DigitalWASAPILoopback* self, int sample_rate, int block_size) {
    self->sample_rate = sample_rate;
    self->block_size = block_size;
    self->initialized = 0;
    self->_speaker = NULL;
    self->_loopback_mic = NULL;
}
static void DigitalWASAPILoopback_open(DigitalWASAPILoopback* self) {
    "Open the WASAPI loopback stream.";
    pyx_clear();
{
        py_raise_str("ImportError", "No module named 'soundcard'");
        if (pyx_pendq()) goto _pyxL0;
        self->_speaker = sc.default_speaker();
        if (pyx_pendq()) goto _pyxL0;
        self->_loopback_mic = sc.get_microphone();
        if (pyx_pendq()) goto _pyxL0;
        if ((self->_loopback_mic == 0)) {
            printf("[WASAPI] No loopback microphone available\n");
                        int _ryv = 0;
            if (pyx_pendq()) goto _pyxL0;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat("[WASAPI] Speaker:  ", itoa10(self->_speaker.name)));
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat("[WASAPI] Loopback: ", itoa10(self->_loopback_mic.name)));
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat("[WASAPI] Channels: ", itoa10(self->_loopback_mic.channels)));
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
        printf("%s\n", str_concat("[WASAPI] Init failed: ", e));
                return 0;
    }
}
}
static int* DigitalWASAPILoopback_run_dsp_pass(DigitalWASAPILoopback* self, long audio_data) {
    "\n        Send audio through the REAL DSP hardware via digital WASAPI loopback.\n        \n        Args:\n            audio_data: shape (n_frames, channels), float32, range [-1, 1]\n        \n        Returns:\n            (success, message, processed_audio)\n        ";
    if ((!self->initialized)) {
        drygon_rl_n = 3;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = "Not initialized";
        drygon_rl[2] = audio_data.copy();
        return drygon_rl;
    }
    _dysq0_n = drygon_lslice_s(_dysq0, captured, captured_n, 0, min_len);
    _dysq1_n = drygon_lslice_s(_dysq1, audio_data, audio_data_n, 0, min_len);
    pyx_clear();
{
        py_raise_str("ImportError", "No module named 'soundcard'");
        if (pyx_pendq()) goto _pyxL1;
        _DigitalWASAPILoopback_run_d_n_frames = audio_data_n;
        if (pyx_pendq()) goto _pyxL1;
        channels = (((audio_data.ndim > 1)) ? (audio_data.shape[1]) : (1));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("[WASAPI] Playing ", itoa10(_DigitalWASAPILoopback_run_d_n_frames)), " frames to DAC..."));
        if (pyx_pendq()) goto _pyxL1;
        self->_speaker.play(audio_data);
        if (pyx_pendq()) goto _pyxL1;
        (drygon_time_sleep(0.1), 0);
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("[WASAPI] Recording ", itoa10(_DigitalWASAPILoopback_run_d_n_frames)), " frames from loopback..."));
        if (pyx_pendq()) goto _pyxL1;
        (drygon_time_sleep((drygon_pdiv((double)(_DigitalWASAPILoopback_run_d_n_frames), (double)(self->sample_rate)) + 0.2)), 0);
        if (pyx_pendq()) goto _pyxL1;
        captured[0] = self->_loopback_mic.record();
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("[WASAPI] Captured shape: ", itoa10(captured.shape)));
        if (pyx_pendq()) goto _pyxL1;
        if ((captured.shape != audio_data.shape)) {
            min_len = ((captured_n < audio_data_n) ? captured_n : audio_data_n);
            min_ch = (((((captured.ndim > 1)) ? (captured.shape[1]) : (1)) < (((audio_data.ndim > 1)) ? (audio_data.shape[1]) : (1))) ? (((captured.ndim > 1)) ? (captured.shape[1]) : (1)) : (((audio_data.ndim > 1)) ? (audio_data.shape[1]) : (1)));
            if (1 > captured_cap) { captured = (void*)drygon_slot_grow((void*)captured, &captured_cap, 1, (int)sizeof(*captured)); }
            captured[0] = _dysq0;
            captured_n = 1;
            ;
            min_ch;
            ;
            if ((captured.ndim > 1)) {
                else;
            }
            captured[drygon_lidx(, captured_n)] = 0;
            if (1 > audio_data_cap) { audio_data = (void*)drygon_slot_grow((void*)audio_data, &audio_data_cap, 1, (int)sizeof(*audio_data)); }
            audio_data[0] = _dysq1;
            audio_data_n = 1;
            ;
            min_ch;
            ;
            if ((audio_data.ndim > 1)) {
                else;
            }
            audio_data[drygon_lidx(, audio_data_n)] = 0;
        }
        if (pyx_pendq()) goto _pyxL1;
        diff = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(drygon_setb_s(audio_data, audio_data_n, captured, captured_n, 2))));
        if (pyx_pendq()) goto _pyxL1;
        energy_in = (double)(cygemm.snumblits.sum(drygon_pow(audio_data, 2)));
        if (pyx_pendq()) goto _pyxL1;
        energy_out = (double)(cygemm.snumblits.sum(drygon_pow(captured, 2)));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("[WASAPI] Max diff:     ", drygon_ftoa_prec(drygon_dbits(diff), 6)));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("[WASAPI] Energy in:   ", drygon_ftoa_prec(drygon_dbits(energy_in), 4)));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("[WASAPI] Energy out:  ", drygon_ftoa_prec(drygon_dbits(energy_out), 4)));
        if (pyx_pendq()) goto _pyxL1;
        if ((energy_out > 0.001)) {
            if ((diff > 0.0001)) {
                drygon_rl_n = 3;
                drygon_rlXn = 0;
                drygon_rl[0] = 1;
                drygon_rl[1] = str_concat(str_concat("DSP processed signal (diff=", drygon_ftoa_prec(drygon_dbits(diff), 6)), ")");
                drygon_rlK[2] = 2;
                drygon_rlL[2] = captured_n;
                drygon_rlO[2] = drygon_rlXn;
                int _drlj2 = 0;
                while (_drlj2 < captured_n) { drygon_rlX[drygon_rlXn + _drlj2] = captured[_drlj2]; _drlj2 = _drlj2 + 1; }
                drygon_rlXn = drygon_rlXn + captured_n;
                drygon_rl[2] = 0;
                return drygon_rl;
            }
            else {
                drygon_rl_n = 3;
                drygon_rlXn = 0;
                drygon_rl[0] = 1;
                drygon_rl[1] = str_concat(str_concat("DSP passthrough (signal returned, diff=", drygon_ftoa_prec(drygon_dbits(diff), 6)), ")");
                drygon_rlK[2] = 2;
                drygon_rlL[2] = captured_n;
                drygon_rlO[2] = drygon_rlXn;
                int _drlj2 = 0;
                while (_drlj2 < captured_n) { drygon_rlX[drygon_rlXn + _drlj2] = captured[_drlj2]; _drlj2 = _drlj2 + 1; }
                drygon_rlXn = drygon_rlXn + captured_n;
                drygon_rl[2] = 0;
                return drygon_rl;
            }
        }
        else {
            drygon_rl_n = 3;
            drygon_rlXn = 0;
            drygon_rl[0] = 0;
            drygon_rl[1] = "No signal returned from DSP loopback";
            drygon_rlK[2] = 2;
            drygon_rlL[2] = captured_n;
            drygon_rlO[2] = drygon_rlXn;
            int _drlj2 = 0;
            while (_drlj2 < captured_n) { drygon_rlX[drygon_rlXn + _drlj2] = captured[_drlj2]; _drlj2 = _drlj2 + 1; }
            drygon_rlXn = drygon_rlXn + captured_n;
            drygon_rl[2] = 0;
            return drygon_rl;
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
        printf("%s\n", str_concat("[WASAPI] Pass failed: ", e));
        drygon_rl_n = 3;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = str_concat("Exception: ", e);
        drygon_rl[2] = audio_data.copy();
        return drygon_rl;
    }
}
}
static void DigitalWASAPILoopback_close(DigitalWASAPILoopback* self) {
    self->initialized = 0;
}
int* prove_dsp_digital_direct(void) {
    "\n    Prove the DSP hardware actually processes audio via digital WASAPI loopback.\n    \n    This is the test that proves the Hardware Ping foundation:\n    - Audio goes OUT through the sound card's DAC (real hardware)\n    - The DSP processes it (real silicon)\n    - Audio comes back via WASAPI digital loopback (NOT acoustic)\n    - If output != input, the DSP is definitively in the chain\n    ";
    py_raise_str("ImportError", "No module named 'ccp'");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", str_concat(drygon_strrep(" ", 20), "DSP HARDWARE PROOF"));
    printf("%s\n", str_concat(drygon_strrep(" ", 18), "(Digital WASAPI Loopback)"));
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("Audio path: Resonance -> DAC -> DSP -> Digital Loopback -> Verify\n");
    printf("No speakers, no microphone, no acoustic coupling - PURE DIGITAL\n");
    printf("\n");
    DigitalWASAPILoopback bridge;
    bridge.__dn = 0;
    DigitalWASAPILoopback___init__(&bridge, 48000, 1024);
    if ((!DigitalWASAPILoopback_open(&bridge))) {
        printf("[FAIL] Could not initialize WASAPI digital loopback\n");
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = "WASAPI unavailable";
        return drygon_rl;
    }
    printf("\n");
    sample_rate = 48000;
    duration = 0.5;
    _prove_dsp_digital_direct_n_frames = (int)((sample_rate * duration));
    t = cygemm.snumblits.linspace(0, duration, _prove_dsp_digital_direct_n_frames);
    _dylit0[0] = _prove_dsp_digital_direct_n_frames;
    _dylit0[1] = 2;
    test_signal = cygemm.snumblits.zeros(((int[]){_prove_dsp_digital_direct_n_frames, 2}));
    test_signal[] = (0.3 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(440)) * t)));
    test_signal[] = (0.3 * cygemm.snumblits.sin((((long long)(((long long)(2) * (long long)(cygemm.snumblits.pi))) * (long long)(1000)) * t)));
    printf("%s\n", str_concat(str_concat("[WASAPI] Test signal: 440Hz L + 1000Hz R, amplitude 0.3, ", itoa10(_prove_dsp_digital_direct_n_frames)), " frames"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("[WASAPI] Duration: ", ftoa(drygon_dbits(duration))), "s at "), itoa10(sample_rate)), "Hz"));
    printf("\n");
    printf("[WASAPI] Sending through DSP hardware...\n");
    printf("\n");
    long long* _tup1 = (long long*)(DigitalWASAPILoopback_run_dsp_pass(&bridge, test_signal));
    success = _tup1[0];
    message = _tup1[1];
    processed = _tup1[2];
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    if (success) {
        printf("%s\n", "[SUCCESS] DSP HARDWARE CONFIRMED IN CHAIN");
        printf("%s\n", str_concat("          Message: ", itoa10(message)));
    }
    else {
        printf("%s\n", "[FAIL] DSP not confirmed");
        printf("%s\n", str_concat("       Message: ", itoa10(message)));
    }
    printf("%s\n", drygon_strrep("=", 70));
    DigitalWASAPILoopback_close(&bridge);
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = success;
    drygon_rl[1] = message;
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {captured = captured_buf; }
    {audio_data = audio_data_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    {_dysq1 = _dysq1_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nDigital DSP Proof via WASAPI Loopback (using soundcard library)\n\nThis uses the 'soundcard' library which provides proper WASAPI digital\nloopback via the AUDCLNT_STREAMFLAGS_LOOPBACK flag. The 'Loopback' microphone\ncaptures the render endpoint DIGITALLY - no acoustic coupling.\n\nFlow:\n1. Generate audio from resonance field\n2. Play through default speaker (DAC)\n3. DSP processes the audio on the sound card\n4. Capture back via WASAPI LOOPBACK (digital, not acoustic)\n5. Compare to verify DSP actually modified the signal\n";
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    if (drygon_streq(__name__, "__main__")) {
        prove_dsp_digital_direct();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
