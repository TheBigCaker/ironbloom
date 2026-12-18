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
int array(void) { return 0; }
int Dict(void) { return 0; }
int List(void) { return 0; }
int Optional(void) { return 0; }
int Set(void) { return 0; }
int Any(void) { return 0; }
int AISMBlackboard(void) { return 0; }
int _TriHNSWNode_aggregate_reson_child_node;
int child_res;
int i;
int n;
int parent_vals;
int _TriHNSWNode_propagate_reson_child_node;
int current_vals;
int cv;
int pv;
int acoustic_tension;
int neighbor_id;
int _TriHNSWGraph_link_node_a;
int _TriHNSWGraph_link_node_b;
int _TriHNSWGraph_unlink_node_a;
int _TriHNSWGraph_unlink_node_b;
int target_node;
int n_id;
int n_obj;
int root_id;
int node;

int iterable_n;
int* iterable;

double v;

char* __slots___buf[DRYGON_SLOT_CAP]; static char* * __slots__ = __slots___buf;
static int __slots___cap = DRYGON_SLOT_CAP;
int __slots___n;
double avg_vec_buf[DRYGON_SLOT_CAP]; static double * avg_vec = avg_vec_buf;
static int avg_vec_cap = DRYGON_SLOT_CAP;
int avg_vec_n;
double modulated_vals_buf[DRYGON_SLOT_CAP]; static double * modulated_vals = modulated_vals_buf;
static int modulated_vals_cap = DRYGON_SLOT_CAP;
int modulated_vals_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
double sum_vec_buf[DRYGON_SLOT_CAP]; static double * sum_vec = sum_vec_buf;
static int sum_vec_cap = DRYGON_SLOT_CAP;
int sum_vec_n;
double _dysq1_buf[DRYGON_SLOT_CAP]; static double * _dysq1 = _dysq1_buf;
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
int avg_vec_k[DRYGON_SLOT_CAP];
double avg_vec_v[DRYGON_SLOT_CAP];
int avg_vec_n;
int avg_vec_kk[DRYGON_SLOT_CAP];
int modulated_vals_k[DRYGON_SLOT_CAP];
double modulated_vals_v[DRYGON_SLOT_CAP];
int modulated_vals_n;
int modulated_vals_kk[DRYGON_SLOT_CAP];


