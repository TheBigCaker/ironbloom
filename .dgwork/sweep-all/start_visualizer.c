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

int HTTPServer(void) { return 0; }
int BaseHTTPRequestHandler(void) { return 0; }
int launch_ace_browser(void) { return 0; }
int TriHNSWGraph(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int ResonanceField(void) { return 0; }
int AcousticCompiler(void) { return 0; }
int NativeViewport(void) { return 0; }
int HolographicRenderer(void) { return 0; }
int png_bytes(void) { return 0; }
int read_ppm(void) { return 0; }
int ccp_render_ace_component(void) { return 0; }
int CCP_NATIVE_WEB_ARTIFACTS(void) { return 0; }
int urlparse(void) { return 0; }
int parse_qs(void) { return 0; }
int BlueprintGraph(void) { return 0; }
char* HNSW_GE_ROOT;
int world_graph;
int resonance_field;
int compiler;
int name;
int s;
int mod;
int layout;
int x;
int y;
int z;
int layer;
int mat;
int _initialize_simulation_node;
int rng;
int _initialize_simulation_t_vals;
int _initialize_simulation_g_vals;
int _ex0;
int node;
int local_edges;
int meta_edges;
char* STUDIO_PAGE;
char* studio;
char* scene;
int tmp;
char* ppm;
int proc;
int w;
int h;
int rgb;
int f;
int markup;
int style;
char* html_page;
int parsed;
int params;
int start;
int target;
int current;
int steps;
int _VisualizerHTTPHandler_do_GE_node;
int neighbors;
int best_neighbor;
int n_id;
int content_length;
char* post_data;
int node_id;
int _VisualizerHTTPHandler_do_PO_node;
int fd;
int _StringIO_writelines_i;
int size;
char* _StringIO_read_r;
int _StringIO_read_n;
char* _StringIO_readline_r;
char* _StringIO_readline_c;
int _File_writelines_i;
char* _File_read_r;
int _File_read_n;
char* _File_readline_r;
char* _File_readline_c;
int captured_stdout;
int old_stdout;
char* output_log;
int peak_hit;
int matched_mat;
char* line;
int n;
int current_res;
int _VisualizerHTTPHandler_do_PO_t_vals;
int _VisualizerHTTPHandler_do_PO_g_vals;
int neighbor;
int neigh_node;
int mat_id;
int graph_id;
int nodes_data;
int links_data;
int bg;
int n_info;
int compiled_code;
char* out_file;
char* ccp_dir;
char* blueprint_py;
char* blueprint_pyx;
char* cmd;
int compile_success;
char* compile_err;
int port;
int httpd;
int _count;
int _tid;
int server_thread;
int browser_thread;
int _ex1;

int iterable_n;
int* iterable;

double _serialize_graph_meta;
double phase;
double png;
double target_meta;
double _VisualizerHTTPHandler_do_GE_meta;
double dist;
double best_dist;

char* ents_buf[DRYGON_SLOT_CAP]; static char* * ents = ents_buf;
static int ents_cap = DRYGON_SLOT_CAP;
int ents_n;
char* path_buf[DRYGON_SLOT_CAP]; static char* * path = path_buf;
static int path_cap = DRYGON_SLOT_CAP;
int path_n;
char* log_buf[DRYGON_SLOT_CAP]; static char* * log = log_buf;
static int log_cap = DRYGON_SLOT_CAP;
int log_n;
char* _StringIO_readlines_out_buf[DRYGON_SLOT_CAP]; static char* * _StringIO_readlines_out = _StringIO_readlines_out_buf;
static int _StringIO_readlines_out_cap = DRYGON_SLOT_CAP;
int _StringIO_readlines_out_n;
char* _File_readlines_out_buf[DRYGON_SLOT_CAP]; static char* * _File_readlines_out = _File_readlines_out_buf;
static int _File_readlines_out_cap = DRYGON_SLOT_CAP;
int _File_readlines_out_n;
char* server_address_buf[DRYGON_SLOT_CAP]; static char* * server_address = server_address_buf;
static int server_address_cap = DRYGON_SLOT_CAP;
int server_address_n;
char server_address_t[DRYGON_SLOT_CAP];
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* material_specs_nk[DRYGON_SLOT_CAP];
double material_specs_back[DRYGON_SLOT_CAP];
int material_specs_off[DRYGON_SLOT_CAP];
int material_specs_ln[DRYGON_SLOT_CAP];
int material_specs_buf[DRYGON_SLOT_CAP]; static int * material_specs = material_specs_buf;
static int material_specs_cap = DRYGON_SLOT_CAP;
int material_specs_n;
char* _nk[DRYGON_SLOT_CAP];
double _back[DRYGON_SLOT_CAP];
double peak_buf[DRYGON_SLOT_CAP]; static double * peak = peak_buf;
static int peak_cap = DRYGON_SLOT_CAP;
int peak_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
double default_tension_buf[DRYGON_SLOT_CAP]; static double * default_tension = default_tension_buf;
static int default_tension_cap = DRYGON_SLOT_CAP;
int default_tension_n;
double _dysq1_buf[DRYGON_SLOT_CAP]; static double * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
double default_gauge_buf[DRYGON_SLOT_CAP]; static double * default_gauge = default_gauge_buf;
static int default_gauge_cap = DRYGON_SLOT_CAP;
int default_gauge_n;
double _dysq2_buf[DRYGON_SLOT_CAP]; static double * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
double _initialize_simulation_res_vals_buf[DRYGON_SLOT_CAP]; static double * _initialize_simulation_res_vals = _initialize_simulation_res_vals_buf;
static int _initialize_simulation_res_vals_cap = DRYGON_SLOT_CAP;
int _initialize_simulation_res_vals_n;
double _dysq3_buf[DRYGON_SLOT_CAP]; static double * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;
char* _dylit2_buf[DRYGON_SLOT_CAP]; static char* * _dylit2 = _dylit2_buf;
static int _dylit2_cap = DRYGON_SLOT_CAP;
int _dylit2_n;
char _dylit2_t[DRYGON_SLOT_CAP];
double _VisualizerHTTPHandler_do_PO_res_vals_buf[DRYGON_SLOT_CAP]; static double * _VisualizerHTTPHandler_do_PO_res_vals = _VisualizerHTTPHandler_do_PO_res_vals_buf;
static int _VisualizerHTTPHandler_do_PO_res_vals_cap = DRYGON_SLOT_CAP;
int _VisualizerHTTPHandler_do_PO_res_vals_n;
double _dysq4_buf[DRYGON_SLOT_CAP]; static double * _dysq4 = _dysq4_buf;
static int _dysq4_cap = DRYGON_SLOT_CAP;
int _dysq4_n;
double _dysq5_buf[DRYGON_SLOT_CAP]; static double * _dysq5 = _dysq5_buf;
static int _dysq5_cap = DRYGON_SLOT_CAP;
int _dysq5_n;
double _dysq6_buf[DRYGON_SLOT_CAP]; static double * _dysq6 = _dysq6_buf;
static int _dysq6_cap = DRYGON_SLOT_CAP;
int _dysq6_n;
double _dysq7_buf[DRYGON_SLOT_CAP]; static double * _dysq7 = _dysq7_buf;
static int _dysq7_cap = DRYGON_SLOT_CAP;
int _dysq7_n;

int node_metadata_k[DRYGON_SLOT_CAP];
double node_metadata_v[DRYGON_SLOT_CAP];
int node_metadata_n;
int node_metadata_kk[DRYGON_SLOT_CAP];
char* material_specs_k[DRYGON_SLOT_CAP];
char* material_specs_v[DRYGON_SLOT_CAP];
int material_specs_n;
int material_specs_kk[DRYGON_SLOT_CAP];
char* nodes_layout_k[DRYGON_SLOT_CAP];
char* nodes_layout_v[DRYGON_SLOT_CAP];
int nodes_layout_n;
int nodes_layout_kk[DRYGON_SLOT_CAP];
char* material_tension_k[DRYGON_SLOT_CAP];
char* material_tension_v[DRYGON_SLOT_CAP];
int material_tension_n;
int material_tension_kk[DRYGON_SLOT_CAP];
char* material_gauge_k[DRYGON_SLOT_CAP];
char* material_gauge_v[DRYGON_SLOT_CAP];
int material_gauge_n;
int material_gauge_kk[DRYGON_SLOT_CAP];
char* serialized_k[DRYGON_SLOT_CAP];
char* serialized_v[DRYGON_SLOT_CAP];
int serialized_n;
int serialized_kk[DRYGON_SLOT_CAP];
char* response_data_k[DRYGON_SLOT_CAP];
int response_data_v[DRYGON_SLOT_CAP];
int response_data_n;
int response_data_kk[DRYGON_SLOT_CAP];
char* props_k[DRYGON_SLOT_CAP];
char* props_v[DRYGON_SLOT_CAP];
int props_n;
int props_kk[DRYGON_SLOT_CAP];
char* _serialize_graph_meta_k[DRYGON_SLOT_CAP];
int _serialize_graph_meta_v[DRYGON_SLOT_CAP];
int _serialize_graph_meta_n;
int _serialize_graph_meta_kk[DRYGON_SLOT_CAP];
char* CCP_NATIVE_WEB_ARTIFACTS_k[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_v[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_n;
int CCP_NATIVE_WEB_ARTIFACTS_kk[DRYGON_SLOT_CAP];
char* _VisualizerHTTPHandler_do_GE_meta_k[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_GE_meta_v[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_GE_meta_n;
int _VisualizerHTTPHandler_do_GE_meta_kk[DRYGON_SLOT_CAP];
char* target_meta_k[DRYGON_SLOT_CAP];
int target_meta_v[DRYGON_SLOT_CAP];
int target_meta_n;
int target_meta_kk[DRYGON_SLOT_CAP];
char* req_json_k[DRYGON_SLOT_CAP];
int req_json_v[DRYGON_SLOT_CAP];
int req_json_n;
int req_json_kk[DRYGON_SLOT_CAP];
char* link_k[DRYGON_SLOT_CAP];
int link_v[DRYGON_SLOT_CAP];
int link_n;
int link_kk[DRYGON_SLOT_CAP];
char* data_k[DRYGON_SLOT_CAP];
char* data_v[DRYGON_SLOT_CAP];
int data_n;
int data_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int peak_k[DRYGON_SLOT_CAP];
double peak_v[DRYGON_SLOT_CAP];
int peak_n;
int peak_kk[DRYGON_SLOT_CAP];
int _initialize_simulation_res_vals_k[DRYGON_SLOT_CAP];
double _initialize_simulation_res_vals_v[DRYGON_SLOT_CAP];
int _initialize_simulation_res_vals_n;
int _initialize_simulation_res_vals_kk[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_PO_res_vals_k[DRYGON_SLOT_CAP];
double _VisualizerHTTPHandler_do_PO_res_vals_v[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_PO_res_vals_n;
int _VisualizerHTTPHandler_do_PO_res_vals_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
char* _dylit1[3];
char* _dylit3[1];
char* _dylit4[1];
int _dylit5[1];
char* _dylit6[3];

static int NamedTemporaryFile_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct NamedTemporaryFile {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* name;
    int _f;
    int delete;
} NamedTemporaryFile;
static NamedTemporaryFile _gcs1;
static NamedTemporaryFile _gct1;
static NamedTemporaryFile* _gt11(NamedTemporaryFile v) { _gcs1 = v; return &_gcs1; }
static NamedTemporaryFile* _gt21(NamedTemporaryFile v) { _gct1 = v; return &_gct1; }
static void NamedTemporaryFile___init__(NamedTemporaryFile* self, char* mode, char** suffix, int suffix_n, char* prefix, int delete) {
    self->name = drygon_fs_mktemp(prefix, suffix);
    self->_f = dg_open(self->name, mode);
    self->delete = delete;
}
static int NamedTemporaryFile_write(NamedTemporaryFile* self, int s) {
    return self->_f.write(s);
}
static char* NamedTemporaryFile_read(NamedTemporaryFile* self) {
    return self->_f.read();
}
static int NamedTemporaryFile_close(NamedTemporaryFile* self) {
    self->_f.close();
    if (self->delete) {
        drygon_fs_unlink(self->name);
    }
    return 0;
}
static int NamedTemporaryFile___enter__(NamedTemporaryFile* self) {
    return self;
}
static int NamedTemporaryFile___exit__(NamedTemporaryFile* self, char* a, char* b, char* c) {
    NamedTemporaryFile_close(self);
    return 0;
}
static int Thread_clsid = 101;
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
    char* args[64];
    int args_n;
    int _has;
} Thread;
static Thread _gcs2;
static Thread _gct2;
static Thread* _gt12(Thread v) { _gcs2 = v; return &_gcs2; }
static Thread* _gt22(Thread v) { _gct2 = v; return &_gct2; }
static void Thread___init__(Thread* self, int target, char** args, int args_n, char* name, int daemon) {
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
        n = self->args_n;
        if ((n == 0)) {
            _targets[drygon_lidx((self->_tid - 1), _targets_n)]();
        }
        else {
            if ((n == 1)) {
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
static int Lock_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Lock {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _locked;
} Lock;
static Lock _gcs3;
static Lock _gct3;
static Lock* _gt13(Lock v) { _gcs3 = v; return &_gcs3; }
static Lock* _gt23(Lock v) { _gct3 = v; return &_gct3; }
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
static int RLock_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct RLock {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _locked;
    int _count;
} RLock;
static RLock _gcs4;
static RLock _gct4;
static RLock* _gt14(RLock v) { _gcs4 = v; return &_gcs4; }
static RLock* _gt24(RLock v) { _gct4 = v; return &_gct4; }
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
static int Event_clsid = 104;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Event {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _flag;
} Event;
static Event _gcs5;
static Event _gct5;
static Event* _gt15(Event v) { _gcs5 = v; return &_gcs5; }
static Event* _gt25(Event v) { _gct5 = v; return &_gct5; }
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
static int Condition_clsid = 105;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Condition {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _flag;
} Condition;
static Condition _gcs6;
static Condition _gct6;
static Condition* _gt16(Condition v) { _gcs6 = v; return &_gcs6; }
static Condition* _gt26(Condition v) { _gct6 = v; return &_gct6; }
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
static int Semaphore_clsid = 106;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Semaphore {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _value;
} Semaphore;
static Semaphore _gcs7;
static Semaphore _gct7;
static Semaphore* _gt17(Semaphore v) { _gcs7 = v; return &_gcs7; }
static Semaphore* _gt27(Semaphore v) { _gct7 = v; return &_gct7; }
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
static int local_clsid = 107;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct local {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int value;
} local;
static local _gcs8;
static local _gct8;
static local* _gt18(local v) { _gcs8 = v; return &_gcs8; }
static local* _gt28(local v) { _gct8 = v; return &_gct8; }
static void local___init__(local* self) {
    self->value = 0;
}
static int current_thread_clsid = 108;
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
static current_thread _gcs9;
static current_thread _gct9;
static current_thread* _gt19(current_thread v) { _gcs9 = v; return &_gcs9; }
static current_thread* _gt29(current_thread v) { _gct9 = v; return &_gct9; }
static void current_thread___init__(current_thread* self) {
    self->_tid = 0;
    self->name = "MainThread";
    self->daemon = 0;
    self->ident = 1;
    self->_alive = 0;
    self->_has = 0;
        self->args_n = 0;
}
static int main_thread_clsid = 109;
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
static main_thread _gcs10;
static main_thread _gct10;
static main_thread* _gt110(main_thread v) { _gcs10 = v; return &_gcs10; }
static main_thread* _gt210(main_thread v) { _gct10 = v; return &_gct10; }
static void main_thread___init__(main_thread* self) {
    self->_tid = 0;
    self->name = "MainThread";
    self->daemon = 0;
    self->ident = 1;
    self->_alive = 0;
    self->_has = 0;
        self->args_n = 0;
}
double initialize_simulation(void) {
    printf("[SERVER] Initializing Tri-HNSW graph and physics field...\n");
    world_graph = TriHNSWGraph("hnswge_visual_world");
    compiler = AcousticCompiler();
    { int _dtop = 0;
    material_specs_k[0] = "steel";
    material_specs_off[0] = _dtop;
    material_specs_nk[_dtop + 0] = "tension";
    material_specs_back[_dtop + 0] = 1.0;
    material_specs_nk[_dtop + 1] = "gauge";
    material_specs_back[_dtop + 1] = 1.0;
    material_specs_nk[_dtop + 2] = "string_0_modifier";
    material_specs_back[_dtop + 2] = 0.1;
    material_specs_nk[_dtop + 3] = "string_1_modifier";
    material_specs_back[_dtop + 3] = 0.2;
    material_specs_ln[0] = 4;
    _dtop = _dtop + 4;
    material_specs_k[1] = "wood";
    material_specs_off[1] = _dtop;
    material_specs_nk[_dtop + 0] = "tension";
    material_specs_back[_dtop + 0] = 0.6;
    material_specs_nk[_dtop + 1] = "gauge";
    material_specs_back[_dtop + 1] = 0.8;
    material_specs_nk[_dtop + 2] = "string_6_modifier";
    material_specs_back[_dtop + 2] = 0.3;
    material_specs_nk[_dtop + 3] = "string_7_modifier";
    material_specs_back[_dtop + 3] = 0.4;
    material_specs_ln[1] = 4;
    _dtop = _dtop + 4;
    material_specs_k[2] = "chrome";
    material_specs_off[2] = _dtop;
    material_specs_nk[_dtop + 0] = "tension";
    material_specs_back[_dtop + 0] = 1.4;
    material_specs_nk[_dtop + 1] = "gauge";
    material_specs_back[_dtop + 1] = 1.2;
    material_specs_nk[_dtop + 2] = "string_8_modifier";
    material_specs_back[_dtop + 2] = 0.5;
    material_specs_nk[_dtop + 3] = "string_9_modifier";
    material_specs_back[_dtop + 3] = 0.6;
    material_specs_ln[2] = 4;
    _dtop = _dtop + 4;
    material_specs_n = 3; }
    peak_n = drygon_lrep(peak, ((int[]){0.0}), 1, 12);
    {
        char* name;
        char* props;
                int _dyi1 = 0;
        while (_dyi1 < material_specs_n) {
            name = material_specs_k[_dyi1];
            int _ddo1 = material_specs_off[_dyi1];
            props_n = material_specs_ln[_dyi1];
            int _ddj1 = 0;
            while (_ddj1 < props_n) { props_k[_ddj1] = material_specs_nk[_ddo1 + _ddj1]; props_v[_ddj1] = material_specs_back[_ddo1 + _ddj1]; _ddj1 = _ddj1 + 1; }
            _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
                        for (s = (0 - 1); ((s + 1) < 12); s = s) {
                s = s + 1;
                mod = (drygon_dhas_s(props_k, props_n, str_concat(str_concat("string_", itoa10(s)), "_modifier")) ? drygon_dget_ss(props_k, props_v, props_n, str_concat(str_concat("string_", itoa10(s)), "_modifier")) : 0.0);
                peak[(s) < 0 ? peak_n + (s) : (s)] = (1.0 + mod);
            }
            compiler.generate_material_matrix(name, props);
            _dyi1 = _dyi1 + 1;
        }
    }
    nodes_layout_k[0] = "sky_0";
    nodes_layout_v[0] = drygon_ilrepr(((char*[]){(- 10.0), 10.0, 12.0, "sky", "chrome"}), 5);
    nodes_layout_kk[0] = 0;
    nodes_layout_k[1] = "sky_1";
    nodes_layout_v[1] = drygon_ilrepr(((char*[]){10.0, 10.0, 12.0, "sky", "chrome"}), 5);
    nodes_layout_kk[1] = 0;
    nodes_layout_k[2] = "sky_2";
    nodes_layout_v[2] = drygon_ilrepr(((char*[]){0.0, (- 12.0), 12.0, "sky", "chrome"}), 5);
    nodes_layout_kk[2] = 0;
    nodes_layout_k[3] = "surf_0";
    nodes_layout_v[3] = drygon_ilrepr(((char*[]){(- 12.0), 12.0, 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[3] = 0;
    nodes_layout_k[4] = "surf_1";
    nodes_layout_v[4] = drygon_ilrepr(((char*[]){12.0, 12.0, 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[4] = 0;
    nodes_layout_k[5] = "surf_2";
    nodes_layout_v[5] = drygon_ilrepr(((char*[]){12.0, (- 12.0), 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[5] = 0;
    nodes_layout_k[6] = "surf_3";
    nodes_layout_v[6] = drygon_ilrepr(((char*[]){(- 12.0), (- 12.0), 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[6] = 0;
    nodes_layout_k[7] = "dung_0";
    nodes_layout_v[7] = drygon_ilrepr(((char*[]){(- 8.0), 8.0, (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[7] = 0;
    nodes_layout_k[8] = "dung_1";
    nodes_layout_v[8] = drygon_ilrepr(((char*[]){0.0, 8.0, (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[8] = 0;
    nodes_layout_k[9] = "dung_2";
    nodes_layout_v[9] = drygon_ilrepr(((char*[]){8.0, 8.0, (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[9] = 0;
    nodes_layout_k[10] = "dung_3";
    nodes_layout_v[10] = drygon_ilrepr(((char*[]){8.0, (- 8.0), (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[10] = 0;
    nodes_layout_k[11] = "dung_4";
    nodes_layout_v[11] = drygon_ilrepr(((char*[]){(- 8.0), (- 8.0), (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[11] = 0;
    nodes_layout_k[12] = "dung_5";
    nodes_layout_v[12] = drygon_ilrepr(((char*[]){0.0, (- 8.0), (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[12] = 0;
    nodes_layout_n = 13;
    default_tension_n = drygon_lrep(default_tension, ((int[]){1.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){1.0}), 1, 12);
        default_gauge_n = drygon_lrep(default_gauge, ((int[]){0.8}), 1, 12);
    _dysq2_n = drygon_lrep(_dysq2, ((int[]){0.8}), 1, 12);
        material_tension_k[0] = "chrome";
    material_tension_v[0] = drygon_ilrepr(((int[]){1.2, 1.2, 1.0, 1.0, 1.0, 1.0, 1.5, 1.0, 1.0, 1.0, 1.0, 1.0}), 12);
    material_tension_kk[0] = 0;
    material_tension_k[1] = "wood";
    material_tension_v[1] = drygon_ilrepr(((int[]){0.6, 0.6, 0.8, 1.0, 1.0, 1.0, 1.0, 1.4, 1.2, 1.0, 1.0, 1.0}), 12);
    material_tension_kk[1] = 0;
    material_tension_n = 2;
    material_gauge_k[0] = "chrome";
    material_gauge_v[0] = drygon_ilrepr(((int[]){0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 1.5, 0.8, 0.8, 0.8, 0.8, 0.8}), 12);
    material_gauge_kk[0] = 0;
    material_gauge_k[1] = "wood";
    material_gauge_v[1] = drygon_ilrepr(((int[]){0.8, 0.8, 1.5, 1.0, 1.0, 1.0, 1.0, 0.8, 1.2, 1.0, 1.0, 1.0}), 12);
    material_gauge_kk[1] = 0;
    material_gauge_n = 2;
    _initialize_simulation_res_vals_n = drygon_lrep(_initialize_simulation_res_vals, ((int[]){0.1}), 1, 12);
    {
        char* name;
        char* layout;
                int _dyi2 = 0;
        while (_dyi2 < nodes_layout_n) {
            name = nodes_layout_k[_dyi2];
            layout = nodes_layout_v[_dyi2];
            long long* _tup2 = (long long*)(layout);
            x = _tup2[0];
            y = _tup2[1];
            z = _tup2[2];
            layer = _tup2[3];
            mat = _tup2[4];
            _initialize_simulation_node = world_graph.add_node(name);
            _initialize_simulation_node.material_id = mat;
            rng = cygemm.snumblits.random.default_rng();
            _dysq3_n = drygon_lrep(_dysq3, ((int[]){0.1}), 1, 12);
                        _initialize_simulation_res_vals[drygon_lidx(0, _initialize_simulation_res_vals_n)] = (double)(rng.uniform(0.1, 0.5));
            _initialize_simulation_res_vals[drygon_lidx(6, _initialize_simulation_res_vals_n)] = (double)(rng.uniform(0.1, 0.9));
            _initialize_simulation_node.update_resonance(ResonanceVector12(_initialize_simulation_res_vals));
            _initialize_simulation_t_vals = (drygon_dhas_s(material_tension_k, material_tension_n, mat) ? drygon_dget_ss(material_tension_k, material_tension_v, material_tension_n, mat) : default_tension).copy();
            _initialize_simulation_g_vals = (drygon_dhas_s(material_gauge_k, material_gauge_n, mat) ? drygon_dget_ss(material_gauge_k, material_gauge_v, material_gauge_n, mat) : default_gauge).copy();
            if ((layer == "sky")) {
                if (1 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 1, (int)sizeof(*ents)); }
                ents[0] = "StaticMesh:CloudPlatform";
                if (2 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 2, (int)sizeof(*ents)); }
                ents[1] = "SkyHighwayAnchor";
                ents_n = 2;
            }
            else {
                if ((layer == "surface")) {
                    if (1 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 1, (int)sizeof(*ents)); }
                    ents[0] = ((drygon_streq(name, "surf_0")) ? ("PlayerStart") : ("LightSource:Lantern"));
                    if (2 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 2, (int)sizeof(*ents)); }
                    ents[1] = "StaticMesh:StoneWall";
                    ents_n = 2;
                }
                else {
                    if (1 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 1, (int)sizeof(*ents)); }
                    ents[0] = "StaticMesh:DungeonFloor";
                    if (2 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 2, (int)sizeof(*ents)); }
                    ents[1] = ((drygon_streq(name, "dung_2")) ? ("MonsterSpawner:Wraith") : ("Chest:Common"));
                    ents_n = 2;
                }
            }
            node_metadata_n = drygon_dset_di(node_metadata_k, node_metadata_v, node_metadata_n, name, 0);
            _dyi2 = _dyi2 + 1;
        }
    }
    world_graph.link("sky_0", "sky_1", "meta");
    world_graph.link("sky_1", "sky_2", "meta");
    world_graph.link("sky_2", "sky_0", "meta");
    world_graph.link("surf_0", "surf_1", "local");
    world_graph.link("surf_1", "surf_2", "local");
    world_graph.link("surf_2", "surf_3", "local");
    world_graph.link("surf_3", "surf_0", "local");
    world_graph.link("dung_0", "dung_1", "local");
    world_graph.link("dung_1", "dung_2", "local");
    world_graph.link("dung_2", "dung_3", "local");
    world_graph.link("dung_3", "dung_5", "local");
    world_graph.link("dung_5", "dung_4", "local");
    world_graph.link("dung_4", "dung_0", "local");
    world_graph.link("surf_0", "sky_0", "meta");
    world_graph.link("surf_1", "sky_1", "meta");
    world_graph.link("surf_3", "sky_2", "meta");
    world_graph.link("dung_0", "surf_0", "meta");
    world_graph.link("dung_2", "surf_1", "meta");
    world_graph.link("dung_3", "surf_2", "meta");
    world_graph.link("dung_4", "surf_3", "meta");
    resonance_field = ResonanceField("visual_physics_shard");
    _ex0 = world_graph.nodes.values();
    resonance_field.sync_nodes(_ex0);
}
int serialize_graph(void) {
    serialized_k[0] = "nodes";
    serialized_v[0] = itoa10(0);
    serialized_kk[0] = 0;
    serialized_k[1] = "chrono_events";
    serialized_v[1] = drygon_ilrepr(((int[]){0}), 0);
    serialized_kk[1] = 0;
    serialized_n = 2;
    {
        int name;
        int node;
                int _dyi3 = 0;
        while (_dyi3 < 0) {
            _serialize_graph_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, name);
            local_edges = sorted(node.local_edges);
            meta_edges = sorted(node.meta_edges);
            drygon_2dset((int*)(drygon_dgeta_ss(serialized_k, serialized_v, serialized_n, "nodes")), name, 0);
            _dyi3 = _dyi3 + 1;
        }
    }
    drygon_rdn = serialized_n;
    int _drlc = 0;
    while (_drlc < serialized_n) { drygon_rdk[_drlc] = serialized_k[_drlc]; drygon_rdvsk[_drlc] = serialized_v[_drlc]; drygon_rdvs[_drlc] = serialized_v[_drlc]; _drlc = _drlc + 1; }
    return 0;
}
char* render_native_studio_png(double width, double height) {
    "Render one frame with src/native/build/studio and return PNG bytes.";
    /* import */
            int gettempdir(void) {
        return drygon_fs_tempdir();
    }
        int mkdtemp(int prefix) {
        return drygon_fs_mkdtemp(prefix);
    }
        int mkstemp(int prefix, int suffix) {
        return drygon_fs_mktemp(prefix, suffix);
    }
        int mktemp(int suffix, int prefix) {
        return drygon_fs_mktemp(prefix, suffix);
    }
        /* import */
    /* import */
    studio = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "src"), "native"), "build"), "studio");
    if ((!drygon_fs_exists(studio))) {
        return NULL;
    }
    pyx_clear();
{
        sys_path.insert(0, HNSW_GE_ROOT);
        if (pyx_pendq()) goto _pyxL0;
        /* import */
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq()) {
pyx_clear();
{
                return NULL;
    }
}
    scene = drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "artifacts"), "native"), "demo.wws");
    pyx_clear();
{
        dg_os_makedirs(drygon_path_parent(scene));
        if (pyx_pendq()) goto _pyxL1;
        if ((!drygon_fs_exists(scene))) {
            _dylit1[0] = studio;
            _dylit1[1] = "scene";
            _dylit1[2] = scene;
            dsp_run(_dylit1, 3, 0, 2, 2, 20000000);
        }
        if (pyx_pendq()) goto _pyxL1;
        _dylit2[0] = studio;
        _dylit2_t[0] = 1;
        _dylit2[1] = "render";
        _dylit2_t[1] = 1;
        _dylit2[2] = scene;
        _dylit2_t[2] = 1;
        _dylit2[3] = itoa10(ppm);
        _dylit2_t[3] = 0;
        _dylit2[4] = itoa10(width);
        _dylit2_t[4] = 1;
        _dylit2[5] = itoa10(height);
        _dylit2_t[5] = 1;
        _dylit2[6] = itoa10(phase);
        _dylit2_t[6] = 0;
        {
            tmp = TemporaryDirectory();
{
                ppm = drygon_path_join(tmp, "frame.ppm");
                phase = drygon_pfmt("%.3f", 1, drygon_dbits((drygon_time_wall() % 6.0)), 0, 0, 0, 0, 0);
                proc = dsp_run(_dylit2, 7, 0, 2, 2, 30000000);
                if ((((dsp_rcv_(proc) != 0)) ? ((dsp_rcv_(proc) != 0)) : ((!drygon_fs_exists(ppm))))) {
                                        int _ryv = NULL;
                    if (pyx_pendq()) goto _pyxL1;
                                        return _ryv;
                }
                long long* _tup3 = (long long*)(read_ppm(ppm));
                w = _tup3[0];
                h = _tup3[1];
                rgb = _tup3[2];
                                int _ryv = png_bytes(w, h, rgb);
                if (pyx_pendq()) goto _pyxL1;
                                return _ryv;
            }
        }
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq()) {
pyx_clear();
{
                return NULL;
    }
}
}
static int VisualizerHTTPHandler_clsid = 110;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct VisualizerHTTPHandler {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* data;
    int pos;
    int closed;
    int path[64];
    int path_n;
    char* mode;
} VisualizerHTTPHandler;
static VisualizerHTTPHandler _gcs0;
static VisualizerHTTPHandler _gct0;
static VisualizerHTTPHandler* _gt10(VisualizerHTTPHandler v) { _gcs0 = v; return &_gcs0; }
static VisualizerHTTPHandler* _gt20(VisualizerHTTPHandler v) { _gct0 = v; return &_gct0; }
static void VisualizerHTTPHandler_log_message(VisualizerHTTPHandler* self, int format, long args) {
    return;
}
static void VisualizerHTTPHandler_do_GET(VisualizerHTTPHandler* self) {
    if (((self->path == "/") || (self->path == "/index.html") || (self->path == "/hnsw_visualizer.html"))) {
        VisualizerHTTPHandler_send_response(self, 200);
        VisualizerHTTPHandler_send_header(self, "Content-Type", "text/html");
        VisualizerHTTPHandler_end_headers(self);
                f = dg_open("hnsw_visualizer.html", "rb");
{
            self->wfile.write(dg_fdread(f));
        }
        dg_fdclose(f);
    }
    else {
        if ((self->path == "/editor")) {
            VisualizerHTTPHandler_send_response(self, 200);
            VisualizerHTTPHandler_send_header(self, "Content-Type", "text/html");
            VisualizerHTTPHandler_end_headers(self);
            /* import */
            markup = ccp_render_ace_component("VisualEditor");
            style = drygon_dgeta_is(CCP_NATIVE_WEB_ARTIFACTS_k, CCP_NATIVE_WEB_ARTIFACTS_v, CCP_NATIVE_WEB_ARTIFACTS_n, "VisualEditor")["style"];
            html_page = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("<!DOCTYPE html>\n<html>\n<head>\n    <title>HNSW-GE Visual Scriptograph Editor (HyperSurface)</title>\n    <style>\n        * ", itoa10(0)), "\n        body, html "), itoa10(0)), "\n        "), itoa10(style)), "\n    </style>\n</head>\n<body>\n    "), itoa10(markup)), "\n    <script>\n        console.log(\"HyperSurface Visual Editor Loaded successfully!\");\n    </script>\n</body>\n</html>");
            self->wfile.write(html_page);
        }
        else {
            if ((self->path == "/studio")) {
                VisualizerHTTPHandler_send_response(self, 200);
                VisualizerHTTPHandler_send_header(self, "Content-Type", "text/html");
                VisualizerHTTPHandler_end_headers(self);
                self->wfile.write(STUDIO_PAGE.encode("utf-8"));
            }
            else {
                if ((self->path == "/studio.png")) {
                    png = render_native_studio_png(1280, 720);
                    if ((png == 0)) {
                        VisualizerHTTPHandler_send_response(self, 503);
                        VisualizerHTTPHandler_send_header(self, "Content-Type", "text/plain");
                        VisualizerHTTPHandler_end_headers(self);
                        self->wfile.write("native studio not built: make -f src/native/Makefile");
                    }
                    else {
                        VisualizerHTTPHandler_send_response(self, 200);
                        VisualizerHTTPHandler_send_header(self, "Content-Type", "image/png");
                        VisualizerHTTPHandler_send_header(self, "Cache-Control", "no-store");
                        VisualizerHTTPHandler_end_headers(self);
                        self->wfile.write(png);
                    }
                }
                else {
                    if ((self->path == "/api/graph")) {
                        VisualizerHTTPHandler_send_response(self, 200);
                        VisualizerHTTPHandler_send_header(self, "Content-Type", "application/json");
                        VisualizerHTTPHandler_end_headers(self);
                                                { int _drc = serialize_graph(); data_n = drygon_rdn; int _drl = 0;
                            while (_drl < drygon_rdn) { data_k[_drl] = drygon_rdk[_drl]; data_v[_drl] = drygon_rdvs[_drl]; _drl = _drl + 1; }
                        }
                        self->wfile.write(json.dumps(data).encode("utf-8"));
                    }
                    else {
                        if (self->path.startswith("/api/search")) {
                            /* import */
                            parsed = urlparse(self->path);
                            params = parse_qs(parsed.query);
                            _dylit3[0] = "sky_0";
                            start = params.get("start", ((char*[]){"sky_0"}))[0];
                            _dylit4[0] = "dung_3";
                            target = params.get("target", ((char*[]){"dung_3"}))[0];
                            if (1 > path_cap) { path = (void*)drygon_slot_grow((void*)path, &path_cap, 1, (int)sizeof(*path)); }
                            path[0] = start;
                            path_n = 1;
                            if (1 > log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, 1, (int)sizeof(*log)); }
                            log[0] = str_concat(str_concat("Entry point established at ", start), " (SKY)");
                            log_n = 1;
                            current = start;
                            steps = 0;
                            while ((((!drygon_streq(current, target))) ? ((steps < 10)) : ((!drygon_streq(current, target))))) {
                                _VisualizerHTTPHandler_do_GE_node = world_graph.nodes.get(current);
                                if ((!_VisualizerHTTPHandler_do_GE_node)) {
                                    break;
                                }
                                neighbors = (_VisualizerHTTPHandler_do_GE_node.local_edges + _VisualizerHTTPHandler_do_GE_node.meta_edges);
                                if ((!neighbors)) {
                                    break;
                                }
                                target_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, target);
                                best_neighbor = NULL;
                                best_dist = cygemm.snumblits.inf;
                                {
                                    int n_id;
                                    int _dyi4 = 0;
                                    while (_dyi4 < neighbors_n) {
                                        n_id = neighbors[_dyi4];
                                        _VisualizerHTTPHandler_do_GE_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, n_id);
                                        dist = cygemm.snumblits.sqrt(((drygon_pow((drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "x") - drygon_dgeta_is(target_meta_k, target_meta_v, target_meta_n, "x")), 2) + drygon_pow((drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "y") - drygon_dgeta_is(target_meta_k, target_meta_v, target_meta_n, "y")), 2)) + drygon_pow((drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "z") - drygon_dgeta_is(target_meta_k, target_meta_v, target_meta_n, "z")), 2)));
                                        if ((((dist < best_dist)) ? ((!drygon_inlist_i(path, path_n, n_id))) : ((dist < best_dist)))) {
                                            best_dist = dist;
                                            best_neighbor = n_id;
                                        }
                                        _dyi4 = _dyi4 + 1;
                                    }
                                }
                                if ((best_neighbor == 0)) {
                                    break;
                                }
                                current = best_neighbor;
                                if (path_n >= path_cap) { path = (void*)drygon_slot_grow((void*)path, &path_cap, path_n + 1, (int)sizeof(*path)); }
                                path[path_n] = itoa10(current);
                                path_n = path_n + 1;
                                _VisualizerHTTPHandler_do_GE_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, current);
                                if (log_n >= log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, log_n + 1, (int)sizeof(*log)); }
                                log[log_n] = str_concat(str_concat(str_concat(str_concat("Traverse edge to ", itoa10(current)), " ("), drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "layer").upper()), ")");
                                log_n = log_n + 1;
                                steps += 1;
                            }
                            if ((current == target)) {
                                if (log_n >= log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, log_n + 1, (int)sizeof(*log)); }
                                log[log_n] = str_concat("Target successfully located: ", target);
                                log_n = log_n + 1;
                            }
                            else {
                                if (log_n >= log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, log_n + 1, (int)sizeof(*log)); }
                                log[log_n] = "Traversal halted - local minimum reached.";
                                log_n = log_n + 1;
                            }
                            VisualizerHTTPHandler_send_response(self, 200);
                            VisualizerHTTPHandler_send_header(self, "Content-Type", "application/json");
                            VisualizerHTTPHandler_end_headers(self);
                            self->wfile.write(json.dumps(0).encode("utf-8"));
                        }
                        else {
                            VisualizerHTTPHandler_send_response(self, 404);
                            VisualizerHTTPHandler_end_headers(self);
                        }
                    }
                }
            }
        }
    }
}
static char** VisualizerHTTPHandler_do_POST(VisualizerHTTPHandler* self) {
    content_length = self->headers["Content-Length"];
    post_data = self->rfile.read(content_length);
    req_json = json.loads(post_data);
    _VisualizerHTTPHandler_do_PO_res_vals_n = drygon_lrep(_VisualizerHTTPHandler_do_PO_res_vals, ((int[]){0.1}), 1, 12);
    _dysq4_n = drygon_lrep(_dysq4, ((int[]){1.0}), 1, 12);
    _dysq5_n = drygon_lrep(_dysq5, ((int[]){0.8}), 1, 12);
    _dysq6_n = drygon_lrep(_dysq6, ((int[]){1.0}), 1, 12);
    if ((self->path == "/api/trigger")) {
        node_id = drygon_dget_is(req_json_k, req_json_v, req_json_n, "node_id");
        _VisualizerHTTPHandler_do_PO_node = world_graph.nodes.get(node_id);
        if (_VisualizerHTTPHandler_do_PO_node) {
            _dysq7_n = drygon_lrep(_dysq7, ((int[]){0.1}), 1, 12);
                        _VisualizerHTTPHandler_do_PO_res_vals[drygon_lidx(0, _VisualizerHTTPHandler_do_PO_res_vals_n)] = 0.9;
            _VisualizerHTTPHandler_do_PO_res_vals[drygon_lidx(6, _VisualizerHTTPHandler_do_PO_res_vals_n)] = 0.95;
            _VisualizerHTTPHandler_do_PO_res_vals[drygon_lidx(8, _VisualizerHTTPHandler_do_PO_res_vals_n)] = 0.8;
            _VisualizerHTTPHandler_do_PO_node.update_resonance(ResonanceVector12(_VisualizerHTTPHandler_do_PO_res_vals));
            resonance_field.sync_nodes(world_graph.nodes.values());
                        "io     the file and in-memory stream objects of the Drygon runtime.\n\nThis is a real Drygon implementation, written in Drygon and compiled by\nDrygon itself: `StringIO` is an in-memory text buffer and `File` is a\nbuffered text file on top of the runtime's own openat/read/write/close\nsyscalls.  `open(path, mode)` in a program that imports this module\nresolves to `File`.\n";
                        int _ioch_exists(int path) {
                fd = sys_openat((- 100), path, 0, 0);
                if ((fd >= 0)) {
                    sys_close(fd);
                    return 1;
                }
                return 0;
            }
                        static int StringIO_clsid = 111;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct StringIO {
                char* __dk[64];
                char* __dv[64];
                int __dn;
                char* data;
                int pos;
                int closed;
            } StringIO;
static void StringIO___init__(StringIO* self, char* initial_value, char** newline, int newline_n) {
                self->data = initial_value;
                self->pos = 0;
                self->closed = 0;
            }
static int StringIO_write(StringIO* self, char* s) {
                self->data = str_concat(self->data, s);
                self->pos = drygon_bytes_len(self->data);
                return drygon_bytes_len(s);
            }
static int StringIO_writelines(StringIO* self, int lines) {
                _StringIO_writelines_i = 0;
                while ((_StringIO_writelines_i < drygon_bytes_len(lines))) {
                    StringIO_write(self, lines[_StringIO_writelines_i]);
                    _StringIO_writelines_i = (_StringIO_writelines_i + 1);
                }
                return 0;
            }
static char* StringIO_getvalue(StringIO* self) {
                return self->data;
            }
static int StringIO_tell(StringIO* self) {
                return self->pos;
            }
static int StringIO_seek(StringIO* self, int p, int whence) {
                if ((whence == 0)) {
                    self->pos = p;
                }
                else {
                    if ((whence == 1)) {
                        self->pos = (self->pos + p);
                    }
                    else {
                        self->pos = (drygon_bytes_len(self->data) + p);
                    }
                }
                if ((self->pos < 0)) {
                    self->pos = 0;
                }
                return self->pos;
            }
static char* StringIO_read(StringIO* self, int size) {
                if ((size < 0)) {
                    size = (drygon_bytes_len(self->data) - self->pos);
                }
                _StringIO_read_r = "";
                _StringIO_read_n = 0;
                while ((((_StringIO_read_n < size)) ? ((self->pos < drygon_bytes_len(self->data))) : ((_StringIO_read_n < size)))) {
                    _StringIO_read_r = str_concat(_StringIO_read_r, drygon_substr(self->data, self->pos, (self->pos + 1)));
                    self->pos = (self->pos + 1);
                    _StringIO_read_n = (_StringIO_read_n + 1);
                }
                return _StringIO_read_r;
            }
static char* StringIO_readline(StringIO* self, int size) {
                _StringIO_readline_r = "";
                while ((self->pos < drygon_bytes_len(self->data))) {
                    _StringIO_readline_c = drygon_substr(self->data, self->pos, (self->pos + 1));
                    self->pos = (self->pos + 1);
                    _StringIO_readline_r = str_concat(_StringIO_readline_r, _StringIO_readline_c);
                    if (drygon_streq(_StringIO_readline_c, "\n")) {
                        break;
                    }
                }
                return _StringIO_readline_r;
            }
static char** StringIO_readlines(StringIO* self) {
                                _StringIO_readlines_out_n = 0;
                while ((self->pos < drygon_bytes_len(self->data))) {
                    if (_StringIO_readlines_out_n >= _StringIO_readlines_out_cap) { _StringIO_readlines_out = (void*)drygon_slot_grow((void*)_StringIO_readlines_out, &_StringIO_readlines_out_cap, _StringIO_readlines_out_n + 1, (int)sizeof(*_StringIO_readlines_out)); }
                    _StringIO_readlines_out[_StringIO_readlines_out_n] = StringIO_readline(self, (- 1));
                    _StringIO_readlines_out_n = _StringIO_readlines_out_n + 1;
                }
                drygon_rls_n = _StringIO_readlines_out_n;
                int _drlc = 0;
                while (_drlc < _StringIO_readlines_out_n) { drygon_rls[_drlc] = _StringIO_readlines_out[_drlc]; _drlc = _drlc + 1; }
                return drygon_rls;
            }
static int StringIO_flush(StringIO* self) {
                return 0;
            }
static int StringIO_close(StringIO* self) {
                self->closed = 1;
                return 0;
            }
static int StringIO___enter__(StringIO* self) {
                return self;
            }
static int StringIO___exit__(StringIO* self, char* t, char* v, char* tb) {
                StringIO_close(self);
                return 0;
            }
                        static int File_clsid = 112;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct File {
                char* __dk[64];
                char* __dv[64];
                int __dn;
                int path;
                char* mode;
                int pos;
                int closed;
                char* data;
            } File;
static void File___init__(File* self, char* path, char** mode, int mode_n, char* encoding) {
                self->path = path;
                self->mode = mode;
                self->pos = 0;
                self->closed = 0;
                self->data = "";
                if (drygon_streq(mode, "r")) {
                    self->data = drygon_fread(path);
                }
                else {
                    if (drygon_streq(mode, "a")) {
                        if (_ioch_exists(path)) {
                            self->data = drygon_fread(path);
                        }
                    }
                }
            }
static int File_write(File* self, char* s) {
                self->data = str_concat(self->data, s);
                self->pos = drygon_bytes_len(self->data);
                return drygon_bytes_len(s);
            }
static int File_writelines(File* self, int lines) {
                _File_writelines_i = 0;
                while ((_File_writelines_i < drygon_bytes_len(lines))) {
                    File_write(self, lines[_File_writelines_i]);
                    _File_writelines_i = (_File_writelines_i + 1);
                }
                return 0;
            }
static int File_flush(File* self) {
                if ((!drygon_streq(self->mode, "r"))) {
                    drygon_fwrite(self->path, self->data);
                }
                return 0;
            }
static char* File_read(File* self, int size) {
                if ((size < 0)) {
                    size = (drygon_bytes_len(self->data) - self->pos);
                }
                _File_read_r = "";
                _File_read_n = 0;
                while ((((_File_read_n < size)) ? ((self->pos < drygon_bytes_len(self->data))) : ((_File_read_n < size)))) {
                    _File_read_r = str_concat(_File_read_r, drygon_substr(self->data, self->pos, (self->pos + 1)));
                    self->pos = (self->pos + 1);
                    _File_read_n = (_File_read_n + 1);
                }
                return _File_read_r;
            }
static char* File_readline(File* self, int size) {
                _File_readline_r = "";
                while ((self->pos < drygon_bytes_len(self->data))) {
                    _File_readline_c = drygon_substr(self->data, self->pos, (self->pos + 1));
                    self->pos = (self->pos + 1);
                    _File_readline_r = str_concat(_File_readline_r, _File_readline_c);
                    if (drygon_streq(_File_readline_c, "\n")) {
                        break;
                    }
                }
                return _File_readline_r;
            }
static char** File_readlines(File* self) {
                                _File_readlines_out_n = 0;
                while ((self->pos < drygon_bytes_len(self->data))) {
                    if (_File_readlines_out_n >= _File_readlines_out_cap) { _File_readlines_out = (void*)drygon_slot_grow((void*)_File_readlines_out, &_File_readlines_out_cap, _File_readlines_out_n + 1, (int)sizeof(*_File_readlines_out)); }
                    _File_readlines_out[_File_readlines_out_n] = File_readline(self, (- 1));
                    _File_readlines_out_n = _File_readlines_out_n + 1;
                }
                drygon_rls_n = _File_readlines_out_n;
                int _drlc = 0;
                while (_drlc < _File_readlines_out_n) { drygon_rls[_drlc] = _File_readlines_out[_drlc]; _drlc = _drlc + 1; }
                return drygon_rls;
            }
static int File_close(File* self) {
                if ((((self->closed == 0)) ? ((!drygon_streq(self->mode, "r"))) : ((self->closed == 0)))) {
                    drygon_fwrite(self->path, self->data);
                }
                self->closed = 1;
                return 0;
            }
static int File___enter__(File* self) {
                return self;
            }
static int File___exit__(File* self, char* t, char* v, char* tb) {
                File_close(self);
                return 0;
            }
            /* import */
            StringIO captured_stdout;
            captured_stdout.__dn = 0;
            StringIO___init__(&captured_stdout, "", "\n");
            old_stdout = 1;
            1 = captured_stdout;
            pyx_clear();
{
                resonance_field.apply_superposition(compiler, world_graph.nodes.values());
                if (pyx_pendq()) goto _pyxL2;
            }
            _pyxL2: ;
{
                1 = old_stdout;
            }
            output_log = StringIO_getvalue(&captured_stdout);
            peak_hit = drygon_instr(output_log, "[PEAK]");
            matched_mat = "default";
            if (peak_hit) {
                {
                    char* _dysl5[64];
                    int _dysn5 = drygon_split(_dysl5, output_log, "\n", 64);
                    char* line;
                    int _dyi5 = 0;
                    while (_dyi5 < _dysn5) {
                        line = _dysl5[_dyi5];
                        if (drygon_instr(line, " resonated at material ")) {
                            matched_mat = drygon_split_at(drygon_split_at(line, " resonated at material ", 1), " peak", 0);
                            break;
                        }
                        _dyi5 = _dyi5 + 1;
                    }
                }
            }
            {
                int name;
                int n;
                                int _dyi6 = 0;
                while (_dyi6 < 0) {
                    current_res = resonance_field.get_node_resonance(name);
                    n.update_resonance(ResonanceVector12(current_res));
                    _dyi6 = _dyi6 + 1;
                }
            }
            response_data_k[0] = "graph";
            response_data_v[0] = serialize_graph();
            response_data_kk[0] = 0;
            response_data_k[1] = "peak_hit";
            response_data_v[1] = peak_hit;
            response_data_kk[1] = 0;
            response_data_k[2] = "material_id";
            response_data_v[2] = matched_mat;
            response_data_kk[2] = 2;
            response_data_n = 3;
        }
        else {
            response_data_k[0] = "graph";
            response_data_v[0] = serialize_graph();
            response_data_kk[0] = 0;
            response_data_k[1] = "peak_hit";
            response_data_v[1] = 0;
            response_data_kk[1] = 0;
            response_data_n = 2;
        }
        self.send_response(200);
        self.send_header("Content-Type", "application/json");
        self.end_headers();
        self->wfile.write(drygon_json_dumps_is(response_data_k, response_data_v, response_data_n));
    }
    else {
        _dysq4_n = drygon_lrep(_dysq4, ((int[]){1.0}), 1, 12);
        _dysq5_n = drygon_lrep(_dysq5, ((int[]){0.8}), 1, 12);
        _dysq6_n = drygon_lrep(_dysq6, ((int[]){1.0}), 1, 12);
        if ((self->path == "/api/update_node")) {
            node_id = drygon_dget_is(req_json_k, req_json_v, req_json_n, "node_id");
            _VisualizerHTTPHandler_do_PO_node = world_graph.nodes.get(node_id);
            if ((!_VisualizerHTTPHandler_do_PO_node)) {
                _VisualizerHTTPHandler_do_PO_node = world_graph.add_node(node_id);
                _VisualizerHTTPHandler_do_PO_node.material_id = (drygon_dhas_s(req_json_k, req_json_n, "material_id") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "material_id") : "steel");
                node_metadata_n = drygon_dset_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id, 0);
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "x")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "x", (double)(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "x")));
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "y")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "y", (double)(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "y")));
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "z")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "z", (double)(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "z")));
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "material_id")) {
                _VisualizerHTTPHandler_do_PO_node.material_id = drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "material_id");
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "entities")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "entities", drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "entities"));
            }
            _VisualizerHTTPHandler_do_PO_t_vals = drygon_dget_is(req_json_k, req_json_v, req_json_n, "tension");
            _VisualizerHTTPHandler_do_PO_g_vals = drygon_dget_is(req_json_k, req_json_v, req_json_n, "gauge");
            if (_VisualizerHTTPHandler_do_PO_t_vals) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "tension", _VisualizerHTTPHandler_do_PO_t_vals);
            }
            if (_VisualizerHTTPHandler_do_PO_g_vals) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "gauge", _VisualizerHTTPHandler_do_PO_g_vals);
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "local_edges")) {
                _VisualizerHTTPHandler_do_PO_node.local_edges = set(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "local_edges"));
                {
                    int neighbor;
                    int _dyi7 = 0;
                    while (_dyi7 < local_edges_n) {
                        neighbor = _VisualizerHTTPHandler_do_PO_node.local_edges[_dyi7];
                        neigh_node = world_graph.nodes.get(neighbor);
                        if (neigh_node) {
                            neigh_node.local_edges.add(node_id);
                        }
                        _dyi7 = _dyi7 + 1;
                    }
                }
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "meta_edges")) {
                _VisualizerHTTPHandler_do_PO_node.meta_edges = set(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "meta_edges"));
                {
                    int neighbor;
                    int _dyi8 = 0;
                    while (_dyi8 < meta_edges_n) {
                        neighbor = _VisualizerHTTPHandler_do_PO_node.meta_edges[_dyi8];
                        neigh_node = world_graph.nodes.get(neighbor);
                        if (neigh_node) {
                            neigh_node.meta_edges.add(node_id);
                        }
                        _dyi8 = _dyi8 + 1;
                    }
                }
            }
            if (((_VisualizerHTTPHandler_do_PO_t_vals) ? (_VisualizerHTTPHandler_do_PO_g_vals) : (_VisualizerHTTPHandler_do_PO_t_vals))) {
                mat_id = _VisualizerHTTPHandler_do_PO_node.material_id;
                if (0) {
                    props_k[0] = "tension";
                    props_v[0] = ftoa(drygon_dbits(drygon_pdiv((double)(sum(_VisualizerHTTPHandler_do_PO_t_vals)), (double)(12.0))));
                    props_kk[0] = 1;
                    props_k[1] = "gauge";
                    props_v[1] = ftoa(drygon_dbits(drygon_pdiv((double)(sum(_VisualizerHTTPHandler_do_PO_g_vals)), (double)(12.0))));
                    props_kk[1] = 1;
                    props_n = 2;
                    compiler.generate_material_matrix(mat_id, props);
                }
            }
            resonance_field.sync_nodes(world_graph.nodes.values());
            self.send_response(200);
            self.end_headers();
            self->wfile.write("OK");
        }
        else {
            if ((self->path == "/api/compile_blueprint")) {
                graph_id = (drygon_dhas_s(req_json_k, req_json_n, "graph_id") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "graph_id") : "default_graph");
                nodes_data = (drygon_dhas_s(req_json_k, req_json_n, "nodes") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "nodes") : 0);
                links_data = (drygon_dhas_s(req_json_k, req_json_n, "links") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "links") : ((int[]){0}));
                /* import */
                bg = BlueprintGraph(graph_id);
                {
                    int n_id;
                    int n_info;
                                        int _dyi9 = 0;
                    while (_dyi9 < nodes_data_n) {
                        n_id = nodes_data_k[_dyi9];
                        n_info = nodes_data_v[_dyi9];
                        _VisualizerHTTPHandler_do_PO_node = bg.add_node(n_id, n_info.get("type", "generic"), n_info.get("language", "ccp"));
                        _VisualizerHTTPHandler_do_PO_node.update_code(n_info.get("code", ""));
                        _VisualizerHTTPHandler_do_PO_node.position = n_info.get("position", 0);
                        _dyi9 = _dyi9 + 1;
                    }
                }
                {
                    int link;
                    int _dyi10 = 0;
                    while (_dyi10 < links_data_n) {
                        link = links_data[_dyi10];
                        bg.link_nodes(drygon_dgeta_is(link_k, link_v, link_n, "from_node"), drygon_dgeta_is(link_k, link_v, link_n, "from_pin"), drygon_dgeta_is(link_k, link_v, link_n, "to_node"), drygon_dgeta_is(link_k, link_v, link_n, "to_pin"));
                        _dyi10 = _dyi10 + 1;
                    }
                }
                compiled_code = bg.compile_graph();
                out_file = drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "src"), "ui"), "compiled_blueprint.ccp");
                {
                    File f;
                    f.__dn = 0;
                    File___init__(&f, out_file, "w", "utf-8");
                    File___enter__(&f);
                    {
                        dg_fdwrite(f, compiled_code);
                    }
                    if (pyx_pendq()) { if (File___exit__(&f, pyx_type_s(), pyx_repr(), 0)) pyx_clear(); } else { File___exit__(&f, (char*)0, (char*)0, 0); }
                }
                pyx_clear();
{
                    /* import */
                    if (pyx_pendq()) goto _pyxL3;
                    ccp_dir = drygon_path_join(drygon_path_parent(HNSW_GE_ROOT), "CCP-C-Cython-Python");
                    if (pyx_pendq()) goto _pyxL3;
                    blueprint_py = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "temp_run"), "src"), "ui"), "compiled_blueprint.py");
                    if (pyx_pendq()) goto _pyxL3;
                    blueprint_pyx = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "temp_run"), "src"), "ui"), "compiled_blueprint.pyx");
                    if (pyx_pendq()) goto _pyxL3;
                    cmd = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("import sys; sys.path.insert(0, ", itoa10(repr(ccp_dir))), "); from ccp.__main__ import main; main(["), itoa10(repr(out_file))), ", '--py', "), itoa10(repr(blueprint_py))), ", '--pyx', "), itoa10(repr(blueprint_pyx))), "])");
                    if (pyx_pendq()) goto _pyxL3;
                    _dylit6[0] = "python";
                    _dylit6[1] = "-c";
                    _dylit6[2] = cmd;
                    dsp_run(_dylit6, 3, 0, 1, 1, 0);
                    if (pyx_pendq()) goto _pyxL3;
                    compile_success = 1;
                    if (pyx_pendq()) goto _pyxL3;
                    compile_err = "";
                    if (pyx_pendq()) goto _pyxL3;
                }
                _pyxL3: ;
