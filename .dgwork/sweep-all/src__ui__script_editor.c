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

int Dict(void) { return 0; }
int List(void) { return 0; }
int Any(void) { return 0; }
int Optional(void) { return 0; }
int ace_search(void) { return 0; }
int render_component(void) { return 0; }
int render_component_with_backend(void) { return 0; }
int validate_ace_runtime_contract(void) { return 0; }
int _BlueprintGraph_add_node_node;
int _BlueprintGraph_compile_grap_node;
int pin;
int parent_id;
int n_id;
char* l;
char* body_str;
int parent_node;
int parent_pin;
char* inputs_str;
int CCP_HYPERSURFACE_ARTIFACTS;
int CCP_WEB_RUNTIME_ARTIFACTS;
int CCP_WEB_ARTIFACTS;

int iterable_n;
int* iterable;

int visited_buf[DRYGON_SLOT_CAP]; static int * visited = visited_buf;
static int visited_cap = DRYGON_SLOT_CAP;
int visited_n;
int order_buf[DRYGON_SLOT_CAP]; static int * order = order_buf;
static int order_cap = DRYGON_SLOT_CAP;
int order_n;
char* compiled_lines_buf[DRYGON_SLOT_CAP]; static char* * compiled_lines = compiled_lines_buf;
static int compiled_lines_cap = DRYGON_SLOT_CAP;
int compiled_lines_n;
char* input_mapping_buf[DRYGON_SLOT_CAP]; static char* * input_mapping = input_mapping_buf;
static int input_mapping_cap = DRYGON_SLOT_CAP;
int input_mapping_n;
char* CCP_ACE_BROWSER_TARGETS_buf[DRYGON_SLOT_CAP]; static char* * CCP_ACE_BROWSER_TARGETS = CCP_ACE_BROWSER_TARGETS_buf;
static int CCP_ACE_BROWSER_TARGETS_cap = DRYGON_SLOT_CAP;
int CCP_ACE_BROWSER_TARGETS_n;
char* lines_buf[DRYGON_SLOT_CAP]; static char* * lines = lines_buf;
static int lines_cap = DRYGON_SLOT_CAP;
int lines_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* CCP_NATIVE_WEB_ARTIFACTS_nk[DRYGON_SLOT_CAP];
double CCP_NATIVE_WEB_ARTIFACTS_back[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_off[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_ln[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_buf[DRYGON_SLOT_CAP]; static int * CCP_NATIVE_WEB_ARTIFACTS = CCP_NATIVE_WEB_ARTIFACTS_buf;
static int CCP_NATIVE_WEB_ARTIFACTS_cap = DRYGON_SLOT_CAP;
int CCP_NATIVE_WEB_ARTIFACTS_n;
char* _nk[DRYGON_SLOT_CAP];
double _back[DRYGON_SLOT_CAP];

char* CCP_ACE_RUNTIME_CONTRACT_k[DRYGON_SLOT_CAP];
char* CCP_ACE_RUNTIME_CONTRACT_v[DRYGON_SLOT_CAP];
int CCP_ACE_RUNTIME_CONTRACT_n;
int CCP_ACE_RUNTIME_CONTRACT_kk[DRYGON_SLOT_CAP];
char* CCP_ACE_SEARCH_V1_k[DRYGON_SLOT_CAP];
char* CCP_ACE_SEARCH_V1_v[DRYGON_SLOT_CAP];
int CCP_ACE_SEARCH_V1_n;
int CCP_ACE_SEARCH_V1_kk[DRYGON_SLOT_CAP];
char* CCP_NATIVE_WEB_ARTIFACTS_k[DRYGON_SLOT_CAP];
char* CCP_NATIVE_WEB_ARTIFACTS_v[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_n;
int CCP_NATIVE_WEB_ARTIFACTS_kk[DRYGON_SLOT_CAP];
char* conn_k[DRYGON_SLOT_CAP];
int conn_v[DRYGON_SLOT_CAP];
int conn_n;
int conn_kk[DRYGON_SLOT_CAP];
char* bindings_k[DRYGON_SLOT_CAP];
int bindings_v[DRYGON_SLOT_CAP];
int bindings_n;
int bindings_kk[DRYGON_SLOT_CAP];
char* index_k[DRYGON_SLOT_CAP];
int index_v[DRYGON_SLOT_CAP];
int index_n;
int index_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
char* lines_k[DRYGON_SLOT_CAP];
char* lines_v[DRYGON_SLOT_CAP];
int lines_n;
int lines_kk[DRYGON_SLOT_CAP];


static int ScriptNode_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct ScriptNode {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int node_id;
    int node_type;
    char* language;
    char* code_body;
    char* inputs_k[DRYGON_SLOT_CAP];
    int inputs_v[DRYGON_SLOT_CAP];
    int inputs_n;
    char* outputs_k[DRYGON_SLOT_CAP];
    int outputs_v[DRYGON_SLOT_CAP];
    int outputs_n;
    char* position_k[DRYGON_SLOT_CAP];
    int position_v[DRYGON_SLOT_CAP];
    int position_n;
} ScriptNode;
static ScriptNode _gcs0;
static ScriptNode _gct0;
static ScriptNode* _gt10(ScriptNode v) { _gcs0 = v; return &_gcs0; }
static ScriptNode* _gt20(ScriptNode v) { _gct0 = v; return &_gct0; }
static void ScriptNode___init__(ScriptNode* self, char* node_id, char* node_type, char* language) {
    self->node_id = node_id;
    self->node_type = node_type;
    self->language = language;
    self->code_body = "";
        self->inputs_n = 0;
        self->outputs_n = 0;
        self->position_n = 0;
    self->position_k[self->position_n] = "x";
    self->position_v[self->position_n] = 0;
    self->position_n = self->position_n + 1;
    self->position_k[self->position_n] = "y";
    self->position_v[self->position_n] = 0;
    self->position_n = self->position_n + 1;
}
static void ScriptNode_update_code(ScriptNode* self, char* code) {
    self->code_body = code;
}
static void ScriptNode_add_connection(ScriptNode* self, char* pin_name, char* target_node_id, char* target_pin_name, char* direction) {
    if ((direction == "input")) {
        self->inputs_n = drygon_dset_is(self->inputs_k, self->inputs_v, self->inputs_n, pin_name, 0);
    }
    else {
        self->outputs_n = drygon_dset_is(self->outputs_k, self->outputs_v, self->outputs_n, pin_name, 0);
    }
}
static int ScriptNode_to_dict(ScriptNode* self) {
    drygon_rdn = 7;
    drygon_rdk[0] = "node_id";
    drygon_rdv[0] = self->node_id;
    drygon_rdk[1] = "node_type";
    drygon_rdv[1] = self->node_type;
    drygon_rdk[2] = "language";
    drygon_rdv[2] = self->language;
    drygon_rdk[3] = "code_body";
    drygon_rdv[3] = self->code_body;
    drygon_rdk[4] = "inputs";
    drygon_rdv[4] = self->inputs;
    drygon_rdk[5] = "outputs";
    drygon_rdv[5] = self->outputs;
    drygon_rdk[6] = "position";
    drygon_rdv[6] = self->position;
    return 0;
}
static int BlueprintGraph_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct BlueprintGraph {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int graph_id;
    char* nodes_k[DRYGON_SLOT_CAP];
    int nodes_v[DRYGON_SLOT_CAP];
    int nodes_n;
} BlueprintGraph;
static BlueprintGraph _gcs1;
static BlueprintGraph _gct1;
static BlueprintGraph* _gt11(BlueprintGraph v) { _gcs1 = v; return &_gcs1; }
static BlueprintGraph* _gt21(BlueprintGraph v) { _gct1 = v; return &_gct1; }
static void BlueprintGraph___init__(BlueprintGraph* self, char* graph_id) {
    self->graph_id = graph_id;
        self->nodes_n = 0;
}
static int BlueprintGraph_add_node(BlueprintGraph* self, char* node_id, char* node_type, char* language) {
    ScriptNode _BlueprintGraph_add_node_node;
    _BlueprintGraph_add_node_node.inputs_n = 0;
    _BlueprintGraph_add_node_node.outputs_n = 0;
    _BlueprintGraph_add_node_node.position_n = 0;
    _BlueprintGraph_add_node_node.__dn = 0;
    ScriptNode___init__(&_BlueprintGraph_add_node_node, node_id, node_type, language);
    self->nodes_n = drygon_dset_is(self->nodes_k, self->nodes_v, self->nodes_n, node_id, _BlueprintGraph_add_node_node);
    return _BlueprintGraph_add_node_node;
}
static void BlueprintGraph_link_nodes(BlueprintGraph* self, char* from_node, char* from_pin, char* to_node, char* to_pin) {
    if (((0) ? (0) : (0))) {
        drygon_dget_is(self->nodes_k, self->nodes_v, self->nodes_n, from_node).add_connection(from_pin, to_node, to_pin);
        drygon_dget_is(self->nodes_k, self->nodes_v, self->nodes_n, to_node).add_connection(to_pin, from_node, from_pin);
    }
}
static char* BlueprintGraph_compile_graph(BlueprintGraph* self) {
        visited_n = 0;
        order_n = 0;
        void visit(int n_id) {
        if (drygon_inlist_i(visited, visited_n, n_id)) {
            return;
        }
        if (drygon_lindex_int(visited, visited_n, n_id) < 0) { visited[visited_n] = n_id; visited_n = visited_n + 1; };
        _BlueprintGraph_compile_grap_node = self->nodes.get(n_id);
        if (_BlueprintGraph_compile_grap_node) {
            {
                int pin;
                int conn;
                                int _dyi1 = 0;
                while (_dyi1 < 0) {
                    parent_id = drygon_dgeta_is(conn_k, conn_v, conn_n, "target_node");
                    visit(parent_id);
                    _dyi1 = _dyi1 + 1;
                }
            }
            if (order_n >= order_cap) { order = (void*)drygon_slot_grow((void*)order, &order_cap, order_n + 1, (int)sizeof(*order)); }
            order[order_n] = n_id;
            order_n = order_n + 1;
        }
    }
    {
        int n_id;
        int _dyi2 = 0;
        while (_dyi2 < nodes_n) {
            n_id = self->nodes[_dyi2];
            visit(n_id);
            _dyi2 = _dyi2 + 1;
        }
    }
        compiled_lines_n = 0;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "# Auto-generated from HNSW-GE Blueprint Visual Editor";
    compiled_lines_n = compiled_lines_n + 1;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "@both";
    compiled_lines_n = compiled_lines_n + 1;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "def execute_blueprint_loop(resonance_inputs: list) -> dict:";
    compiled_lines_n = compiled_lines_n + 1;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "    results = {}";
    compiled_lines_n = compiled_lines_n + 1;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "    # Initialize inputs";
    compiled_lines_n = compiled_lines_n + 1;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "    results['resonance_in'] = resonance_inputs";
    compiled_lines_n = compiled_lines_n + 1;
    {
        int n_id;
        int _dyi3 = 0;
        while (_dyi3 < order_n) {
            n_id = order[_dyi3];
            _BlueprintGraph_compile_grap_node = drygon_dget_is(self->nodes_k, self->nodes_v, self->nodes_n, n_id);
            if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
            compiled_lines[compiled_lines_n] = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    # Node: ", itoa10(n_id)), " ("), itoa10(_BlueprintGraph_compile_grap_node.node_type)), " - "), itoa10(_BlueprintGraph_compile_grap_node.language)), ")");
            compiled_lines_n = compiled_lines_n + 1;
            if (((_BlueprintGraph_compile_grap_node.language == "ccp") || (_BlueprintGraph_compile_grap_node.language == "python") || (_BlueprintGraph_compile_grap_node.language == "py"))) {
                                lines_n = 0;
                {
                    char* _dysl4[64];
                    int _dysn4 = drygon_split(_dysl4, _BlueprintGraph_compile_grap_node.code_body.strip(), "\n", 64);
                    char* l;
                    int _dyi4 = 0;
                    while (_dyi4 < _dysn4) {
                        l = _dysl4[_dyi4];
                        lines[(lines_n) < 0 ? lines_n + (lines_n) : (lines_n)] = str_concat("        ", l);
                        lines_n = (lines_n + 1);
                        _dyi4 = _dyi4 + 1;
                    }
                }
                body_str = drygon_join("\n", lines, lines_n);
                if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
                compiled_lines[compiled_lines_n] = str_concat(str_concat("    def run_", itoa10(n_id)), "(inputs: dict) -> dict:");
                compiled_lines_n = compiled_lines_n + 1;
                if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
                compiled_lines[compiled_lines_n] = ((_BlueprintGraph_compile_grap_node.code_body) ? (body_str) : ("        return {}"));
                compiled_lines_n = compiled_lines_n + 1;
                                input_mapping_n = 0;
                {
                    int pin;
                    int conn;
                                        int _dyi5 = 0;
                    while (_dyi5 < 0) {
                        parent_node = drygon_dgeta_is(conn_k, conn_v, conn_n, "target_node");
                        parent_pin = drygon_dgeta_is(conn_k, conn_v, conn_n, "target_pin");
                        if (input_mapping_n >= input_mapping_cap) { input_mapping = (void*)drygon_slot_grow((void*)input_mapping, &input_mapping_cap, input_mapping_n + 1, (int)sizeof(*input_mapping)); }
                        input_mapping[input_mapping_n] = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("'", itoa10(pin)), "': results.get('"), itoa10(parent_node)), "', "), itoa10(0)), ").get('"), itoa10(parent_pin)), "', 0.0)");
                        input_mapping_n = input_mapping_n + 1;
                        _dyi5 = _dyi5 + 1;
                    }
                }
                inputs_str = str_concat(str_concat("{", drygon_join(", ", input_mapping, input_mapping_n)), "}");
                if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
                compiled_lines[compiled_lines_n] = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    results['", itoa10(n_id)), "'] = run_"), itoa10(n_id)), "("), inputs_str), ")");
                compiled_lines_n = compiled_lines_n + 1;
            }
            else {
                if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
                compiled_lines[compiled_lines_n] = str_concat("    # Polyglot wrapper for ", itoa10(_BlueprintGraph_compile_grap_node.language));
                compiled_lines_n = compiled_lines_n + 1;
                if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
                compiled_lines[compiled_lines_n] = str_concat(str_concat(str_concat("    results['", itoa10(n_id)), "'] = "), itoa10(0));
                compiled_lines_n = compiled_lines_n + 1;
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "    return results";
    compiled_lines_n = compiled_lines_n + 1;
    if (compiled_lines_n >= compiled_lines_cap) { compiled_lines = (void*)drygon_slot_grow((void*)compiled_lines, &compiled_lines_cap, compiled_lines_n + 1, (int)sizeof(*compiled_lines)); }
    compiled_lines[compiled_lines_n] = "@end";
    compiled_lines_n = compiled_lines_n + 1;
    return drygon_join("\n", compiled_lines, compiled_lines_n);
}
void ccp_validate_ace_runtime_contract(void) {
    _ccp_validate_ace_runtime_contract(CCP_ACE_RUNTIME_CONTRACT_k, CCP_ACE_RUNTIME_CONTRACT_v, CCP_ACE_RUNTIME_CONTRACT_n);
}
char* ccp_render_component(int name, char** bindings_k, int* bindings_v, int bindings_n) {
    return _ccp_render_component(CCP_NATIVE_WEB_ARTIFACTS_k, CCP_NATIVE_WEB_ARTIFACTS_v, CCP_NATIVE_WEB_ARTIFACTS_n, name, bindings_k, bindings_v, bindings_n);
}
char* ccp_render_ace_component(int name, int backend, char** bindings_k, int* bindings_v, int bindings_n) {
    ccp_validate_ace_runtime_contract();
    return _ccp_render_component_with_backend(CCP_NATIVE_WEB_ARTIFACTS_k, CCP_NATIVE_WEB_ARTIFACTS_v, CCP_NATIVE_WEB_ARTIFACTS_n, name);
}
char* ccp_render_hypersurface(int name, char** bindings_k, int* bindings_v, int bindings_n) {
    return ccp_render_component(name, bindings_k, bindings_v, bindings_n);
}
int* ccp_ace_search(char** index_k, int* index_v, int index_n, int query, int mode) {
    return _ccp_ace_search(index_k, index_v, index_n, query);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {visited = visited_buf; }
    {order = order_buf; }
    {compiled_lines = compiled_lines_buf; }
    {input_mapping = input_mapping_buf; }
    {CCP_ACE_BROWSER_TARGETS = CCP_ACE_BROWSER_TARGETS_buf; }
    {lines = lines_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {CCP_NATIVE_WEB_ARTIFACTS = CCP_NATIVE_WEB_ARTIFACTS_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    CCP_ACE_RUNTIME_CONTRACT_k[0] = "interface_version";
    CCP_ACE_RUNTIME_CONTRACT_v[0] = "1.0";
    CCP_ACE_RUNTIME_CONTRACT_kk[0] = 2;
    CCP_ACE_RUNTIME_CONTRACT_k[1] = "browser_targets";
    CCP_ACE_RUNTIME_CONTRACT_v[1] = drygon_slrepr(((char*[]){"ace-runtime-target", "ace-native-browser-shell", "ace-embedded-browser-adapter"}), 3);
    CCP_ACE_RUNTIME_CONTRACT_kk[1] = 0;
    CCP_ACE_RUNTIME_CONTRACT_k[2] = "artifact_schema_version";
    CCP_ACE_RUNTIME_CONTRACT_v[2] = "1.0";
    CCP_ACE_RUNTIME_CONTRACT_kk[2] = 2;
    CCP_ACE_RUNTIME_CONTRACT_k[3] = "artifact_payload";
    CCP_ACE_RUNTIME_CONTRACT_v[3] = "CCP_NATIVE_WEB_ARTIFACTS";
    CCP_ACE_RUNTIME_CONTRACT_kk[3] = 2;
    CCP_ACE_RUNTIME_CONTRACT_k[4] = "required_artifact_fields";
    CCP_ACE_RUNTIME_CONTRACT_v[4] = drygon_slrepr(((char*[]){"markup", "style", "markup_source_map", "style_source_map"}), 4);
    CCP_ACE_RUNTIME_CONTRACT_kk[4] = 0;
    CCP_ACE_RUNTIME_CONTRACT_k[5] = "compatibility_aliases";
    CCP_ACE_RUNTIME_CONTRACT_v[5] = drygon_slrepr(((char*[]){"CCP_HYPERSURFACE_ARTIFACTS", "CCP_WEB_RUNTIME_ARTIFACTS", "CCP_WEB_ARTIFACTS"}), 3);
    CCP_ACE_RUNTIME_CONTRACT_kk[5] = 0;
    CCP_ACE_RUNTIME_CONTRACT_k[6] = "deterministic_emit";
    CCP_ACE_RUNTIME_CONTRACT_v[6] = itoa10(1);
    CCP_ACE_RUNTIME_CONTRACT_kk[6] = 0;
    CCP_ACE_RUNTIME_CONTRACT_k[7] = "ace_search_profile";
    CCP_ACE_RUNTIME_CONTRACT_v[7] = "Ace Search v1";
    CCP_ACE_RUNTIME_CONTRACT_kk[7] = 2;
    CCP_ACE_RUNTIME_CONTRACT_n = 8;
    if (1 > CCP_ACE_BROWSER_TARGETS_cap) { CCP_ACE_BROWSER_TARGETS = (void*)drygon_slot_grow((void*)CCP_ACE_BROWSER_TARGETS, &CCP_ACE_BROWSER_TARGETS_cap, 1, (int)sizeof(*CCP_ACE_BROWSER_TARGETS)); }
    CCP_ACE_BROWSER_TARGETS[0] = "ace-runtime-target";
    if (2 > CCP_ACE_BROWSER_TARGETS_cap) { CCP_ACE_BROWSER_TARGETS = (void*)drygon_slot_grow((void*)CCP_ACE_BROWSER_TARGETS, &CCP_ACE_BROWSER_TARGETS_cap, 2, (int)sizeof(*CCP_ACE_BROWSER_TARGETS)); }
    CCP_ACE_BROWSER_TARGETS[1] = "ace-native-browser-shell";
    if (3 > CCP_ACE_BROWSER_TARGETS_cap) { CCP_ACE_BROWSER_TARGETS = (void*)drygon_slot_grow((void*)CCP_ACE_BROWSER_TARGETS, &CCP_ACE_BROWSER_TARGETS_cap, 3, (int)sizeof(*CCP_ACE_BROWSER_TARGETS)); }
    CCP_ACE_BROWSER_TARGETS[2] = "ace-embedded-browser-adapter";
    CCP_ACE_BROWSER_TARGETS_n = 3;
    CCP_ACE_SEARCH_V1_k[0] = "name";
    CCP_ACE_SEARCH_V1_v[0] = "Ace Search v1";
    CCP_ACE_SEARCH_V1_kk[0] = 2;
    CCP_ACE_SEARCH_V1_k[1] = "indexes";
    CCP_ACE_SEARCH_V1_v[1] = drygon_slrepr(((char*[]){"local", "web"}), 2);
    CCP_ACE_SEARCH_V1_kk[1] = 0;
    CCP_ACE_SEARCH_V1_k[2] = "ranking";
    CCP_ACE_SEARCH_V1_v[2] = "deterministic-score-v1";
    CCP_ACE_SEARCH_V1_kk[2] = 2;
    CCP_ACE_SEARCH_V1_k[3] = "privacy_model";
    CCP_ACE_SEARCH_V1_v[3] = "minimal-query-retention";
    CCP_ACE_SEARCH_V1_kk[3] = 2;
    CCP_ACE_SEARCH_V1_k[4] = "query_api_modes";
    CCP_ACE_SEARCH_V1_v[4] = drygon_slrepr(((char*[]){"exact", "phrase", "prefix"}), 3);
    CCP_ACE_SEARCH_V1_kk[4] = 0;
    CCP_ACE_SEARCH_V1_n = 5;
    { int _dtop = 0;
    CCP_NATIVE_WEB_ARTIFACTS_k[0] = "VisualEditor";
    CCP_NATIVE_WEB_ARTIFACTS_off[0] = _dtop;
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 0] = "markup";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 0] = "<div class=\"ue5-container\" id=\"main-container\">\n<div class=\"ue5-header\">\n<div class=\"header-left\">\n<img alt=\"UE Logo\" class=\"ue5-logo\" height=\"24\" src=\"https://raw.githubusercontent.com/EpicGames/UnrealEngine/release/Engine/Content/Slate/Identifiers/UnrealEngineLogo.png\" width=\"24\">\n</img>\n<div class=\"project-title\">\nHNSW_GE_WORLD_EDITOR (HYPERSURFACE MODE)\n</div>\n<div class=\"menu-item-text\">\nFile\n</div>\n<div class=\"menu-item-text\">\nEdit\n</div>\n<div class=\"menu-item-text\">\nWindow\n</div>\n<div class=\"menu-item-text\">\nTools\n</div>\n</div>\n<div class=\"header-center\">\n<button class=\"mode-btn mode-btn-active\" id=\"mode-select-btn\">\nSELECT MODE\n</button>\n<button class=\"mode-btn\" id=\"mode-landscape-btn\">\nMODELING\n</button>\n<button class=\"mode-btn\" id=\"mode-foliage-btn\">\nTOPOLOGY\n</button>\n</div>\n<div class=\"header-right\">\n<button class=\"play-btn\" id=\"toolbar-play-btn\">\n▶ PLAY\n</button>\n<button class=\"stop-btn\" id=\"toolbar-stop-btn\">\n■ STOP\n</button>\n</div>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"ue5-workspace\">\n<div class=\"left-panel\">\n<div class=\"tab-header-row\">\n<button class=\"panel-tab panel-tab-active\" id=\"tab-btn-place-actors\">\nPLACE ACTORS\n</button>\n<button class=\"panel-tab\" id=\"tab-btn-variables\">\nBLUEPRINT VARS\n</button>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"tab-content tab-content-active\" id=\"panel-place-actors\">\n<div class=\"panel-section-title\">\nBASIC ENTITIES\n</div>\n<div class=\"actor-list\">\n<div class=\"actor-item type-sky material-chrome\">\nSky Node (Chrome)\n</div>\n<div class=\"actor-item type-surface material-steel\">\nSurface Node (Steel)\n</div>\n<div class=\"actor-item type-dungeon material-wood\">\nDungeon Node (Wood)\n</div>\n</div>\n</div>\n<div class=\"tab-content\" id=\"panel-variables\">\n<div class=\"variable-manager\">\n<button class=\"action-btn\" id=\"add-variable-btn\">\n+ ADD VARIABLE\n</button>\n<div class=\"variables-list\" id=\"vars-list-container\">\n</div>\n</div>\n</div>\n</div>\n<div class=\"v-divider\">\n</div>\n<div class=\"center-area\">\n<div class=\"tab-header-row\">\n<button class=\"viewport-tab viewport-tab-active\" id=\"tab-btn-3d-viewport\">\n3D VIEWPORT\n</button>\n<button class=\"viewport-tab\" id=\"tab-btn-blueprint-graph\">\n2D TOPOLOGICAL MAP\n</button>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"viewport-container viewport-container-active\" id=\"viewport-3d-pane\">\n<canvas class=\"viewport-3d\" id=\"viewport3d\">\n</canvas>\n<div class=\"viewport-overlay\">\n<div class=\"overlay-label\">\nLIT / PERSPECTIVE\n</div>\n<button class=\"overlay-btn\" id=\"btn-reset-cam\">\nRESET CAMERA\n</button>\n</div>\n</div>\n<div class=\"viewport-container\" id=\"viewport-blueprint-pane\">\n<div class=\"blueprint-canvas\" id=\"editor-canvas\">\n<svg class=\"connections-svg\" id=\"editor-connections-layer\">\n</svg>\n<div class=\"node-layer\" id=\"editor-nodes-layer\">\n</div>\n<div class=\"context-menu\" id=\"canvas-context-menu\">\n<input class=\"menu-search\" id=\"menu-search-input\" placeholder=\"Search actions...\">\n</input>\n<div class=\"menu-items\" id=\"menu-items-list\">\n</div>\n</div>\n</div>\n</div>\n</div>\n<div class=\"v-divider\">\n</div>\n<div class=\"right-panel\">\n<div class=\"panel-section-title\">\nOUTLINER (WORLD PARTITION)\n</div>\n<div class=\"outliner-container\" id=\"world-outliner\">\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"panel-section-title\">\nDETAILS\n</div>\n<div class=\"details-container\" id=\"selected-actor-details\">\n<div class=\"empty-details-text\">\nSelect an Actor to view details\n</div>\n</div>\n</div>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"bottom-panel\">\n<div class=\"tab-header-row\">\n<button class=\"bottom-tab bottom-tab-active\" id=\"tab-btn-content-drawer\">\nCONTENT DRAWER\n</button>\n<button class=\"bottom-tab\" id=\"tab-btn-output-log\">\nOUTPUT LOG\n</button>\n<button class=\"bottom-tab\" id=\"tab-btn-oscilloscope\">\nRESONANCE OSCILLOSCOPE\n</button>\n<button class=\"bottom-tab\" id=\"tab-btn-chrono-hnsw\">\nCHRONO-HNSW TIMELINE\n</button>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"bottom-tab-content bottom-tab-content-active\" id=\"bottom-content-drawer\">\n<div class=\"content-drawer-layout\">\n<div class=\"folder-tree\">\n<div class=\"folder-item folder-item-active\">\n📂 Content\n</div>\n<div class=";
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 1] = "style";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 1] = "'.ue5-container {\n  display: flex;\n  flex-direction: column;\n  width: 100%;\n  height: 100%;\n  background-color: #0c0c0e;\n  color: #e2e8f0;\n  font-family: sans-serif;\n}\n.ue5-header {\n  display: flex;\n  align-items: center;\n  justify-content: space-between;\n  height: 48px;\n  background-color: #151518;\n  padding-left: 12px;\n  padding-right: 12px;\n  z-index: 100;\n}\n.header-left {\n  display: flex;\n  align-items: center;\n  gap: 16px;\n}\n.project-title {\n  font-weight: 800;\n  font-size: 0.85rem;\n  color: #e25c00;\n  letter-spacing: 1px;\n}\n.menu-item-text {\n  font-size: 0.78rem;\n  color: #a1a1aa;\n  cursor: pointer;\n}\n.header-center {\n  display: flex;\n  gap: 4px;\n}\n.mode-btn {\n  background-color: #27272a;\n  border: 1px;\n  border-style: solid;\n  border-color: #3f3f46;\n  color: #e4e4e7;\n  padding: 4px 12px;\n  border-radius: 4px;\n  font-size: 0.78rem;\n  cursor: pointer;\n}\n.mode-btn-active {\n  background-color: #e25c00;\n  border: 1px;\n  border-style: solid;\n  border-color: #ff7300;\n  color: #ffffff;\n}\n.header-right {\n  display: flex;\n  gap: 8px;\n}\n.play-btn {\n  background-color: #166534;\n  border: 1px;\n  border-style: solid;\n  border-color: #15803d;\n  color: #ffffff;\n  padding: 6px 12px;\n  border-radius: 4px;\n  font-size: 0.78rem;\n  font-weight: 700;\n  cursor: pointer;\n}\n.stop-btn {\n  background-color: #991b1b;\n  border: 1px;\n  border-style: solid;\n  border-color: #b91c1c;\n  color: #ffffff;\n  padding: 6px 12px;\n  border-radius: 4px;\n  font-size: 0.78rem;\n  font-weight: 700;\n  cursor: pointer;\n}\n.h-divider {\n  height: 1px;\n  background-color: #27272a;\n  width: 100%;\n}\n.v-divider {\n  width: 1px;\n  background-color: #27272a;\n  height: 100%;\n}\n.ue5-workspace {\n  display: flex;\n  flex: 1;\n  height: 480px;\n  background-color: #09090b;\n}\n.left-panel {\n  display: flex;\n  flex-direction: column;\n  width: 260px;\n  background-color: #121214;\n}\n.tab-header-row {\n  display: flex;\n  background-color: #18181b;\n}\n.panel-tab {\n  flex: 1;\n  background: transparent;\n  border: none;\n  color: #a1a1aa;\n  padding: 8px;\n  font-size: 0.75rem;\n  font-weight: 600;\n  cursor: pointer;\n  text-align: center;\n}\n.panel-tab-active {\n  background-color: #121214;\n  color: #ffffff;\n}\n.tab-content {\n  display: none;\n  flex-direction: column;\n  padding: 12px;\n  gap: 12px;\n  overflow: auto;\n}\n.tab-content-active {\n  display: flex;\n}\n.panel-section-title {\n  color: #a1a1aa;\n  font-size: 0.7rem;\n  font-weight: 700;\n  letter-spacing: 1px;\n  margin-bottom: 8px;\n  padding-bottom: 4px;\n}\n.actor-list {\n  display: flex;\n  flex-direction: column;\n  gap: 6px;\n}\n.actor-item {\n  background-color: #1e1e24;\n  border: 1px;\n  border-style: solid;\n  border-color: #2d2d34;\n  border-radius: 4px;\n  padding: 8px 12px;\n  font-size: 0.78rem;\n  color: #e4e4e7;\n  cursor: pointer;\n}\n.variable-manager {\n  display: flex;\n  flex-direction: column;\n  gap: 12px;\n}\n.action-btn {\n  background-color: #27272a;\n  border: 1px;\n  border-style: solid;\n  border-color: #3f3f46;\n  color: #ffffff;\n  padding: 6px 12px;\n  border-radius: 4px;\n  font-size: 0.75rem;\n  cursor: pointer;\n  font-weight: 600;\n  text-align: center;\n}\n.variables-list {\n  display: flex;\n  flex-direction: column;\n  gap: 6px;\n}\n.var-item {\n  display: flex;\n  align-items: center;\n  gap: 6px;\n  background-color: #18181b;\n  padding: 4px 6px;\n  border-radius: 4px;\n}\n.var-name-input {\n  background: transparent;\n  border: none;\n  color: #ffffff;\n  font-size: 0.75rem;\n  width: 90px;\n}\n.var-type-select {\n  background-color: #0c0c0e;\n  border: 1px;\n  border-style: solid;\n  border-color: #27272a;\n  color: #a1a1aa;\n  font-size: 0.7rem;\n  border-radius: 3px;\n  padding: 2px;\n}\n.var-indicator {\n  display: inline-block;\n  width: 8px;\n  height: 8px;\n  border-radius: 4px;\n}\n.center-area {\n  display: flex;\n  flex-direction: column;\n  flex: 1;\n  background-color: #0c0c0e;\n}\n.viewport-tab {\n  background: transparent;\n  border: none;\n  color: #a1a1aa;\n  padding: 10px 16px;\n  font-size: 0.78rem;\n  font-weight: 600;\n  cursor: pointer;\n}\n.viewport-tab-active {\n  background-color: #0c0c0e;\n  color: #ffffff;\n}\n.viewport-container {\n  display: none;\n  flex: 1;\n  position: relative;\n  overf";
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 2] = "markup_source_map";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 2] = 0;
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 3] = "style_source_map";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 3] = 0;
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 4] = "html";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 4] = "<div class=\"ue5-container\" id=\"main-container\">\n<div class=\"ue5-header\">\n<div class=\"header-left\">\n<img alt=\"UE Logo\" class=\"ue5-logo\" height=\"24\" src=\"https://raw.githubusercontent.com/EpicGames/UnrealEngine/release/Engine/Content/Slate/Identifiers/UnrealEngineLogo.png\" width=\"24\">\n</img>\n<div class=\"project-title\">\nHNSW_GE_WORLD_EDITOR (HYPERSURFACE MODE)\n</div>\n<div class=\"menu-item-text\">\nFile\n</div>\n<div class=\"menu-item-text\">\nEdit\n</div>\n<div class=\"menu-item-text\">\nWindow\n</div>\n<div class=\"menu-item-text\">\nTools\n</div>\n</div>\n<div class=\"header-center\">\n<button class=\"mode-btn mode-btn-active\" id=\"mode-select-btn\">\nSELECT MODE\n</button>\n<button class=\"mode-btn\" id=\"mode-landscape-btn\">\nMODELING\n</button>\n<button class=\"mode-btn\" id=\"mode-foliage-btn\">\nTOPOLOGY\n</button>\n</div>\n<div class=\"header-right\">\n<button class=\"play-btn\" id=\"toolbar-play-btn\">\n▶ PLAY\n</button>\n<button class=\"stop-btn\" id=\"toolbar-stop-btn\">\n■ STOP\n</button>\n</div>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"ue5-workspace\">\n<div class=\"left-panel\">\n<div class=\"tab-header-row\">\n<button class=\"panel-tab panel-tab-active\" id=\"tab-btn-place-actors\">\nPLACE ACTORS\n</button>\n<button class=\"panel-tab\" id=\"tab-btn-variables\">\nBLUEPRINT VARS\n</button>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"tab-content tab-content-active\" id=\"panel-place-actors\">\n<div class=\"panel-section-title\">\nBASIC ENTITIES\n</div>\n<div class=\"actor-list\">\n<div class=\"actor-item type-sky material-chrome\">\nSky Node (Chrome)\n</div>\n<div class=\"actor-item type-surface material-steel\">\nSurface Node (Steel)\n</div>\n<div class=\"actor-item type-dungeon material-wood\">\nDungeon Node (Wood)\n</div>\n</div>\n</div>\n<div class=\"tab-content\" id=\"panel-variables\">\n<div class=\"variable-manager\">\n<button class=\"action-btn\" id=\"add-variable-btn\">\n+ ADD VARIABLE\n</button>\n<div class=\"variables-list\" id=\"vars-list-container\">\n</div>\n</div>\n</div>\n</div>\n<div class=\"v-divider\">\n</div>\n<div class=\"center-area\">\n<div class=\"tab-header-row\">\n<button class=\"viewport-tab viewport-tab-active\" id=\"tab-btn-3d-viewport\">\n3D VIEWPORT\n</button>\n<button class=\"viewport-tab\" id=\"tab-btn-blueprint-graph\">\n2D TOPOLOGICAL MAP\n</button>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"viewport-container viewport-container-active\" id=\"viewport-3d-pane\">\n<canvas class=\"viewport-3d\" id=\"viewport3d\">\n</canvas>\n<div class=\"viewport-overlay\">\n<div class=\"overlay-label\">\nLIT / PERSPECTIVE\n</div>\n<button class=\"overlay-btn\" id=\"btn-reset-cam\">\nRESET CAMERA\n</button>\n</div>\n</div>\n<div class=\"viewport-container\" id=\"viewport-blueprint-pane\">\n<div class=\"blueprint-canvas\" id=\"editor-canvas\">\n<svg class=\"connections-svg\" id=\"editor-connections-layer\">\n</svg>\n<div class=\"node-layer\" id=\"editor-nodes-layer\">\n</div>\n<div class=\"context-menu\" id=\"canvas-context-menu\">\n<input class=\"menu-search\" id=\"menu-search-input\" placeholder=\"Search actions...\">\n</input>\n<div class=\"menu-items\" id=\"menu-items-list\">\n</div>\n</div>\n</div>\n</div>\n</div>\n<div class=\"v-divider\">\n</div>\n<div class=\"right-panel\">\n<div class=\"panel-section-title\">\nOUTLINER (WORLD PARTITION)\n</div>\n<div class=\"outliner-container\" id=\"world-outliner\">\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"panel-section-title\">\nDETAILS\n</div>\n<div class=\"details-container\" id=\"selected-actor-details\">\n<div class=\"empty-details-text\">\nSelect an Actor to view details\n</div>\n</div>\n</div>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"bottom-panel\">\n<div class=\"tab-header-row\">\n<button class=\"bottom-tab bottom-tab-active\" id=\"tab-btn-content-drawer\">\nCONTENT DRAWER\n</button>\n<button class=\"bottom-tab\" id=\"tab-btn-output-log\">\nOUTPUT LOG\n</button>\n<button class=\"bottom-tab\" id=\"tab-btn-oscilloscope\">\nRESONANCE OSCILLOSCOPE\n</button>\n<button class=\"bottom-tab\" id=\"tab-btn-chrono-hnsw\">\nCHRONO-HNSW TIMELINE\n</button>\n</div>\n<div class=\"h-divider\">\n</div>\n<div class=\"bottom-tab-content bottom-tab-content-active\" id=\"bottom-content-drawer\">\n<div class=\"content-drawer-layout\">\n<div class=\"folder-tree\">\n<div class=\"folder-item folder-item-active\">\n📂 Content\n</div>\n<div class=";
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 5] = "css";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 5] = "'.ue5-container {\n  display: flex;\n  flex-direction: column;\n  width: 100%;\n  height: 100%;\n  background-color: #0c0c0e;\n  color: #e2e8f0;\n  font-family: sans-serif;\n}\n.ue5-header {\n  display: flex;\n  align-items: center;\n  justify-content: space-between;\n  height: 48px;\n  background-color: #151518;\n  padding-left: 12px;\n  padding-right: 12px;\n  z-index: 100;\n}\n.header-left {\n  display: flex;\n  align-items: center;\n  gap: 16px;\n}\n.project-title {\n  font-weight: 800;\n  font-size: 0.85rem;\n  color: #e25c00;\n  letter-spacing: 1px;\n}\n.menu-item-text {\n  font-size: 0.78rem;\n  color: #a1a1aa;\n  cursor: pointer;\n}\n.header-center {\n  display: flex;\n  gap: 4px;\n}\n.mode-btn {\n  background-color: #27272a;\n  border: 1px;\n  border-style: solid;\n  border-color: #3f3f46;\n  color: #e4e4e7;\n  padding: 4px 12px;\n  border-radius: 4px;\n  font-size: 0.78rem;\n  cursor: pointer;\n}\n.mode-btn-active {\n  background-color: #e25c00;\n  border: 1px;\n  border-style: solid;\n  border-color: #ff7300;\n  color: #ffffff;\n}\n.header-right {\n  display: flex;\n  gap: 8px;\n}\n.play-btn {\n  background-color: #166534;\n  border: 1px;\n  border-style: solid;\n  border-color: #15803d;\n  color: #ffffff;\n  padding: 6px 12px;\n  border-radius: 4px;\n  font-size: 0.78rem;\n  font-weight: 700;\n  cursor: pointer;\n}\n.stop-btn {\n  background-color: #991b1b;\n  border: 1px;\n  border-style: solid;\n  border-color: #b91c1c;\n  color: #ffffff;\n  padding: 6px 12px;\n  border-radius: 4px;\n  font-size: 0.78rem;\n  font-weight: 700;\n  cursor: pointer;\n}\n.h-divider {\n  height: 1px;\n  background-color: #27272a;\n  width: 100%;\n}\n.v-divider {\n  width: 1px;\n  background-color: #27272a;\n  height: 100%;\n}\n.ue5-workspace {\n  display: flex;\n  flex: 1;\n  height: 480px;\n  background-color: #09090b;\n}\n.left-panel {\n  display: flex;\n  flex-direction: column;\n  width: 260px;\n  background-color: #121214;\n}\n.tab-header-row {\n  display: flex;\n  background-color: #18181b;\n}\n.panel-tab {\n  flex: 1;\n  background: transparent;\n  border: none;\n  color: #a1a1aa;\n  padding: 8px;\n  font-size: 0.75rem;\n  font-weight: 600;\n  cursor: pointer;\n  text-align: center;\n}\n.panel-tab-active {\n  background-color: #121214;\n  color: #ffffff;\n}\n.tab-content {\n  display: none;\n  flex-direction: column;\n  padding: 12px;\n  gap: 12px;\n  overflow: auto;\n}\n.tab-content-active {\n  display: flex;\n}\n.panel-section-title {\n  color: #a1a1aa;\n  font-size: 0.7rem;\n  font-weight: 700;\n  letter-spacing: 1px;\n  margin-bottom: 8px;\n  padding-bottom: 4px;\n}\n.actor-list {\n  display: flex;\n  flex-direction: column;\n  gap: 6px;\n}\n.actor-item {\n  background-color: #1e1e24;\n  border: 1px;\n  border-style: solid;\n  border-color: #2d2d34;\n  border-radius: 4px;\n  padding: 8px 12px;\n  font-size: 0.78rem;\n  color: #e4e4e7;\n  cursor: pointer;\n}\n.variable-manager {\n  display: flex;\n  flex-direction: column;\n  gap: 12px;\n}\n.action-btn {\n  background-color: #27272a;\n  border: 1px;\n  border-style: solid;\n  border-color: #3f3f46;\n  color: #ffffff;\n  padding: 6px 12px;\n  border-radius: 4px;\n  font-size: 0.75rem;\n  cursor: pointer;\n  font-weight: 600;\n  text-align: center;\n}\n.variables-list {\n  display: flex;\n  flex-direction: column;\n  gap: 6px;\n}\n.var-item {\n  display: flex;\n  align-items: center;\n  gap: 6px;\n  background-color: #18181b;\n  padding: 4px 6px;\n  border-radius: 4px;\n}\n.var-name-input {\n  background: transparent;\n  border: none;\n  color: #ffffff;\n  font-size: 0.75rem;\n  width: 90px;\n}\n.var-type-select {\n  background-color: #0c0c0e;\n  border: 1px;\n  border-style: solid;\n  border-color: #27272a;\n  color: #a1a1aa;\n  font-size: 0.7rem;\n  border-radius: 3px;\n  padding: 2px;\n}\n.var-indicator {\n  display: inline-block;\n  width: 8px;\n  height: 8px;\n  border-radius: 4px;\n}\n.center-area {\n  display: flex;\n  flex-direction: column;\n  flex: 1;\n  background-color: #0c0c0e;\n}\n.viewport-tab {\n  background: transparent;\n  border: none;\n  color: #a1a1aa;\n  padding: 10px 16px;\n  font-size: 0.78rem;\n  font-weight: 600;\n  cursor: pointer;\n}\n.viewport-tab-active {\n  background-color: #0c0c0e;\n  color: #ffffff;\n}\n.viewport-container {\n  display: none;\n  flex: 1;\n  position: relative;\n  overf";
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 6] = "html_source_map";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 6] = 0;
    CCP_NATIVE_WEB_ARTIFACTS_nk[_dtop + 7] = "css_source_map";
    CCP_NATIVE_WEB_ARTIFACTS_back[_dtop + 7] = 0;
    CCP_NATIVE_WEB_ARTIFACTS_ln[0] = 8;
    _dtop = _dtop + 8;
    CCP_NATIVE_WEB_ARTIFACTS_n = 1; }
    CCP_HYPERSURFACE_ARTIFACTS = CCP_NATIVE_WEB_ARTIFACTS;
    CCP_WEB_RUNTIME_ARTIFACTS = CCP_NATIVE_WEB_ARTIFACTS;
    CCP_WEB_ARTIFACTS = CCP_NATIVE_WEB_ARTIFACTS;
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
