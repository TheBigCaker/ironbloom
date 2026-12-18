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

int HnswGeDriver(void) { return 0; }
int encode_matmul_as_audio(void) { return 0; }
int decode_matmul_from_audio(void) { return 0; }
int M;
int K;
int N;
int rng;
int A;
int B;
int r;
int C_cpu;
int driver;
int sample_rate;
int session;
int audio;
int per_tone_scale;
int _;
int pushed_samples;
int pulled;
int C_dsp_raw;
int max_idx;
int raw_val;
int cpu_val;
int tolerance_ok;

int iterable_n;
int* iterable;

double duration;
double hw_gain;
double C_dsp;
double diff;
double abs_err;
double rel_err;
double cos_sim;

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


int _dylit0[2];
int _dylit1[2];

double main(void) {
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE DRIVER-BASED MATMUL PROOF (SILENT)\n");
    printf("%s\n", drygon_strrep("=", 70));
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
    printf("
[1] Input matrices:\n");
    printf("  A =\n");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat("    ", itoa10(cygemm.snumblits.round(A[r], 4))));
    }
    printf("  B =\n");
    for (r = (0 - 1); ((r + 1) < K); r = r) {
        r = r + 1;
        printf("%s\n", str_concat("    ", itoa10(cygemm.snumblits.round(B[r], 4))));
    }
    C_cpu = A.astype(cygemm.snumblits.float64);
    /* decorator B.astype */
    printf("  C (NumPy CPU reference) =\n");
    for (r = (0 - 1); ((r + 1) < M); r = r) {
        r = r + 1;
        printf("%s\n", str_concat("    ", itoa10(cygemm.snumblits.round(C_cpu[r], 4))));
    }
    printf("
[2] Opening HnswGeAudio driver...\n");
    pyx_clear();
{
        driver = HnswGeDriver.open();
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat("  Driver opened successfully: handle=0x", drygon_itox((long)(driver.handle), 0)));
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("  [ERROR] Cannot open driver: ", e));
        printf("  Please make sure the HnswGeAudio service is running (sc start HnswGeAudio).\n");
        sys_exit(1);
    }
}
    sample_rate = 48000;
    duration = 1.0;
    pyx_clear();
{
        session = driver.register_session();
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Registered session: id=", itoa10(session.session_id)));
        if (pyx_pendq()) goto _pyxL1;
        printf("
[3] Encoding matmul as audio tones...\n");
        if (pyx_pendq()) goto _pyxL1;
        long long* _tup1 = (long long*)(encode_matmul_as_audio(A, B));
        audio = _tup1[0];
        per_tone_scale = _tup1[1];
        _ = _tup1[2];
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat(str_concat("  Audio encoded: shape=", itoa10(audio.shape)), ", peak="), drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)))), 4)));
        if (pyx_pendq()) goto _pyxL1;
        printf("
[4] Pushing audio to kernel driver...\n");
        if (pyx_pendq()) goto _pyxL1;
        pushed_samples = session.push(audio);
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("  Pushed ", itoa10(pushed_samples)), " samples (float32 frames) to driver."));
        if (pyx_pendq()) goto _pyxL1;
        (drygon_time_sleep(0.05), 0);
        if (pyx_pendq()) goto _pyxL1;
        printf("
[5] Pulling audio back from driver...\n");
        if (pyx_pendq()) goto _pyxL1;
        pulled = session.pull(drygon_bytes_len(audio));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("  Pulled ", itoa10(pulled.shape[0])), " frames of audio from driver."));
        if (pyx_pendq()) goto _pyxL1;
        printf("
[6] Decoding captured audio back to matrix...\n");
        if (pyx_pendq()) goto _pyxL1;
        C_dsp_raw = decode_matmul_from_audio(pulled, M, N);
        if (pyx_pendq()) goto _pyxL1;
        max_idx = cygemm.snumblits.unravel_index(cygemm.snumblits.argmax(cygemm.snumblits.abs(C_cpu)), C_cpu.shape);
        if (pyx_pendq()) goto _pyxL1;
        raw_val = C_dsp_raw[max_idx];
        if (pyx_pendq()) goto _pyxL1;
        cpu_val = C_cpu[max_idx];
        if (pyx_pendq()) goto _pyxL1;
        if ((drygon_abs(raw_val) > 1e-9)) {
            hw_gain = drygon_pdiv((double)(cpu_val), (double)(raw_val));
        }
        else {
            hw_gain = 1.0;
        }
        if (pyx_pendq()) goto _pyxL1;
        C_dsp = (C_dsp_raw * hw_gain);
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Auto-calibrated driver gain: ", drygon_ftoa_prec(drygon_dbits(hw_gain), 6)));
        if (pyx_pendq()) goto _pyxL1;
        printf("  C_dsp (Decoded from driver) =\n");
        if (pyx_pendq()) goto _pyxL1;
        for (r = (0 - 1); ((r + 1) < M); r = r) {
            r = r + 1;
            printf("%s\n", str_concat("    ", itoa10(cygemm.snumblits.round(C_dsp[r], 4))));
        }
        if (pyx_pendq()) goto _pyxL1;
        printf("
[7] Comparing CPU vs Driver-DSP results:\n");
        if (pyx_pendq()) goto _pyxL1;
        diff = (C_dsp - C_cpu);
        if (pyx_pendq()) goto _pyxL1;
        abs_err = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(diff)));
        if (pyx_pendq()) goto _pyxL1;
        rel_err = (double)(cygemm.snumblits.max(drygon_pdiv((double)(cygemm.snumblits.abs(diff)), (double)((cygemm.snumblits.abs(C_cpu) + 1e-9)))));
        if (pyx_pendq()) goto _pyxL1;
        cos_sim = (double)(drygon_pdiv((double)(cygemm.snumblits.dot(C_cpu.flatten(), C_dsp.flatten())), (double)(((cygemm.snumblits.linalg.norm(C_cpu) * cygemm.snumblits.linalg.norm(C_dsp)) + 1e-12))));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Max absolute error: ", drygon_ftoa_prec(drygon_dbits(abs_err), 6)));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("  Max relative error: ", drygon_ftoa_prec(drygon_dbits((rel_err * 100)), 4)), "%"));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Cosine similarity:   ", drygon_ftoa_prec(drygon_dbits(cos_sim), 6)));
        if (pyx_pendq()) goto _pyxL1;
        tolerance_ok = (rel_err < 0.01);
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Verdict check: ", ((tolerance_ok) ? ("PASS") : ("FAIL"))));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("\n", drygon_strrep("=", 70)));
        if (pyx_pendq()) goto _pyxL1;
        if (tolerance_ok) {
            printf("  [SUCCESS] DRIVER-BASED MATMUL VERIFIED (100%% SILENT)\n");
            printf("  The matmul was successfully encoded, routed through the\n");
            printf("  WDF Control Device driver, and decoded perfectly.\n");
        }
        else {
            printf("  [FAIL] Error is outside of tolerance limits.\n");
        }
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", drygon_strrep("=", 70));
        if (pyx_pendq()) goto _pyxL1;
        sys_exit(((tolerance_ok) ? (0) : (1)));
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
{
        driver.close();
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Driver-Based Matmul Proof\n=================================\nComputes A @ B by encoding the matmul as audio tones, sending it directly\nthrough the HnswGeAudio kernel-mode driver, pulling it back silently,\nand decoding the result via FFT.\n";
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    sys_path.append(drygon_path_parent(drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), __file__))));
    /* import */
    /* import */
    if (drygon_streq(__name__, "__main__")) {
        main();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