if (pyx_pendq()) {
char* e = pyx_repr();
                char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
                char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                    compile_success = 0;
                    compile_err = e;
                }
}
                self.send_response(200);
                self.send_header("Content-Type", "application/json");
                self.end_headers();
                self->wfile.write(json.dumps(0).encode("utf-8"));
            }
            else {
                self.send_response(404);
                self.end_headers();
            }
        }
    }
}
char* main(void) {
    initialize_simulation();
    port = 8000;
    httpd = NULL;
    while ((port < 8100)) {
        pyx_clear();
{
            if (1 > server_address_cap) { server_address = (void*)drygon_slot_grow((void*)server_address, &server_address_cap, 1, (int)sizeof(*server_address)); }
            server_address[0] = "";
            if (2 > server_address_cap) { server_address = (void*)drygon_slot_grow((void*)server_address, &server_address_cap, 2, (int)sizeof(*server_address)); }
            server_address[1] = itoa10(port);
            server_address_t[0] = 1;
            server_address_t[1] = 0;
            server_address_n = 2;
            if (pyx_pendq()) goto _pyxL4;
            httpd = HTTPServer(server_address, VisualizerHTTPHandler_clsid);
            if (pyx_pendq()) goto _pyxL4;
            break;
            if (pyx_pendq()) goto _pyxL4;
        }
        _pyxL4: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
char* e = pyx_repr();
        char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
        char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("[SERVER] Port ", itoa10(port)), " is busy or forbidden ("), e), "), trying next one..."));
            port += 1;
        }
}
    }
    if ((!httpd)) {
        printf("[SERVER] Error: Could not find any available port in range 8000-8100.\n");
        return;
    }
    pyx_clear();
{
        printf("%s\n", str_concat("\n", drygon_strrep("=", 70)));
        if (pyx_pendq()) goto _pyxL5;
        printf("  HNSW-GE TOPOLOGICAL VIEWPORT & WAVE RESONANCE SIMULATOR\n");
        if (pyx_pendq()) goto _pyxL5;
        printf("%s\n", drygon_strrep("=", 70));
        if (pyx_pendq()) goto _pyxL5;
        printf("%s\n", str_concat(str_concat("  Local server started successfully at http://localhost:", itoa10(port)), "/"));
        if (pyx_pendq()) goto _pyxL5;
        printf("  Auto-launching default web browser client...\n");
        if (pyx_pendq()) goto _pyxL5;
        printf("  Press Ctrl+C to stop the server.\n");
        if (pyx_pendq()) goto _pyxL5;
        printf("%s\n", str_concat(drygon_strrep("=", 70), "\n"));
        if (pyx_pendq()) goto _pyxL5;
                "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
        _count = 0;
        _tid = 0;
                _targets_n = 0;
                _args_n = 0;
                                                                                        int active_count(void) {
                        int _ryv = (_count + 1);
            if (pyx_pendq()) goto _pyxL5;
                        return _ryv;
        }
                int get_ident(void) {
                        int _ryv = (_count + 1);
            if (pyx_pendq()) goto _pyxL5;
                        return _ryv;
        }
        /* import */
        if (pyx_pendq()) goto _pyxL5;
        Thread server_thread;
        server_thread.args_n = 0;
        server_thread.__dn = 0;
        Thread___init__(&server_thread, httpd.serve_forever, 1, 0, "Thread", 0);
        if (pyx_pendq()) goto _pyxL5;
        Thread_start(&server_thread);
        if (pyx_pendq()) goto _pyxL5;
        printf("  Launching Ace Browser standalone shell...\n");
        if (pyx_pendq()) goto _pyxL5;
        Thread browser_thread;
        browser_thread.args_n = 0;
        browser_thread.__dn = 0;
        Thread___init__(&browser_thread, launch_ace_browser, ((char*[]){str_concat(str_concat("http://localhost:", itoa10(port)), "/editor")}), 1, 0, 1);
        if (pyx_pendq()) goto _pyxL5;
        Thread_start(&browser_thread);
        if (pyx_pendq()) goto _pyxL5;
        printf("  Visualizer server is running on the main thread...\n");
        if (pyx_pendq()) goto _pyxL5;
        /* import */
        if (pyx_pendq()) goto _pyxL5;
        while (1) {
            _ex1 = world_graph.nodes.values();
            resonance_field.apply_superposition(compiler, _ex1);
            (drygon_time_sleep(0.016), 0);
        }
        if (pyx_pendq()) goto _pyxL5;
    }
    _pyxL5: ;
