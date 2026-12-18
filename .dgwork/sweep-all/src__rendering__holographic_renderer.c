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

int annotations(void) { return 0; }
int List(void) { return 0; }
int Tuple(void) { return 0; }
int Dict(void) { return 0; }
int Any(void) { return 0; }
int array(void) { return 0; }
int ResonanceField(void) { return 0; }
int TriHNSWGraph(void) { return 0; }
int TriHNSWNode(void) { return 0; }
int wave_wash_native(void) { return 0; }
int _HolographicRenderer__silu_q_pos;
int neg;
int n_nodes;
int vbo_size_bytes;
int node_id;
int idx;
int _HolographicRenderer_render__res;
int _HolographicRenderer_render__v;
int shimmer;
int rows;
int result;
int _rgb;
int _HolographicRenderer_generat_v;
int start_node;
int current;
int _HolographicRenderer_generat_res;
int neighbors;
int best_neighbor;
int n;

int iterable_n;
int* iterable;

double amplitude;
double global_phase;
double max_res;
double n_res;

char* __slots___buf[DRYGON_SLOT_CAP]; static char* * __slots__ = __slots___buf;
static int __slots___cap = DRYGON_SLOT_CAP;
int __slots___n;
void* _HolographicRenderer_render__voxels_buf[DRYGON_SLOT_CAP]; static void* * _HolographicRenderer_render__voxels = _HolographicRenderer_render__voxels_buf;
static int _HolographicRenderer_render__voxels_cap = DRYGON_SLOT_CAP;
int _HolographicRenderer_render__voxels_n;
int _HolographicRenderer_render__pos_buf[DRYGON_SLOT_CAP]; static int * _HolographicRenderer_render__pos = _HolographicRenderer_render__pos_buf;
static int _HolographicRenderer_render__pos_cap = DRYGON_SLOT_CAP;
int _HolographicRenderer_render__pos_n;
int color_buf[DRYGON_SLOT_CAP]; static int * color = color_buf;
static int color_cap = DRYGON_SLOT_CAP;
int color_n;
int chains_buf[DRYGON_SLOT_CAP]; static int * chains = chains_buf;
static int chains_cap = DRYGON_SLOT_CAP;
int chains_n;
int chains_back[DRYGON_SLOT_CAP];
int chains_off[DRYGON_SLOT_CAP];
int chains_ln[DRYGON_SLOT_CAP];
int chain_buf[DRYGON_SLOT_CAP]; static int * chain = chain_buf;
static int chain_cap = DRYGON_SLOT_CAP;
int chain_n;
int visited_buf[DRYGON_SLOT_CAP]; static int * visited = visited_buf;
static int visited_cap = DRYGON_SLOT_CAP;
int visited_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int hotspots_buf[DRYGON_SLOT_CAP]; static int * hotspots = hotspots_buf;
static int hotspots_cap = DRYGON_SLOT_CAP;
int hotspots_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* stats_k[DRYGON_SLOT_CAP];
int stats_v[DRYGON_SLOT_CAP];
int stats_n;
int stats_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


