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
int List(void) { return 0; }
int Tuple(void) { return 0; }
int Dict(void) { return 0; }
int Any(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int voxel;
int vector;
int tension;
int gauge;
int matrix;
int i;
int res;

int iterable_n;
int* iterable;

double scale;

char* __slots___buf[DRYGON_SLOT_CAP]; static char* * __slots__ = __slots___buf;
static int __slots___cap = DRYGON_SLOT_CAP;
int __slots___n;
int voxels_buf[DRYGON_SLOT_CAP]; static int * voxels = voxels_buf;
static int voxels_cap = DRYGON_SLOT_CAP;
int voxels_n;
int resonance_vectors_buf[DRYGON_SLOT_CAP]; static int * resonance_vectors = resonance_vectors_buf;
static int resonance_vectors_cap = DRYGON_SLOT_CAP;
int resonance_vectors_n;
double spatial_buf[DRYGON_SLOT_CAP]; static double * spatial = spatial_buf;
static int spatial_cap = DRYGON_SLOT_CAP;
int spatial_n;
int energy_buf[DRYGON_SLOT_CAP]; static int * energy = energy_buf;
static int energy_cap = DRYGON_SLOT_CAP;
int energy_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* material_properties_k[DRYGON_SLOT_CAP];
int material_properties_v[DRYGON_SLOT_CAP];
int material_properties_n;
int material_properties_kk[DRYGON_SLOT_CAP];
char* props_k[DRYGON_SLOT_CAP];
double props_v[DRYGON_SLOT_CAP];
int props_n;
int props_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int matrix_k[DRYGON_SLOT_CAP];
double matrix_v[DRYGON_SLOT_CAP];
int matrix_n;
int matrix_kk[DRYGON_SLOT_CAP];


static int AcousticCompiler_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
static int AcousticCompiler___slots__ = 0;
typedef struct AcousticCompiler {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int __slots__;
    int target_resolution;
    char* material_library_k[DRYGON_SLOT_CAP];
    int material_library_v[DRYGON_SLOT_CAP];
    int material_library_n;
    char* peak_library_k[DRYGON_SLOT_CAP];
    int peak_library_v[DRYGON_SLOT_CAP];
    int peak_library_n;
} AcousticCompiler;
static AcousticCompiler _gcs0;
static AcousticCompiler _gct0;
static AcousticCompiler* _gt10(AcousticCompiler v) { _gcs0 = v; return &_gcs0; }
static AcousticCompiler* _gt20(AcousticCompiler v) { _gct0 = v; return &_gct0; }
static void AcousticCompiler___init__(AcousticCompiler* self, double target_resolution) {
    self->target_resolution = target_resolution;
        self->material_library_n = 0;
        self->peak_library_n = 0;
}
static int* AcousticCompiler_compile_asset(AcousticCompiler* self, long mesh_data, long material_properties) {
    "\n        Converts a mesh and its materials into a set of resonance vectors for TriHNSWNodes.\n        ";
        { int* _lcp = AcousticCompiler__voxelize(self, mesh_data); int _lcn = drygon_rl_n; if (_lcn > DRYGON_SLOT_CAP) _lcn = DRYGON_SLOT_CAP; int _lci; for (_lci = 0; _lci < _lcn; _lci++) voxels[_lci] = _lcp[_lci]; voxels_n = _lcn; }
        resonance_vectors_n = 0;
    {
        int voxel;
        int _dyi1 = 0;
        while (_dyi1 < voxels_n) {
            voxel = voxels[_dyi1];
            vector = AcousticCompiler__map_to_resonance(self, voxel, material_properties);
            if (resonance_vectors_n >= resonance_vectors_cap) { resonance_vectors = (void*)drygon_slot_grow((void*)resonance_vectors, &resonance_vectors_cap, resonance_vectors_n + 1, (int)sizeof(*resonance_vectors)); }
            resonance_vectors[resonance_vectors_n] = vector;
            resonance_vectors_n = resonance_vectors_n + 1;
            _dyi1 = _dyi1 + 1;
        }
    }
    drygon_rl_n = resonance_vectors_n;
    int _drlc = 0;
    while (_drlc < resonance_vectors_n) { drygon_rl[_drlc] = resonance_vectors[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
static int* AcousticCompiler__voxelize(AcousticCompiler* self, long mesh_data) {
    "\n        Simulates converting a mesh into a point cloud of HNSW nodes.\n        ";
    drygon_rl_n = 8;
    drygon_rl[0] = ((int[]){0.0, 0.0, 0.0});
    drygon_rl[1] = ((int[]){1.0, 0.0, 0.0});
    drygon_rl[2] = ((int[]){0.0, 1.0, 0.0});
    drygon_rl[3] = ((int[]){0.0, 0.0, 1.0});
    drygon_rl[4] = ((int[]){1.0, 1.0, 0.0});
    drygon_rl[5] = ((int[]){1.0, 0.0, 1.0});
    drygon_rl[6] = ((int[]){0.0, 1.0, 1.0});
    drygon_rl[7] = ((int[]){1.0, 1.0, 1.0});
    return drygon_rl;
}
static int AcousticCompiler__map_to_resonance(AcousticCompiler* self, int* voxel, char** props_k, double* props_v, int props_n) {
    if (1 > spatial_cap) { spatial = (void*)drygon_slot_grow((void*)spatial, &spatial_cap, 1, (int)sizeof(*spatial)); }
    spatial[0] = (voxel[0]) + 0.0;
    if (2 > spatial_cap) { spatial = (void*)drygon_slot_grow((void*)spatial, &spatial_cap, 2, (int)sizeof(*spatial)); }
    spatial[1] = (voxel[1]) + 0.0;
    if (3 > spatial_cap) { spatial = (void*)drygon_slot_grow((void*)spatial, &spatial_cap, 3, (int)sizeof(*spatial)); }
    spatial[2] = (voxel[2]) + 0.0;
    if (4 > spatial_cap) { spatial = (void*)drygon_slot_grow((void*)spatial, &spatial_cap, 4, (int)sizeof(*spatial)); }
    spatial[3] = 0.0;
    if (5 > spatial_cap) { spatial = (void*)drygon_slot_grow((void*)spatial, &spatial_cap, 5, (int)sizeof(*spatial)); }
    spatial[4] = 0.0;
    if (6 > spatial_cap) { spatial = (void*)drygon_slot_grow((void*)spatial, &spatial_cap, 6, (int)sizeof(*spatial)); }
    spatial[5] = 0.0;
    spatial_n = 6;
    if (1 > energy_cap) { energy = (void*)drygon_slot_grow((void*)energy, &energy_cap, 1, (int)sizeof(*energy)); }
    energy[0] = (drygon_dhas_s(props_k, props_n, "conductivity") ? drygon_dget_ds(props_k, props_v, props_n, "conductivity") : 0.1);
    if (2 > energy_cap) { energy = (void*)drygon_slot_grow((void*)energy, &energy_cap, 2, (int)sizeof(*energy)); }
    energy[1] = (drygon_dhas_s(props_k, props_n, "density") ? drygon_dget_ds(props_k, props_v, props_n, "density") : 1.0);
    if (3 > energy_cap) { energy = (void*)drygon_slot_grow((void*)energy, &energy_cap, 3, (int)sizeof(*energy)); }
    energy[2] = (drygon_dhas_s(props_k, props_n, "thermal_cap") ? drygon_dget_ds(props_k, props_v, props_n, "thermal_cap") : 0.5);
    if (4 > energy_cap) { energy = (void*)drygon_slot_grow((void*)energy, &energy_cap, 4, (int)sizeof(*energy)); }
    energy[3] = (drygon_dhas_s(props_k, props_n, "mass") ? drygon_dget_ds(props_k, props_v, props_n, "mass") : 1.0);
    if (5 > energy_cap) { energy = (void*)drygon_slot_grow((void*)energy, &energy_cap, 5, (int)sizeof(*energy)); }
    energy[4] = (drygon_dhas_s(props_k, props_n, "viscosity") ? drygon_dget_ds(props_k, props_v, props_n, "viscosity") : 0.1);
    if (6 > energy_cap) { energy = (void*)drygon_slot_grow((void*)energy, &energy_cap, 6, (int)sizeof(*energy)); }
    energy[5] = (drygon_dhas_s(props_k, props_n, "spin") ? drygon_dget_ds(props_k, props_v, props_n, "spin") : 0.0);
    energy_n = 6;
    return ResonanceVector12((spatial + energy));
}
static int AcousticCompiler_generate_material_matrix(AcousticCompiler* self, char* material_id, char** props_k, double* props_v, int props_n, long peak_res) {
    "\n        Generates a specific 12x12 anisotropic interaction matrix and defines harmonic peaks.\n        ";
    tension = (drygon_dhas_s(props_k, props_n, "tension") ? drygon_dget_ds(props_k, props_v, props_n, "tension") : 1.0);
    gauge = (drygon_dhas_s(props_k, props_n, "gauge") ? drygon_dget_ds(props_k, props_v, props_n, "gauge") : 1.0);
    matrix = ((int)drygon_alloc(256));
    for (i = (0 - 1); ((i + 1) < 12); i = i) {
        i = i + 1;
        scale = ((tension * gauge) * (1.0 + (drygon_dhas_s(props_k, props_n, str_concat(str_concat("string_", itoa10(i)), "_modifier")) ? drygon_dget_ds(props_k, props_v, props_n, str_concat(str_concat("string_", itoa10(i)), "_modifier")) : 0.0)));
        matrix[(((long long)(i) * (long long)(12)) + i)] = scale;
    }
    res = array("f", matrix);
    self->material_library_n = drygon_dset_is(self->material_library_k, self->material_library_v, self->material_library_n, material_id, res);
    if (peak_res) {
        self->peak_library_n = drygon_dset_is(self->peak_library_k, self->peak_library_v, self->peak_library_n, material_id, peak_res);
    }
    return res;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {__slots__ = __slots___buf; }
    {voxels = voxels_buf; }
    {resonance_vectors = resonance_vectors_buf; }
    {spatial = spatial_buf; }
    {energy = energy_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