if (pyx_pendq() && (pyx_is("KeyboardInterrupt"))) {
pyx_clear();
{
        printf("
[SERVER] Stopping visualizer local server...\n");
    }
}
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        /* import */
        traceback.print_exc();
        printf("%s\n", str_concat("\n[SERVER] Failed to start server: ", e));
    }
}
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {ents = ents_buf; }
    {path = path_buf; }
    {log = log_buf; }
    {_StringIO_readlines_out = _StringIO_readlines_out_buf; }
    {_File_readlines_out = _File_readlines_out_buf; }
    {server_address = server_address_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {material_specs = material_specs_buf; }
    {peak = peak_buf; }
    {_dysq0 = _dysq0_buf; }
    {default_tension = default_tension_buf; }
    {_dysq1 = _dysq1_buf; }
    {default_gauge = default_gauge_buf; }
    {_dysq2 = _dysq2_buf; }
    {_initialize_simulation_res_vals = _initialize_simulation_res_vals_buf; }
    {_dysq3 = _dysq3_buf; }
    {_dylit2 = _dylit2_buf; }
    {_VisualizerHTTPHandler_do_PO_res_vals = _VisualizerHTTPHandler_do_PO_res_vals_buf; }
    {_dysq4 = _dysq4_buf; }
    {_dysq5 = _dysq5_buf; }
    {_dysq6 = _dysq6_buf; }
    {_dysq7 = _dysq7_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Web Visualizer & Local Server\n=====================================\nIntegrates the Tri-HNSW graph, Acoustic Compiler, and Resonance Field physics \nwith an interactive local HTTP server. Serves the premium visualizer UI at\nhttp://localhost:8000/ and exposes APIs to trigger physics calculations,\ntraverse layers, and update gauges/tensions in real-time.\n";
    /* import */
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    HNSW_GE_ROOT = drygon_path_parent(drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), __file__)));
    sys_path.append(HNSW_GE_ROOT);
    sys_path.insert(1, drygon_path_join(HNSW_GE_ROOT, "temp_run"));
    sys_path.insert(0, drygon_path_join(drygon_path_parent(HNSW_GE_ROOT), "CCP-C-Cython-Python"));
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    world_graph = NULL;
    resonance_field = NULL;
    compiler = NULL;
        node_metadata_n = 0;
    STUDIO_PAGE = "<!doctype html>\n<html><head><meta charset=\"utf-8\">\n<title>HNSW-GE Wave Studio (native)</title>\n<meta http-equiv=\"refresh\" content=\"2\">\n<style>\n  html,body{margin:0;height:100%;background:#05080e;color:#8fb8cf;\n            font:13px/1.5 ui-monospace,Menlo,Consolas,monospace}\n  header{padding:10px 16px;border-bottom:1px solid #16293a;display:flex;\n         gap:14px;align-items:baseline}\n  header b{color:#e6f4ff;letter-spacing:.08em;text-transform:uppercase;font-size:12px}\n  main{display:grid;place-items:center;height:calc(100% - 46px)}\n  img{max-width:100%;max-height:100%;image-rendering:auto;\n      box-shadow:0 0 60px #0a2b44 inset}\n  a{color:#5fd0ff;text-decoration:none}\n</style></head>\n<body>\n<header><b>Wave Studio</b>\n  <span>native C wave wash &middot; refreshes every 2s</span>\n  <span style=\"margin-left:auto\"><a href=\"/\">graph view</a></span>\n</header>\n<main><img src=\"/studio.png\" alt=\"native wave wash frame\"></main>\n</body></html>";
    if (drygon_streq(__name__, "__main__")) {
        main();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