static int HolographicRenderer_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int HolographicRenderer___slots__ = 0;
typedef struct HolographicRenderer {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int __slots__;
    int resolution[64];
    int resolution_n;
    int saliency_threshold;
    int vk_device_ptr;
    int vk_vbo_memory_ptr;
    char* last_wash_k[DRYGON_SLOT_CAP];
    int last_wash_v[DRYGON_SLOT_CAP];
    int last_wash_n;
} HolographicRenderer;
static HolographicRenderer _gcs0;
static HolographicRenderer _gct0;
static HolographicRenderer* _gt10(HolographicRenderer v) { _gcs0 = v; return &_gcs0; }
static HolographicRenderer* _gt20(HolographicRenderer v) { _gct0 = v; return &_gct0; }
static void HolographicRenderer___init__(HolographicRenderer* self, int* resolution, int resolution_n, double saliency_threshold) {
    self->resolution_n = resolution_n;
        self->resolution_n = 0;
    { int _xk1 = 0; while (_xk1 < resolution_n && _xk1 < 64) { self->resolution[self->resolution_n] = resolution[_xk1]; self->resolution_n = self->resolution_n + 1; _xk1 = _xk1 + 1; } }
    self->saliency_threshold = saliency_threshold;
    self->vk_device_ptr = 0;
    self->vk_vbo_memory_ptr = 0;
        self->last_wash_n = 0;
}
static int HolographicRenderer__silu_quad(HolographicRenderer* self, double x, double cos_p, double sin_p) {
    "Quadrature SiLU approximation for wave interference visuals.";
        int silu(int val) {
        return drygon_pdiv((double)(val), (double)((1.0 + drygon_m_exp((- val)))));
    }
    _HolographicRenderer__silu_q_pos = (((x > 0)) ? (silu(x)) : (0.0));
    neg = (((x < 0)) ? (silu(x)) : (0.0));
    return ((_HolographicRenderer__silu_q_pos * cos_p) + (neg * sin_p));
}
static void HolographicRenderer_dispatch_compute_shader(HolographicRenderer* self, long field) {
    "\n        DirectX / Vulkan Compute Shader Pipeline:\n        Maps the continuous wave mathematics float array directly to GPU Vertex Buffer memory.\n        The DSP output buffer physically becomes the rendered geometry.\n        ";
    n_nodes = drygon_bytes_len(field.node_map);
    if ((n_nodes == 0)) {
        return;
    }
    vbo_size_bytes = ((long long)(((long long)(n_nodes) * (long long)(7))) * (long long)(4));
    /* pass */
}
static int* HolographicRenderer_render_frame_legacy(HolographicRenderer* self, long field, long world) {
    "\n        Legacy Python fallback. Use dispatch_compute_shader for production.\n        ";
        _HolographicRenderer_render__voxels_n = 0;
    {
        int node_id;
        int idx;
                int _dyi1 = 0;
        while (_dyi1 < 0) {
            _HolographicRenderer_render__res = field.get_node_resonance(node_id);
                                    _dycp0_n = 0;
            {
                int _HolographicRenderer_render__v;
                int _dyi2 = 0;
                while (_dyi2 < _HolographicRenderer_render__res_n) {
                    _HolographicRenderer_render__v = _HolographicRenderer_render__res[_dyi2];
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (_HolographicRenderer_render__v * _HolographicRenderer_render__v);
                    _dycp0_n = (_dycp0_n + 1);
                    _dyi2 = _dyi2 + 1;
                }
            }
            amplitude = drygon_powf(drygon_sum_int(_dycp0, _dycp0_n), 0.5);
            if ((amplitude < self->saliency_threshold)) {
                continue;
            }
            if (1 > _HolographicRenderer_render__pos_cap) { _HolographicRenderer_render__pos = (void*)drygon_slot_grow((void*)_HolographicRenderer_render__pos, &_HolographicRenderer_render__pos_cap, 1, (int)sizeof(*_HolographicRenderer_render__pos)); }
            _HolographicRenderer_render__pos[0] = _HolographicRenderer_render__res[0];
            if (2 > _HolographicRenderer_render__pos_cap) { _HolographicRenderer_render__pos = (void*)drygon_slot_grow((void*)_HolographicRenderer_render__pos, &_HolographicRenderer_render__pos_cap, 2, (int)sizeof(*_HolographicRenderer_render__pos)); }
            _HolographicRenderer_render__pos[1] = _HolographicRenderer_render__res[1];
            if (3 > _HolographicRenderer_render__pos_cap) { _HolographicRenderer_render__pos = (void*)drygon_slot_grow((void*)_HolographicRenderer_render__pos, &_HolographicRenderer_render__pos_cap, 3, (int)sizeof(*_HolographicRenderer_render__pos)); }
            _HolographicRenderer_render__pos[2] = _HolographicRenderer_render__res[2];
            _HolographicRenderer_render__pos_n = 3;
            if (1 > color_cap) { color = (void*)drygon_slot_grow((void*)color, &color_cap, 1, (int)sizeof(*color)); }
            color[0] = ((long long)(drygon_abs(_HolographicRenderer_render__res[6])) * (long long)(255));
            if (2 > color_cap) { color = (void*)drygon_slot_grow((void*)color, &color_cap, 2, (int)sizeof(*color)); }
            color[1] = ((long long)(drygon_abs(_HolographicRenderer_render__res[7])) * (long long)(255));
            if (3 > color_cap) { color = (void*)drygon_slot_grow((void*)color, &color_cap, 3, (int)sizeof(*color)); }
            color[2] = ((long long)(drygon_abs(_HolographicRenderer_render__res[8])) * (long long)(255));
            color_n = 3;
            global_phase = drygon_m_sin(_HolographicRenderer_render__res[11]);
            shimmer = HolographicRenderer__silu_quad(self, amplitude, drygon_m_cos(global_phase), drygon_m_sin(global_phase));
            if (_HolographicRenderer_render__voxels_n >= _HolographicRenderer_render__voxels_cap) { _HolographicRenderer_render__voxels = (void*)drygon_slot_grow((void*)_HolographicRenderer_render__voxels, &_HolographicRenderer_render__voxels_cap, _HolographicRenderer_render__voxels_n + 1, (int)sizeof(*_HolographicRenderer_render__voxels)); }
            _HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n] = drygon_dd_make(5);
            drygon_dd_setk((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 0, "pos");
            drygon_dd_setv((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 0, itoa10((long)(_HolographicRenderer_render__pos)));
            drygon_dd_setk((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 1, "color");
            drygon_dd_setv((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 1, itoa10((long)(color)));
            drygon_dd_setk((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 2, "intensity");
            drygon_dd_setv((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 2, ftoa(drygon_dbits(amplitude)));
            drygon_dd_setk((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 3, "shimmer");
            drygon_dd_setv((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 3, itoa10((long)(shimmer)));
            drygon_dd_setk((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 4, "node_id");
            drygon_dd_setv((char*)_HolographicRenderer_render__voxels[_HolographicRenderer_render__voxels_n], 4, itoa10((long)(node_id)));
            _HolographicRenderer_render__voxels_n = _HolographicRenderer_render__voxels_n + 1;
            _dyi1 = _dyi1 + 1;
        }
    }
    drygon_rl_n = _HolographicRenderer_render__voxels_n;
    int _drlc = 0;
    while (_drlc < _HolographicRenderer_render__voxels_n) { drygon_rl[_drlc] = _HolographicRenderer_render__voxels[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
static int* HolographicRenderer_render_frame(HolographicRenderer* self, long field, long world) {
    "\n        Public render entry point used by the Hardware Ping loop (main.py).\n        Projects the field to voxels for the existing callers of\n        render_frame_legacy (NativeViewport.update_vram_buffer), then washes the\n        live field with the native C engine and keeps the frame stats.\n        ";
        { int* _lcp = HolographicRenderer_render_frame_legacy(self, field, world); int _lcn = drygon_rl_n; if (_lcn > DRYGON_SLOT_CAP) _lcn = DRYGON_SLOT_CAP; int _lci; for (_lci = 0; _lci < _lcn; _lci++) _HolographicRenderer_render__voxels[_lci] = _lcp[_lci]; _HolographicRenderer_render__voxels_n = _lcn; }
    self->last_wash = HolographicRenderer_wash_frame(self, field, 480, 270);
    drygon_rl_n = _HolographicRenderer_render__voxels_n;
    int _drlc = 0;
    while (_drlc < _HolographicRenderer_render__voxels_n) { drygon_rl[_drlc] = _HolographicRenderer_render__voxels[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
static int HolographicRenderer_wash_frame(HolographicRenderer* self, long field, int width, int height) {
    "\n        Native wave wash pass over the live resonance field.\n\n        Returns the frame stats, or {'native': False} when the library in\n        src/native has not been built yet (`make -f src/native/Makefile`).\n        ";
    rows = array("f");
    {
        int node_id;
        int _dyi3 = 0;
        while (_dyi3 < node_map_n) {
            node_id = field.node_map[_dyi3];
            rows.extend(field.get_node_resonance(node_id));
            _dyi3 = _dyi3 + 1;
        }
    }
    result = wave_wash_native.wash_field(rows, drygon_bytes_len(field.node_map), width, height, self->saliency_threshold);
    if ((result == 0)) {
        drygon_rdn = 1;
        drygon_rdk[0] = "native";
        drygon_rdv[0] = 0;
        return 0;
    }
    long long* _tup2 = (long long*)(result);
    _rgb = _tup2[0];
    stats = _tup2[1];
    stats_n = drygon_dset_is(stats_k, stats_v, stats_n, "native", 1);
    stats_n = drygon_dset_is(stats_k, stats_v, stats_n, "size", ((int[]){width, height}));
    drygon_rdn = stats_n;
    int _drlc = 0;
    while (_drlc < stats_n) { drygon_rdk[_drlc] = stats_k[_drlc]; drygon_rdvsk[_drlc] = itoa10(stats_v[_drlc]); drygon_rdv[_drlc] = stats_v[_drlc]; _drlc = _drlc + 1; }
    return 0;
}
static int* HolographicRenderer_generate_nerve_chains(HolographicRenderer* self, long field, long world) {
    "\n        Connects high-resonance hotspots into holographic 'nerve chains'.\n        ";
        chains_n = 0;
        hotspots_n = 0;
    {
        int node_id;
        int idx;
                int _dyi4 = 0;
        while (_dyi4 < 0) {
            if ((drygon_powf(drygon_sum_int(_dycp1, _dycp1_n), 0.5) > ((long long)(self->saliency_threshold) * (long long)(2)))) {
                                _dycp1_n = 0;
                {
                    int _HolographicRenderer_generat_v;
                    int _dyi5 = 0;
                    while (_dyi5 < 0) {
                        _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (_HolographicRenderer_generat_v * _HolographicRenderer_generat_v);
                        _dycp1_n = (_dycp1_n + 1);
                        _dyi5 = _dyi5 + 1;
                    }
                }
                hotspots[(hotspots_n) < 0 ? hotspots_n + (hotspots_n) : (hotspots_n)] = node_id;
                hotspots_n = (hotspots_n + 1);
            }
            _dyi4 = _dyi4 + 1;
        }
    }
    {
        int start_node;
        int _dyi6 = 0;
        while (_dyi6 < hotspots_n) {
            start_node = hotspots[_dyi6];
                        chain_n = 0;
            current = start_node;
            if (1 > visited_cap) { visited = (void*)drygon_slot_grow((void*)visited, &visited_cap, 1, (int)sizeof(*visited)); }
            visited[0] = start_node;
            visited_n = 1;
            while ((chain_n < 10)) {
                _HolographicRenderer_generat_res = field.get_node_resonance(current);
                if (chain_n >= chain_cap) { chain = (void*)drygon_slot_grow((void*)chain, &chain_cap, chain_n + 1, (int)sizeof(*chain)); }
                chain[chain_n] = drygon_substr(_HolographicRenderer_generat_res, 0, 3);
                chain_n = chain_n + 1;
                neighbors = world.get_neighbors(current);
                best_neighbor = NULL;
                max_res = (- 1.0);
                {
                    int n;
                    int _dyi7 = 0;
                    while (_dyi7 < neighbors_n) {
                        n = neighbors[_dyi7];
                                                                        _dycp2_n = 0;
                        {
                            int _HolographicRenderer_generat_v;
                            int _dyi8 = 0;
                            while (_dyi8 < 0) {
                                _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (_HolographicRenderer_generat_v * _HolographicRenderer_generat_v);
                                _dycp2_n = (_dycp2_n + 1);
                                _dyi8 = _dyi8 + 1;
                            }
                        }
                        n_res = drygon_powf(drygon_sum_int(_dycp2, _dycp2_n), 0.5);
                        if ((((n_res > max_res)) ? ((!drygon_inlist_i(visited, visited_n, n))) : ((n_res > max_res)))) {
                            max_res = n_res;
                            best_neighbor = n;
                        }
                        _dyi7 = _dyi7 + 1;
                    }
                }
                if ((((!best_neighbor)) ? ((!best_neighbor)) : ((max_res < self->saliency_threshold)))) {
                    break;
                }
                current = best_neighbor;
                if (drygon_lindex_int(visited, visited_n, current) < 0) { visited[visited_n] = current; visited_n = visited_n + 1; };
            }
            if ((chain_n > 1)) {
                { int _rw3 = chains_n; chains_off[_rw3] = (_rw3 == 0) ? 0 : (chains_off[_rw3 - 1] + chains_ln[_rw3 - 1]); chains_ln[_rw3] = chain_n; }
                { int _ri4 = 0; while (_ri4 < chain_n) { chains_back[chains_off[chains_n] + _ri4] = chain[_ri4]; _ri4 = _ri4 + 1; } }
                chains_n = chains_n + 1;
            }
            _dyi6 = _dyi6 + 1;
        }
    }
    drygon_rl_n = chains_n;
    int _drlc = 0;
    while (_drlc < chains_n) { drygon_rl[_drlc] = chains[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
static char* HolographicRenderer___repr__(HolographicRenderer* self) {
    return str_concat(str_concat("HolographicRenderer(res=", itoa10(self->resolution)), ", compute_dispatch=ready)");
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {__slots__ = __slots___buf; }
    {_HolographicRenderer_render__voxels = _HolographicRenderer_render__voxels_buf; }
    {_HolographicRenderer_render__pos = _HolographicRenderer_render__pos_buf; }
    {color = color_buf; }
    {chains = chains_buf; }
    {chain = chain_buf; }
    {visited = visited_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {hotspots = hotspots_buf; }
    {_dycp2 = _dycp2_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
