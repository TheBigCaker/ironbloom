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

int annotations(void) { return 0; }
int Dict(void) { return 0; }
int Any(void) { return 0; }
int List(void) { return 0; }
int Optional(void) { return 0; }
int Callable(void) { return 0; }
int TriHNSWNode(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int DragonRuntimeRegistry(void) { return 0; }
int scriptograph_execute_dragon_step(void) { return 0; }
int create_default_dragon_registry(void) { return 0; }
int CCPNativeDB(void) { return 0; }
int cb;
char* state_id;
int provider_name;
int new_res;

int iterable_n;
int* iterable;

char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* payload_k[DRYGON_SLOT_CAP];
int payload_v[DRYGON_SLOT_CAP];
int payload_n;
int payload_kk[DRYGON_SLOT_CAP];
char* mapping_k[DRYGON_SLOT_CAP];
char* mapping_v[DRYGON_SLOT_CAP];
int mapping_n;
int mapping_kk[DRYGON_SLOT_CAP];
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


static int AISMBlackboard_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct AISMBlackboard {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* data_k[DRYGON_SLOT_CAP];
    int data_v[DRYGON_SLOT_CAP];
    int data_n;
    char* subscribers_k[DRYGON_SLOT_CAP];
    int subscribers_v[DRYGON_SLOT_CAP];
    int subscribers_n;
    double last_updated;
} AISMBlackboard;
static AISMBlackboard _gcs0;
static AISMBlackboard _gct0;
static AISMBlackboard* _gt10(AISMBlackboard v) { _gcs0 = v; return &_gcs0; }
static AISMBlackboard* _gt20(AISMBlackboard v) { _gct0 = v; return &_gct0; }
static void AISMBlackboard___init__(AISMBlackboard* self) {
        self->data_n = 0;
        self->subscribers_n = 0;
    self->last_updated = 0.0;
}
static void AISMBlackboard_subscribe(AISMBlackboard* self, char* key, long callback) {
    if ((!0)) {
        self->subscribers_n = drygon_dset_is(self->subscribers_k, self->subscribers_v, self->subscribers_n, key, ((int[]){0}));
    }
    ((void)0);
}
static void AISMBlackboard_set(AISMBlackboard* self, char* key, long value) {
    self->data_n = drygon_dset_is(self->data_k, self->data_v, self->data_n, key, value);
    if (0) {
        {
            int cb;
            int _dyi1 = 0;
            while (_dyi1 < 0) {
                cb = drygon_dget_is(self->subscribers_k, self->subscribers_v, self->subscribers_n, key)[_dyi1];
                cb(key, value);
                _dyi1 = _dyi1 + 1;
            }
        }
    }
}
static int AISMBlackboard_get(AISMBlackboard* self, char* key, long default) {
    return self->data.get(key, default);
}
static char* AISMBlackboard___repr__(AISMBlackboard* self) {
    return str_concat(str_concat("<AISMBlackboard keys=", itoa10(self->data.keys())), ">");
}
static int AISM_Aizen_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct AISM_Aizen {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int node;
    int db;
    AISMBlackboard* blackboard;
    int registry;
    char* cognitive_cycle[64];
    int cognitive_cycle_n;
    char* state_k[DRYGON_SLOT_CAP];
    char* state_v[DRYGON_SLOT_CAP];
    int state_n;
} AISM_Aizen;
static AISM_Aizen _gcs1;
static AISM_Aizen _gct1;
static AISM_Aizen* _gt11(AISM_Aizen v) { _gcs1 = v; return &_gcs1; }
static AISM_Aizen* _gt21(AISM_Aizen v) { _gct1 = v; return &_gct1; }
static void AISM_Aizen___init__(AISM_Aizen* self, long node, long db) {
    self->node = node;
    self->db = db;
        _gcs0.data_n = 0;
    _gcs0.subscribers_n = 0;
    _gcs0.__dn = 0;
    AISMBlackboard___init__(&_gcs0);
    self->blackboard = &_gcs0;
    self->node.blackboard = self->blackboard;
    self->registry = DragonRuntimeRegistry(create_default_dragon_registry());
        self->cognitive_cycle_n = 0;
    self->cognitive_cycle[self->cognitive_cycle_n] = "SYMBOLIC";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "FUZZY";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "EXPERT";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "BAYESIAN";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "EVOLUTIONARY";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "GENERATOR";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "CNN";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "RL";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "MEMORY";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "TOOL";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "SANDBOX";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "SUBGRAPH";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "PLANNER";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "SENSOR";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "WORLD";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
    self->cognitive_cycle[self->cognitive_cycle_n] = "REASONER";
    self->cognitive_cycle_n = self->cognitive_cycle_n + 1;
        self->state_n = 0;
    self->state_k[self->state_n] = "graph_id";
    self->state_v[self->state_n] = str_concat("aizen-brain-", itoa10(node.node_id));
    self->state_n = self->state_n + 1;
    self->state_k[self->state_n] = "events";
    self->state_v[self->state_n] = drygon_ilrepr(((int[]){0}), 0);
    self->state_n = self->state_n + 1;
    self->state_k[self->state_n] = "status";
    self->state_v[self->state_n] = "idle";
    self->state_n = self->state_n + 1;
    self->state_k[self->state_n] = "active_node_id";
    self->state_v[self->state_n] = itoa10(NULL);
    self->state_n = self->state_n + 1;
    self->state_k[self->state_n] = "dragon_last_provider";
    self->state_v[self->state_n] = itoa10(NULL);
    self->state_n = self->state_n + 1;
}
static void AISM_Aizen_tick(AISM_Aizen* self, long current_resonance) {
    "\n        Executes one cycle of the true 8AISM symbolic loop.\n        ";
    AISMBlackboard_set(self->blackboard, "input_resonance", current_resonance);
    {
        char* state_id;
        int _dyi2 = 0;
        while (_dyi2 < self->cognitive_cycle_n) {
            state_id = self->cognitive_cycle[_dyi2];
            provider_name = AISM_Aizen__resolve_provider_for_state(self, state_id);
            payload_k[0] = "node_id";
            payload_v[0] = self->node.node_id;
            payload_kk[0] = 0;
            payload_k[1] = "resonance";
            payload_v[1] = self->node.resonance_vector.to_list();
            payload_kk[1] = 0;
            payload_k[2] = "blackboard";
            payload_v[2] = self->blackboard;
            payload_kk[2] = 0;
            payload_k[3] = "state";
            payload_v[3] = state_id;
            payload_kk[3] = 2;
            payload_n = 4;
            result = scriptograph_execute_dragon_step();
            if (0) {
                new_res = drygon_dgeta_is(result_k, result_v, result_n, "event")["output_resonance"];
                self->node.update_resonance(ResonanceVector12(new_res));
            }
            AISMBlackboard_set(self->blackboard, str_concat(str_concat("state_", state_id), "_out"), drygon_dgeta_is(result_k, result_v, result_n, "event").get("result"));
            _dyi2 = _dyi2 + 1;
        }
    }
}
static int AISM_Aizen__resolve_provider_for_state(AISM_Aizen* self, char* state_id) {
    mapping_k[0] = "SYMBOLIC";
    mapping_v[0] = "urokoma";
    mapping_kk[0] = 2;
    mapping_k[1] = "REASONER";
    mapping_v[1] = "urokoma";
    mapping_kk[1] = 2;
    mapping_k[2] = "WORLD";
    mapping_v[2] = "urokoma";
    mapping_kk[2] = 2;
    mapping_k[3] = "PLANNER";
    mapping_v[3] = "urokoma";
    mapping_kk[3] = 2;
    mapping_k[4] = "TOOL";
    mapping_v[4] = "urokoma";
    mapping_kk[4] = 2;
    mapping_k[5] = "SANDBOX";
    mapping_v[5] = "urokoma";
    mapping_kk[5] = 2;
    mapping_k[6] = "FUZZY";
    mapping_v[6] = "souryuu";
    mapping_kk[6] = 2;
    mapping_k[7] = "EXPERT";
    mapping_v[7] = "souryuu";
    mapping_kk[7] = 2;
    mapping_k[8] = "BAYESIAN";
    mapping_v[8] = "senryuu";
    mapping_kk[8] = 2;
    mapping_k[9] = "EVOLUTIONARY";
    mapping_v[9] = "senryuu";
    mapping_kk[9] = 2;
    mapping_k[10] = "GENERATOR";
    mapping_v[10] = "senryuu";
    mapping_kk[10] = 2;
    mapping_k[11] = "CNN";
    mapping_v[11] = "senryuu";
    mapping_kk[11] = 2;
    mapping_k[12] = "RL";
    mapping_v[12] = "senryuu";
    mapping_kk[12] = 2;
    mapping_k[13] = "MEMORY";
    mapping_v[13] = "ryujin";
    mapping_kk[13] = 2;
    mapping_k[14] = "SENSOR";
    mapping_v[14] = "ryujin";
    mapping_kk[14] = 2;
    mapping_k[15] = "SUBGRAPH";
    mapping_v[15] = "ryujin";
    mapping_kk[15] = 2;
    mapping_n = 16;
    return (drygon_dhas_s(mapping_k, mapping_n, state_id) ? drygon_dget_ss(mapping_k, mapping_v, mapping_n, state_id) : "souryuu");
}
static char* AISM_Aizen___repr__(AISM_Aizen* self) {
    return str_concat(str_concat(str_concat(str_concat("AISM_Aizen(node=", itoa10(self->node.node_id)), ", status="), itoa10(drygon_dget_ss(self->state_k, self->state_v, self->state_n, "status"))), ")");
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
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
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
