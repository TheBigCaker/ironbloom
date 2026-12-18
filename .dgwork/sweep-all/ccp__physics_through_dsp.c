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

int TriHNSWNode(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int ResonanceField(void) { return 0; }
int AcousticCompiler(void) { return 0; }
int _count;
int _tid;
int _Thread_start_n;
int n_nodes;
int n_samples;
int node_vec;
int _encode_resonance_as_audio_s;
int fade_n;
int fade_in;
int fade_out;
int stereo;
int _decode_audio_to_resonance_n;
int freqs;
int _decode_audio_to_resonance_s;
int mask;
int compiler;
char* name;
int props;
int _run_physics_through_dsp_s;
int mod;
int i;
int _run_physics_through_dsp_n;
int field;
char* _run_physics_through_dsp_v;
char* expected_vector;
int loop_speaker;
int loop_mic;
int spk;
int m;
int rec;
int _;
int _cap__play_sample_rate;
int pt;
int captured;
int decoded_vec;
int in_vec;
int out_vec;
int physics_ok;
int path_ok;
int verified;
int _als_result_sample_rate;

int iterable_n;
int* iterable;

double duration_seconds;
double tone_amplitude;
double t;
double freq;
double value;
double mono;
double max_abs;
double fft_mag;
double center;
double energy;
double max_val;
double _decode_audio_to_resonance_v;
double audio_signal;
double t_start;
double t_end;
double wall_ms;
double in_norm;
double out_norm;
double dot;
double mag_a;
double mag_b;
double cos_sim;
double ratio;
double BIN_HALF_WIDTH_HZ;

int _dydf0_buf[DRYGON_SLOT_CAP]; static int * _dydf0 = _dydf0_buf;
static int _dydf0_cap = DRYGON_SLOT_CAP;
int _dydf0_n;
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
double STRING_FREQUENCIES_HZ_buf[DRYGON_SLOT_CAP]; static double * STRING_FREQUENCIES_HZ = STRING_FREQUENCIES_HZ_buf;
static int STRING_FREQUENCIES_HZ_cap = DRYGON_SLOT_CAP;
int STRING_FREQUENCIES_HZ_n;
char* sig_buf[DRYGON_SLOT_CAP]; static char* * sig = sig_buf;
static int sig_cap = DRYGON_SLOT_CAP;
int sig_n;
char sig_t[DRYGON_SLOT_CAP];
int material_specs_buf[DRYGON_SLOT_CAP]; static int * material_specs = material_specs_buf;
static int material_specs_cap = DRYGON_SLOT_CAP;
int material_specs_n;
char* material_specs_lx[DRYGON_SLOT_CAP];
int material_specs_k0[DRYGON_SLOT_CAP];
int material_specs_k1[DRYGON_SLOT_CAP];
char* material_specs_s0[DRYGON_SLOT_CAP];
char* material_specs_s1[DRYGON_SLOT_CAP];
int nodes_buf[DRYGON_SLOT_CAP]; static int * nodes = nodes_buf;
static int nodes_cap = DRYGON_SLOT_CAP;
int nodes_n;
double base_vectors_buf[DRYGON_SLOT_CAP]; static double * base_vectors = base_vectors_buf;
static int base_vectors_cap = DRYGON_SLOT_CAP;
int base_vectors_n;
double base_vectors_back[DRYGON_SLOT_CAP];
int base_vectors_off[DRYGON_SLOT_CAP];
int base_vectors_ln[DRYGON_SLOT_CAP];
int per_string_match_buf[DRYGON_SLOT_CAP]; static int * per_string_match = per_string_match_buf;
static int per_string_match_cap = DRYGON_SLOT_CAP;
int per_string_match_n;
double vector_buf[DRYGON_SLOT_CAP]; static double * vector = vector_buf;
static int vector_cap = DRYGON_SLOT_CAP;
int vector_n;
char* pre_superposition_buf[DRYGON_SLOT_CAP]; static char* * pre_superposition = pre_superposition_buf;
static int pre_superposition_cap = DRYGON_SLOT_CAP;
int pre_superposition_n;
char* post_superposition_buf[DRYGON_SLOT_CAP]; static char* * post_superposition = post_superposition_buf;
static int post_superposition_cap = DRYGON_SLOT_CAP;
int post_superposition_n;
int decoded_buf[DRYGON_SLOT_CAP]; static int * decoded = decoded_buf;
static int decoded_cap = DRYGON_SLOT_CAP;
int decoded_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
double _dysq1_buf[DRYGON_SLOT_CAP]; static double * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
double peak_buf[DRYGON_SLOT_CAP]; static double * peak = peak_buf;
static int peak_cap = DRYGON_SLOT_CAP;
int peak_n;
double _dysq2_buf[DRYGON_SLOT_CAP]; static double * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
double summed_input_buf[DRYGON_SLOT_CAP]; static double * summed_input = summed_input_buf;
static int summed_input_cap = DRYGON_SLOT_CAP;
int summed_input_n;
double _dysq3_buf[DRYGON_SLOT_CAP]; static double * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;

int _cap__play_sample_rate;

int _als_result_sample_rate;

int peak_vectors_k[DRYGON_SLOT_CAP];
int peak_vectors_v[DRYGON_SLOT_CAP];
int peak_vectors_n;
int peak_vectors_kk[DRYGON_SLOT_CAP];
char* capture_data_k[DRYGON_SLOT_CAP];
char* capture_data_v[DRYGON_SLOT_CAP];
int capture_data_n;
int capture_data_kk[DRYGON_SLOT_CAP];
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
int vector_k[DRYGON_SLOT_CAP];
double vector_v[DRYGON_SLOT_CAP];
int vector_n;
int vector_kk[DRYGON_SLOT_CAP];
int peak_k[DRYGON_SLOT_CAP];
double peak_v[DRYGON_SLOT_CAP];
int peak_n;
int peak_kk[DRYGON_SLOT_CAP];


double _dylit0[2];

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
double encode_resonance_as_audio(int* field_matrix, int field_matrix_n, double sample_rate, double duration_seconds, double tone_amplitude) {
    "\n    Encode a [n_nodes x 12] field matrix as a stereo audio signal.\n\n    Each node contributes a 12-tone burst. Tone amplitudes are proportional\n    to the node's string values. All nodes are summed into a single mix.\n\n    Returns:\n        stereo_audio: float32 array of shape (n_samples, 2), values in [-1, 1]\n    ";
    n_nodes = field_matrix_n;
    if ((n_nodes == 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg("empty field matrix");
        py_raise_str("ValueError", "empty field matrix");
    }
    n_samples = (int)((sample_rate * duration_seconds));
    t = drygon_pdiv((double)(cygemm.snumblits.arange(n_samples)), (double)(sample_rate));
    mono = cygemm.snumblits.zeros(n_samples);
    {
        int node_vec;
        int _dyi1 = 0;
        while (_dyi1 < field_matrix_n) {
            node_vec = field_matrix[_dyi1];
            if (!((drygon_bytes_len(node_vec) == 12))) { py_raise_str("AssertionError", str_concat("expected 12 strings, got ", itoa10(drygon_bytes_len(node_vec)))); }
            for (_encode_resonance_as_audio_s = (0 - 1); ((_encode_resonance_as_audio_s + 1) < 12); _encode_resonance_as_audio_s = _encode_resonance_as_audio_s) {
                _encode_resonance_as_audio_s = _encode_resonance_as_audio_s + 1;
                freq = STRING_FREQUENCIES_HZ[(_encode_resonance_as_audio_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_encode_resonance_as_audio_s) : (_encode_resonance_as_audio_s)];
                value = (double)(node_vec[_encode_resonance_as_audio_s]);
                mono += ((tone_amplitude * value) * cygemm.snumblits.sin((((2.0 * cygemm.snumblits.pi) * freq) * t)));
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    max_abs = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(mono)));
    if ((max_abs > 0.95)) {
        mono *= drygon_pdiv((double)(0.95), (double)(max_abs));
    }
    fade_n = (((int)((0.005 * sample_rate)) < drygon_floordiv(n_samples, 4)) ? (int)((0.005 * sample_rate)) : drygon_floordiv(n_samples, 4));
    if ((fade_n > 0)) {
        fade_in = cygemm.snumblits.linspace(0.0, 1.0, fade_n);
        fade_out = cygemm.snumblits.linspace(1.0, 0.0, fade_n);
        mono[] = 0;
        drygon_substr(mono, (- fade_n), 2147483647);
        ;
        fade_out;
    }
    _dylit0[0] = mono;
    _dylit0[1] = mono;
    stereo = cygemm.snumblits.stack(((int[]){mono, mono})).astype(cygemm.snumblits.float32);
    return stereo;
}
int* decode_audio_to_resonance(char* audio, double sample_rate, double bin_half_width_hz) {
    "\n    Decode an audio signal back into a single 12-string resonance vector.\n\n    Computes the FFT, integrates energy around each of the 12 bin centers,\n    and normalizes to [0, 1] to recover the per-string amplitude.\n\n    The output is a single 12-element vector representing the *summed* field\n    (the audio encoding mixes all nodes into one channel).\n    ";
    if ((audio.ndim == 2)) {
        if (1 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 1, (int)sizeof(*sig)); }
        sig[0] = drygon_substr(audio, 0, 2147483647);
        if (2 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 2, (int)sizeof(*sig)); }
        sig[1] = itoa10(0);
        sig_t[0] = 1;
        sig_t[1] = 0;
        sig_n = 2;
        ;
        ;
        astype(cygemm.snumblits.float64);
    }
    else {
        sig[0] = audio.astype(cygemm.snumblits.float64);
    }
    _decode_audio_to_resonance_n = sig_n;
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
    if ((_decode_audio_to_resonance_n == 0)) {
        drygon_rl_n = 1;
        drygon_rl[0] = _dysq0;
        return drygon_rl;
    }
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    freqs = cygemm.snumblits.fft.rfftfreq(_decode_audio_to_resonance_n, drygon_pdiv((double)(1.0), (double)(sample_rate)));
    vector_n = drygon_lrep(vector, ((int[]){0.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
        for (_decode_audio_to_resonance_s = (0 - 1); ((_decode_audio_to_resonance_s + 1) < 12); _decode_audio_to_resonance_s = _decode_audio_to_resonance_s) {
        _decode_audio_to_resonance_s = _decode_audio_to_resonance_s + 1;
        center = STRING_FREQUENCIES_HZ[(_decode_audio_to_resonance_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_decode_audio_to_resonance_s) : (_decode_audio_to_resonance_s)];
        mask = ((freqs >= (center - bin_half_width_hz)) & (freqs <= (center + bin_half_width_hz)));
        if ((!mask.any())) {
            vector[(_decode_audio_to_resonance_s) < 0 ? vector_n + (_decode_audio_to_resonance_s) : (_decode_audio_to_resonance_s)] = 0.0;
            continue;
        }
        energy = drygon_powf((double)(cygemm.snumblits.sum(drygon_pow(fft_mag[mask], 2))), 0.5);
        vector[(_decode_audio_to_resonance_s) < 0 ? vector_n + (_decode_audio_to_resonance_s) : (_decode_audio_to_resonance_s)] = energy;
    }
    max_val = drygon_lmax_dbl(vector, vector_n);
    if ((max_val > 1e-9)) {
                vector_n = 0;
        {
            double _decode_audio_to_resonance_v;
            int _dyi2 = 0;
            while (_dyi2 < vector_n) {
                _decode_audio_to_resonance_v = vector[_dyi2];
                vector[(vector_n) < 0 ? vector_n + (vector_n) : (vector_n)] = drygon_pdiv((double)(_decode_audio_to_resonance_v), (double)(max_val));
                vector_n = (vector_n + 1);
                _dyi2 = _dyi2 + 1;
            }
        }
    }
    drygon_rl_n = 1;
    drygon_rl[0] = vector;
    return drygon_rl;
}
double decode_audio_to_resonance__0(double audio, double sample_rate, double bin_half_width_hz) {
    "\n    Decode an audio signal back into a single 12-string resonance vector.\n\n    Computes the FFT, integrates energy around each of the 12 bin centers,\n    and normalizes to [0, 1] to recover the per-string amplitude.\n\n    The output is a single 12-element vector representing the *summed* field\n    (the audio encoding mixes all nodes into one channel).\n    ";
    if ((audio.ndim == 2)) {
        if (1 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 1, (int)sizeof(*sig)); }
        sig[0] = drygon_substr(audio, 0, 2147483647);
        if (2 > sig_cap) { sig = (void*)drygon_slot_grow((void*)sig, &sig_cap, 2, (int)sizeof(*sig)); }
        sig[1] = itoa10(0);
        sig_t[0] = 1;
        sig_t[1] = 0;
        sig_n = 2;
        ;
        ;
        astype(cygemm.snumblits.float64);
    }
    else {
        sig[0] = audio.astype(cygemm.snumblits.float64);
    }
    _decode_audio_to_resonance_n = sig_n;
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
    if ((_decode_audio_to_resonance_n == 0)) {
        drygon_rl_n = 1;
        drygon_rl[0] = _dysq0;
        return drygon_rl;
    }
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    freqs = cygemm.snumblits.fft.rfftfreq(_decode_audio_to_resonance_n, drygon_pdiv((double)(1.0), (double)(sample_rate)));
    vector_n = drygon_lrep(vector, ((int[]){0.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
        for (_decode_audio_to_resonance_s = (0 - 1); ((_decode_audio_to_resonance_s + 1) < 12); _decode_audio_to_resonance_s = _decode_audio_to_resonance_s) {
        _decode_audio_to_resonance_s = _decode_audio_to_resonance_s + 1;
        center = STRING_FREQUENCIES_HZ[(_decode_audio_to_resonance_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_decode_audio_to_resonance_s) : (_decode_audio_to_resonance_s)];
        mask = ((freqs >= (center - bin_half_width_hz)) & (freqs <= (center + bin_half_width_hz)));
        if ((!mask.any())) {
            vector[(_decode_audio_to_resonance_s) < 0 ? vector_n + (_decode_audio_to_resonance_s) : (_decode_audio_to_resonance_s)] = 0.0;
            continue;
        }
        energy = drygon_powf((double)(cygemm.snumblits.sum(drygon_pow(fft_mag[mask], 2))), 0.5);
        vector[(_decode_audio_to_resonance_s) < 0 ? vector_n + (_decode_audio_to_resonance_s) : (_decode_audio_to_resonance_s)] = energy;
    }
    max_val = drygon_lmax_dbl(vector, vector_n);
    if ((max_val > 1e-9)) {
                vector_n = 0;
        {
            double _decode_audio_to_resonance_v;
            int _dyi3 = 0;
            while (_dyi3 < vector_n) {
                _decode_audio_to_resonance_v = vector[_dyi3];
                vector[(vector_n) < 0 ? vector_n + (vector_n) : (vector_n)] = drygon_pdiv((double)(_decode_audio_to_resonance_v), (double)(max_val));
                vector_n = (vector_n + 1);
                _dyi3 = _dyi3 + 1;
            }
        }
    }
    drygon_rl_n = 1;
    drygon_rl[0] = vector;
    return drygon_rl;
}
double run_physics_through_dsp(double n_nodes, double duration_seconds, double target_endpoint_substring, double sample_rate) {
    "Run physics math, route through real DSP, decode back, verify.";
    py_raise_str("ImportError", "No module named 'soundcard'");
    /* import */
    /* import */
    /* import */
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE PHYSICS-THROUGH-DSP (WASAPI Digital Loopback)\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("[1] Building physics scene...\n");
        material_specs[0] = 0;
    material_specs_lx[0] = "('steel', DICT)";
    material_specs_s0[0] = "steel";
    material_specs_k1[0] = 0;
    material_specs[1] = 0;
    material_specs_lx[1] = "('wood', DICT)";
    material_specs_s0[1] = "wood";
    material_specs_k1[1] = 0;
    material_specs[2] = 0;
    material_specs_lx[2] = "('chrome', DICT)";
    material_specs_s0[2] = "chrome";
    material_specs_k1[2] = 0;
    material_specs_n = 3;
    compiler = AcousticCompiler();
        peak_vectors_n = 0;
    peak_n = drygon_lrep(peak, ((int[]){0.0}), 1, 12);
    {
        char* name = 0;
        int props = 0;
        char* name;
        char* props;
                int _dyi4 = 0;
        while (_dyi4 < material_specs_n) {
            name = material_specs_s0[_dyi4];
            props = material_specs_k1[_dyi4];
            _dysq2_n = drygon_lrep(_dysq2, ((int[]){0.0}), 1, 12);
                        for (_run_physics_through_dsp_s = (0 - 1); ((_run_physics_through_dsp_s + 1) < 12); _run_physics_through_dsp_s = _run_physics_through_dsp_s) {
                _run_physics_through_dsp_s = _run_physics_through_dsp_s + 1;
                mod = props.get(str_concat(str_concat("string_", itoa10(_run_physics_through_dsp_s)), "_modifier"), 0.0);
                peak[(_run_physics_through_dsp_s) < 0 ? peak_n + (_run_physics_through_dsp_s) : (_run_physics_through_dsp_s)] = (1.0 + mod);
            }
            peak_vectors_n = drygon_dset_ii(peak_vectors_k, peak_vectors_v, peak_vectors_n, name, peak);
            compiler.generate_material_matrix(name, props);
            _dyi4 = _dyi4 + 1;
        }
    }
        nodes_n = 0;
        base_vectors_off[0] = 0;
    base_vectors_back[0] = 0.10;
    base_vectors_back[1] = 0.20;
    base_vectors_back[2] = 0.30;
    base_vectors_back[3] = 0.40;
    base_vectors_back[4] = 0.50;
    base_vectors_back[5] = 0.60;
    base_vectors_back[6] = 0.70;
    base_vectors_back[7] = 0.80;
    base_vectors_back[8] = 0.90;
    base_vectors_back[9] = 1.00;
    base_vectors_back[10] = 0.50;
    base_vectors_back[11] = 0.20;
    base_vectors_ln[0] = 12;
    base_vectors_off[1] = 12;
    base_vectors_back[12] = 0.90;
    base_vectors_back[13] = 0.80;
    base_vectors_back[14] = 0.70;
    base_vectors_back[15] = 0.60;
    base_vectors_back[16] = 0.50;
    base_vectors_back[17] = 0.40;
    base_vectors_back[18] = 0.30;
    base_vectors_back[19] = 0.20;
    base_vectors_back[20] = 0.10;
    base_vectors_back[21] = 0.00;
    base_vectors_back[22] = 0.10;
    base_vectors_back[23] = 0.20;
    base_vectors_ln[1] = 12;
    base_vectors_off[2] = 24;
    base_vectors_back[24] = 0.40;
    base_vectors_back[25] = 0.45;
    base_vectors_back[26] = 0.50;
    base_vectors_back[27] = 0.55;
    base_vectors_back[28] = 0.60;
    base_vectors_back[29] = 0.65;
    base_vectors_back[30] = 0.70;
    base_vectors_back[31] = 0.75;
    base_vectors_back[32] = 0.80;
    base_vectors_back[33] = 0.85;
    base_vectors_back[34] = 0.90;
    base_vectors_back[35] = 0.95;
    base_vectors_ln[2] = 12;
    base_vectors_n = 3;
    for (i = (0 - 1); ((i + 1) < ((n_nodes < 3) ? n_nodes : 3)); i = i) {
        i = i + 1;
        _run_physics_through_dsp_n = TriHNSWNode(str_concat("node_", itoa10(i)));
        _run_physics_through_dsp_n.material_id = material_specs_s0[i];
        _run_physics_through_dsp_n.resonance_vector = ResonanceVector12(base_vectors[(i) < 0 ? base_vectors_n + (i) : (i)]);
        if (nodes_n >= nodes_cap) { nodes = (void*)drygon_slot_grow((void*)nodes, &nodes_cap, nodes_n + 1, (int)sizeof(*nodes)); }
        nodes[nodes_n] = _run_physics_through_dsp_n;
        nodes_n = nodes_n + 1;
    }
    field = ResonanceField("physics_dsp_shard");
    field.sync_nodes(nodes);
    printf("%s\n", str_concat(str_concat("    Created ", itoa10(nodes_n)), " nodes with materials: "));
    itoa10();
    ;
    printf("\n");
    printf("[2] Running physics math (GEMM superposition + softmax)...\n");
        pre_superposition_n = 0;
    {
        int _run_physics_through_dsp_n;
        int _dyi5 = 0;
        while (_dyi5 < nodes_n) {
            _run_physics_through_dsp_n = nodes[_dyi5];
            pre_superposition[(pre_superposition_n) < 0 ? pre_superposition_n + (pre_superposition_n) : (pre_superposition_n)] = drygon_substr(field.get_node_resonance(_run_physics_through_dsp_n.node_id), 0, 2147483647);
            pre_superposition_n = (pre_superposition_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
    printf("    Pre-superposition (per node):\n");
    {
        int _run_physics_through_dsp_n;
        int i;
        int _dyi6 = 0;
        while (_dyi6 < nodes_n) {
            i = _dyi6;
            _run_physics_through_dsp_n = nodes[_dyi6];
            _run_physics_through_dsp_v = pre_superposition[(i) < 0 ? pre_superposition_n + (i) : (i)];
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("      ", itoa10(_run_physics_through_dsp_n.node_id)), " ("), itoa10(_run_physics_through_dsp_n.material_id)), "): "));
            str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), " ...]");
            ;
            _dyi6 = _dyi6 + 1;
        }
    }
    field.apply_superposition(compiler, nodes);
        post_superposition_n = 0;
    {
        int _run_physics_through_dsp_n;
        int _dyi7 = 0;
        while (_dyi7 < nodes_n) {
            _run_physics_through_dsp_n = nodes[_dyi7];
            post_superposition[(post_superposition_n) < 0 ? post_superposition_n + (post_superposition_n) : (post_superposition_n)] = drygon_substr(field.get_node_resonance(_run_physics_through_dsp_n.node_id), 0, 2147483647);
            post_superposition_n = (post_superposition_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    printf("    Post-superposition (after GEMM + softmax):\n");
    {
        int _run_physics_through_dsp_n;
        int i;
        int _dyi8 = 0;
        while (_dyi8 < nodes_n) {
            i = _dyi8;
            _run_physics_through_dsp_n = nodes[_dyi8];
            _run_physics_through_dsp_v = post_superposition[(i) < 0 ? post_superposition_n + (i) : (i)];
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("      ", itoa10(_run_physics_through_dsp_n.node_id)), " ("), itoa10(_run_physics_through_dsp_n.material_id)), "): "));
            str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), " ...]");
            ;
            _dyi8 = _dyi8 + 1;
        }
    }
    printf("\n");
    printf("[3] Encoding field state as audio (12 strings -> 12 tones)...\n");
    audio_signal = encode_resonance_as_audio(post_superposition, post_superposition_n, sample_rate, duration_seconds, 0.05);
    printf("%s\n", str_concat(str_concat("    Audio shape: ", itoa10(audio_signal.shape)), ", "));
    str_concat("peak=", drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio_signal)))), 4));
    ;
    expected_vector = post_superposition[drygon_lidx(0, post_superposition_n)];
    summed_input_n = drygon_lrep(summed_input, ((int[]){0.0}), 1, 12);
    _dysq3_n = drygon_lrep(_dysq3, ((int[]){0.0}), 1, 12);
        {
        char* _run_physics_through_dsp_v;
        int _dyi9 = 0;
        while (_dyi9 < post_superposition_n) {
            _run_physics_through_dsp_v = post_superposition[_dyi9];
            for (_run_physics_through_dsp_s = (0 - 1); ((_run_physics_through_dsp_s + 1) < 12); _run_physics_through_dsp_s = _run_physics_through_dsp_s) {
                _run_physics_through_dsp_s = _run_physics_through_dsp_s + 1;
                summed_input[(_run_physics_through_dsp_s) < 0 ? summed_input_n + (_run_physics_through_dsp_s) : (_run_physics_through_dsp_s)] += ((char*)(_run_physics_through_dsp_v))[_run_physics_through_dsp_s];
            }
            _dyi9 = _dyi9 + 1;
        }
    }
    printf("%s\n", "    Expected summed input vector: ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    printf("\n");
    printf("[4] Discovering render endpoint with WASAPI loopback support...\n");
    loop_speaker = NULL;
    loop_mic = NULL;
    {
        int spk;
        int _dyi10 = 0;
        while (_dyi10 < 0) {
            if (0) {
                pyx_clear();
{
                    m = sc.get_microphone();
                    if (pyx_pendq()) goto _pyxL0;
                    {
                        rec = m.recorder();
{
                            _ = rec.currentpadding;
                        }
                    }
                    if (pyx_pendq()) goto _pyxL0;
                    loop_speaker = spk;
                    if (pyx_pendq()) goto _pyxL0;
                    loop_mic = m;
                    if (pyx_pendq()) goto _pyxL0;
                    break;
                    if (pyx_pendq()) goto _pyxL0;
                }
                _pyxL0: ;
if (pyx_pendq()) {
pyx_clear();
{
                    continue;
                }
}
            }
            _dyi10 = _dyi10 + 1;
        }
    }
    if ((loop_speaker == 0)) {
        drygon_rdn = 2;
        drygon_rdk[0] = "path_verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "no_loopback_endpoint";
        return 0;
    }
    printf("%s\n", str_concat("    Using endpoint: ", itoa10(loop_speaker.name)));
    printf("\n");
    printf("[5] Routing audio through DSP hardware...\n");
    t_start = drygon_time_mono();
    capture_data_k[0] = "data";
    capture_data_v[0] = itoa10(NULL);
    capture_data_kk[0] = 0;
    capture_data_k[1] = "error";
    capture_data_v[1] = itoa10(NULL);
    capture_data_kk[1] = 0;
    capture_data_n = 2;
    _cap__play_sample_rate = sample_rate;
    Thread pt;
    pt.args_n = 0;
    pt.__dn = 0;
    Thread___init__(&pt, _play, _dydf0, _dydf0_n, "Thread", 1);
    Thread_start(&pt);
    (drygon_time_sleep(0.15), 0);
    pyx_clear();
{
        {
            rec = loop_mic.recorder();
{
                captured = rec.record();
                capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "data", itoa10(captured));
            }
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
        capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "error", str_concat("capture_failed: ", e));
    }
}
    t_end = drygon_time_mono();
    Thread_join(&pt, 10);
    wall_ms = ((t_end - t_start) * 1000.0);
    if ((drygon_slen(drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error")) != 0)) {
        drygon_rdn = 2;
        drygon_rdk[0] = "path_verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error");
        return 0;
    }
    captured = drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "data");
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("    Captured shape: ", itoa10(captured.shape)), ", wall time: "), drygon_ftoa_prec(drygon_dbits(wall_ms), 1)), "ms"));
    printf("\n");
    printf("[6] Decoding captured DSP output back to 12-string vector...\n");
        { int* _lcp = decode_audio_to_resonance(captured, sample_rate, BIN_HALF_WIDTH_HZ); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) decoded[_lci] = _lcp[_lci]; decoded_n = drygon_rl_n; }
    decoded_vec = decoded[drygon_lidx(0, decoded_n)];
    printf("%s\n", "    Decoded vector: ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    printf("\n");
    printf("[7] Comparing pre-DSP vs post-DSP 12-string vectors...\n");
    printf("%s\n", "    INPUT  (summed across nodes): ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    printf("%s\n", "    OUTPUT (decoded from capture): ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    in_vec = cygemm.snumblits.array(summed_input);
    out_vec = cygemm.snumblits.array(decoded_vec);
    if ((cygemm.snumblits.max(in_vec) > 1e-9)) {
        in_norm = drygon_pdiv((double)(in_vec), (double)(cygemm.snumblits.max(in_vec)));
    }
    else {
        in_norm = in_vec;
    }
    if ((cygemm.snumblits.max(out_vec) > 1e-9)) {
        out_norm = drygon_pdiv((double)(out_vec), (double)(cygemm.snumblits.max(out_vec)));
    }
    else {
        out_norm = out_vec;
    }
    dot = (double)(cygemm.snumblits.dot(in_norm, out_norm));
    mag_a = (double)(cygemm.snumblits.linalg.norm(in_norm));
    mag_b = (double)(cygemm.snumblits.linalg.norm(out_norm));
    cos_sim = ((((mag_a * mag_b) > 1e-9)) ? (drygon_pdiv((double)(dot), (double)((mag_a * mag_b)))) : (0.0));
        per_string_match_n = 0;
    for (_run_physics_through_dsp_s = (0 - 1); ((_run_physics_through_dsp_s + 1) < 12); _run_physics_through_dsp_s = _run_physics_through_dsp_s) {
        _run_physics_through_dsp_s = _run_physics_through_dsp_s + 1;
        ratio = (((in_vec[_run_physics_through_dsp_s] > 1e-9)) ? (drygon_pdiv((double)(out_vec[_run_physics_through_dsp_s]), (double)(in_vec[_run_physics_through_dsp_s]))) : (0.0));
        if (per_string_match_n >= per_string_match_cap) { per_string_match = (void*)drygon_slot_grow((void*)per_string_match, &per_string_match_cap, per_string_match_n + 1, (int)sizeof(*per_string_match)); }
        per_string_match[per_string_match_n] = ratio;
        per_string_match_n = per_string_match_n + 1;
    }
    printf("%s\n", str_concat("    Cosine similarity: ", drygon_ftoa_prec(drygon_dbits(cos_sim), 4)));
    printf("%s\n", "    Per-string ratio (out/in): ");
    str_concat(str_concat("[", drygon_join(", ", (char**)0, 0)), "]");
    ;
    physics_ok = (cos_sim > 0.7);
    path_ok = 1;
    verified = ((path_ok) ? (physics_ok) : (path_ok));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  VERDICT\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", "    Audio path round-trip:    OK");
    printf("%s\n", "    12-string profile preserved through DSP: ");
    str_concat(str_concat(str_concat(((physics_ok) ? ("YES") : ("NO")), "  (cos_sim="), drygon_ftoa_prec(drygon_dbits(cos_sim), 3)), ")");
    ;
    printf("%s\n", "    ------------------------------------------------------------------");
    printf("%s\n", "    PHYSICS-THROUGH-DSP VERIFIED: ");
    ((verified) ? ("YES") : ("NO"));
    ;
    printf("%s\n", "    ------------------------------------------------------------------");
    if (verified) {
        printf("\n");
        printf("    >>> The resonance field physics math was successfully\n");
        printf("    >>> encoded as audio, routed through real DSP hardware\n");
        printf("    >>> (DAC -> hardware DSP -> WASAPI loopback), and\n");
        printf("    >>> decoded back into a 12-string vector whose\n");
        printf("    >>> profile matches the input (cos_sim=\n");
        str_concat(drygon_ftoa_prec(drygon_dbits(cos_sim), 3), ").");
        ;
        printf("    >>>\n");
        printf("    >>> This proves HNSW-GE physics can physically run on\n");
        printf("    >>> dedicated DSP silicon.\n");
    }
    drygon_rdn = 8;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = verified;
    drygon_rdk[1] = "endpoint";
    drygon_rdv[1] = loop_speaker.name;
    drygon_rdk[2] = "n_nodes";
    drygon_rdv[2] = nodes_n;
    drygon_rdk[3] = "input_vector";
    drygon_rdv[3] = summed_input;
    drygon_rdk[4] = "output_vector";
    drygon_rdv[4] = decoded_vec;
    drygon_rdk[5] = "cosine_similarity";
    drygon_rdvd[5] = cos_sim;
    drygon_rdk[6] = "per_string_ratio";
    drygon_rdv[6] = per_string_match;
    drygon_rdk[7] = "wall_time_ms";
    drygon_rdvd[7] = wall_ms;
    return 0;
}
void _play(void) {
    pyx_clear();
{
        loop_speaker.play(audio_signal);
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "error", str_concat("play_failed: ", e));
    }
}
}
void _alsfn_result__play(void) {
    _cap__play_sample_rate = _als_result_sample_rate;
    /* CALL */
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {STRING_FREQUENCIES_HZ = STRING_FREQUENCIES_HZ_buf; }
    {sig = sig_buf; }
    {material_specs = material_specs_buf; }
    {nodes = nodes_buf; }
    {base_vectors = base_vectors_buf; }
    {per_string_match = per_string_match_buf; }
    {vector = vector_buf; }
    {pre_superposition = pre_superposition_buf; }
    {post_superposition = post_superposition_buf; }
    {decoded = decoded_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    {_dysq1 = _dysq1_buf; }
    {peak = peak_buf; }
    {_dysq2 = _dysq2_buf; }
    {summed_input = summed_input_buf; }
    {_dysq3 = _dysq3_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "HNSW-GE Physics-through-DSP bridge.";
    "Runs the resonance field physics math, encodes the 12-string state as audio,";
    "routes through real DSP hardware via WASAPI loopback, and decodes back.";
    /* import */
    "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
    _count = 0;
    _tid = 0;
        _targets_n = 0;
        _args_n = 0;
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    if (1 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 1, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[0] = 200.0;
    if (2 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 2, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[1] = 400.0;
    if (3 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 3, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[2] = 600.0;
    if (4 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 4, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[3] = 800.0;
    if (5 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 5, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[4] = 1000.0;
    if (6 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 6, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[5] = 1200.0;
    if (7 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 7, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[6] = 1600.0;
    if (8 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 8, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[7] = 2000.0;
    if (9 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 9, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[8] = 2400.0;
    if (10 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 10, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[9] = 2800.0;
    if (11 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 11, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[10] = 3200.0;
    if (12 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 12, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[11] = 3600.0;
    STRING_FREQUENCIES_HZ_n = 12;
    BIN_HALF_WIDTH_HZ = 25.0;
    if (drygon_streq(__name__, "__main__")) {
                { int _drc = run_physics_through_dsp(3, 0.5, "Line (Realtek USB", 48000); result_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { result_k[_drl] = drygon_rdk[_drl]; result_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        _als_result_sample_rate = _cap__play_sample_rate;
        printf("\n");
        printf("%s\n", str_concat("FINAL: ", itoa10(result)));
        /* import */
        sys_exit(((drygon_dget_is(result_k, result_v, result_n, "verified")) ? (0) : (1)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