static int ResonanceVector12_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int ResonanceVector12___slots__ = 0;
typedef struct ResonanceVector12 {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int __slots__;
    int data[64];
    int data_n;
} ResonanceVector12;
static ResonanceVector12 _gcs0;
static ResonanceVector12 _gct0;
static ResonanceVector12* _gt10(ResonanceVector12 v) { _gcs0 = v; return &_gcs0; }
static ResonanceVector12* _gt20(ResonanceVector12 v) { _gct0 = v; return &_gct0; }
static void ResonanceVector12___init__(ResonanceVector12* self, long values) {
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
        self->data_n = 0;
}
static int ResonanceVector12___getitem__(ResonanceVector12* self, int idx) {
    return self->data[(idx) < 0 ? self->data_n + (idx) : (idx)];
}
static void ResonanceVector12___setitem__(ResonanceVector12* self, int idx, double value) {
    self->data[(idx) < 0 ? self->data_n + (idx) : (idx)] = value;
}
static int ResonanceVector12___len__(ResonanceVector12* self) {
    return 12;
}
static int ResonanceVector12_to_list(ResonanceVector12* self) {
    return self->data.tolist();
}
static char* ResonanceVector12___repr__(ResonanceVector12* self) {
    return str_concat(str_concat("ResonanceVector12(", itoa10(ResonanceVector12_to_list(self))), ")");
}
static int TriHNSWNode_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int TriHNSWNode___slots__ = 0;
typedef struct TriHNSWNode {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int __slots__;
    int node_id;
    ResonanceVector12* resonance_vector;
    DummyBlackboard* blackboard;
    char* data_k[DRYGON_SLOT_CAP];
    int data_v[DRYGON_SLOT_CAP];
    int data_n;
    char* material_id;
    int local_edges[64];
    int local_edges_n;
    int meta_edges[64];
    int meta_edges_n;
    int chrono_events[64];
    int chrono_events_n;
    int sub_graph;
} TriHNSWNode;
static TriHNSWNode _gcs1;
static TriHNSWNode _gct1;
static TriHNSWNode* _gt11(TriHNSWNode v) { _gcs1 = v; return &_gcs1; }
static TriHNSWNode* _gt21(TriHNSWNode v) { _gct1 = v; return &_gct1; }
static void TriHNSWNode___init__(TriHNSWNode* self, char* node_id) {
    self->node_id = node_id;
        _gcs0.data_n = 0;
    _gcs0.__dn = 0;
    ResonanceVector12___init__(&_gcs0);
    self->resonance_vector = &_gcs0;
    pyx_clear();
{
        /* import */
        if (pyx_pendq()) goto _pyxL0;
        self->blackboard = AISMBlackboard();
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq() && (pyx_is("ImportError"))) {
pyx_clear();
{
                static int DummyBlackboard_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct DummyBlackboard {
            char* __dk[64];
            char* __dv[64];
            int __dn;
            char* data_k[DRYGON_SLOT_CAP];
            int data_v[DRYGON_SLOT_CAP];
            int data_n;
        } DummyBlackboard;
static void DummyBlackboard___init__(DummyBlackboard* self) {
                        self->data_n = 0;
        }
static void DummyBlackboard_set(DummyBlackboard* self, int k, int v) {
            self->data_n = drygon_dset_is(self->data_k, self->data_v, self->data_n, k, v);
        }
static int DummyBlackboard_get(DummyBlackboard* self, int k, int d) {
                        return self->data.get(k, d);
        }
        self->blackboard = ((void*)1);
    }
}
    self->material_id = "default";
    self->local_edges = ((int[]){0});
    self->meta_edges = ((int[]){0});
    self->chrono_events = ((int[]){0});
    self->sub_graph = NULL;
}
static void TriHNSWNode_update_resonance(TriHNSWNode* self, long new_vector) {
    self->resonance_vector = new_vector;
}
static int TriHNSWNode_aggregate_resonance(TriHNSWNode* self) {
    "Bottom-up aggregation: The node's resonance is the average of its sub-graph children.";
    if ((((!self->sub_graph)) ? ((!self->sub_graph)) : ((!self->sub_graph.nodes)))) {
        return self->resonance_vector;
    }
    sum_vec_n = drygon_lrep(sum_vec, ((int[]){0.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
        {
        int _TriHNSWNode_aggregate_reson_child_node;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            child_res = _TriHNSWNode_aggregate_reson_child_node.aggregate_resonance().to_list();
            for (i = (0 - 1); ((i + 1) < 12); i = i) {
                i = i + 1;
                sum_vec[(i) < 0 ? sum_vec_n + (i) : (i)] += child_res[i];
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    n = drygon_bytes_len(self->sub_graph.nodes);
        avg_vec_n = 0;
    {
        double v;
        int _dyi2 = 0;
        while (_dyi2 < sum_vec_n) {
            v = sum_vec[_dyi2];
            avg_vec[(avg_vec_n) < 0 ? avg_vec_n + (avg_vec_n) : (avg_vec_n)] = drygon_pdiv((double)(v), (double)(n));
            avg_vec_n = (avg_vec_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    return ((void*)1);
}
static void TriHNSWNode_propagate_resonance(TriHNSWNode* self, long parent_vec) {
    "Top-down propagation: The parent resonance modulates the child graph.";
    if ((!self->sub_graph)) {
        return;
    }
    parent_vals = parent_vec.to_list();
    {
        int _TriHNSWNode_propagate_reson_child_node;
        int _dyi3 = 0;
        while (_dyi3 < 0) {
            current_vals = _TriHNSWNode_propagate_reson_child_node.resonance_vector.to_list();
                        modulated_vals_n = 0;
            {
                char* cv;
                char* pv;
                                int _dyi4 = 0;
                while (_dyi4 < 0) {
                    modulated_vals[(modulated_vals_n) < 0 ? modulated_vals_n + (modulated_vals_n) : (modulated_vals_n)] = (cv + (pv * 0.1));
                    modulated_vals_n = (modulated_vals_n + 1);
                    _dyi4 = _dyi4 + 1;
                }
            }
            _TriHNSWNode_propagate_reson_child_node.update_resonance(((void*)1));
            _TriHNSWNode_propagate_reson_child_node.propagate_resonance(parent_vec);
            _dyi3 = _dyi3 + 1;
        }
    }
}
static void TriHNSWNode_trigger_fracture(TriHNSWNode* self, double threshold, long graph) {
    "\n        Destruction/Fracture Physics:\n        Deletes local_edges if the acoustic tension violently exceeds the threshold.\n        String 7 is Acoustic Energy.\n        ";
    acoustic_tension = self->resonance_vector[7];
    if ((acoustic_tension > threshold)) {
        {
            int neighbor_id;
            int _dyi5 = 0;
            while (_dyi5 < 0) {
                graph.unlink(self->node_id, neighbor_id);
                _dyi5 = _dyi5 + 1;
            }
        }
        self->blackboard.set("fractured", 1);
    }
}
static char* TriHNSWNode___repr__(TriHNSWNode* self) {
    return str_concat(str_concat(str_concat(str_concat("TriHNSWNode(id=", itoa10(self->node_id)), ", resonance="), itoa10(self->resonance_vector)), ")");
}
static int TriHNSWGraph_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct TriHNSWGraph {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int graph_id;
    char* nodes_k[DRYGON_SLOT_CAP];
    int nodes_v[DRYGON_SLOT_CAP];
    int nodes_n;
} TriHNSWGraph;
static TriHNSWGraph _gcs2;
static TriHNSWGraph _gct2;
static TriHNSWGraph* _gt12(TriHNSWGraph v) { _gcs2 = v; return &_gcs2; }
static TriHNSWGraph* _gt22(TriHNSWGraph v) { _gct2 = v; return &_gct2; }
static void TriHNSWGraph___init__(TriHNSWGraph* self, char* graph_id) {
    self->graph_id = graph_id;
        self->nodes_n = 0;
}
static int TriHNSWGraph_add_node(TriHNSWGraph* self, char* node_id) {
    if ((!0)) {
        self->nodes_n = drygon_dset_is(self->nodes_k, self->nodes_v, self->nodes_n, node_id, ((void*)1));
    }
    return drygon_dget_is(self->nodes_k, self->nodes_v, self->nodes_n, node_id);
}
static void TriHNSWGraph_link(TriHNSWGraph* self, char* id_a, char* id_b, char* layer) {
    _TriHNSWGraph_link_node_a = self->nodes.get(id_a);
    _TriHNSWGraph_link_node_b = self->nodes.get(id_b);
    if ((((!_TriHNSWGraph_link_node_a)) ? ((!_TriHNSWGraph_link_node_a)) : ((!_TriHNSWGraph_link_node_b)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat(str_concat(str_concat(str_concat("Nodes ", itoa10(id_a)), " or "), itoa10(id_b)), " not found in graph "), itoa10(self->graph_id)));
        py_raise_str("ValueError", str_concat(str_concat(str_concat(str_concat(str_concat("Nodes ", itoa10(id_a)), " or "), itoa10(id_b)), " not found in graph "), itoa10(self->graph_id)));
    }
    if ((layer == "local")) {
        _TriHNSWGraph_link_node_a.local_edges.add(id_b);
        _TriHNSWGraph_link_node_b.local_edges.add(id_a);
    }
    else {
        if ((layer == "meta")) {
            _TriHNSWGraph_link_node_a.meta_edges.add(id_b);
            _TriHNSWGraph_link_node_b.meta_edges.add(id_a);
        }
        else {
            pyx_setargs(); pyx_setargsn();
            pyx_addarg(str_concat("Unknown layer: ", itoa10(layer)));
            py_raise_str("ValueError", str_concat("Unknown layer: ", itoa10(layer)));
        }
    }
}
static void TriHNSWGraph_unlink(TriHNSWGraph* self, char* id_a, char* id_b, char* layer) {
    _TriHNSWGraph_unlink_node_a = self->nodes.get(id_a);
    _TriHNSWGraph_unlink_node_b = self->nodes.get(id_b);
    if ((((!_TriHNSWGraph_unlink_node_a)) ? ((!_TriHNSWGraph_unlink_node_a)) : ((!_TriHNSWGraph_unlink_node_b)))) {
        return;
    }
    if ((layer == "local")) {
        _TriHNSWGraph_unlink_node_a.local_edges.discard(id_b);
        _TriHNSWGraph_unlink_node_b.local_edges.discard(id_a);
    }
    else {
        if ((layer == "meta")) {
            _TriHNSWGraph_unlink_node_a.meta_edges.discard(id_b);
            _TriHNSWGraph_unlink_node_b.meta_edges.discard(id_a);
        }
    }
}
static void TriHNSWGraph_spawn_actor(TriHNSWGraph* self, TriHNSWGraph actor_graph, char* target_node_id) {
    "\n        Core Object Model: UE5 SpawnActor equivalent.\n        Inserts a new actor graph organically into the main HNSW without breaking meta_edges.\n        ";
    target_node = self->nodes.get(target_node_id);
    if ((!target_node)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(str_concat("Target node ", itoa10(target_node_id)), " not found."));
        py_raise_str("ValueError", str_concat(str_concat("Target node ", itoa10(target_node_id)), " not found."));
    }
    {
        int n_id;
        int n_obj;
                int _dyi6 = 0;
        while (_dyi6 < 0) {
            self->nodes_n = drygon_dset_is(self->nodes_k, self->nodes_v, self->nodes_n, n_id, n_obj);
            _dyi6 = _dyi6 + 1;
        }
    }
    if (actor_graph.nodes) {
        root_id = actor_graph.nodes.keys()[0];
        TriHNSWGraph_link(self, target_node_id, root_id, "local");
        {
            int n_id;
            int _dyi7 = 0;
            while (_dyi7 < 0) {
                if ((n_id != root_id)) {
                    TriHNSWGraph_link(self, target_node_id, n_id, "meta");
                }
                _dyi7 = _dyi7 + 1;
            }
        }
    }
}
static int* TriHNSWGraph_get_neighbors(TriHNSWGraph* self, char* node_id, char* layer) {
    node = self->nodes.get(node_id);
    if ((!node)) {
        drygon_rl_n = 0;
        return drygon_rl;
    }
    return (((layer == "local")) ? (node.local_edges) : (node.meta_edges));
}
static char* TriHNSWGraph___repr__(TriHNSWGraph* self) {
    return str_concat(str_concat(str_concat(str_concat("TriHNSWGraph(id=", itoa10(self->graph_id)), ", nodes="), itoa10(drygon_bytes_len(self->nodes))), ")");
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {__slots__ = __slots___buf; }
    {avg_vec = avg_vec_buf; }
    {modulated_vals = modulated_vals_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    {sum_vec = sum_vec_buf; }
    {_dysq1 = _dysq1_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
