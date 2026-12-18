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

static char drygon_ljbuf[262144];
char* drygon_ljson(void* kv, int n) { char* r = drygon_ljbuf; void** k = (void**)kv; int m = 0; int i = 0; int j = 0; char* b = 0; char** bk = 0; char** bv = 0; int cnt = 0; r[m] = 91; m = m + 1; while (i < n && m < 260000) { if (i > 0) { r[m] = 44; m = m + 1; } b = (char*)(long)k[i]; r[m] = 123; m = m + 1; if ((long)b > 4096) { bk = (char**)((long long*)b)[1]; bv = (char**)((long long*)b)[2]; cnt = (int)((long long*)b)[0]; j = 0; while (j < cnt && m < 259000) { if (j > 0) { r[m] = 44; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (bk && bk[j]) ? bk[j] : ""); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; if (bv && bv[j]) { m = drygon_dcat(r, m, bv[j]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } j = j + 1; } } r[m] = 125; m = m + 1; i = i + 1; } r[m] = 93; m = m + 1; r[m] = 0; return r; }
char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int DSPTransportBackend(void) { return 0; }
int dsp_transport_and_multiply(void) { return 0; }
int softmax_f32(void) { return 0; }
int TriHNSWNode(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int AcousticCompiler(void) { return 0; }
int ResonanceField(void) { return 0; }
int ole32;
int dsp;
int n_nodes;
int out_field;
int node_id;
int idx;
int n;
int node;
int m_id;
int matrix;
int group_in;
int group_in_block;
int matrix_tensor;
int group_out_block;
int i;
int j;
char* row_data;
int tmp_in;
int tmp_out;
int v;
int peak_vec;
int current_vec;
int a;
int b;
int dot_prod;
int similarity;
int compiler;
int stats;

int iterable_n;
int* iterable;

double max_val;
double sum_exps;
double mag_a;
double mag_b;

int nodes_buf[DRYGON_SLOT_CAP]; static int * nodes = nodes_buf;
static int nodes_cap = DRYGON_SLOT_CAP;
int nodes_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
double exps_buf[DRYGON_SLOT_CAP]; static double * exps = exps_buf;
static int exps_cap = DRYGON_SLOT_CAP;
int exps_n;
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
int indices_buf[DRYGON_SLOT_CAP]; static int * indices = indices_buf;
static int indices_cap = DRYGON_SLOT_CAP;
int indices_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
double _dysq1_buf[DRYGON_SLOT_CAP]; static double * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;

char* groups_k[DRYGON_SLOT_CAP];
int groups_v[DRYGON_SLOT_CAP];
int groups_n;
int groups_kk[DRYGON_SLOT_CAP];
char* result_k[DRYGON_SLOT_CAP];
int result_v[DRYGON_SLOT_CAP];
int result_n;
int result_kk[DRYGON_SLOT_CAP];
char* field_k[DRYGON_SLOT_CAP];
int field_v[DRYGON_SLOT_CAP];
int field_n;
int field_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int exps_k[DRYGON_SLOT_CAP];
double exps_v[DRYGON_SLOT_CAP];
int exps_n;
int exps_kk[DRYGON_SLOT_CAP];
int tmp_out_k[DRYGON_SLOT_CAP];
double tmp_out_v[DRYGON_SLOT_CAP];
int tmp_out_n;
int tmp_out_kk[DRYGON_SLOT_CAP];
int out_field_k[DRYGON_SLOT_CAP];
double out_field_v[DRYGON_SLOT_CAP];
int out_field_n;
int out_field_kk[DRYGON_SLOT_CAP];

static int* groups_row[DRYGON_SLOT_CAP]; static int groups_len[DRYGON_SLOT_CAP]; static int groups_cap[DRYGON_SLOT_CAP];
static int groups_find(char* key) { int i = 0; while (i < groups_n) { if (drygon_strord(groups_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void groups_push(char* key, int val) { int i = groups_find(key); if (i < 0) { i = groups_n; groups_k[i] = key; groups_v[i] = 0; groups_row[i] = 0; groups_len[i] = 0; groups_cap[i] = 0; groups_n = groups_n + 1; } if (groups_len[i] >= groups_cap[i]) { int nc = groups_cap[i] ? groups_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < groups_len[i]) { np[j] = groups_row[i][j]; j = j + 1; } groups_row[i] = np; groups_cap[i] = nc; } groups_row[i][groups_len[i]] = val; groups_len[i] = groups_len[i] + 1; }
static int groups_lenof(char* key) { int i = groups_find(key); return i < 0 ? 0 : groups_len[i]; }
static int* groups_rowof(char* key) { int i = groups_find(key); return i < 0 ? 0 : groups_row[i]; }

int _dylit0[1];

static int DSPPIMResonanceField_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct DSPPIMResonanceField {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _dsp_backend;
    int _dsp_transport_count;
    double _dsp_total_transport_ms;
    int current_field;
} DSPPIMResonanceField;
static DSPPIMResonanceField _gcs0;
static DSPPIMResonanceField _gct0;
static DSPPIMResonanceField* _gt10(DSPPIMResonanceField v) { _gcs0 = v; return &_gcs0; }
static DSPPIMResonanceField* _gt20(DSPPIMResonanceField v) { _gct0 = v; return &_gct0; }
static void DSPPIMResonanceField___init__(DSPPIMResonanceField* self, char* shard_id) {
    ((void)0);
    self->_dsp_backend = dsp;
    self->_dsp_transport_count = 0;
    self->_dsp_total_transport_ms = 0.0;
}
static void DSPPIMResonanceField__dsp_matmul(DSPPIMResonanceField* self, long A, long B) {
    "Run GEMM via DSP transport + CPU multiply.";
    pyx_clear();
{
        result = dsp_transport_and_multiply(A.astype(cygemm.snumblits.float32), B.astype(cygemm.snumblits.float32));
        if (pyx_pendq()) goto _pyxL0;
        self->_dsp_transport_count += 1;
        if (pyx_pendq()) goto _pyxL0;
        self->_dsp_total_transport_ms += drygon_dgeta_is(result_k, result_v, result_n, "transport_ms");
        if (pyx_pendq()) goto _pyxL0;
                int _ryv = drygon_dgeta_is(result_k, result_v, result_n, "C").astype(cygemm.snumblits.float64);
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
                return A.astype(cygemm.snumblits.float64);
        /* decorator B.astype */
    }
}
}
static void DSPPIMResonanceField_apply_superposition(DSPPIMResonanceField* self, int compiler, int nodes) {
    "Override to use DSP transport for GEMM when matrix fits.";
    n_nodes = drygon_bytes_len(self->node_map);
    if ((n_nodes == 0)) {
        return;
    }
    out_field = cygemm.snumblits.zeros(((long long)(n_nodes) * (long long)(12)));
        groups_n = 0;
    {
        int node_id;
        int idx;
                int _dyi1 = 0;
        while (_dyi1 < 0) {
                                    _dycp0_n = 0;
            {
                int n;
                int _dyi2 = 0;
                while (_dyi2 < nodes_n) {
                    n = nodes[_dyi2];
                    if ((n.node_id == node_id)) {
                        _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = n;
                        _dycp0_n = (_dycp0_n + 1);
                    }
                    _dyi2 = _dyi2 + 1;
                }
            }
            node = drygon_next(_dycp0, &_dycp0_n);
            m_id = ((node) ? (node.material_id) : ("default"));
            groups_push(m_id, idx);
            _dyi1 = _dyi1 + 1;
        }
    }
        {
        int _si[DRYGON_SLOT_CAP]; int _sn = groups_n; int _i = 0;
        while (_i < _sn) { _si[_i] = _i; _i = _i + 1; }
        _i = 1; while (_i < _sn) { int _v = _si[_i]; int _j = _i - 1; int _done = 0;
        while (_done == 0) { if (_j >= 0) { if (drygon_strord(groups_k[_si[_j]], groups_k[_v]) > 0) { _si[_j + 1] = _si[_j]; _j = _j - 1; } else { _done = 1; } } else { _done = 1; } }
        _si[_j + 1] = _v; _i = _i + 1; }
        char* m_id;
        int indices[DRYGON_SLOT_CAP]; int indices_n;
        _i = 0; while (_i < _sn) {
            m_id = groups_k[_si[_i]];
            indices_n = groups_len[_si[_i]]; { int _j = 0; while (_j < indices_n) { indices[_j] = groups_row[_si[_i]][_j]; _j = _j + 1; } }
{
                matrix = compiler.material_library.get(m_id);
                if ((!matrix)) {
                    continue;
                }
                group_in = cygemm.snumblits.array(self->current_field).reshape((- 1), 12);
                group_in_block = group_in[indices].flatten();
                matrix_tensor = cygemm.snumblits.array(matrix).reshape(12, 12);
                group_in_block = group_in_block.reshape(indices_n, 12);
                group_out_block = DSPPIMResonanceField__dsp_matmul(self, group_in_block, matrix_tensor);
                {
                    int idx;
                    int i;
                    int _dyi4 = 0;
                    while (_dyi4 < indices_n) {
                        i = _dyi4;
                        idx = indices[_dyi4];
                        for (j = (0 - 1); ((j + 1) < 12); j = j) {
                            j = j + 1;
                            out_field[(((long long)(idx) * (long long)(12)) + j)] = group_out_block[drygon_igv(i, j, 2)];
                        }
                        _dyi4 = _dyi4 + 1;
                    }
                }
            }
            _i = _i + 1;
        }
    }
    for (i = (0 - 1); ((i + 1) < n_nodes); i = i) {
        i = i + 1;
        row_data = drygon_substr(out_field, ((long long)(i) * (long long)(12)), ((long long)((i + 1)) * (long long)(12)));
        tmp_in = cygemm.snumblits.array(row_data);
        tmp_out = cygemm.snumblits.zeros(12);
        pyx_clear();
{
            /* import */
            if (pyx_pendq()) goto _pyxL1;
            softmax_f32(tmp_in, tmp_out, 12);
            if (pyx_pendq()) goto _pyxL1;
        }
        _pyxL1: ;
if (pyx_pendq()) {
pyx_clear();
{
            tmp_out = tmp_in;
        }
}
        if (cygemm.snumblits.all((tmp_out == 0.0))) {
            max_val = ((drygon_bytes_len(tmp_in)) ? ((double)(cygemm.snumblits.max(tmp_in))) : (0.0));
                        exps_n = 0;
            {
                int v;
                int _dyi5 = 0;
                while (_dyi5 < tmp_in_n) {
                    v = tmp_in[_dyi5];
                    exps[(exps_n) < 0 ? exps_n + (exps_n) : (exps_n)] = (double)(cygemm.snumblits.exp((v - max_val)));
                    exps_n = (exps_n + 1);
                    _dyi5 = _dyi5 + 1;
                }
            }
            sum_exps = (((exps_n != 0)) ? (drygon_sum_dbl(exps, exps_n)) : (0.0));
            if ((sum_exps > 0)) {
                for (j = (0 - 1); ((j + 1) < 12); j = j) {
                    j = j + 1;
                    tmp_out[j] = drygon_pdiv((double)(exps[(j) < 0 ? exps_n + (j) : (j)]), (double)(sum_exps));
                }
            }
            else {
                for (j = (0 - 1); ((j + 1) < 12); j = j) {
                    j = j + 1;
                    tmp_out[j] = drygon_pdiv((double)(1.0), (double)(12.0));
                }
            }
        }
        for (j = (0 - 1); ((j + 1) < 12); j = j) {
            j = j + 1;
            out_field[(((long long)(i) * (long long)(12)) + j)] = tmp_out[j];
        }
                        _dycp1_n = 0;
        {
            int n;
            int _dyi6 = 0;
            while (_dyi6 < nodes_n) {
                n = nodes[_dyi6];
                if ((n.node_id == self->node_map.keys()[i])) {
                    _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = n;
                    _dycp1_n = (_dycp1_n + 1);
                }
                _dyi6 = _dyi6 + 1;
            }
        }
        node = drygon_next(_dycp1, &_dycp1_n);
        if (node) {
            m_id = node.material_id;
            peak_vec = compiler.peak_library.get(m_id);
            if (peak_vec) {
                current_vec = tmp_out.tolist();
                                                _dycp2_n = 0;
                {
                    char* a;
                    char* b;
                                        int _dyi7 = 0;
                    while (_dyi7 < 0) {
                        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (a * b);
                        _dycp2_n = (_dycp2_n + 1);
                        _dyi7 = _dyi7 + 1;
                    }
                }
                dot_prod = drygon_sum_int(_dycp2, _dycp2_n);
                                                _dycp3_n = 0;
                {
                    int a;
                    int _dyi8 = 0;
                    while (_dyi8 < current_vec_n) {
                        a = current_vec[_dyi8];
                        _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = (a * a);
                        _dycp3_n = (_dycp3_n + 1);
                        _dyi8 = _dyi8 + 1;
                    }
                }
                mag_a = drygon_powf(drygon_sum_int(_dycp3, _dycp3_n), 0.5);
                                                _dycp4_n = 0;
                {
                    int b;
                    int _dyi9 = 0;
                    while (_dyi9 < peak_vec_n) {
                        b = peak_vec[_dyi9];
                        _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = (b * b);
                        _dycp4_n = (_dycp4_n + 1);
                        _dyi9 = _dyi9 + 1;
                    }
                }
                mag_b = drygon_powf(drygon_sum_int(_dycp4, _dycp4_n), 0.5);
                similarity = ((((mag_a * mag_b) > 0)) ? (drygon_pdiv((double)(dot_prod), (double)((mag_a * mag_b)))) : (0));
                if ((similarity > 0.98)) {
                    printf("%s\n", str_concat(str_concat(str_concat(str_concat("  🔔 SYMPHONIC PEAK HIT: Node ", itoa10(node.node_id)), " resonated at material "), itoa10(m_id)), " peak!"));
                    node.blackboard.set("harmonic_hit", 1);
                    node.blackboard.set("last_peak_sim", similarity);
                }
            }
        }
    }
    self->current_field = out_field;
    if (self->packer) {
        pyx_clear();
{
            self->packer.pack(self->current_field);
            if (pyx_pendq()) goto _pyxL2;
        }
        _pyxL2: ;
if (pyx_pendq()) {
pyx_clear();
{
            /* pass */
        }
}
    }
}
static int DSPPIMResonanceField_get_dsp_stats(DSPPIMResonanceField* self) {
    "Return DSP transport statistics.";
    drygon_rdn = 3;
    drygon_rdk[0] = "transports";
    drygon_rdv[0] = self->_dsp_transport_count;
    drygon_rdk[1] = "total_ms";
    drygon_rdvd[1] = self->_dsp_total_transport_ms;
    drygon_rdk[2] = "avg_ms";
    drygon_rdvd[2] = drygon_pdiv((double)(self->_dsp_total_transport_ms), (double)(((self->_dsp_transport_count > 1) ? self->_dsp_transport_count : 1)));
    return 0;
}
double make_dsp_pim_resonance_field(char* shard_id, double fallback_resonance_field_class) {
    "\n    Create a ResonanceField subclass that uses DSP transport for GEMM.\n    Falls back to the original CPU-only class if DSP is unavailable.\n    ";
    py_raise_str("ImportError", "No module named 'ctypes'");
    ole32 = ctypes.windll.ole32;
    ole32.CoInitialize(NULL);
    pyx_clear();
{
        /* import */
        if (pyx_pendq()) goto _pyxL3;
        dsp = DSPTransportBackend();
        if (pyx_pendq()) goto _pyxL3;
        if ((!dsp.available)) {
            printf("%s\n", "[DSP-PIM] No DSP loopback endpoint; using CPU-only field");
                        int _ryv = fallback_resonance_field_class(shard_id);
            if (pyx_pendq()) goto _pyxL3;
                        return _ryv;
        }
        if (pyx_pendq()) goto _pyxL3;
        printf("%s\n", str_concat("[DSP-PIM] DSP transport backend available: ", itoa10(dsp)));
        if (pyx_pendq()) goto _pyxL3;
    }
    _pyxL3: ;
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat(str_concat("[DSP-PIM] Backend init failed: ", e), "; using CPU-only field"));
                return fallback_resonance_field_class(shard_id);
    }
}
        return ((void*)1);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {nodes = nodes_buf; }
    {_dycp0 = _dycp0_buf; }
    {exps = exps_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {indices = indices_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "DSP-PIM integration for HNSW-GE physics engine.";
    "Wires the DSPTransportBackend into ResonanceField so every GEMM call";
    "routes through DSP transport (data movement) + CPU multiply (FLOPs).";
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){1.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){(0.5 + (0.1 * i))}), 1, 12);
    if (drygon_streq(__name__, "__main__")) {
        /* import */
        /* import */
        printf("Testing DSP-PIM resonance field...\n");
        printf("\n");
                int cpu_field(int shard_id) {
            /* import */
            return ResonanceField(shard_id);
        }
                { int _drc = make_dsp_pim_resonance_field("test_shard", cpu_field); field_n = drygon_rdn; int _drl = 0;
            while (_drl < drygon_rdn) { field_k[_drl] = drygon_rdk[_drl]; field_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
        }
        printf("%s\n", str_concat("Field type: ", "dict"));
        compiler = AcousticCompiler();
        _dysq0_n = drygon_lrep(_dysq0, ((int[]){1.0}), 1, 12);
        compiler.generate_material_matrix("steel", 0);
                nodes_n = 0;
        _dysq1_n = drygon_lrep(_dysq1, ((int[]){(0.5 + (0.1 * i))}), 1, 12);
        for (i = (0 - 1); ((i + 1) < 3); i = i) {
            i = i + 1;
            n = TriHNSWNode(str_concat("node_", itoa10(i)));
            n.material_id = "steel";
            n.resonance_vector = ResonanceVector12(_dysq1);
            if (nodes_n >= nodes_cap) { nodes = (void*)drygon_slot_grow((void*)nodes, &nodes_cap, nodes_n + 1, (int)sizeof(*nodes)); }
            nodes[nodes_n] = n;
            nodes_n = nodes_n + 1;
        }
        field.sync_nodes(nodes);
        printf("%s\n", str_concat("Before: alpha = ", itoa10()));
        field.apply_superposition(compiler, nodes);
        printf("%s\n", str_concat("After:  alpha = ", itoa10()));
        stats = ((0) ? (field.get_dsp_stats()) : (0));
        printf("%s\n", str_concat("DSP stats: ", itoa10(stats)));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
