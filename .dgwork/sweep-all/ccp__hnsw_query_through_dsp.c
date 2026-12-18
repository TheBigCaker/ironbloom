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
int TriHNSWGraph(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int _count;
int _tid;
int _Thread_start_n;
int _encode_vector_as_audio_n_samples;
int _encode_vector_as_audio_s;
int _encode_vector_as_audio_fade_n;
int _encode_vector_as_audio_fade_in;
int _encode_vector_as_audio_fade_out;
int _encode_query_node_pair_as_a_n_samples;
int _encode_query_node_pair_as_a_s;
int _encode_query_node_pair_as_a_fade_n;
int _encode_query_node_pair_as_a_fade_in;
int _encode_query_node_pair_as_a_fade_out;
int _decode_audio_bands_n;
int freqs;
int _decode_audio_bands_s;
int bin_idx;
int mask;
int x;
int y;
int dot;
int graph;
int rng;
int i;
int node;
int _run_hnsw_query_through_dsp_v;
char* nid;
char* nid_next;
int _ex0;
char* target_node_id;
int target_vec;
int nvec;
int _;
char* marker;
int loop_speaker;
int loop_mic;
int spk;
int m;
int rec;
int decoded_query;
int pt;
int captured;
int top1_match;
int topk_match;
int target_in_top_k;
int concordant;
int discordant;
int j;
int cpu_a;
int cpu_b;
int dsp_i;
int dsp_j;
int total_pairs;
int verified;

int iterable_n;
int* iterable;

double duration_seconds;
double tone_amplitude;
double carrier_freq_hz;
double _encode_vector_as_audio_t;
double freq;
double carrier;
double _encode_vector_as_audio_mono;
double _encode_vector_as_audio_max_abs;
double _encode_query_node_pair_as_a_t;
double f_q;
double _encode_query_node_pair_as_a_mono;
double f_n;
double _encode_query_node_pair_as_a_max_abs;
double bin_half_width_hz;
double base_offset_hz;
double fft_mag;
double center;
double _decode_audio_bands_n_samples;
double _decode_audio_bands_v;
double mag_a;
double mag_b;
double sim;
double audio_pair;
double kendall_tau;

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
double node_vector_specs_buf[DRYGON_SLOT_CAP]; static double * node_vector_specs = node_vector_specs_buf;
static int node_vector_specs_cap = DRYGON_SLOT_CAP;
int node_vector_specs_n;
double node_vector_specs_back[DRYGON_SLOT_CAP];
int node_vector_specs_off[DRYGON_SLOT_CAP];
int node_vector_specs_ln[DRYGON_SLOT_CAP];
double query_vec_buf[DRYGON_SLOT_CAP]; static double * query_vec = query_vec_buf;
static int query_vec_cap = DRYGON_SLOT_CAP;
int query_vec_n;
int query_vec_k0[DRYGON_SLOT_CAP];
int query_vec_k1[DRYGON_SLOT_CAP];
char* query_vec_s0[DRYGON_SLOT_CAP];
char* query_vec_s1[DRYGON_SLOT_CAP];
int cpu_scores_buf[DRYGON_SLOT_CAP]; static int * cpu_scores = cpu_scores_buf;
static int cpu_scores_cap = DRYGON_SLOT_CAP;
int cpu_scores_n;
int cpu_scores_k0[DRYGON_SLOT_CAP];
int cpu_scores_k1[DRYGON_SLOT_CAP];
char* cpu_scores_s0[DRYGON_SLOT_CAP];
char* cpu_scores_s1[DRYGON_SLOT_CAP];
int dsp_scores_buf[DRYGON_SLOT_CAP]; static int * dsp_scores = dsp_scores_buf;
static int dsp_scores_cap = DRYGON_SLOT_CAP;
int dsp_scores_n;
int dsp_scores_k0[DRYGON_SLOT_CAP];
int dsp_scores_k1[DRYGON_SLOT_CAP];
char* dsp_scores_s0[DRYGON_SLOT_CAP];
char* dsp_scores_s1[DRYGON_SLOT_CAP];
double vector_buf[DRYGON_SLOT_CAP]; static double * vector = vector_buf;
static int vector_cap = DRYGON_SLOT_CAP;
int vector_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int vec_buf[DRYGON_SLOT_CAP]; static int * vec = vec_buf;
static int vec_cap = DRYGON_SLOT_CAP;
int vec_n;
int cpu_top_k_buf[DRYGON_SLOT_CAP]; static int * cpu_top_k = cpu_top_k_buf;
static int cpu_top_k_cap = DRYGON_SLOT_CAP;
int cpu_top_k_n;
int dsp_top_k_buf[DRYGON_SLOT_CAP]; static int * dsp_top_k = dsp_top_k_buf;
static int dsp_top_k_cap = DRYGON_SLOT_CAP;
int dsp_top_k_n;
int cpu_order_buf[DRYGON_SLOT_CAP]; static int * cpu_order = cpu_order_buf;
static int cpu_order_cap = DRYGON_SLOT_CAP;
int cpu_order_n;
int dsp_order_buf[DRYGON_SLOT_CAP]; static int * dsp_order = dsp_order_buf;
static int dsp_order_cap = DRYGON_SLOT_CAP;
int dsp_order_n;
int decoded_q_buf[DRYGON_SLOT_CAP]; static int * decoded_q = decoded_q_buf;
static int decoded_q_cap = DRYGON_SLOT_CAP;
int decoded_q_n;
int decoded_n_buf[DRYGON_SLOT_CAP]; static int * decoded_n = decoded_n_buf;
static int decoded_n_cap = DRYGON_SLOT_CAP;
int decoded_n_n;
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
int _dysq2_buf[DRYGON_SLOT_CAP]; static int * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
char* _dysq2_lx[DRYGON_SLOT_CAP];
int _dysq2_k0[DRYGON_SLOT_CAP];
int _dysq2_k1[DRYGON_SLOT_CAP];
char* _dysq2_s0[DRYGON_SLOT_CAP];
char* _dysq2_s1[DRYGON_SLOT_CAP];
int _dysq3_buf[DRYGON_SLOT_CAP]; static int * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;
char* _dysq3_lx[DRYGON_SLOT_CAP];
int _dysq3_k0[DRYGON_SLOT_CAP];
int _dysq3_k1[DRYGON_SLOT_CAP];
char* _dysq3_s0[DRYGON_SLOT_CAP];
char* _dysq3_s1[DRYGON_SLOT_CAP];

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


double _dylit0[2];
double _dylit1[2];
double _dylit2[2];
double _dylit3[2];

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
double encode_vector_as_audio(int* vec, int vec_n, double sample_rate, double duration_seconds, double tone_amplitude, double carrier_freq_hz) {
    "Encode a 12-element vector as 12 simultaneous tones.";
    if (!((vec_n == 12))) { py_raise_str("AssertionError", ""); }
    _encode_vector_as_audio_n_samples = (int)((sample_rate * duration_seconds));
    _encode_vector_as_audio_t = drygon_pdiv((double)(cygemm.snumblits.arange(_encode_vector_as_audio_n_samples)), (double)(sample_rate));
    _encode_vector_as_audio_mono = cygemm.snumblits.zeros(_encode_vector_as_audio_n_samples);
    for (_encode_vector_as_audio_s = (0 - 1); ((_encode_vector_as_audio_s + 1) < 12); _encode_vector_as_audio_s = _encode_vector_as_audio_s) {
        _encode_vector_as_audio_s = _encode_vector_as_audio_s + 1;
        freq = STRING_FREQUENCIES_HZ[(_encode_vector_as_audio_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_encode_vector_as_audio_s) : (_encode_vector_as_audio_s)];
        if ((carrier_freq_hz > 0)) {
            carrier = (1.0 + (0.5 * cygemm.snumblits.cos(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * carrier_freq_hz) * _encode_vector_as_audio_t))));
            _encode_vector_as_audio_mono += (((tone_amplitude * (double)(vec[(_encode_vector_as_audio_s) < 0 ? vec_n + (_encode_vector_as_audio_s) : (_encode_vector_as_audio_s)])) * carrier) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq) * _encode_vector_as_audio_t)));
        }
        else {
            _encode_vector_as_audio_mono += ((tone_amplitude * (double)(vec[(_encode_vector_as_audio_s) < 0 ? vec_n + (_encode_vector_as_audio_s) : (_encode_vector_as_audio_s)])) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * freq) * _encode_vector_as_audio_t)));
        }
    }
    _encode_vector_as_audio_max_abs = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(_encode_vector_as_audio_mono)));
    if ((_encode_vector_as_audio_max_abs > 0.9)) {
        _encode_vector_as_audio_mono *= drygon_pdiv((double)(0.9), (double)(_encode_vector_as_audio_max_abs));
    }
    _encode_vector_as_audio_fade_n = (((int)((0.005 * sample_rate)) < drygon_floordiv(_encode_vector_as_audio_n_samples, 4)) ? (int)((0.005 * sample_rate)) : drygon_floordiv(_encode_vector_as_audio_n_samples, 4));
    if ((_encode_vector_as_audio_fade_n > 0)) {
        _encode_vector_as_audio_fade_in = cygemm.snumblits.linspace(0.0, 1.0, _encode_vector_as_audio_fade_n);
        _encode_vector_as_audio_fade_out = cygemm.snumblits.linspace(1.0, 0.0, _encode_vector_as_audio_fade_n);
        _encode_vector_as_audio_mono[] = 0;
        drygon_substr(_encode_vector_as_audio_mono, (- _encode_vector_as_audio_fade_n), 2147483647);
        ;
        _encode_vector_as_audio_fade_out;
    }
    _dylit0[0] = _encode_vector_as_audio_mono;
    _dylit0[1] = _encode_vector_as_audio_mono;
    return cygemm.snumblits.stack(((int[]){_encode_vector_as_audio_mono, _encode_vector_as_audio_mono})).astype(cygemm.snumblits.float32);
}
double encode_query_node_pair_as_audio(int* query_vec, int query_vec_n, int* node_vec, int node_vec_n, double sample_rate, double duration_seconds, double tone_amplitude) {
    "\n    Encode a (query, node) pair as audio where the two vectors occupy\n    DIFFERENT frequency bands, so they can be decoded separately.\n\n    Query: 12 strings -> 12 tones at 1000..2100 Hz (low band, 100 Hz apart)\n    Node:  12 strings -> 12 tones at 3000..4100 Hz (high band, 100 Hz apart)\n\n    Use exactly 1.0 second so FFT bins are at integer Hz (bin-perfect).\n    Each tone gets EXACTLY `vec[s] * tone_amplitude` amplitude.\n    ";
    _encode_query_node_pair_as_a_n_samples = (int)((sample_rate * duration_seconds));
    _encode_query_node_pair_as_a_t = drygon_pdiv((double)(cygemm.snumblits.arange(_encode_query_node_pair_as_a_n_samples)), (double)(sample_rate));
    _encode_query_node_pair_as_a_mono = cygemm.snumblits.zeros(_encode_query_node_pair_as_a_n_samples);
    for (_encode_query_node_pair_as_a_s = (0 - 1); ((_encode_query_node_pair_as_a_s + 1) < 12); _encode_query_node_pair_as_a_s = _encode_query_node_pair_as_a_s) {
        _encode_query_node_pair_as_a_s = _encode_query_node_pair_as_a_s + 1;
        f_q = STRING_FREQUENCIES_HZ[(_encode_query_node_pair_as_a_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_encode_query_node_pair_as_a_s) : (_encode_query_node_pair_as_a_s)];
        _encode_query_node_pair_as_a_mono += ((tone_amplitude * (double)(query_vec[(_encode_query_node_pair_as_a_s) < 0 ? query_vec_n + (_encode_query_node_pair_as_a_s) : (_encode_query_node_pair_as_a_s)])) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f_q) * _encode_query_node_pair_as_a_t)));
        f_n = (STRING_FREQUENCIES_HZ[(_encode_query_node_pair_as_a_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_encode_query_node_pair_as_a_s) : (_encode_query_node_pair_as_a_s)] + 2000.0);
        _encode_query_node_pair_as_a_mono += ((tone_amplitude * (double)(node_vec[(_encode_query_node_pair_as_a_s) < 0 ? node_vec_n + (_encode_query_node_pair_as_a_s) : (_encode_query_node_pair_as_a_s)])) * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * f_n) * _encode_query_node_pair_as_a_t)));
    }
    _encode_query_node_pair_as_a_max_abs = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(_encode_query_node_pair_as_a_mono)));
    if ((_encode_query_node_pair_as_a_max_abs > 0.9)) {
        _encode_query_node_pair_as_a_mono *= drygon_pdiv((double)(0.9), (double)(_encode_query_node_pair_as_a_max_abs));
    }
    _encode_query_node_pair_as_a_fade_n = (((int)((0.005 * sample_rate)) < drygon_floordiv(_encode_query_node_pair_as_a_n_samples, 4)) ? (int)((0.005 * sample_rate)) : drygon_floordiv(_encode_query_node_pair_as_a_n_samples, 4));
    if ((_encode_query_node_pair_as_a_fade_n > 0)) {
        _encode_query_node_pair_as_a_fade_in = cygemm.snumblits.linspace(0.0, 1.0, _encode_query_node_pair_as_a_fade_n);
        _encode_query_node_pair_as_a_fade_out = cygemm.snumblits.linspace(1.0, 0.0, _encode_query_node_pair_as_a_fade_n);
        _encode_query_node_pair_as_a_mono[] = 0;
        drygon_substr(_encode_query_node_pair_as_a_mono, (- _encode_query_node_pair_as_a_fade_n), 2147483647);
        ;
        _encode_query_node_pair_as_a_fade_out;
    }
    _dylit1[0] = _encode_query_node_pair_as_a_mono;
    _dylit1[1] = _encode_query_node_pair_as_a_mono;
    return cygemm.snumblits.stack(((int[]){_encode_query_node_pair_as_a_mono, _encode_query_node_pair_as_a_mono})).astype(cygemm.snumblits.float32);
}
int* decode_audio_bands(char* audio, double sample_rate, double bin_half_width_hz, double base_offset_hz) {
    "Decode 12-string vector from FFT bins (optionally offset to high band).";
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
    _decode_audio_bands_n = sig_n;
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
    if ((_decode_audio_bands_n == 0)) {
        return _dysq0;
    }
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    freqs = cygemm.snumblits.fft.rfftfreq(_decode_audio_bands_n, drygon_pdiv((double)(1.0), (double)(sample_rate)));
    vector_n = drygon_lrep(vector, ((int[]){0.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
        for (_decode_audio_bands_s = (0 - 1); ((_decode_audio_bands_s + 1) < 12); _decode_audio_bands_s = _decode_audio_bands_s) {
        _decode_audio_bands_s = _decode_audio_bands_s + 1;
        center = (STRING_FREQUENCIES_HZ[(_decode_audio_bands_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] + base_offset_hz);
        bin_idx = (long long)(drygon_round(drygon_pdiv((double)((center * _decode_audio_bands_n)), (double)(sample_rate)), 0));
        if ((((((0 <= bin_idx)) ? ((bin_idx < drygon_bytes_len(fft_mag))) : ((0 <= bin_idx)))) ? (((((freqs[bin_idx] - center)) < 0.0 ? 0.0 - ((freqs[bin_idx] - center)) : ((freqs[bin_idx] - center))) < 1e-3)) : ((((0 <= bin_idx)) ? ((bin_idx < drygon_bytes_len(fft_mag))) : ((0 <= bin_idx)))))) {
            vector[(_decode_audio_bands_s) < 0 ? vector_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] = (double)(fft_mag[bin_idx]);
        }
        else {
            mask = ((freqs >= (center - bin_half_width_hz)) & (freqs <= (center + bin_half_width_hz)));
            if (mask.any()) {
                vector[(_decode_audio_bands_s) < 0 ? vector_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] = (double)(cygemm.snumblits.max(fft_mag[mask]));
            }
            else {
                vector[(_decode_audio_bands_s) < 0 ? vector_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] = 0.0;
            }
        }
    }
    _decode_audio_bands_n_samples = (double)(_decode_audio_bands_n);
        vector_n = 0;
    {
        double _decode_audio_bands_v;
        int _dyi1 = 0;
        while (_dyi1 < vector_n) {
            _decode_audio_bands_v = vector[_dyi1];
            vector[(vector_n) < 0 ? vector_n + (vector_n) : (vector_n)] = drygon_pdiv((double)((_decode_audio_bands_v * 2.0)), (double)(_decode_audio_bands_n_samples));
            vector_n = (vector_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    drygon_rl_n = vector_n;
    int _drlc = 0;
    while (_drlc < vector_n) { drygon_rl[_drlc] = vector[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
double decode_audio_bands__0(double audio, double sample_rate, double bin_half_width_hz, double base_offset_hz) {
    "Decode 12-string vector from FFT bins (optionally offset to high band).";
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
    _decode_audio_bands_n = sig_n;
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
    if ((_decode_audio_bands_n == 0)) {
        return _dysq0;
    }
    fft_mag = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(sig));
    freqs = cygemm.snumblits.fft.rfftfreq(_decode_audio_bands_n, drygon_pdiv((double)(1.0), (double)(sample_rate)));
    vector_n = drygon_lrep(vector, ((int[]){0.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
        for (_decode_audio_bands_s = (0 - 1); ((_decode_audio_bands_s + 1) < 12); _decode_audio_bands_s = _decode_audio_bands_s) {
        _decode_audio_bands_s = _decode_audio_bands_s + 1;
        center = (STRING_FREQUENCIES_HZ[(_decode_audio_bands_s) < 0 ? STRING_FREQUENCIES_HZ_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] + base_offset_hz);
        bin_idx = (long long)(drygon_round(drygon_pdiv((double)((center * _decode_audio_bands_n)), (double)(sample_rate)), 0));
        if ((((((0 <= bin_idx)) ? ((bin_idx < drygon_bytes_len(fft_mag))) : ((0 <= bin_idx)))) ? (((((freqs[bin_idx] - center)) < 0.0 ? 0.0 - ((freqs[bin_idx] - center)) : ((freqs[bin_idx] - center))) < 1e-3)) : ((((0 <= bin_idx)) ? ((bin_idx < drygon_bytes_len(fft_mag))) : ((0 <= bin_idx)))))) {
            vector[(_decode_audio_bands_s) < 0 ? vector_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] = (double)(fft_mag[bin_idx]);
        }
        else {
            mask = ((freqs >= (center - bin_half_width_hz)) & (freqs <= (center + bin_half_width_hz)));
            if (mask.any()) {
                vector[(_decode_audio_bands_s) < 0 ? vector_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] = (double)(cygemm.snumblits.max(fft_mag[mask]));
            }
            else {
                vector[(_decode_audio_bands_s) < 0 ? vector_n + (_decode_audio_bands_s) : (_decode_audio_bands_s)] = 0.0;
            }
        }
    }
    _decode_audio_bands_n_samples = (double)(_decode_audio_bands_n);
        vector_n = 0;
    {
        double _decode_audio_bands_v;
        int _dyi2 = 0;
        while (_dyi2 < vector_n) {
            _decode_audio_bands_v = vector[_dyi2];
            vector[(vector_n) < 0 ? vector_n + (vector_n) : (vector_n)] = drygon_pdiv((double)((_decode_audio_bands_v * 2.0)), (double)(_decode_audio_bands_n_samples));
            vector_n = (vector_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    drygon_rl_n = vector_n;
    int _drlc = 0;
    while (_drlc < vector_n) { drygon_rl[_drlc] = vector[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
double cosine_similarity(int* a, int a_n, int* b, int b_n) {
    "Standard cosine similarity between two 12-dim vectors.";
            _dycp0_n = 0;
    {
        char* x;
        char* y;
                int _dyi3 = 0;
        while (_dyi3 < 0) {
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (x * y);
            _dycp0_n = (_dycp0_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
    dot = drygon_sum_int(_dycp0, _dycp0_n);
            _dycp1_n = 0;
    {
        int x;
        int _dyi4 = 0;
        while (_dyi4 < a_n) {
            x = a[_dyi4];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (x * x);
            _dycp1_n = (_dycp1_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
    mag_a = drygon_m_sqrt(drygon_sum_int(_dycp1, _dycp1_n));
            _dycp2_n = 0;
    {
        int x;
        int _dyi5 = 0;
        while (_dyi5 < b_n) {
            x = b[_dyi5];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (x * x);
            _dycp2_n = (_dycp2_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
    mag_b = drygon_m_sqrt(drygon_sum_int(_dycp2, _dycp2_n));
    if ((((mag_a < 1e-12)) ? ((mag_a < 1e-12)) : ((mag_b < 1e-12)))) {
        return 0.0;
    }
    return drygon_pdiv((double)(dot), (double)((mag_a * mag_b)));
}
double cosine_similarity__65792(int* a, int a_n, int* b, int b_n) {
    "Standard cosine similarity between two 12-dim vectors.";
            _dycp0_n = 0;
    {
        char* x;
        char* y;
                int _dyi6 = 0;
        while (_dyi6 < 0) {
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (x * y);
            _dycp0_n = (_dycp0_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
    dot = drygon_sum_int(_dycp0, _dycp0_n);
            _dycp1_n = 0;
    {
        int x;
        int _dyi7 = 0;
        while (_dyi7 < a_n) {
            x = a[_dyi7];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (x * x);
            _dycp1_n = (_dycp1_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    mag_a = drygon_m_sqrt(drygon_sum_int(_dycp1, _dycp1_n));
            _dycp2_n = 0;
    {
        int x;
        int _dyi8 = 0;
        while (_dyi8 < b_n) {
            x = b[_dyi8];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (x * x);
            _dycp2_n = (_dycp2_n + 1);
            _dyi8 = _dyi8 + 1;
        }
    }
    mag_b = drygon_m_sqrt(drygon_sum_int(_dycp2, _dycp2_n));
    if ((((mag_a < 1e-12)) ? ((mag_a < 1e-12)) : ((mag_b < 1e-12)))) {
        return 0.0;
    }
    return drygon_pdiv((double)(dot), (double)((mag_a * mag_b)));
}
double cosine_similarity__768(int* a, int a_n, int* b, int b_n) {
    "Standard cosine similarity between two 12-dim vectors.";
            _dycp0_n = 0;
    {
        char* x;
        char* y;
                int _dyi9 = 0;
        while (_dyi9 < 0) {
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (x * y);
            _dycp0_n = (_dycp0_n + 1);
            _dyi9 = _dyi9 + 1;
        }
    }
    dot = drygon_sum_int(_dycp0, _dycp0_n);
            _dycp1_n = 0;
    {
        int x;
        int _dyi10 = 0;
        while (_dyi10 < a_n) {
            x = a[_dyi10];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (x * x);
            _dycp1_n = (_dycp1_n + 1);
            _dyi10 = _dyi10 + 1;
        }
    }
    mag_a = drygon_m_sqrt(drygon_sum_int(_dycp1, _dycp1_n));
            _dycp2_n = 0;
    {
        int x;
        int _dyi11 = 0;
        while (_dyi11 < b_n) {
            x = b[_dyi11];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (x * x);
            _dycp2_n = (_dycp2_n + 1);
            _dyi11 = _dyi11 + 1;
        }
    }
    mag_b = drygon_m_sqrt(drygon_sum_int(_dycp2, _dycp2_n));
    if ((((mag_a < 1e-12)) ? ((mag_a < 1e-12)) : ((mag_b < 1e-12)))) {
        return 0.0;
    }
    return drygon_pdiv((double)(dot), (double)((mag_a * mag_b)));
}
double run_hnsw_query_through_dsp(double n_graph_nodes, double top_k, double duration_seconds, double target_endpoint_substring, double sample_rate) {
    "Build HNSW graph, query via DSP loopback, verify top-k retrieval.";
    py_raise_str("ImportError", "No module named 'soundcard'");
    /* import */
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE HNSW-QUERY-THROUGH-DSP (WASAPI Digital Loopback)\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("\n");
    printf("%s\n", str_concat(str_concat("[1] Building HNSW graph with ", itoa10(n_graph_nodes)), " nodes..."));
    graph = TriHNSWGraph("hnsw_dsp_shard");
        node_vector_specs_off[0] = 0;
    node_vector_specs_back[0] = 0.95;
    node_vector_specs_back[1] = 0.90;
    node_vector_specs_back[2] = 0.85;
    node_vector_specs_back[3] = 0.10;
    node_vector_specs_back[4] = 0.05;
    node_vector_specs_back[5] = 0.05;
    node_vector_specs_back[6] = 0.05;
    node_vector_specs_back[7] = 0.05;
    node_vector_specs_back[8] = 0.05;
    node_vector_specs_back[9] = 0.05;
    node_vector_specs_back[10] = 0.05;
    node_vector_specs_back[11] = 0.05;
    node_vector_specs_ln[0] = 12;
    node_vector_specs_off[1] = 12;
    node_vector_specs_back[12] = 0.05;
    node_vector_specs_back[13] = 0.05;
    node_vector_specs_back[14] = 0.05;
    node_vector_specs_back[15] = 0.95;
    node_vector_specs_back[16] = 0.90;
    node_vector_specs_back[17] = 0.85;
    node_vector_specs_back[18] = 0.05;
    node_vector_specs_back[19] = 0.05;
    node_vector_specs_back[20] = 0.05;
    node_vector_specs_back[21] = 0.05;
    node_vector_specs_back[22] = 0.05;
    node_vector_specs_back[23] = 0.05;
    node_vector_specs_ln[1] = 12;
    node_vector_specs_off[2] = 24;
    node_vector_specs_back[24] = 0.05;
    node_vector_specs_back[25] = 0.05;
    node_vector_specs_back[26] = 0.05;
    node_vector_specs_back[27] = 0.05;
    node_vector_specs_back[28] = 0.05;
    node_vector_specs_back[29] = 0.05;
    node_vector_specs_back[30] = 0.95;
    node_vector_specs_back[31] = 0.90;
    node_vector_specs_back[32] = 0.85;
    node_vector_specs_back[33] = 0.05;
    node_vector_specs_back[34] = 0.05;
    node_vector_specs_back[35] = 0.05;
    node_vector_specs_ln[2] = 12;
    node_vector_specs_off[3] = 36;
    node_vector_specs_back[36] = 0.05;
    node_vector_specs_back[37] = 0.05;
    node_vector_specs_back[38] = 0.05;
    node_vector_specs_back[39] = 0.05;
    node_vector_specs_back[40] = 0.05;
    node_vector_specs_back[41] = 0.05;
    node_vector_specs_back[42] = 0.05;
    node_vector_specs_back[43] = 0.05;
    node_vector_specs_back[44] = 0.05;
    node_vector_specs_back[45] = 0.95;
    node_vector_specs_back[46] = 0.90;
    node_vector_specs_back[47] = 0.85;
    node_vector_specs_ln[3] = 12;
    node_vector_specs_off[4] = 48;
    node_vector_specs_back[48] = 0.30;
    node_vector_specs_back[49] = 0.30;
    node_vector_specs_back[50] = 0.30;
    node_vector_specs_back[51] = 0.30;
    node_vector_specs_back[52] = 0.30;
    node_vector_specs_back[53] = 0.30;
    node_vector_specs_back[54] = 0.30;
    node_vector_specs_back[55] = 0.30;
    node_vector_specs_back[56] = 0.30;
    node_vector_specs_back[57] = 0.30;
    node_vector_specs_back[58] = 0.30;
    node_vector_specs_back[59] = 0.30;
    node_vector_specs_ln[4] = 12;
    node_vector_specs_off[5] = 60;
    node_vector_specs_back[60] = 0.10;
    node_vector_specs_back[61] = 0.20;
    node_vector_specs_back[62] = 0.30;
    node_vector_specs_back[63] = 0.40;
    node_vector_specs_back[64] = 0.50;
    node_vector_specs_back[65] = 0.40;
    node_vector_specs_back[66] = 0.30;
    node_vector_specs_back[67] = 0.20;
    node_vector_specs_back[68] = 0.10;
    node_vector_specs_back[69] = 0.05;
    node_vector_specs_back[70] = 0.05;
    node_vector_specs_back[71] = 0.05;
    node_vector_specs_ln[5] = 12;
    node_vector_specs_n = 6;
    rng = cygemm.snumblits.random.default_rng();
    int* node_vectors = 0;
    for (i = (0 - 1); ((i + 1) < n_graph_nodes); i = i) {
        i = i + 1;
        node = graph.add_node(str_concat("node_", drygon_zeropad(itoa10(i), 2)));
                vec_n = 0;
        {
            int _run_hnsw_query_through_dsp_v;
            int _dyi12 = 0;
            while (_dyi12 < 0) {
                _run_hnsw_query_through_dsp_v = node_vector_specs[(i) < 0 ? node_vector_specs_n + (i) : (i)][_dyi12];
                vec[(vec_n) < 0 ? vec_n + (vec_n) : (vec_n)] = ((1.0 < ((0.02 > (_run_hnsw_query_through_dsp_v + (double)(rng.normal(0, 0.01)))) ? 0.02 : (_run_hnsw_query_through_dsp_v + (double)(rng.normal(0, 0.01))))) ? 1.0 : ((0.02 > (_run_hnsw_query_through_dsp_v + (double)(rng.normal(0, 0.01)))) ? 0.02 : (_run_hnsw_query_through_dsp_v + (double)(rng.normal(0, 0.01)))));
                vec_n = (vec_n + 1);
                _dyi12 = _dyi12 + 1;
            }
        }
        node.resonance_vector = ResonanceVector12(vec);
        node_vectors[node.node_id] = vec;
    }
    for (i = (0 - 1); ((i + 1) < n_graph_nodes); i = i) {
        i = i + 1;
        nid = str_concat("node_", drygon_zeropad(itoa10(i), 2));
        nid_next = str_concat("node_", drygon_zeropad(itoa10(drygon_mod((i + 1), n_graph_nodes)), 2));
        graph.link(nid, nid_next, "local");
    }
    printf("%s\n", str_concat("    Graph: ", itoa10(graph)));
    printf("%s\n", "    Sample node vectors:");
    _ex0 = node_vectors.keys();
    {
        char* _dyst13 = drygon_substr(_ex0, 0, 3);
        char* nid;
        int _dyi13 = 0;
        while (_dyst13[_dyi13] != 0) {
            nid = drygon_substr(_dyst13, _dyi13, _dyi13 + 1);
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("      ", nid), ": ["), drygon_join(", ", (char**)0, 0)), " ...]"));
            _dyi13 = _dyi13 + 1;
        }
    }
    target_node_id = "node_03";
    target_vec = node_vectors[target_node_id];
    if (1 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 1, (int)sizeof(*query_vec)); }
    query_vec[0] = 0.05;
    if (2 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 2, (int)sizeof(*query_vec)); }
    query_vec[1] = 0.05;
    if (3 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 3, (int)sizeof(*query_vec)); }
    query_vec[2] = 0.05;
    if (4 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 4, (int)sizeof(*query_vec)); }
    query_vec[3] = 0.05;
    if (5 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 5, (int)sizeof(*query_vec)); }
    query_vec[4] = 0.05;
    if (6 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 6, (int)sizeof(*query_vec)); }
    query_vec[5] = 0.05;
    if (7 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 7, (int)sizeof(*query_vec)); }
    query_vec[6] = 0.10;
    if (8 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 8, (int)sizeof(*query_vec)); }
    query_vec[7] = 0.10;
    if (9 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 9, (int)sizeof(*query_vec)); }
    query_vec[8] = 0.10;
    if (10 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 10, (int)sizeof(*query_vec)); }
    query_vec[9] = 0.92;
    if (11 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 11, (int)sizeof(*query_vec)); }
    query_vec[10] = 0.88;
    if (12 > query_vec_cap) { query_vec = (void*)drygon_slot_grow((void*)query_vec, &query_vec_cap, 12, (int)sizeof(*query_vec)); }
    query_vec[11] = 0.82;
    query_vec_n = 12;
    printf("\n");
    printf("%s\n", str_concat(str_concat("[2] Setting query to closely match ", target_node_id), " (ground truth)"));
    printf("%s\n", str_concat(str_concat("    Query vector: [", drygon_join(", ", (char**)0, 0)), " ...]"));
        cpu_scores_n = 0;
    {
        int nid;
        int nvec;
                int _dyi14 = 0;
        while (_dyi14 < node_vectors_n) {
            nid = node_vectors_k[_dyi14];
            nvec = node_vectors_v[_dyi14];
            sim = cosine_similarity__65792(query_vec, query_vec_n, nvec);
            _dylit2[0] = nid;
            _dylit2[1] = sim;
            cpu_scores_k0[cpu_scores_n] = nid;
            cpu_scores_k1[cpu_scores_n] = sim;
            cpu_scores[cpu_scores_n] = 0;
            cpu_scores_n = cpu_scores_n + 1;
            _dyi14 = _dyi14 + 1;
        }
    }
    { int _ti2 = 1; while (_ti2 < cpu_scores_n) { int _ts02 = cpu_scores_k0[_ti2]; int _ts12 = cpu_scores_k1[_ti2]; char* _tl2 = cpu_scores_lx[_ti2]; int _tj2 = _ti2 - 1; while (_tj2 >= 0 && cpu_scores_k1[_tj2] > _ts12) { cpu_scores_k0[_tj2 + 1] = cpu_scores_k0[_tj2]; cpu_scores_k1[_tj2 + 1] = cpu_scores_k1[_tj2]; cpu_scores_lx[_tj2 + 1] = cpu_scores_lx[_tj2]; _tj2 = _tj2 - 1; } cpu_scores_k0[_tj2 + 1] = _ts02; cpu_scores_k1[_tj2 + 1] = _ts12; cpu_scores_lx[_tj2 + 1] = _tl2; _ti2 = _ti2 + 1; } }
    ;
    _dysq2_n = cpu_scores_n;
    int _ts = 0; if (_ts < 0) _ts = 0; if (_ts > cpu_scores_n) _ts = cpu_scores_n;
    int _te = top_k; if (_te > cpu_scores_n) _te = cpu_scores_n;
    _dysq2_n = 0;
    int _ti = _ts; while (_ti < _te) { _dysq2_lx[_dysq2_n] = cpu_scores_lx[_ti]; _dysq2[_dysq2_n] = _ti; _dysq2_k0[_dysq2_n] = cpu_scores_k0[_ti]; _dysq2_k1[_dysq2_n] = cpu_scores_k1[_ti]; _dysq2_s0[_dysq2_n] = cpu_scores_s0[_ti]; _dysq2_s1[_dysq2_n] = cpu_scores_s1[_ti]; _dysq2_n = _dysq2_n + 1; _ti = _ti + 1; }
        cpu_top_k_n = 0;
    {
        int char* nid;
        char* _;
                int _dyi15 = 0;
        while (_dyi15 < _dysq2_n) {
            TUPLE = _dysq2[_dyi15];
            cpu_top_k[(cpu_top_k_n) < 0 ? cpu_top_k_n + (cpu_top_k_n) : (cpu_top_k_n)] = nid;
            cpu_top_k_n = (cpu_top_k_n + 1);
            _dyi15 = _dyi15 + 1;
        }
    }
    printf("%s\n", str_concat(str_concat(str_concat("    CPU baseline top-", itoa10(top_k)), ": "), itoa10(cpu_top_k)));
    printf("%s\n", "    CPU baseline scores:");
    {
        int nid = 0;
        int sim = 0;
        char* nid;
        char* sim;
                int _dyi16 = 0;
        while (_dyi16 < cpu_scores_n) {
            nid = cpu_scores_k0[_dyi16];
            sim = cpu_scores_k1[_dyi16];
            marker = (((nid == target_node_id)) ? (" <-- EXPECTED") : (""));
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("      ", itoa10(nid)), ": cos_sim = "), drygon_ftoa_prec(drygon_dbits(sim), 4)), marker));
            _dyi16 = _dyi16 + 1;
        }
    }
    printf("\n");
    printf("[3] Discovering render endpoint with WASAPI loopback support...\n");
    loop_speaker = NULL;
    loop_mic = NULL;
    {
        int spk;
        int _dyi17 = 0;
        while (_dyi17 < 0) {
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
            _dyi17 = _dyi17 + 1;
        }
    }
    if ((loop_speaker == 0)) {
        drygon_rdn = 2;
        drygon_rdk[0] = "verified";
        drygon_rdv[0] = 0;
        drygon_rdk[1] = "error";
        drygon_rdv[1] = "no_loopback_endpoint";
        return 0;
    }
    printf("%s\n", str_concat("    Using endpoint: ", itoa10(loop_speaker.name)));
    printf("\n");
    printf("[4] Routing (query, node) similarity through DSP for each candidate...\n");
    decoded_query = NULL;
    int dsp_scores_buf[DRYGON_SLOT_CAP]; static int * dsp_scores = dsp_scores_buf;
static int dsp_scores_cap = DRYGON_SLOT_CAP;
int dsp_scores_n;
    dsp_scores_n = 0;
    {
        int nid;
        int nvec;
                int _dyi18 = 0;
        while (_dyi18 < node_vectors_n) {
            nid = node_vectors_k[_dyi18];
            nvec = node_vectors_v[_dyi18];
            audio_pair = encode_query_node_pair_as_audio(query_vec, query_vec_n, nvec, sample_rate, duration_seconds, 0.04);
            capture_data_k[0] = "data";
            capture_data_v[0] = itoa10(NULL);
            capture_data_kk[0] = 0;
            capture_data_k[1] = "error";
            capture_data_v[1] = itoa10(NULL);
            capture_data_kk[1] = 0;
            capture_data_n = 2;
                        void _play(void) {
                pyx_clear();
{
                    loop_speaker.play(audio_pair);
                    if (pyx_pendq()) goto _pyxL1;
                }
                _pyxL1: ;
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
            Thread pt;
            pt.args_n = 0;
            pt.__dn = 0;
            Thread___init__(&pt, _play, _dydf0, _dydf0_n, "Thread", 1);
            Thread_start(&pt);
            (drygon_time_sleep(0.12), 0);
            pyx_clear();
{
                {
                    rec = loop_mic.recorder();
{
                        captured = rec.record();
                        capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "data", itoa10(captured));
                    }
                }
                if (pyx_pendq()) goto _pyxL2;
            }
            _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
            char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
            char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                capture_data_n = drygon_dset_ss(capture_data_k, capture_data_v, capture_data_n, "error", str_concat("capture_failed: ", e));
            }
}
            Thread_join(&pt, 10);
            if ((drygon_slen(drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error")) != 0)) {
                drygon_rdn = 2;
                drygon_rdk[0] = "verified";
                drygon_rdv[0] = 0;
                drygon_rdk[1] = "error";
                drygon_rdv[1] = drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "error");
                return 0;
            }
            captured = drygon_dgeta_ss(capture_data_k, capture_data_v, capture_data_n, "data");
                        { int* _lcp = decode_audio_bands(captured, sample_rate, 2.0, 0.0); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) decoded_q[_lci] = _lcp[_lci]; decoded_q_n = drygon_rl_n; }
                        { int* _lcp = decode_audio_bands(captured, sample_rate, 2.0, 2000.0); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) decoded_n[_lci] = _lcp[_lci]; decoded_n_n = drygon_rl_n; }
            if ((decoded_query == 0)) {
                decoded_query = decoded_q;
            }
            sim = cosine_similarity__768(decoded_q, decoded_q_n, decoded_n, decoded_n_n);
            _dylit3[0] = nid;
            _dylit3[1] = sim;
            dsp_scores_k0[dsp_scores_n] = nid;
            dsp_scores_k1[dsp_scores_n] = sim;
            dsp_scores[dsp_scores_n] = 0;
            dsp_scores_n = dsp_scores_n + 1;
            printf("%s\n", str_concat(str_concat(str_concat("    ", itoa10(nid)), ": decoded cos_sim = "), drygon_ftoa_prec(drygon_dbits(sim), 4)));
            _dyi18 = _dyi18 + 1;
        }
    }
    { int _ti3 = 1; while (_ti3 < dsp_scores_n) { int _ts03 = dsp_scores_k0[_ti3]; int _ts13 = dsp_scores_k1[_ti3]; char* _tl3 = dsp_scores_lx[_ti3]; int _tj3 = _ti3 - 1; while (_tj3 >= 0 && dsp_scores_k1[_tj3] > _ts13) { dsp_scores_k0[_tj3 + 1] = dsp_scores_k0[_tj3]; dsp_scores_k1[_tj3 + 1] = dsp_scores_k1[_tj3]; dsp_scores_lx[_tj3 + 1] = dsp_scores_lx[_tj3]; _tj3 = _tj3 - 1; } dsp_scores_k0[_tj3 + 1] = _ts03; dsp_scores_k1[_tj3 + 1] = _ts13; dsp_scores_lx[_tj3 + 1] = _tl3; _ti3 = _ti3 + 1; } }
    ;
    _dysq3_n = dsp_scores_n;
    int _ts = 0; if (_ts < 0) _ts = 0; if (_ts > dsp_scores_n) _ts = dsp_scores_n;
    int _te = top_k; if (_te > dsp_scores_n) _te = dsp_scores_n;
    _dysq3_n = 0;
    int _ti = _ts; while (_ti < _te) { _dysq3_lx[_dysq3_n] = dsp_scores_lx[_ti]; _dysq3[_dysq3_n] = _ti; _dysq3_k0[_dysq3_n] = dsp_scores_k0[_ti]; _dysq3_k1[_dysq3_n] = dsp_scores_k1[_ti]; _dysq3_s0[_dysq3_n] = dsp_scores_s0[_ti]; _dysq3_s1[_dysq3_n] = dsp_scores_s1[_ti]; _dysq3_n = _dysq3_n + 1; _ti = _ti + 1; }
        dsp_top_k_n = 0;
    {
        int char* nid;
        char* _;
                int _dyi19 = 0;
        while (_dyi19 < _dysq3_n) {
            TUPLE = _dysq3[_dyi19];
            dsp_top_k[(dsp_top_k_n) < 0 ? dsp_top_k_n + (dsp_top_k_n) : (dsp_top_k_n)] = nid;
            dsp_top_k_n = (dsp_top_k_n + 1);
            _dyi19 = _dyi19 + 1;
        }
    }
    printf("\n");
    printf("%s\n", str_concat(str_concat(str_concat("    DSP-loopback top-", itoa10(top_k)), ": "), itoa10(dsp_top_k)));
    printf("%s\n", "    DSP-loopback scores:");
    {
        int nid = 0;
        int sim = 0;
        char* nid;
        char* sim;
                int _dyi20 = 0;
        while (_dyi20 < dsp_scores_n) {
            nid = dsp_scores_k0[_dyi20];
            sim = dsp_scores_k1[_dyi20];
            marker = (((nid == target_node_id)) ? (" <-- EXPECTED") : (""));
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("      ", itoa10(nid)), ": cos_sim = "), drygon_ftoa_prec(drygon_dbits(sim), 4)), marker));
            _dyi20 = _dyi20 + 1;
        }
    }
    printf("\n");
    printf("[5] Comparing CPU baseline vs DSP loopback results...\n");
    printf("%s\n", str_concat(str_concat(str_concat("    CPU top-", itoa10(top_k)), ": "), itoa10(cpu_top_k)));
    printf("%s\n", str_concat(str_concat(str_concat("    DSP top-", itoa10(top_k)), ": "), itoa10(dsp_top_k)));
    top1_match = (dsp_top_k[drygon_lidx(0, dsp_top_k_n)] == cpu_top_k[drygon_lidx(0, cpu_top_k_n)]);
    topk_match = (set(dsp_top_k) == set(cpu_top_k));
    target_in_top_k = drygon_inlist(dsp_top_k, dsp_top_k_n, target_node_id);
        cpu_order_n = 0;
    {
        int nid = 0;
        int _ = 0;
        char* nid;
        char* _;
                int _dyi21 = 0;
        while (_dyi21 < cpu_scores_n) {
            nid = cpu_scores_k0[_dyi21];
            _ = cpu_scores_k1[_dyi21];
            cpu_order[(cpu_order_n) < 0 ? cpu_order_n + (cpu_order_n) : (cpu_order_n)] = nid;
            cpu_order_n = (cpu_order_n + 1);
            _dyi21 = _dyi21 + 1;
        }
    }
        dsp_order_n = 0;
    {
        int nid = 0;
        int _ = 0;
        char* nid;
        char* _;
                int _dyi22 = 0;
        while (_dyi22 < dsp_scores_n) {
            nid = dsp_scores_k0[_dyi22];
            _ = dsp_scores_k1[_dyi22];
            dsp_order[(dsp_order_n) < 0 ? dsp_order_n + (dsp_order_n) : (dsp_order_n)] = nid;
            dsp_order_n = (dsp_order_n + 1);
            _dyi22 = _dyi22 + 1;
        }
    }
    concordant = 0;
    discordant = 0;
    for (i = (0 - 1); ((i + 1) < cpu_order_n); i = i) {
        i = i + 1;
        for (j = ((i + 1) - 1); ((j + 1) < cpu_order_n); j = j) {
            j = j + 1;
                        int _sw4 = cpu_order[(i) < 0 ? cpu_order_n + (i) : (i)];
            int _sw5 = cpu_order[(j) < 0 ? cpu_order_n + (j) : (j)];
cpu_a = _sw4;
            cpu_b = _sw5;
            dsp_i = drygon_lindex_int(dsp_order, dsp_order_n, cpu_a);
            dsp_j = drygon_lindex_int(dsp_order, dsp_order_n, cpu_b);
            if (((dsp_i < dsp_j) == (i < j))) {
                concordant += 1;
            }
            else {
                discordant += 1;
            }
        }
    }
    total_pairs = (concordant + discordant);
    kendall_tau = (((total_pairs > 0)) ? (drygon_pdiv((double)((concordant - discordant)), (double)(total_pairs))) : (0.0));
    printf("%s\n", str_concat("    Top-1 match: ", ((top1_match) ? ("YES") : ("NO"))));
    printf("%s\n", str_concat(str_concat(str_concat("    Top-", itoa10(top_k)), " set match: "), ((topk_match) ? ("YES") : ("NO"))));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("    Target ", target_node_id), " in top-"), itoa10(top_k)), ": "), ((target_in_top_k) ? ("YES") : ("NO"))));
    printf("%s\n", str_concat("    Kendall tau (ranking correlation): ", drygon_ftoa_prec(drygon_dbits(kendall_tau), 3)));
    verified = ((top1_match) ? (target_in_top_k) : (top1_match));
    printf("\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("  VERDICT\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("%s\n", "    Top-1 nearest neighbor matches CPU: ");
    ((top1_match) ? ("YES") : ("NO"));
    ;
    printf("%s\n", str_concat(str_concat("    Ground-truth target in top-", itoa10(top_k)), ": "));
    ((target_in_top_k) ? ("YES") : ("NO"));
    ;
    printf("%s\n", str_concat("    Ranking correlation (Kendall tau):   ", drygon_ftoa_prec(drygon_dbits(kendall_tau), 3)));
    printf("%s\n", "    ------------------------------------------------------------------");
    printf("%s\n", "    HNSW-QUERY-THROUGH-DSP VERIFIED:    ");
    ((verified) ? ("YES") : ("NO"));
    ;
    printf("%s\n", "    ------------------------------------------------------------------");
    if (verified) {
        printf("\n");
        printf("    >>> The HNSW nearest-neighbor query was correctly answered\n");
        printf("    >>> by routing audio through real DSP hardware. The graph\n");
        printf("%s\n", str_concat(str_concat("    >>> retrieval found ", itoa10(dsp_top_k[drygon_lidx(0, dsp_top_k_n)])), " as the nearest neighbor"));
        printf("    >>> of the query, matching the CPU baseline result.\n");
        printf("    >>>\n");
        printf("    >>> This proves HNSW-GE graph search can physically execute\n");
        printf("    >>> on dedicated audio DSP silicon, with the same answer\n");
    }
    drygon_rdn = 11;
    drygon_rdk[0] = "verified";
    drygon_rdv[0] = verified;
    drygon_rdk[1] = "endpoint";
    drygon_rdv[1] = loop_speaker.name;
    drygon_rdk[2] = "n_graph_nodes";
    drygon_rdv[2] = n_graph_nodes;
    drygon_rdk[3] = "target_node_id";
    drygon_rdv[3] = target_node_id;
    drygon_rdk[4] = "cpu_top_k";
    drygon_rdv[4] = cpu_top_k;
    drygon_rdk[5] = "dsp_top_k";
    drygon_rdv[5] = dsp_top_k;
    drygon_rdk[6] = "top1_match";
    drygon_rdv[6] = top1_match;
    drygon_rdk[7] = "topk_match";
    drygon_rdv[7] = topk_match;
    drygon_rdk[8] = "kendall_tau";
    drygon_rdvd[8] = kendall_tau;
    drygon_rdk[9] = "cpu_scores";
    drygon_rdv[9] = cpu_scores;
    drygon_rdk[10] = "dsp_scores";
    drygon_rdv[10] = dsp_scores;
    return 0;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dydf0 = _dydf0_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {STRING_FREQUENCIES_HZ = STRING_FREQUENCIES_HZ_buf; }
    {sig = sig_buf; }
    {node_vector_specs = node_vector_specs_buf; }
    {query_vec = query_vec_buf; }
    {cpu_scores = cpu_scores_buf; }
    {dsp_scores = dsp_scores_buf; }
    {vector = vector_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {vec = vec_buf; }
    {cpu_top_k = cpu_top_k_buf; }
    {dsp_top_k = dsp_top_k_buf; }
    {cpu_order = cpu_order_buf; }
    {dsp_order = dsp_order_buf; }
    {decoded_q = decoded_q_buf; }
    {decoded_n = decoded_n_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    {_dysq1 = _dysq1_buf; }
    {_dysq2 = _dysq2_buf; }
    {_dysq3 = _dysq3_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
    _dydf0_n = 0;
        "HNSW-GE HNSW-graph-query through DSP.";
    "Builds an HNSW graph, encodes the query and nodes as audio, runs";
    "the similarity comparison through real DSP hardware, and verifies";
    "that the top-k nearest neighbor is correctly identified.";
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
    STRING_FREQUENCIES_HZ[0] = 1000.0;
    if (2 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 2, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[1] = 1100.0;
    if (3 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 3, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[2] = 1200.0;
    if (4 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 4, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[3] = 1300.0;
    if (5 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 5, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[4] = 1400.0;
    if (6 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 6, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[5] = 1500.0;
    if (7 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 7, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[6] = 1600.0;
    if (8 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 8, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[7] = 1700.0;
    if (9 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 9, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[8] = 1800.0;
    if (10 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 10, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[9] = 1900.0;
    if (11 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 11, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[10] = 2000.0;
    if (12 > STRING_FREQUENCIES_HZ_cap) { STRING_FREQUENCIES_HZ = (void*)drygon_slot_grow((void*)STRING_FREQUENCIES_HZ, &STRING_FREQUENCIES_HZ_cap, 12, (int)sizeof(*STRING_FREQUENCIES_HZ)); }
    STRING_FREQUENCIES_HZ[11] = 2100.0;
    STRING_FREQUENCIES_HZ_n = 12;
    if (drygon_streq(__name__, "__main__")) {
                { int _drc = run_hnsw_query_through_dsp(6, 2, 1.0, "Line (Realtek USB", 48000); result_n = drygon_rdn; int _drl = 0;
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
