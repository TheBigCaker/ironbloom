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

int array(void) { return 0; }
int List(void) { return 0; }
int Dict(void) { return 0; }
int Optional(void) { return 0; }
int sgemm_f32(void) { return 0; }
int softmax_f32(void) { return 0; }
int TriCorePimDispatcher(void) { return 0; }
int initialize_tricore_dispatch(void) { return 0; }
int pin_model_weights_to_vram(void) { return 0; }
int TriHNSWNode(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int AsioBufferPacker(void) { return 0; }
int AsioBufferReceiver(void) { return 0; }
int HnswGeDriver(void) { return 0; }
int sgemm_f32;
int softmax_f32;
int TriCorePimDispatcher;
int i;
int _ResonanceField_sync_nodes_node;
int _ResonanceField_sync_nodes_n_nodes;
int _ResonanceField_apply_superp_n_nodes;
int out_field;
int node_id;
int _ResonanceField_apply_superp_idx;
int n;
int _ResonanceField_apply_superp_node;
int m_id;
int matrix;
int group_in;
int group_out;
int A_tensor;
int B_tensor;
int C_tensor;
int j;
char* row_data;
int tmp_in;
int tmp_out;
int v;
int max_val;
int peak_vec;
int current_vec;
int a;
int b;
int dot_prod;
int similarity;
int processed_field;
int _ResonanceField_get_node_res_idx;

int iterable_n;
int* iterable;

double sum_exps;
double mag_a;
double mag_b;

char* __slots___buf[DRYGON_SLOT_CAP]; static char* * __slots__ = __slots___buf;
static int __slots___cap = DRYGON_SLOT_CAP;
int __slots___n;
int data_buf[DRYGON_SLOT_CAP]; static int * data = data_buf;
static int data_cap = DRYGON_SLOT_CAP;
int data_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
double exps_buf[DRYGON_SLOT_CAP]; static double * exps = exps_buf;
static int exps_cap = DRYGON_SLOT_CAP;
int exps_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
int _dycp5_buf[DRYGON_SLOT_CAP]; static int * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
int _dycp6_buf[DRYGON_SLOT_CAP]; static int * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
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

int _dycp0_k[DRYGON_SLOT_CAP];
int _dycp0_v[DRYGON_SLOT_CAP];
int _dycp0_n;
int _dycp0_kk[DRYGON_SLOT_CAP];
char* groups_k[DRYGON_SLOT_CAP];
int groups_v[DRYGON_SLOT_CAP];
int groups_n;
int groups_kk[DRYGON_SLOT_CAP];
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

static int ResonanceField_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int ResonanceField___slots__ = 0;
typedef struct ResonanceField {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int __slots__;
    int shard_id;
    int use_hardware_dsp;
    int dsp_session;
    int current_field;
    char* node_map_k[DRYGON_SLOT_CAP];
    int node_map_v[DRYGON_SLOT_CAP];
    int node_map_n;
    int dispatcher;
    int packer;
    int receiver;
    int dsp_stream;
} ResonanceField;
static ResonanceField _gcs0;
static ResonanceField _gct0;
static ResonanceField* _gt10(ResonanceField v) { _gcs0 = v; return &_gcs0; }
static ResonanceField* _gt20(ResonanceField v) { _gct0 = v; return &_gct0; }
static void ResonanceField___init__(ResonanceField* self, char* shard_id, int use_hardware_dsp) {
    self->shard_id = shard_id;
    self->use_hardware_dsp = use_hardware_dsp;
    self->dsp_session = NULL;
    self->current_field = array("f");
        self->node_map_n = 0;
    initialize_tricore_dispatch();
    if (TriCorePimDispatcher) {
                py_raise_str("AttributeError", "'ResonanceField' object has no attribute 'dispatcher'");
    }
    else {
                py_raise_str("AttributeError", "'ResonanceField' object has no attribute 'dispatcher'");
    }
    pyx_clear();
{
        /* import */
        if (pyx_pendq()) goto _pyxL0;
        self->packer = AsioBufferPacker();
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq() && (pyx_is("ImportError"))) {
pyx_clear();
{
        self->packer = NULL;
    }
}
    pyx_clear();
{
        /* import */
        if (pyx_pendq()) goto _pyxL1;
        self->receiver = AsioBufferReceiver();
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq() && (pyx_is("ImportError"))) {
pyx_clear();
{
        self->receiver = NULL;
    }
}
    if (self->use_hardware_dsp) {
        pyx_clear();
{
            /* import */
            if (pyx_pendq()) goto _pyxL2;
            printf("[DSP] Connecting to custom HnswGeAudio kernel driver...\n");
            if (pyx_pendq()) goto _pyxL2;
            self->dsp_session = HnswGeDriver.open();
            if (pyx_pendq()) goto _pyxL2;
            self->dsp_stream = self->dsp_session.register_session();
            if (pyx_pendq()) goto _pyxL2;
            printf("[DSP] Successfully initialized custom HNSW-GE kernel driver.\n");
            if (pyx_pendq()) goto _pyxL2;
        }
        _pyxL2: ;
if (pyx_pendq()) {
char* e = pyx_repr();
        char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
        char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
            printf("%s\n", str_concat(str_concat("[WARN] Failed to initialize custom driver: ", e), ". Falling back to CythOS."));
            self->use_hardware_dsp = 0;
        }
}
    }
}
static void ResonanceField_close(ResonanceField* self) {
    "\n        Closes the hardware DSP session if active.\n        ";
    if (self->dsp_session) {
        pyx_clear();
{
            self->dsp_session.close();
            if (pyx_pendq()) goto _pyxL3;
        }
        _pyxL3: ;
if (pyx_pendq()) {
pyx_clear();
{
            /* pass */
        }
}
        self->dsp_session = NULL;
    }
}
static void ResonanceField_sync_nodes(ResonanceField* self, long nodes) {
    "\n        Updates the field state to match the current set of active nodes.\n        ";
                _dycp0_n = 0;
    {
        int _ResonanceField_sync_nodes_node;
        int i;
        int _dyi1 = 0;
        while (_dyi1 < nodes_n) {
            i = _dyi1;
            _ResonanceField_sync_nodes_node = nodes[_dyi1];
                        _dycp0_n = drygon_dset_ii(_dycp0_k, _dycp0_v, _dycp0_n, _ResonanceField_sync_nodes_node.node_id, i);
            _dyi1 = _dyi1 + 1;
        }
    }
    self->node_map = _dycp0;
    _ResonanceField_sync_nodes_n_nodes = drygon_bytes_len(nodes);
        data_n = 0;
    {
        int _ResonanceField_sync_nodes_node;
        int _dyi2 = 0;
        while (_dyi2 < nodes_n) {
            _ResonanceField_sync_nodes_node = nodes[_dyi2];
            data.extend(_ResonanceField_sync_nodes_node.resonance_vector.to_list());
            _dyi2 = _dyi2 + 1;
        }
    }
    self->current_field = array("f", data);
}
static void ResonanceField_apply_superposition(ResonanceField* self, int compiler, long nodes) {
    "\n        Computes the new field state via material-grouped wave superposition\n        and detects non-linear harmonic peaks.\n        Leverages CythOS Tri-Core Dispatcher and VRAM pinned matrices.\n        ";
    _ResonanceField_apply_superp_n_nodes = drygon_bytes_len(self->node_map);
    if ((_ResonanceField_apply_superp_n_nodes == 0)) {
        return;
    }
    out_field = array("f", ((int)drygon_alloc(256)));
    int* groups = 0;
    {
        int node_id;
        int _ResonanceField_apply_superp_idx;
                int _dyi3 = 0;
        while (_dyi3 < 0) {
                                    _dycp1_n = 0;
            {
                int n;
                int _dyi4 = 0;
                while (_dyi4 < nodes_n) {
                    n = nodes[_dyi4];
                    if ((n.node_id == node_id)) {
                        _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = n;
                        _dycp1_n = (_dycp1_n + 1);
                    }
                    _dyi4 = _dyi4 + 1;
                }
            }
            _ResonanceField_apply_superp_node = drygon_next(_dycp1, &_dycp1_n);
            m_id = ((_ResonanceField_apply_superp_node) ? (_ResonanceField_apply_superp_node.material_id) : ("default"));
            groups_push(m_id, _ResonanceField_apply_superp_idx);
            _dyi3 = _dyi3 + 1;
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
                pin_model_weights_to_vram(m_id, matrix);
                group_in = array("f");
                {
                    int _ResonanceField_apply_superp_idx;
                    int _dyi6 = 0;
                    while (_dyi6 < indices_n) {
                        _ResonanceField_apply_superp_idx = indices[_dyi6];
                        group_in.extend(drygon_substr(self->current_field, ((long long)(_ResonanceField_apply_superp_idx) * (long long)(12)), ((long long)((_ResonanceField_apply_superp_idx + 1)) * (long long)(12))));
                        _dyi6 = _dyi6 + 1;
                    }
                }
                group_out = array("f", ((int)drygon_alloc(256)));
                if (((self->use_hardware_dsp) ? (self->dsp_session) : (self->use_hardware_dsp))) {
                    pyx_clear();
{
                        A_tensor = cygemm.snumblits.array(group_in).reshape(indices_n, 12);
                        if (pyx_pendq()) goto _pyxL4;
                        B_tensor = cygemm.snumblits.array(matrix).reshape(12, 12);
                        if (pyx_pendq()) goto _pyxL4;
                        if (self->dispatcher) {
                            C_tensor = self->dispatcher.matmul(A_tensor, B_tensor);
                        }
                        else {
                            C_tensor = cygemm.snumblits.dot(A_tensor, B_tensor);
                        }
                        if (pyx_pendq()) goto _pyxL4;
                        group_out = array("f", C_tensor.flatten().astype(cygemm.snumblits.float32).tolist());
                        if (pyx_pendq()) goto _pyxL4;
                    }
                    _pyxL4: ;
if (pyx_pendq()) {
char* e = pyx_repr();
                    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
                    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                        printf("%s\n", str_concat(str_concat("[WARN] Hardware DSP matmul failed: ", e), ". Falling back to CythOS/numpy."));
                        if (self->dispatcher) {
                            self->dispatcher.matmul(group_in, matrix, group_out);
                        }
                        else {
                            A_tensor = cygemm.snumblits.array(group_in).reshape(indices_n, 12);
                            B_tensor = cygemm.snumblits.array(matrix).reshape(12, 12);
                            C_tensor = cygemm.snumblits.dot(A_tensor, B_tensor);
                            group_out = array("f", C_tensor.flatten().astype(cygemm.snumblits.float32).tolist());
                        }
                    }
}
                }
                else {
                    if (self->dispatcher) {
                        self->dispatcher.matmul(group_in, matrix, group_out);
                    }
                    else {
                        A_tensor = cygemm.snumblits.array(group_in).reshape(indices_n, 12);
                        B_tensor = cygemm.snumblits.array(matrix).reshape(12, 12);
                        C_tensor = cygemm.snumblits.dot(A_tensor, B_tensor);
                        group_out = array("f", C_tensor.flatten().astype(cygemm.snumblits.float32).tolist());
                    }
                }
                {
                    int _ResonanceField_apply_superp_idx;
                    int i;
                    int _dyi7 = 0;
                    while (_dyi7 < indices_n) {
                        i = _dyi7;
                        _ResonanceField_apply_superp_idx = indices[_dyi7];
                        for (j = (0 - 1); ((j + 1) < 12); j = j) {
                            j = j + 1;
                            out_field[(((long long)(_ResonanceField_apply_superp_idx) * (long long)(12)) + j)] = group_out[(((long long)(i) * (long long)(12)) + j)];
                        }
                        _dyi7 = _dyi7 + 1;
                    }
                }
            }
            _i = _i + 1;
        }
    }
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
    for (i = (0 - 1); ((i + 1) < _ResonanceField_apply_superp_n_nodes); i = i) {
        i = i + 1;
        row_data = drygon_substr(out_field, ((long long)(i) * (long long)(12)), ((long long)((i + 1)) * (long long)(12)));
        tmp_in = array("f", row_data);
        tmp_out = array("f", _dysq0);
        pyx_clear();
{
            softmax_f32(tmp_in, tmp_out, 12);
            if (pyx_pendq()) goto _pyxL5;
        }
        _pyxL5: ;
if (pyx_pendq()) {
pyx_clear();
{
            /* pass */
        }
}
                        _dycp2_n = 0;
        {
            int v;
            int _dyi8 = 0;
            while (_dyi8 < tmp_out_n) {
                v = tmp_out[_dyi8];
                _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (v == 0.0);
                _dycp2_n = (_dycp2_n + 1);
                _dyi8 = _dyi8 + 1;
            }
        }
        if (drygon_all_int(_dycp2, _dycp2_n)) {
            max_val = ((tmp_in) ? (max(tmp_in)) : (0.0));
                        exps_n = 0;
            {
                int v;
                int _dyi9 = 0;
                while (_dyi9 < tmp_in_n) {
                    v = tmp_in[_dyi9];
                    exps[(exps_n) < 0 ? exps_n + (exps_n) : (exps_n)] = drygon_m_exp((v - max_val));
                    exps_n = (exps_n + 1);
                    _dyi9 = _dyi9 + 1;
                }
            }
            sum_exps = drygon_sum_dbl(exps, exps_n);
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
                        _dycp3_n = 0;
        {
            int n;
            int _dyi10 = 0;
            while (_dyi10 < nodes_n) {
                n = nodes[_dyi10];
                if ((n.node_id == self->node_map.keys()[i])) {
                    _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = n;
                    _dycp3_n = (_dycp3_n + 1);
                }
                _dyi10 = _dyi10 + 1;
            }
        }
        _ResonanceField_apply_superp_node = drygon_next(_dycp3, &_dycp3_n);
        if (_ResonanceField_apply_superp_node) {
            m_id = _ResonanceField_apply_superp_node.material_id;
            peak_vec = compiler.peak_library.get(m_id);
            if (peak_vec) {
                current_vec = tmp_out.tolist();
                                                _dycp4_n = 0;
                {
                    char* a;
                    char* b;
                                        int _dyi11 = 0;
                    while (_dyi11 < 0) {
                        _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = (a * b);
                        _dycp4_n = (_dycp4_n + 1);
                        _dyi11 = _dyi11 + 1;
                    }
                }
                dot_prod = drygon_sum_int(_dycp4, _dycp4_n);
                                                _dycp5_n = 0;
                {
                    int a;
                    int _dyi12 = 0;
                    while (_dyi12 < current_vec_n) {
                        a = current_vec[_dyi12];
                        _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = (a * a);
                        _dycp5_n = (_dycp5_n + 1);
                        _dyi12 = _dyi12 + 1;
                    }
                }
                mag_a = drygon_powf(drygon_sum_int(_dycp5, _dycp5_n), 0.5);
                                                _dycp6_n = 0;
                {
                    int b;
                    int _dyi13 = 0;
                    while (_dyi13 < peak_vec_n) {
                        b = peak_vec[_dyi13];
                        _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = (b * b);
                        _dycp6_n = (_dycp6_n + 1);
                        _dyi13 = _dyi13 + 1;
                    }
                }
                mag_b = drygon_powf(drygon_sum_int(_dycp6, _dycp6_n), 0.5);
                similarity = ((((mag_a * mag_b) > 0)) ? (drygon_pdiv((double)(dot_prod), (double)((mag_a * mag_b)))) : (0));
                if ((similarity > 0.98)) {
                    _ResonanceField_apply_superp_node.blackboard.set("harmonic_hit", 1);
                    _ResonanceField_apply_superp_node.blackboard.set("last_peak_sim", similarity);
                }
            }
        }
    }
    self->current_field = out_field;
    if (self->packer) {
        self->packer.pack(self->current_field);
    }
}
static void ResonanceField_apply_echo(ResonanceField* self, int n_nodes) {
    "\n        The Return Path: Pulls processed resonance from hardware and updates the field.\n        ";
    if ((!self->receiver)) {
        return;
    }
    processed_field = self->receiver.pull_processed_field(n_nodes);
    if ((drygon_bytes_len(processed_field) != ((long long)(n_nodes) * (long long)(12)))) {
        return;
    }
    if ((!any(processed_field))) {
        return;
    }
    self->current_field = processed_field;
}
static char* ResonanceField_get_node_resonance(ResonanceField* self, char* node_id) {
    "\n        Returns the current resonance state of a specific node.\n        ";
    _ResonanceField_get_node_res_idx = self->node_map.get(node_id);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
    if ((_ResonanceField_get_node_res_idx == 0)) {
        return itoa10(_dysq1);
    }
    return drygon_substr(self->current_field, ((long long)(_ResonanceField_get_node_res_idx) * (long long)(12)), ((long long)((_ResonanceField_get_node_res_idx + 1)) * (long long)(12)));
}
static char* ResonanceField___repr__(ResonanceField* self) {
    return str_concat(str_concat(str_concat(str_concat("ResonanceField(shard=", itoa10(self->shard_id)), ", nodes="), itoa10(drygon_bytes_len(self->node_map))), ")");
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {__slots__ = __slots___buf; }
    {data = data_buf; }
    {_dycp1 = _dycp1_buf; }
    {exps = exps_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {_dycp6 = _dycp6_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {indices = indices_buf; }
    {_dysq0 = _dysq0_buf; }
    {_dysq1 = _dysq1_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    pyx_clear();
{
        /* import */
        if (pyx_pendq()) goto _pyxL6;
        /* import */
        if (pyx_pendq()) goto _pyxL6;
        /* import */
        if (pyx_pendq()) goto _pyxL6;
    }
    _pyxL6: ;
if (pyx_pendq() && (pyx_is("ImportError"))) {
pyx_clear();
{
        sgemm_f32 = NULL;
        softmax_f32 = NULL;
        TriCorePimDispatcher = NULL;
                void initialize_tricore_dispatch(void) {
            /* pass */
        }
                void pin_model_weights_to_vram(int* args, int args_n) {
            /* pass */
        }
    }
}
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
