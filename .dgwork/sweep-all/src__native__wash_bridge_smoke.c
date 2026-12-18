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
char* nm;
int _Path_suffixes_n;
int dot;
int _Path_suffixes_i;
int start;
int _Path_parts_n;
int _Path_parts_i;
int _Path_iterdir_i;
int _Path_glob_i;
int _Path_rglob_i;
int ROOT;
int EXPECTED_ABI;
int STRINGS;
int _run;
int spec;
int module;
int c;
int rng;
int vals;
int _;
int _wash_points_checks_lib;
int w;
int h;
int n_points;
int _wash_points_checks_xyz;
int _wash_points_checks_rgb_in;
int _wash_points_checks_i;
int _wash_points_checks_rc;
int frame;
int _wash_points_checks_stats;
int rc2;
int frame2;
int stats2;
int rc_bad;
int _wash_points_scaling_lib;
int _wash_points_scaling_xyz;
int _wash_points_scaling_rgb_in;
int _wash_points_scaling_i;
int _wash_points_scaling_out;
int _wash_points_scaling_stats;
int _wash_points_scaling_rc;
int _wash_points_scaled_lib;
int iw;
int ih;
int ow;
int oh;
int _wash_points_scaled_xyz;
int _wash_points_scaled_rgb_in;
int _wash_points_scaled_i;
int _wash_points_scaled_out;
int _wash_points_scaled_stats;
int _wash_points_scaled_rc;
int _wash_points_scaled_frame;
int same;
int y;
int x;
int i0;
int base;
int base_stats;
int sx;
int sy;
int base_b;
int out_b;
int exact;
char* want;
int dy;
int row;
int dx;
int _output_stage_checks_lib;
int cfg;
int _output_stage_checks_xyz;
int _output_stage_checks_rgb_in;
int _output_stage_checks_i;
int dim;
int bright;
int flat;
int halo;
int smooth_flat;
int smooth_dither;
char* b;
int _splat_budget_checks_lib;
int _splat_budget_checks_xyz;
int _splat_budget_checks_rgb_in;
int _splat_budget_checks_i;
int _splat_budget_checks_out;
int _splat_budget_checks_stats;
char* _splat_budget_checks_prev;
int budget;
int _splat_budget_checks_rc;
int _splat_budget_checks_frame;
int _wash_points_cam_lib;
int n;
int _wash_points_cam_xyz;
int _wash_points_cam_rgb_in;
int _wash_points_cam_i;
int cam;
int tgt;
int _wash_points_cam_rc;
int _wash_points_cam_stats;
int ms;
int rc_small;
int small;
int rc_big;
int big;
int rc4;
int f4;
int st4;
int rc10;
int f10;
int st10;
int want4;
int want10;
int f_lo;
int f_hi;
int f_thin;
int f_thick;
int rc_d;
int f_d;
int st_d;
int f_def;
int st_def;
int bind;
int width;
int height;
int n_nodes;
int field;
int first;
int rgb;
int stats;
int peak;
int second;
char* _main_prev;
int single;
int many;
int empty;
int high;
int _wash_points_checks_out;
int _output_stage_checks_out;
int _output_stage_checks_stats;
int radii;
int _wash_points_cam_out;

int iterable_n;
int* iterable;

double _wash_points_checks_a;
double _wash_points_scaling_a;
double _wash_points_scaling_r;
double _wash_points_scaled_a;
double _output_stage_checks_a;
double z;
double _splat_budget_checks_r;
double _splat_budget_checks_a;
double _wash_points_cam_a;
double exposure;
double threshold;
double amount;
double energy;
double BINDING;

char* _Path_suffixes_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_suffixes_out = _Path_suffixes_out_buf;
static int _Path_suffixes_out_cap = DRYGON_SLOT_CAP;
int _Path_suffixes_out_n;
char* _Path_parts_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_parts_out = _Path_parts_out_buf;
static int _Path_parts_out_cap = DRYGON_SLOT_CAP;
int _Path_parts_out_n;
char* _Path_iterdir_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_iterdir_out = _Path_iterdir_out_buf;
static int _Path_iterdir_out_cap = DRYGON_SLOT_CAP;
int _Path_iterdir_out_n;
char* _Path_glob_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_glob_out = _Path_glob_out_buf;
static int _Path_glob_out_cap = DRYGON_SLOT_CAP;
int _Path_glob_out_n;
char* _Path_rglob_out_buf[DRYGON_SLOT_CAP]; static char* * _Path_rglob_out = _Path_rglob_out_buf;
static int _Path_rglob_out_cap = DRYGON_SLOT_CAP;
int _Path_rglob_out_n;
int _failures_buf[DRYGON_SLOT_CAP]; static int * _failures = _failures_buf;
static int _failures_cap = DRYGON_SLOT_CAP;
int _failures_n;
int defaults_buf[DRYGON_SLOT_CAP]; static int * defaults = defaults_buf;
static int defaults_cap = DRYGON_SLOT_CAP;
int defaults_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _Path_iterdir_parts_buf[DRYGON_SLOT_CAP]; static char* * _Path_iterdir_parts = _Path_iterdir_parts_buf;
static int _Path_iterdir_parts_cap = DRYGON_SLOT_CAP;
int _Path_iterdir_parts_n;
char* _Path_glob_parts_buf[DRYGON_SLOT_CAP]; static char* * _Path_glob_parts = _Path_glob_parts_buf;
static int _Path_glob_parts_cap = DRYGON_SLOT_CAP;
int _Path_glob_parts_n;
char* _Path_rglob_parts_buf[DRYGON_SLOT_CAP]; static char* * _Path_rglob_parts = _Path_rglob_parts_buf;
static int _Path_rglob_parts_cap = DRYGON_SLOT_CAP;
int _Path_rglob_parts_n;

char* pts_k[DRYGON_SLOT_CAP];
char* pts_v[DRYGON_SLOT_CAP];
int pts_n;
int pts_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _wash_points_checks_xyz_k[DRYGON_SLOT_CAP];
double _wash_points_checks_xyz_v[DRYGON_SLOT_CAP];
int _wash_points_checks_xyz_n;
int _wash_points_checks_xyz_kk[DRYGON_SLOT_CAP];
int _wash_points_checks_rgb_in_k[DRYGON_SLOT_CAP];
double _wash_points_checks_rgb_in_v[DRYGON_SLOT_CAP];
int _wash_points_checks_rgb_in_n;
int _wash_points_checks_rgb_in_kk[DRYGON_SLOT_CAP];
int _wash_points_scaling_xyz_k[DRYGON_SLOT_CAP];
double _wash_points_scaling_xyz_v[DRYGON_SLOT_CAP];
int _wash_points_scaling_xyz_n;
int _wash_points_scaling_xyz_kk[DRYGON_SLOT_CAP];
int _wash_points_scaling_rgb_in_k[DRYGON_SLOT_CAP];
double _wash_points_scaling_rgb_in_v[DRYGON_SLOT_CAP];
int _wash_points_scaling_rgb_in_n;
int _wash_points_scaling_rgb_in_kk[DRYGON_SLOT_CAP];
int _wash_points_scaled_xyz_k[DRYGON_SLOT_CAP];
double _wash_points_scaled_xyz_v[DRYGON_SLOT_CAP];
int _wash_points_scaled_xyz_n;
int _wash_points_scaled_xyz_kk[DRYGON_SLOT_CAP];
int _wash_points_scaled_rgb_in_k[DRYGON_SLOT_CAP];
double _wash_points_scaled_rgb_in_v[DRYGON_SLOT_CAP];
int _wash_points_scaled_rgb_in_n;
int _wash_points_scaled_rgb_in_kk[DRYGON_SLOT_CAP];
int _output_stage_checks_xyz_k[DRYGON_SLOT_CAP];
double _output_stage_checks_xyz_v[DRYGON_SLOT_CAP];
int _output_stage_checks_xyz_n;
int _output_stage_checks_xyz_kk[DRYGON_SLOT_CAP];
int _output_stage_checks_rgb_in_k[DRYGON_SLOT_CAP];
double _output_stage_checks_rgb_in_v[DRYGON_SLOT_CAP];
int _output_stage_checks_rgb_in_n;
int _output_stage_checks_rgb_in_kk[DRYGON_SLOT_CAP];
int _dycp1_k[DRYGON_SLOT_CAP];
double _dycp1_v[DRYGON_SLOT_CAP];
int _dycp1_n;
int _dycp1_kk[DRYGON_SLOT_CAP];
int _splat_budget_checks_xyz_k[DRYGON_SLOT_CAP];
double _splat_budget_checks_xyz_v[DRYGON_SLOT_CAP];
int _splat_budget_checks_xyz_n;
int _splat_budget_checks_xyz_kk[DRYGON_SLOT_CAP];
int _splat_budget_checks_rgb_in_k[DRYGON_SLOT_CAP];
double _splat_budget_checks_rgb_in_v[DRYGON_SLOT_CAP];
int _splat_budget_checks_rgb_in_n;
int _splat_budget_checks_rgb_in_kk[DRYGON_SLOT_CAP];
int _wash_points_cam_xyz_k[DRYGON_SLOT_CAP];
double _wash_points_cam_xyz_v[DRYGON_SLOT_CAP];
int _wash_points_cam_xyz_n;
int _wash_points_cam_xyz_kk[DRYGON_SLOT_CAP];
int _wash_points_cam_rgb_in_k[DRYGON_SLOT_CAP];
double _wash_points_cam_rgb_in_v[DRYGON_SLOT_CAP];
int _wash_points_cam_rgb_in_n;
int _wash_points_cam_rgb_in_kk[DRYGON_SLOT_CAP];


double _dylit0[3];

static int Path_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Path {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* _s;
} Path;
static Path _gcs0;
static Path _gct0;
static Path* _gt10(Path v) { _gcs0 = v; return &_gcs0; }
static Path* _gt20(Path v) { _gct0 = v; return &_gct0; }
static void Path___init__(Path* self, char* s) {
    if (drygon_streq(s, "")) {
        self->_s = ".";
    }
    else {
        self->_s = s;
    }
}
static char* Path___str__(Path* self) {
    return self->_s;
}
static char* Path___repr__(Path* self) {
    return self->_s;
}
static char* Path___fspath__(Path* self) {
    return self->_s;
}
static int Path___hash__(Path* self) {
    return drygon_path_len(self->_s);
}
static int Path___eq__(Path* self, Path* o) {
    return drygon_streq(self->_s, o->_s);
}
static int Path___ne__(Path* self, Path* o) {
    return (drygon_streq(self->_s, o->_s) == 0);
}
static Path  Path___truediv__(Path* self, char* o) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(self->_s, o));
    return __ret;
}
static Path  Path___rtruediv__(Path* self, char* o) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(o, self->_s));
    return __ret;
}
static char* Path_name(Path* self) {
    return drygon_path_name(self->_s);
}
static char* Path_stem(Path* self) {
    return drygon_path_stem(self->_s);
}
static char* Path_suffix(Path* self) {
    return drygon_path_suffix(self->_s);
}
static char** Path_suffixes(Path* self) {
        _Path_suffixes_out_n = 0;
    nm = self->_s;
    _Path_suffixes_n = drygon_path_len(drygon_path_name(nm));
    dot = (0 - 1);
    _Path_suffixes_i = 1;
    while ((_Path_suffixes_i < _Path_suffixes_n)) {
        if ((dot < 0)) {
            if (drygon_path_charis(drygon_path_name(nm), _Path_suffixes_i, 46)) {
                dot = _Path_suffixes_i;
            }
        }
        _Path_suffixes_i = (_Path_suffixes_i + 1);
    }
    if ((dot >= 0)) {
        start = dot;
        _Path_suffixes_i = (dot + 1);
        while ((_Path_suffixes_i <= _Path_suffixes_n)) {
            if ((_Path_suffixes_i == _Path_suffixes_n)) {
                if (_Path_suffixes_out_n >= _Path_suffixes_out_cap) { _Path_suffixes_out = (void*)drygon_slot_grow((void*)_Path_suffixes_out, &_Path_suffixes_out_cap, _Path_suffixes_out_n + 1, (int)sizeof(*_Path_suffixes_out)); }
                _Path_suffixes_out[_Path_suffixes_out_n] = str_concat(".", drygon_path_sub(drygon_path_name(nm), (start + 1), _Path_suffixes_i));
                _Path_suffixes_out_n = _Path_suffixes_out_n + 1;
            }
            else {
                if (drygon_path_charis(drygon_path_name(nm), _Path_suffixes_i, 46)) {
                    if (_Path_suffixes_out_n >= _Path_suffixes_out_cap) { _Path_suffixes_out = (void*)drygon_slot_grow((void*)_Path_suffixes_out, &_Path_suffixes_out_cap, _Path_suffixes_out_n + 1, (int)sizeof(*_Path_suffixes_out)); }
                    _Path_suffixes_out[_Path_suffixes_out_n] = str_concat(".", drygon_path_sub(drygon_path_name(nm), (start + 1), _Path_suffixes_i));
                    _Path_suffixes_out_n = _Path_suffixes_out_n + 1;
                    start = _Path_suffixes_i;
                }
            }
            _Path_suffixes_i = (_Path_suffixes_i + 1);
        }
    }
    drygon_rls_n = _Path_suffixes_out_n;
    int _drlc = 0;
    while (_drlc < _Path_suffixes_out_n) { drygon_rls[_drlc] = _Path_suffixes_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static Path  Path_parent(Path* self) {
    Path __ret;
    Path___init__(&__ret, drygon_path_parent(self->_s));
    return __ret;
}
static char** Path_parts(Path* self) {
        _Path_parts_out_n = 0;
    _Path_parts_n = drygon_path_nparts(self->_s);
    _Path_parts_i = 0;
    while ((_Path_parts_i < _Path_parts_n)) {
        if (_Path_parts_out_n >= _Path_parts_out_cap) { _Path_parts_out = (void*)drygon_slot_grow((void*)_Path_parts_out, &_Path_parts_out_cap, _Path_parts_out_n + 1, (int)sizeof(*_Path_parts_out)); }
        _Path_parts_out[_Path_parts_out_n] = drygon_path_part(self->_s, _Path_parts_i);
        _Path_parts_out_n = _Path_parts_out_n + 1;
        _Path_parts_i = (_Path_parts_i + 1);
    }
    drygon_rls_n = _Path_parts_out_n;
    int _drlc = 0;
    while (_drlc < _Path_parts_out_n) { drygon_rls[_drlc] = _Path_parts_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static char* Path_as_posix(Path* self) {
    return self->_s;
}
static int Path_is_absolute(Path* self) {
    return drygon_path_isabs(self->_s);
}
static int Path_exists(Path* self) {
    return drygon_fs_exists(self->_s);
}
static int Path_is_dir(Path* self) {
    return drygon_fs_isdir(self->_s);
}
static int Path_is_file(Path* self) {
    return drygon_fs_isfile(self->_s);
}
static int Path_is_symlink(Path* self) {
    return drygon_fs_islink(self->_s);
}
static Path  Path_absolute(Path* self) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(drygon_fs_getcwd(), self->_s));
    return __ret;
}
static Path  Path_resolve(Path* self) {
    Path __ret;
    Path___init__(&__ret, drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), self->_s)));
    return __ret;
}
static char** Path_iterdir(Path* self) {
        _Path_iterdir_out_n = 0;
    { char** _sl1 = drygon_splitlines(drygon_fs_listdir(self->_s)); _Path_iterdir_parts_n = drygon_nlines_; int _si1; for (_si1 = 0; _si1 < _Path_iterdir_parts_n; _si1++) _Path_iterdir_parts[_si1] = _sl1[_si1]; }
        _Path_iterdir_i = 0;
    while ((_Path_iterdir_i < drygon_nlines_)) {
        if (_Path_iterdir_out_n >= _Path_iterdir_out_cap) { _Path_iterdir_out = (void*)drygon_slot_grow((void*)_Path_iterdir_out, &_Path_iterdir_out_cap, _Path_iterdir_out_n + 1, (int)sizeof(*_Path_iterdir_out)); }
        _Path_iterdir_out[_Path_iterdir_out_n] = drygon_path_join(self->_s, _Path_iterdir_parts[(_Path_iterdir_i) < 0 ? _Path_iterdir_parts_n + (_Path_iterdir_i) : (_Path_iterdir_i)]);
        _Path_iterdir_out_n = _Path_iterdir_out_n + 1;
        _Path_iterdir_i = (_Path_iterdir_i + 1);
    }
    drygon_rls_n = _Path_iterdir_out_n;
    int _drlc = 0;
    while (_drlc < _Path_iterdir_out_n) { drygon_rls[_drlc] = _Path_iterdir_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static char** Path_glob(Path* self, char* pat) {
        _Path_glob_out_n = 0;
    { char** _sl2 = drygon_splitlines(drygon_fs_glob(self->_s, pat)); _Path_glob_parts_n = drygon_nlines_; int _si2; for (_si2 = 0; _si2 < _Path_glob_parts_n; _si2++) _Path_glob_parts[_si2] = _sl2[_si2]; }
        _Path_glob_i = 0;
    while ((_Path_glob_i < drygon_nlines_)) {
        if (_Path_glob_out_n >= _Path_glob_out_cap) { _Path_glob_out = (void*)drygon_slot_grow((void*)_Path_glob_out, &_Path_glob_out_cap, _Path_glob_out_n + 1, (int)sizeof(*_Path_glob_out)); }
        _Path_glob_out[_Path_glob_out_n] = drygon_path_join("", _Path_glob_parts[(_Path_glob_i) < 0 ? _Path_glob_parts_n + (_Path_glob_i) : (_Path_glob_i)]);
        _Path_glob_out_n = _Path_glob_out_n + 1;
        _Path_glob_i = (_Path_glob_i + 1);
    }
    drygon_rls_n = _Path_glob_out_n;
    int _drlc = 0;
    while (_drlc < _Path_glob_out_n) { drygon_rls[_drlc] = _Path_glob_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static char** Path_rglob(Path* self, char* pat) {
        _Path_rglob_out_n = 0;
    { char** _sl3 = drygon_splitlines(drygon_fs_rglob(self->_s, pat)); _Path_rglob_parts_n = drygon_nlines_; int _si3; for (_si3 = 0; _si3 < _Path_rglob_parts_n; _si3++) _Path_rglob_parts[_si3] = _sl3[_si3]; }
        _Path_rglob_i = 0;
    while ((_Path_rglob_i < drygon_nlines_)) {
        if (_Path_rglob_out_n >= _Path_rglob_out_cap) { _Path_rglob_out = (void*)drygon_slot_grow((void*)_Path_rglob_out, &_Path_rglob_out_cap, _Path_rglob_out_n + 1, (int)sizeof(*_Path_rglob_out)); }
        _Path_rglob_out[_Path_rglob_out_n] = drygon_path_join("", _Path_rglob_parts[(_Path_rglob_i) < 0 ? _Path_rglob_parts_n + (_Path_rglob_i) : (_Path_rglob_i)]);
        _Path_rglob_out_n = _Path_rglob_out_n + 1;
        _Path_rglob_i = (_Path_rglob_i + 1);
    }
    drygon_rls_n = _Path_rglob_out_n;
    int _drlc = 0;
    while (_drlc < _Path_rglob_out_n) { drygon_rls[_drlc] = _Path_rglob_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
static int Path_mkdir(Path* self) {
    return drygon_fs_mkdir(self->_s);
}
static int Path_mkdirp(Path* self) {
    return drygon_fs_mkdirp(self->_s);
}
static int Path_rmdir(Path* self) {
    return drygon_fs_rmdir(self->_s);
}
static int Path_unlink(Path* self) {
    return drygon_fs_unlink(self->_s);
}
static int Path_touch(Path* self) {
    return drygon_fs_write(self->_s, "");
}
static int Path_rename(Path* self, char* o) {
    return drygon_fs_rename(self->_s, o);
}
static int Path_stat_size(Path* self) {
    return drygon_fs_size(self->_s);
}
static int Path_write_text(Path* self, char* data) {
    return drygon_fs_write(self->_s, data);
}
static int Path_write_bytes(Path* self, char* data) {
    return drygon_fs_write(self->_s, data);
}
static char* Path_read_text(Path* self) {
    return drygon_fs_read(self->_s);
}
static char* Path_read_bytes(Path* self) {
    return drygon_fs_read(self->_s);
}
static Path  Path_with_suffix(Path* self, char* sfx) {
    Path __ret;
    Path___init__(&__ret, drygon_path_with_suffix(self->_s, sfx));
    return __ret;
}
static Path  Path_with_name(Path* self, char* nm) {
    Path __ret;
    Path___init__(&__ret, drygon_path_with_name(self->_s, nm));
    return __ret;
}
static Path  Path_joinpath(Path* self, char* a, char* b) {
    Path __ret;
    Path___init__(&__ret, drygon_path_join(drygon_path_join(self->_s, a), b));
    return __ret;
}
int check(char* name, int ok, char* detail) {
    _run += 1;
    printf("%s\n", str_concat(str_concat(((ok) ? ("  [PASS] ") : ("  [FAIL] ")), name), ((((drygon_slen(detail) != 0) ? ((!ok)) : (detail))) ? (str_concat(" -- ", detail)) : (""))));
    if ((!ok)) {
        if (_failures_n >= _failures_cap) { _failures = (void*)drygon_slot_grow((void*)_failures, &_failures_cap, _failures_n + 1, (int)sizeof(*_failures)); }
        _failures[_failures_n] = name;
        _failures_n = _failures_n + 1;
    }
    return ok;
}
int load_binding(void) {
    spec = importlib.util.spec_from_file_location("wave_wash_native_smoke", BINDING);
    module = importlib.util.module_from_spec(spec);
    spec.loader.exec_module(module);
    return module;
}
int uniform_frame(char* rgb) {
    "True when every pixel is the same colour -- a sky-only frame.\n\n    A wash that draws nothing is NOT a black buffer: the framebuffer resolves to\n    the scene's sky colour first, so the check is uniformity, not zeroes.\n    ";
    return (((drygon_bytes_len(rgb) >= 3)) ? ((rgb == (bytes(drygon_substr(rgb, 0, 3)) * drygon_floordiv(drygon_bytes_len(rgb), 3)))) : ((drygon_bytes_len(rgb) >= 3)));
}
int uniform_frame__0(int rgb) {
    "True when every pixel is the same colour -- a sky-only frame.\n\n    A wash that draws nothing is NOT a black buffer: the framebuffer resolves to\n    the scene's sky colour first, so the check is uniformity, not zeroes.\n    ";
    return (((drygon_bytes_len(rgb) >= 3)) ? ((rgb == (bytes(drygon_substr(rgb, 0, 3)) * drygon_floordiv(drygon_bytes_len(rgb), 3)))) : ((drygon_bytes_len(rgb) >= 3)));
}
int near_uniform(char* rgb, int tol) {
    "True when every CHANNEL is within `tol` of every other sample.\n\n    With dither on, a frame with nothing drawn is still a sky frame -- but each\n    byte alternates by one step, which is the point of the dither. Uniform to one\n    8-bit step per channel is the honest form of \"the wash drew nothing\"; the\n    channels themselves are the sky colour and differ from each other.\n    ";
    if ((drygon_bytes_len(rgb) < 3)) {
        return 0;
    }
            _dycp0_n = 0;
    for (c = 0; (c < 3); c += 1) {
        _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = ((drygon_maxstr(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0), drygon_slen(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0))) - drygon_minstr(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0), drygon_slen(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0)))) <= tol);
        _dycp0_n = (_dycp0_n + 1);
    }
    return drygon_all_int(_dycp0, _dycp0_n);
}
int near_uniform__0(int rgb, int tol) {
    "True when every CHANNEL is within `tol` of every other sample.\n\n    With dither on, a frame with nothing drawn is still a sky frame -- but each\n    byte alternates by one step, which is the point of the dither. Uniform to one\n    8-bit step per channel is the honest form of \"the wash drew nothing\"; the\n    channels themselves are the sky colour and differ from each other.\n    ";
    if ((drygon_bytes_len(rgb) < 3)) {
        return 0;
    }
            _dycp0_n = 0;
    for (c = 0; (c < 3); c += 1) {
        _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = ((drygon_maxstr(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0), drygon_slen(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0))) - drygon_minstr(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0), drygon_slen(drygon_substr_step(rgb, c, 2147483647, 3, 1, 0)))) <= tol);
        _dycp0_n = (_dycp0_n + 1);
    }
    return drygon_all_int(_dycp0, _dycp0_n);
}
int probe_field(int n_nodes, int seed) {
    rng = random.Random(seed);
    vals = darr_new0("f");
    for (_ = (0 - 1); ((_ + 1) < n_nodes); _ = _) {
        _ = _ + 1;
        for (_ = (0 - 1); ((_ + 1) < STRINGS); _ = _) {
            _ = _ + 1;
            vals.append(rng.uniform((- 1.0), 1.0));
        }
    }
    return vals;
}
double wash_points_checks(double bind) {
    "hnswge_wash_points -- the other export the peak fix touched.\n\n    The binding has no wrapper for this one (the engine renders fields, not point\n    clouds), so the test calls the C symbol directly. It resolves RGB8 through the\n    same fb_resolve_rgba, i.e. w*h*3 bytes, and reports the same five stats.\n    ";
    _wash_points_checks_lib = bind._load();
    _wash_points_checks_lib.hnswge_wash_points.restype = ctypes.c_int;
    _wash_points_checks_lib.hnswge_wash_points.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
        w = 128;
    h = 72;
    n_points = 12;
    _wash_points_checks_xyz = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    _wash_points_checks_rgb_in = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    for (_wash_points_checks_i = (0 - 1); ((_wash_points_checks_i + 1) < n_points); _wash_points_checks_i = _wash_points_checks_i) {
        _wash_points_checks_i = _wash_points_checks_i + 1;
        _wash_points_checks_a = drygon_pdiv((double)(((2.0 * 3.141592653589793) * _wash_points_checks_i)), (double)(n_points));
        _wash_points_checks_xyz[(((long long)(_wash_points_checks_i) * (long long)(3)) + 0)] = (0.9 * drygon_m_cos(_wash_points_checks_a));
        _wash_points_checks_xyz[(((long long)(_wash_points_checks_i) * (long long)(3)) + 1)] = (0.9 * drygon_m_sin(_wash_points_checks_a));
        _wash_points_checks_xyz[(((long long)(_wash_points_checks_i) * (long long)(3)) + 2)] = (0.25 * drygon_m_sin((3.0 * _wash_points_checks_a)));
        _wash_points_checks_rgb_in[(((long long)(_wash_points_checks_i) * (long long)(3)) + 0)] = (0.5 + (0.5 * drygon_m_cos(_wash_points_checks_a)));
        _wash_points_checks_rgb_in[(((long long)(_wash_points_checks_i) * (long long)(3)) + 1)] = (0.5 + (0.5 * drygon_m_sin(_wash_points_checks_a)));
        _wash_points_checks_rgb_in[(((long long)(_wash_points_checks_i) * (long long)(3)) + 2)] = (0.5 + (0.25 * drygon_m_cos((2.0 * _wash_points_checks_a))));
    }
    drygon_rl_n = drygon_rl_n;
    int* _tup4 = call(_wash_points_checks_xyz, _wash_points_checks_rgb_in, n_points, w, h);
    _wash_points_checks_rc = _tup4[0];
    frame = _tup4[1];
    _wash_points_checks_stats = _tup4[2];
    if ((!check("wash_points returns 0", (_wash_points_checks_rc == 0), drygon_pfmt("rc=%d", 0, _wash_points_checks_rc, 0, 0, 0, 0, 0)))) {
        return;
    }
    check("wash_points rgb buffer is w*h*3 bytes", (drygon_bytes_len(frame) == ((long long)((w * h)) * (long long)(3))), drygon_pfmt("got %d, want %d", 0, drygon_bytes_len(frame), ((long long)((w * h)) * (long long)(3)), 0, 0, 0, 0));
    check("wash_points drew something", (!uniform_frame__0(frame)), "");
    pts_k[0] = "prims";
    pts_v[0] = itoa10(_wash_points_checks_stats[0]);
    pts_kk[0] = 0;
    pts_k[1] = "taps";
    pts_v[1] = itoa10(_wash_points_checks_stats[1]);
    pts_kk[1] = 0;
    pts_k[2] = "splats";
    pts_v[2] = itoa10(_wash_points_checks_stats[2]);
    pts_kk[2] = 0;
    pts_k[3] = "pixels";
    pts_v[3] = itoa10(_wash_points_checks_stats[3]);
    pts_kk[3] = 0;
    pts_k[4] = "peak";
    pts_v[4] = ftoa(drygon_dbits(drygon_pdiv((double)(_wash_points_checks_stats[4]), (double)(1000000.0))));
    pts_kk[4] = 1;
    pts_k[5] = "dropped";
    pts_v[5] = itoa10(_wash_points_checks_stats[5]);
    pts_kk[5] = 0;
    pts_n = 6;
    check("wash_points every point became a primitive", (drygon_dgeta_ss(pts_k, pts_v, pts_n, "prims") == n_points), drygon_pfmt("got %r", 2, (long)(drygon_dgeta_ss(pts_k, pts_v, pts_n, "prims")), 0, 0, 0, 0, 0));
    check("wash_points drops nothing", (drygon_atof_num(drygon_dgeta_ss(pts_k, pts_v, pts_n, "dropped")) == 0), drygon_pfmt("got %r", 2, (long)(drygon_dgeta_ss(pts_k, pts_v, pts_n, "dropped")), 0, 0, 0, 0, 0));
    check("wash_points taps issued", (drygon_dgeta_ss(pts_k, pts_v, pts_n, "taps") > 0), drygon_pfmt("got %r", 2, (long)(drygon_dgeta_ss(pts_k, pts_v, pts_n, "taps")), 0, 0, 0, 0, 0));
    check("wash_points splats issued", (drygon_dgeta_ss(pts_k, pts_v, pts_n, "splats") > 0), drygon_pfmt("got %r", 2, (long)(drygon_dgeta_ss(pts_k, pts_v, pts_n, "splats")), 0, 0, 0, 0, 0));
    check("wash_points pixels drawn", (((0 < drygon_dgeta_ss(pts_k, pts_v, pts_n, "pixels"))) ? ((drygon_dgeta_ss(pts_k, pts_v, pts_n, "pixels") <= (w * h))) : ((0 < drygon_dgeta_ss(pts_k, pts_v, pts_n, "pixels")))), drygon_pfmt("got %r", 2, (long)(drygon_dgeta_ss(pts_k, pts_v, pts_n, "pixels")), 0, 0, 0, 0, 0));
    check("wash_points peak is a positive finite float", ((drygon_m_isfinite((double)atof(drygon_dgeta_ss(pts_k, pts_v, pts_n, "peak")))) ? ((double)(((double)atof(drygon_dgeta_ss(pts_k, pts_v, pts_n, "peak")) > 0.0))) : ((double)(drygon_m_isfinite((double)atof(drygon_dgeta_ss(pts_k, pts_v, pts_n, "peak")))))), drygon_pfmt("got %r", 1, drygon_dbits((double)atof(drygon_dgeta_ss(pts_k, pts_v, pts_n, "peak"))), 0, 0, 0, 0, 0));
    int* _tup5 = call(_wash_points_checks_xyz, _wash_points_checks_rgb_in, n_points, w, h);
    rc2 = _tup5[0];
    frame2 = _tup5[1];
    stats2 = _tup5[2];
    check("wash_points same input, same frame", (((rc2 == 0)) ? ((frame2 == frame)) : ((rc2 == 0))), "");
    check("wash_points same input, same stats", (((rc2 == 0)) ? ((stats2 == _wash_points_checks_stats)) : ((rc2 == 0))), "");
    int* _tup6 = call(NULL, _wash_points_checks_rgb_in, n_points, w, h);
    rc_bad = _tup6[0];
    _ = _tup6[1];
    _ = _tup6[2];
    check("wash_points refuses NULL points", (rc_bad != 0), drygon_pfmt("rc=%d", 0, rc_bad, 0, 0, 0, 0, 0));
    int* _tup7 = call(_wash_points_checks_xyz, _wash_points_checks_rgb_in, 0, w, h);
    rc_bad = _tup7[0];
    _ = _tup7[1];
    _ = _tup7[2];
    check("wash_points refuses n_points = 0", (rc_bad != 0), drygon_pfmt("rc=%d", 0, rc_bad, 0, 0, 0, 0, 0));
}
double wash_points_scaling(double bind) {
    "No primitive ceiling, and no silence about the geometry that is missing.\n\n    The scene's primitive list used to be a fixed `wash_prim prims[64]`, so 256\n    and 1024 points both came back as prims = 64 with nothing anywhere recording\n    the 192 or 960 points that vanished. 200 is the smallest count that provably\n    leaves the old ceiling behind; 1000 that it keeps growing past it.\n    ";
    _wash_points_scaling_lib = bind._load();
    _wash_points_scaling_lib.hnswge_wash_points.restype = ctypes.c_int;
    _wash_points_scaling_lib.hnswge_wash_points.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
    {
        int _dyt1_0[2];
        int _dyt1_1[2];
        int _dyt1_2[2];
        _dyt1_0[0] = 200;
        _dyt1_1[0] = 96;
        _dyt1_2[0] = 54;
        _dyt1_0[1] = 1000;
        _dyt1_1[1] = 64;
        _dyt1_2[1] = 36;
        int n_points = 0;
        int w = 0;
        int h = 0;
        int n_points;
        int w;
        int h;
                int _dyi1 = 0;
        while (_dyi1 < 2) {
            TUPLE = _dyt1_0[_dyi1];
            n_points = _dyt1_0[_dyi1];
            w = _dyt1_1[_dyi1];
            h = _dyt1_2[_dyi1];
            _wash_points_scaling_xyz = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
            _wash_points_scaling_rgb_in = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
            for (_wash_points_scaling_i = (0 - 1); ((_wash_points_scaling_i + 1) < n_points); _wash_points_scaling_i = _wash_points_scaling_i) {
                _wash_points_scaling_i = _wash_points_scaling_i + 1;
                _wash_points_scaling_a = drygon_pdiv((double)(((2.0 * 3.141592653589793) * _wash_points_scaling_i)), (double)(n_points));
                _wash_points_scaling_r = (0.25 + drygon_pdiv((double)((0.75 * drygon_mod(((long long)(_wash_points_scaling_i) * (long long)(37)), 100))), (double)(100.0)));
                _wash_points_scaling_xyz[(((long long)(_wash_points_scaling_i) * (long long)(3)) + 0)] = (_wash_points_scaling_r * drygon_m_cos(_wash_points_scaling_a));
                _wash_points_scaling_xyz[(((long long)(_wash_points_scaling_i) * (long long)(3)) + 1)] = (_wash_points_scaling_r * drygon_m_sin(_wash_points_scaling_a));
                _wash_points_scaling_xyz[(((long long)(_wash_points_scaling_i) * (long long)(3)) + 2)] = drygon_m_sin((3.0 * _wash_points_scaling_a));
                _wash_points_scaling_rgb_in[(((long long)(_wash_points_scaling_i) * (long long)(3)) + 0)] = (0.5 + (0.5 * drygon_m_cos(_wash_points_scaling_a)));
                _wash_points_scaling_rgb_in[(((long long)(_wash_points_scaling_i) * (long long)(3)) + 1)] = (0.5 + (0.5 * drygon_m_sin(_wash_points_scaling_a)));
                _wash_points_scaling_rgb_in[(((long long)(_wash_points_scaling_i) * (long long)(3)) + 2)] = (0.5 + (0.5 * drygon_m_cos((2.0 * _wash_points_scaling_a))));
            }
            _wash_points_scaling_out = (ctypes.c_ubyte * ((long long)((w * h)) * (long long)(3)))();
            _wash_points_scaling_stats = ((long long)(ctypes.c_long) * (long long)(6))();
            _wash_points_scaling_rc = _wash_points_scaling_lib.hnswge_wash_points(_wash_points_scaling_xyz, _wash_points_scaling_rgb_in, 2.0, n_points, w, h, _wash_points_scaling_out, _wash_points_scaling_stats);
            if ((!check(drygon_pfmt("%d points: returns 0", 0, n_points, 0, 0, 0, 0, 0), (_wash_points_scaling_rc == 0), drygon_pfmt("rc=%d", 0, _wash_points_scaling_rc, 0, 0, 0, 0, 0)))) {
                continue;
            }
            check(drygon_pfmt("%d points: every point kept", 0, n_points, 0, 0, 0, 0, 0), (_wash_points_scaling_stats[0] == n_points), drygon_pfmt("got %d of %d", 0, _wash_points_scaling_stats[0], n_points, 0, 0, 0, 0));
            check(drygon_pfmt("%d points: nothing dropped", 0, n_points, 0, 0, 0, 0, 0), (_wash_points_scaling_stats[5] == 0), drygon_pfmt("dropped %d", 0, _wash_points_scaling_stats[5], 0, 0, 0, 0, 0));
            check(drygon_pfmt("%d points: a frame was drawn", 0, n_points, 0, 0, 0, 0, 0), (_wash_points_scaling_stats[3] > 0), drygon_pfmt("pixels %d", 0, _wash_points_scaling_stats[3], 0, 0, 0, 0, 0));
            _dyi1 = _dyi1 + 1;
        }
    }
}
double wash_points_scaled(double bind) {
    "The bandwidth-matched path: wash at the field's bandwidth, reconstruct out.\n\n    This is the 16K story in code. The tap kernels have finite support, so the\n    frame has a bandwidth of its own; rendering at an output resolution far\n    above it is work spent on detail the basis does not carry. Render small,\n    reconstruct once -- and the output buffer is the size the caller asked for.\n    ";
    _wash_points_scaled_lib = bind._load();
    _wash_points_scaled_lib.hnswge_wash_points_scaled.restype = ctypes.c_int;
    _wash_points_scaled_lib.hnswge_wash_points_scaled.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
        n_points = 12;
    iw = 96;
    ih = 54;
    ow = 384;
    oh = 216;
    _wash_points_scaled_xyz = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    _wash_points_scaled_rgb_in = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    for (_wash_points_scaled_i = (0 - 1); ((_wash_points_scaled_i + 1) < n_points); _wash_points_scaled_i = _wash_points_scaled_i) {
        _wash_points_scaled_i = _wash_points_scaled_i + 1;
        _wash_points_scaled_a = drygon_pdiv((double)(((2.0 * 3.141592653589793) * _wash_points_scaled_i)), (double)(n_points));
        _wash_points_scaled_xyz[(((long long)(_wash_points_scaled_i) * (long long)(3)) + 0)] = (0.9 * drygon_m_cos(_wash_points_scaled_a));
        _wash_points_scaled_xyz[(((long long)(_wash_points_scaled_i) * (long long)(3)) + 1)] = (0.9 * drygon_m_sin(_wash_points_scaled_a));
        _wash_points_scaled_xyz[(((long long)(_wash_points_scaled_i) * (long long)(3)) + 2)] = (0.25 * drygon_m_sin((3.0 * _wash_points_scaled_a)));
        _wash_points_scaled_rgb_in[(((long long)(_wash_points_scaled_i) * (long long)(3)) + 0)] = (0.5 + (0.5 * drygon_m_cos(_wash_points_scaled_a)));
        _wash_points_scaled_rgb_in[(((long long)(_wash_points_scaled_i) * (long long)(3)) + 1)] = (0.5 + (0.5 * drygon_m_sin(_wash_points_scaled_a)));
        _wash_points_scaled_rgb_in[(((long long)(_wash_points_scaled_i) * (long long)(3)) + 2)] = 0.6;
    }
    _wash_points_scaled_out = (ctypes.c_ubyte * ((long long)((ow * oh)) * (long long)(3)))();
    _wash_points_scaled_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    _wash_points_scaled_rc = _wash_points_scaled_lib.hnswge_wash_points_scaled(_wash_points_scaled_xyz, _wash_points_scaled_rgb_in, 2.0, n_points, iw, ih, ow, oh, _wash_points_scaled_out, _wash_points_scaled_stats);
    if ((!check("scaled wash returns 0", (_wash_points_scaled_rc == 0), drygon_pfmt("rc=%d", 0, _wash_points_scaled_rc, 0, 0, 0, 0, 0)))) {
        return;
    }
    _wash_points_scaled_frame = bytes(_wash_points_scaled_out);
    check("scaled output is out_w*out_h*3 bytes", (drygon_bytes_len(_wash_points_scaled_frame) == ((long long)((ow * oh)) * (long long)(3))), drygon_pfmt("got %d, want %d", 0, drygon_bytes_len(_wash_points_scaled_frame), ((long long)((ow * oh)) * (long long)(3)), 0, 0, 0, 0));
    check("scaled wash drew something", (!uniform_frame__0(_wash_points_scaled_frame)), "");
    check("scaled wash kept every primitive", (_wash_points_scaled_stats[0] == n_points), drygon_pfmt("got %d", 0, _wash_points_scaled_stats[0], 0, 0, 0, 0, 0));
    same = 0;
    for (y = (0 - 7); ((y + 7) < (oh - 1)); y = y) {
        y = y + 7;
        for (x = (0 - 7); ((x + 7) < (ow - 1)); x = x) {
            x = x + 7;
            i0 = ((long long)(((y * ow) + x)) * (long long)(3));
            if (drygon_streq(drygon_substr(_wash_points_scaled_frame, i0, (i0 + 3)), drygon_substr(_wash_points_scaled_frame, (i0 + 3), (i0 + 6)))) {
                same += 1;
            }
        }
    }
    check("scaled wash repeats pixels horizontally", (same > 0), drygon_pfmt("repeats=%d", 0, same, 0, 0, 0, 0, 0));
    _wash_points_scaled_lib.hnswge_wash_points.restype = ctypes.c_int;
    _wash_points_scaled_lib.hnswge_wash_points.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
    base = (ctypes.c_ubyte * ((long long)((iw * ih)) * (long long)(3)))();
    base_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    _wash_points_scaled_rc = _wash_points_scaled_lib.hnswge_wash_points(_wash_points_scaled_xyz, _wash_points_scaled_rgb_in, 2.0, n_points, iw, ih, base, base_stats);
    check("scaled: base render returns 0", (_wash_points_scaled_rc == 0), drygon_pfmt("rc=%d", 0, _wash_points_scaled_rc, 0, 0, 0, 0, 0));
        int _sw8 = drygon_floordiv(ow, iw);
    int _sw9 = drygon_floordiv(oh, ih);
sx = _sw8;
    sy = _sw9;
        int _sw10 = bytes(base);
    int _sw11 = _wash_points_scaled_frame;
base_b = _sw10;
    out_b = _sw11;
    exact = 1;
    for (y = (0 - 1); ((y + 1) < ih); y = y) {
        y = y + 1;
        for (x = (0 - 1); ((x + 1) < iw); x = x) {
            x = x + 1;
            want = drygon_substr(base_b, ((long long)(((y * iw) + x)) * (long long)(3)), (((long long)(((y * iw) + x)) * (long long)(3)) + 3));
            for (dy = (0 - 1); ((dy + 1) < sy); dy = dy) {
                dy = dy + 1;
                row = ((long long)(((((y * sy) + dy) * ow) + (x * sx))) * (long long)(3));
                for (dx = (0 - 1); ((dx + 1) < sx); dx = dx) {
                    dx = dx + 1;
                    if ((!drygon_streq(drygon_substr(out_b, (row + ((long long)(dx) * (long long)(3))), ((row + ((long long)(dx) * (long long)(3))) + 3)), want))) {
                        exact = 0;
                        break;
                    }
                }
                if ((!exact)) {
                    break;
                }
            }
            if ((!exact)) {
                break;
            }
        }
        if ((!exact)) {
            break;
        }
    }
    check("scaled run-fill is exact nearest", exact, "output pixel does not equal its source pixel");
}
double output_stage_checks(double bind) {
    "Exposure, film curve, bloom and dither -- the display stage.\n\n    These are the knobs between linear radiance and 8-bit colour, so the checks\n    are about the properties that make them worth having: exposure moves the\n    frame one way only, bloom puts light where there was none, dither removes\n    banding instead of adding it.\n    ";
    _output_stage_checks_lib = bind._load();
    _output_stage_checks_lib.hnswge_wash_points.restype = ctypes.c_int;
    _output_stage_checks_lib.hnswge_wash_points.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
    _output_stage_checks_lib.hnswge_wash_set_output.restype = NULL;
    _output_stage_checks_lib.hnswge_wash_set_output.argtypes = ((int[]){ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int});
    _output_stage_checks_lib.hnswge_wash_get_output.restype = NULL;
    _output_stage_checks_lib.hnswge_wash_get_output.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float)});
    cfg = ((long long)(ctypes.c_float) * (long long)(4))();
    _output_stage_checks_lib.hnswge_wash_get_output(cfg);
    defaults[0] = cfg;
    check("output defaults are filmic", ((((((defaults[drygon_lidx(0, defaults_n)] - 1.0)) < 0.0 ? 0.0 - ((defaults[drygon_lidx(0, defaults_n)] - 1.0)) : ((defaults[drygon_lidx(0, defaults_n)] - 1.0))) < 1e-6)) ? ((defaults[drygon_lidx(3, defaults_n)] > 0.5)) : (((((defaults[drygon_lidx(0, defaults_n)] - 1.0)) < 0.0 ? 0.0 - ((defaults[drygon_lidx(0, defaults_n)] - 1.0)) : ((defaults[drygon_lidx(0, defaults_n)] - 1.0))) < 1e-6))), drygon_pfmt("%r", 2, (long)drygon_ilrepr(defaults, defaults_n), 0, 0, 0, 0, 0));
        w = 96;
    h = 54;
    n_points = 5;
    _output_stage_checks_xyz = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    _output_stage_checks_rgb_in = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    for (_output_stage_checks_i = (0 - 1); ((_output_stage_checks_i + 1) < n_points); _output_stage_checks_i = _output_stage_checks_i) {
        _output_stage_checks_i = _output_stage_checks_i + 1;
        _output_stage_checks_a = drygon_pdiv((double)(((2.0 * 3.141592653589793) * _output_stage_checks_i)), (double)(n_points));
        _output_stage_checks_xyz[(((long long)(_output_stage_checks_i) * (long long)(3)) + 0)] = (1.2 * drygon_m_cos(_output_stage_checks_a));
        _output_stage_checks_xyz[(((long long)(_output_stage_checks_i) * (long long)(3)) + 1)] = (0.5 * drygon_m_sin((2.0 * _output_stage_checks_a)));
        _output_stage_checks_xyz[(((long long)(_output_stage_checks_i) * (long long)(3)) + 2)] = 0.0;
        _output_stage_checks_rgb_in[(((long long)(_output_stage_checks_i) * (long long)(3)) + 0)] = 0.9;
        _output_stage_checks_rgb_in[(((long long)(_output_stage_checks_i) * (long long)(3)) + 1)] = 0.7;
        _output_stage_checks_rgb_in[(((long long)(_output_stage_checks_i) * (long long)(3)) + 2)] = 0.3;
    }
    drygon_rl_n = drygon_rl_n;
    drygon_rl_n = drygon_rl_n;
    dim = render(0.5, , , );
    bright = render(2.0, , , );
    check("exposure brightens the frame", (mean(bright) > (mean(dim) + 5.0)), drygon_pfmt("mean %.1f vs %.1f", 5, drygon_dbits(mean(bright)), drygon_dbits(mean(dim)), 0, 0, 0, 0));
    flat = render(, , 0.0, );
    halo = render(, , 0.9, );
    check("bloom adds light", (sum(halo) > (sum(flat) + 200)), drygon_pfmt("mean %.2f -> %.2f", 5, drygon_dbits(mean(flat)), drygon_dbits(mean(halo)), 0, 0, 0, 0));
    check("bloom keeps the bright core", (max(halo) >= (max(flat) - 1)), drygon_pfmt("max %d vs %d", 0, max(halo), max(flat), 0, 0, 0, 0));
    smooth_flat = render(, 0.0, 0.0, 0);
    smooth_dither = render(, 0.0, 0.0, 1);
    check("dither keeps the frame size", (drygon_bytes_len(smooth_flat) == drygon_bytes_len(smooth_dither)), "");
            _dycp1_n = 0;
    {
        char* _output_stage_checks_a;
        char* b;
                int _dyi2 = 0;
        while (_dyi2 < 0) {
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (((_output_stage_checks_a - b)) < 0.0 ? 0.0 - ((_output_stage_checks_a - b)) : ((_output_stage_checks_a - b)));
            _dycp1_n = (_dycp1_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    check("dither is a sub-step perturbation", (drygon_lmax_int(_dycp1, _dycp1_n) <= 1), "dither moved a byte by more than one step");
    _output_stage_checks_lib.hnswge_wash_set_output(defaults[drygon_lidx(0, defaults_n)], defaults[drygon_lidx(1, defaults_n)], defaults[drygon_lidx(2, defaults_n)], defaults[drygon_lidx(3, defaults_n)]);
    _output_stage_checks_lib.hnswge_wash_get_output(cfg);
    check("output settings restore", (defaults_n == 1 && defaults[0] == cfg), drygon_pfmt("%r", 0, cfg, 0, 0, 0, 0, 0));
}
double splat_budget_checks(double bind) {
    "One million points must not become a multi-gigabyte splat list.\n\n    Each point queues up to WASH_MAX_TAPS + 1 splats, so an uncapped frame of a\n    million-point cloud asks for hundreds of megabytes to gigabytes depending on\n    taps. The budget stops the queue and REPORTS the shortfall in stats.dropped;\n    the frame still renders, and nothing silently disappears.\n    ";
    _splat_budget_checks_lib = bind._load();
    _splat_budget_checks_lib.hnswge_wash_points.restype = ctypes.c_int;
    _splat_budget_checks_lib.hnswge_wash_points.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long)});
        n_points = 1000000;
    w = 64;
    h = 36;
    _splat_budget_checks_xyz = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    _splat_budget_checks_rgb_in = (ctypes.c_float * ((long long)(n_points) * (long long)(3)))();
    for (_splat_budget_checks_i = (0 - 1); ((_splat_budget_checks_i + 1) < n_points); _splat_budget_checks_i = _splat_budget_checks_i) {
        _splat_budget_checks_i = _splat_budget_checks_i + 1;
        z = (1.0 - drygon_pdiv((double)((2.0 * (_splat_budget_checks_i + 0.5))), (double)(n_points)));
        _splat_budget_checks_r = drygon_m_sqrt(((0.0 > (1.0 - (z * z))) ? 0.0 : (1.0 - (z * z))));
        _splat_budget_checks_a = (((2.0 * 3.141592653589793) * _splat_budget_checks_i) * 0.6180339887498949);
        _splat_budget_checks_xyz[(((long long)(_splat_budget_checks_i) * (long long)(3)) + 0)] = ((1.2 * _splat_budget_checks_r) * drygon_m_cos(_splat_budget_checks_a));
        _splat_budget_checks_xyz[(((long long)(_splat_budget_checks_i) * (long long)(3)) + 1)] = (1.2 * z);
        _splat_budget_checks_xyz[(((long long)(_splat_budget_checks_i) * (long long)(3)) + 2)] = ((1.2 * _splat_budget_checks_r) * drygon_m_sin(_splat_budget_checks_a));
        _splat_budget_checks_rgb_in[(((long long)(_splat_budget_checks_i) * (long long)(3)) + 0)] = (0.5 + (0.5 * drygon_m_cos(_splat_budget_checks_a)));
        _splat_budget_checks_rgb_in[(((long long)(_splat_budget_checks_i) * (long long)(3)) + 1)] = (0.5 + (0.5 * drygon_m_sin(_splat_budget_checks_a)));
        _splat_budget_checks_rgb_in[(((long long)(_splat_budget_checks_i) * (long long)(3)) + 2)] = (0.5 + (0.5 * z));
    }
    _splat_budget_checks_out = (ctypes.c_ubyte * ((long long)((w * h)) * (long long)(3)))();
    _splat_budget_checks_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    _splat_budget_checks_prev = drygon_dget_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_MAX_SPLATS");
    budget = 20000;
    drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_MAX_SPLATS") = itoa10(budget);
    pyx_clear();
{
        _splat_budget_checks_rc = _splat_budget_checks_lib.hnswge_wash_points(_splat_budget_checks_xyz, _splat_budget_checks_rgb_in, 2.0, n_points, w, h, _splat_budget_checks_out, _splat_budget_checks_stats);
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
{
        if ((_splat_budget_checks_prev == 0)) {
            drygon_dpop_ss(os_environ_k, os_environ_v, &os_environ_n, "HNSWGE_MAX_SPLATS");
        }
        else {
            drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_MAX_SPLATS") = _splat_budget_checks_prev;
        }
    }
    _splat_budget_checks_frame = bytes(_splat_budget_checks_out);
    check("million points: capped wash still returns 0", (_splat_budget_checks_rc == 0), drygon_pfmt("rc=%d", 0, _splat_budget_checks_rc, 0, 0, 0, 0, 0));
    check("million points: every point is counted", (_splat_budget_checks_stats[0] == n_points), drygon_pfmt("prims=%d", 0, _splat_budget_checks_stats[0], 0, 0, 0, 0, 0));
    check("million points: splats stay inside the budget", (((0 < _splat_budget_checks_stats[2])) ? ((_splat_budget_checks_stats[2] <= (budget + 257))) : ((0 < _splat_budget_checks_stats[2]))), drygon_pfmt("splats=%d", 0, _splat_budget_checks_stats[2], 0, 0, 0, 0, 0));
    check("million points: the shortfall is reported", (((0 < _splat_budget_checks_stats[5])) ? ((_splat_budget_checks_stats[5] <= n_points)) : ((0 < _splat_budget_checks_stats[5]))), drygon_pfmt("dropped=%d", 0, _splat_budget_checks_stats[5], 0, 0, 0, 0, 0));
    check("million points: capped frame still draws", (!uniform_frame__0(_splat_budget_checks_frame)), "");
    _splat_budget_checks_prev = drygon_dget_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_MAX_SPLATS");
    drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_MAX_SPLATS") = "100000000";
    pyx_clear();
{
        _splat_budget_checks_rc = _splat_budget_checks_lib.hnswge_wash_points(_splat_budget_checks_xyz, _splat_budget_checks_rgb_in, 2.0, n_points, w, h, _splat_budget_checks_out, _splat_budget_checks_stats);
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
{
        if ((_splat_budget_checks_prev == 0)) {
            drygon_dpop_ss(os_environ_k, os_environ_v, &os_environ_n, "HNSWGE_MAX_SPLATS");
        }
        else {
            drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_MAX_SPLATS") = _splat_budget_checks_prev;
        }
    }
    check("million points: a large budget drops nothing", (_splat_budget_checks_stats[5] == 0), drygon_pfmt("dropped=%d", 0, _splat_budget_checks_stats[5], 0, 0, 0, 0, 0));
}
double wash_points_cam(double bind) {
    "Explicit camera, per-point radius, wash knobs, and the timing split.\n\n    A game hands a renderer a camera and geometry it does not own; the old\n    points entry fixed the camera from a single scalar and gave every point the\n    same size. This checks that the radii actually reach the splats (a bigger\n    radius must light more pixels), that taps/energy/absorb reach the frame,\n    that the sentinel defaults behave, and that the engine reports its own\n    timing.\n    ";
    _wash_points_cam_lib = bind._load();
    _wash_points_cam_lib.hnswge_wash_points_cam.restype = ctypes.c_int;
    _wash_points_cam_lib.hnswge_wash_points_cam.argtypes = ((int[]){ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_int, ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.c_float, ctypes.c_int, ctypes.c_float, ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.POINTER(ctypes.c_ubyte), ctypes.POINTER(ctypes.c_long), ctypes.POINTER(ctypes.c_double)});
    n = 24;
    _wash_points_cam_xyz = (ctypes.c_float * ((long long)(n) * (long long)(3)))();
    _wash_points_cam_rgb_in = (ctypes.c_float * ((long long)(n) * (long long)(3)))();
    for (_wash_points_cam_i = (0 - 1); ((_wash_points_cam_i + 1) < n); _wash_points_cam_i = _wash_points_cam_i) {
        _wash_points_cam_i = _wash_points_cam_i + 1;
        _wash_points_cam_a = drygon_pdiv((double)(((2.0 * 3.141592653589793) * _wash_points_cam_i)), (double)(n));
        _wash_points_cam_xyz[(((long long)(_wash_points_cam_i) * (long long)(3)) + 0)] = (0.8 * drygon_m_cos(_wash_points_cam_a));
        _wash_points_cam_xyz[(((long long)(_wash_points_cam_i) * (long long)(3)) + 1)] = (0.8 * drygon_m_sin(_wash_points_cam_a));
        _wash_points_cam_xyz[(((long long)(_wash_points_cam_i) * (long long)(3)) + 2)] = (0.3 * drygon_m_sin((2.0 * _wash_points_cam_a)));
        _wash_points_cam_rgb_in[(((long long)(_wash_points_cam_i) * (long long)(3)) + 0)] = 0.6;
        _wash_points_cam_rgb_in[(((long long)(_wash_points_cam_i) * (long long)(3)) + 1)] = 0.7;
        _wash_points_cam_rgb_in[(((long long)(_wash_points_cam_i) * (long long)(3)) + 2)] = 0.9;
    }
    cam = ((long long)(ctypes.c_float) * (long long)(3))(0.2, 0.4, 4.0);
    tgt = ((long long)(ctypes.c_float) * (long long)(3))(0.0, 0.0, 0.0);
    drygon_rl_n = drygon_rl_n;
    int* _tup12 = shoot__0_1(0.06, 10, 0.8, (- 1.0));
    _wash_points_cam_rc = _tup12[0];
    frame = _tup12[1];
    _wash_points_cam_stats = _tup12[2];
    ms = _tup12[3];
    if ((!check("camera wash returns 0", (_wash_points_cam_rc == 0), drygon_pfmt("rc=%d", 0, _wash_points_cam_rc, 0, 0, 0, 0, 0)))) {
        return;
    }
    check("camera wash output is out_w*out_h*3", (drygon_bytes_len(frame) == ((long long)(((long long)(128) * (long long)(72))) * (long long)(3))), drygon_pfmt("got %d", 0, drygon_bytes_len(frame), 0, 0, 0, 0, 0));
    check("camera wash drew something", (!uniform_frame__0(frame)), "");
    check("camera wash kept every point", (_wash_points_cam_stats[0] == n), drygon_pfmt("got %d", 0, _wash_points_cam_stats[0], 0, 0, 0, 0, 0));
    check("camera wash reports render time", (ms[0] > 0.0), drygon_pfmt("render ms %r", 0, ms[0], 0, 0, 0, 0, 0));
    check("camera wash reports reconstruct time", (ms[1] >= 0.0), drygon_pfmt("reconstruct ms %r", 0, ms[1], 0, 0, 0, 0, 0));
    int* _tup13 = shoot__0_1(0.02, 10, 0.8, (- 1.0));
    rc_small = _tup13[0];
    _ = _tup13[1];
    small = _tup13[2];
    _ = _tup13[3];
    int* _tup14 = shoot__0_1(0.20, 10, 0.8, (- 1.0));
    rc_big = _tup14[0];
    _ = _tup14[1];
    big = _tup14[2];
    _ = _tup14[3];
    check("per-point radius reaches the splats", (((((rc_small == 0)) ? ((rc_big == 0)) : ((rc_small == 0)))) ? ((big[3] > small[3])) : ((((rc_small == 0)) ? ((rc_big == 0)) : ((rc_small == 0))))), drygon_pfmt("pixels %d at r=0.02 vs %d at r=0.20", 0, small[3], big[3], 0, 0, 0, 0));
    int* _tup15 = shoot(0.06, 4, , );
    rc4 = _tup15[0];
    f4 = _tup15[1];
    st4 = _tup15[2];
    _ = _tup15[3];
    int* _tup16 = shoot(0.06, 10, , );
    rc10 = _tup16[0];
    f10 = _tup16[1];
    st10 = _tup16[2];
    _ = _tup16[3];
    want4 = (((long long)(4) * (long long)(n)) + n);
    want10 = (((long long)(10) * (long long)(n)) + n);
    check("tap count reaches the splats", (((((((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))) ? ((st10[1] == ((long long)(10) * (long long)(n)))) : ((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))))) ? ((st4[2] == want4)) : ((((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))) ? ((st10[1] == ((long long)(10) * (long long)(n)))) : ((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))))))) ? ((st10[2] == want10)) : ((((((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))) ? ((st10[1] == ((long long)(10) * (long long)(n)))) : ((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))))) ? ((st4[2] == want4)) : ((((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))))) ? ((st10[1] == ((long long)(10) * (long long)(n)))) : ((((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0)))) ? ((st4[1] == ((long long)(4) * (long long)(n)))) : ((((rc4 == 0)) ? ((rc10 == 0)) : ((rc4 == 0))))))))))), drygon_pfmt("4 taps: %d taps / %d splats (want %d); 10 taps: %d / %d (want %d)", 0, st4[1], st4[2], want4, st10[1], st10[2], want10));
    check("tap count changes the frame", (f4 != f10), "");
    int* _tup17 = shoot(0.06, , 0.2, );
    _ = _tup17[0];
    f_lo = _tup17[1];
    _ = _tup17[2];
    _ = _tup17[3];
    int* _tup18 = shoot(0.06, , 1.0, );
    _ = _tup18[0];
    f_hi = _tup18[1];
    _ = _tup18[2];
    _ = _tup18[3];
    check("energy reaches the frame", (f_lo != f_hi), "");
    int* _tup19 = shoot(0.06, , , 0.2);
    _ = _tup19[0];
    f_thin = _tup19[1];
    _ = _tup19[2];
    _ = _tup19[3];
    int* _tup20 = shoot(0.06, , , 0.99);
    _ = _tup20[0];
    f_thick = _tup20[1];
    _ = _tup20[2];
    _ = _tup20[3];
    check("absorb reaches the frame", (f_thin != f_thick), "");
    int* _tup21 = shoot(0.06, 0, (- 1.0), (- 1.0));
    rc_d = _tup21[0];
    f_d = _tup21[1];
    st_d = _tup21[2];
    _ = _tup21[3];
    int* _tup22 = shoot(0.06, 10, 0.8, (- 1.0));
    _ = _tup22[0];
    f_def = _tup22[1];
    st_def = _tup22[2];
    _ = _tup22[3];
    check("knob sentinels: taps<=0 -> 10, energy<=0 -> 0.8, absorb<0 -> scene", (((((rc_d == 0)) ? ((st_d[1] == ((long long)(10) * (long long)(n)))) : ((rc_d == 0)))) ? ((f_d == f_def)) : ((((rc_d == 0)) ? ((st_d[1] == ((long long)(10) * (long long)(n)))) : ((rc_d == 0))))), drygon_pfmt("taps %d vs %d, frame %s", 32, st_d[1], st_def[1], (long)((((f_d == f_def)) ? ("same") : ("differs"))), 0, 0, 0));
}
double main(void) {
    printf("=== native wave wash bridge smoke test ===\n");
    bind = load_binding();
    if ((!bind.available())) {
        printf("  [SKIP] libhnswge_wave.so is not built -- run `make -f src/native/Makefile`\n");
        return 2;
    }
    check(drygon_pfmt("abi version is %d", 0, EXPECTED_ABI, 0, 0, 0, 0, 0), (bind.abi_version() == EXPECTED_ABI), drygon_pfmt("got %r", 0, bind.abi_version(), 0, 0, 0, 0, 0));
    check("12 strings per node", (bind.strings_per_node() == STRINGS), drygon_pfmt("got %r", 0, bind.strings_per_node(), 0, 0, 0, 0, 0));
        width = 160;
    height = 90;
    n_nodes = 16;
    field = probe_field(n_nodes, 7);
    first = bind.wash_field(field, n_nodes, width, height, 0.05);
    if ((!check("wash_field returns a result", (first != 0), ""))) {
        return 1;
    }
    long long* _tup23 = (long long*)(first);
    rgb = _tup23[0];
    stats = _tup23[1];
    check("rgb buffer is w*h*3 bytes", (drygon_bytes_len(rgb) == ((long long)((width * height)) * (long long)(3))), drygon_pfmt("got %d, want %d", 0, drygon_bytes_len(rgb), ((long long)((width * height)) * (long long)(3)), 0, 0, 0, 0));
    check("the wash drew something", (!((uniform_frame__0(rgb)) ? ((stats.get("pixels", 0) > 0)) : (uniform_frame__0(rgb)))), "");
    check("stats keys", (set(stats) == ((char*[]){"prims", "taps", "splats", "pixels", "peak", "dropped"})), drygon_pfmt("got %r", 0, sorted(stats), 0, 0, 0, 0, 0));
    check("no primitives dropped", (stats.get("dropped") == 0), drygon_pfmt("got %r", 0, stats.get("dropped"), 0, 0, 0, 0, 0));
    check("every node became a primitive", (stats.get("prims") == n_nodes), drygon_pfmt("got %r", 0, stats.get("prims"), 0, 0, 0, 0, 0));
    check("taps issued", (stats.get("taps", 0) > 0), drygon_pfmt("got %r", 0, stats.get("taps"), 0, 0, 0, 0, 0));
    check("splats issued", (stats.get("splats", 0) > 0), drygon_pfmt("got %r", 0, stats.get("splats"), 0, 0, 0, 0, 0));
    check("pixels drawn", (((0 < stats.get("pixels", 0))) ? ((stats.get("pixels", 0) <= (width * height))) : ((0 < stats.get("pixels", 0)))), drygon_pfmt("got %r", 0, stats.get("pixels"), 0, 0, 0, 0, 0));
    peak = stats.get("peak");
    check("peak is a positive finite float", ((((1) ? ((double)(drygon_m_isfinite(peak))) : ((double)(1)))) ? ((double)((peak > 0.0))) : ((double)(((1) ? ((double)(drygon_m_isfinite(peak))) : ((double)(1)))))), drygon_pfmt("got %r", 0, peak, 0, 0, 0, 0, 0));
    second = bind.wash_field(field, n_nodes, width, height, 0.05);
    check("same input, same frame", (((second != 0)) ? ((second[0] == rgb)) : ((second != 0))), "");
    check("same input, same stats", (((second != 0)) ? ((second[1] == stats)) : ((second != 0))), "");
    _main_prev = drygon_dget_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_THREADS");
    pyx_clear();
{
        drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_THREADS") = "1";
        if (pyx_pendq()) goto _pyxL2;
        single = bind.wash_field(field, n_nodes, width, height, 0.05);
        if (pyx_pendq()) goto _pyxL2;
        drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_THREADS") = "8";
        if (pyx_pendq()) goto _pyxL2;
        many = bind.wash_field(field, n_nodes, width, height, 0.05);
        if (pyx_pendq()) goto _pyxL2;
    }
    _pyxL2: ;
{
        if ((_main_prev == 0)) {
            drygon_dpop_ss(os_environ_k, os_environ_v, &os_environ_n, "HNSWGE_THREADS");
        }
        else {
            drygon_dgeta_ss(os_environ_k, os_environ_v, os_environ_n, "HNSWGE_THREADS") = _main_prev;
        }
    }
    check("threads do not change the frame", (((((single != 0)) ? ((many != 0)) : ((single != 0)))) ? ((single[0] == many[0])) : ((((single != 0)) ? ((many != 0)) : ((single != 0))))), "1 thread and 8 threads differ");
    check("threads do not change the stats", (((((single != 0)) ? ((many != 0)) : ((single != 0)))) ? ((single[1] == many[1])) : ((((single != 0)) ? ((many != 0)) : ((single != 0))))), drygon_pfmt("%r vs %r", 0, ((single) ? (single[1]) : (single)), ((many) ? (many[1]) : (many)), 0, 0, 0, 0));
    empty = bind.wash_field(darr_new_d("f", ((int)drygon_alloc(256)), 2), 4, 64, 48, 0.05);
    if (check("all-zero field still returns a frame", (empty != 0), "")) {
        check("all-zero field draws nothing", (((empty[1]["pixels"] == 0)) ? (near_uniform__0(empty[0], 1)) : ((empty[1]["pixels"] == 0))), "");
        check("all-zero field stats are zero", (((((((empty[1]["prims"] == 0)) ? ((empty[1]["pixels"] == 0)) : ((empty[1]["prims"] == 0)))) ? ((empty[1]["peak"] == 0.0)) : ((((empty[1]["prims"] == 0)) ? ((empty[1]["pixels"] == 0)) : ((empty[1]["prims"] == 0)))))) ? ((empty[1]["dropped"] == 0)) : ((((((empty[1]["prims"] == 0)) ? ((empty[1]["pixels"] == 0)) : ((empty[1]["prims"] == 0)))) ? ((empty[1]["peak"] == 0.0)) : ((((empty[1]["prims"] == 0)) ? ((empty[1]["pixels"] == 0)) : ((empty[1]["prims"] == 0))))))), drygon_pfmt("got %r", 0, empty[1], 0, 0, 0, 0, 0));
    }
    high = bind.wash_field(field, n_nodes, 64, 48, 1.0e9);
    if (check("impossible threshold still returns a frame", (high != 0), "")) {
        check("impossible threshold draws nothing", (((((high[1]["prims"] == 0)) ? ((high[1]["pixels"] == 0)) : ((high[1]["prims"] == 0)))) ? (near_uniform__0(high[0], 1)) : ((((high[1]["prims"] == 0)) ? ((high[1]["pixels"] == 0)) : ((high[1]["prims"] == 0))))), drygon_pfmt("got %r", 0, high[1], 0, 0, 0, 0, 0));
    }
    check("n_nodes = 0 is refused", (bind.wash_field(field, 0) == 0), "");
    check("width = 0 is refused", (bind.wash_field(field, n_nodes, 0, 10) == 0), "");
    _dylit0[0] = 0.5;
    _dylit0[1] = (- 0.5);
    _dylit0[2] = 0.25;
    check("short input is padded, not rejected", (bind.wash_field(darr_new_d("f", (double[]){0.5, (- 0.5), 0.25}, 3), 1, 32, 32, 0.0) != 0), "");
    wash_points_checks(bind);
    wash_points_scaling(bind);
    wash_points_scaled(bind);
    splat_budget_checks(bind);
    output_stage_checks(bind);
    wash_points_cam(bind);
    if ((_failures_n != 0)) {
        printf("%s\n", drygon_pfmt("=== FAILED: %d check(s): %s", 8, _failures_n, (long)(drygon_join(", ", (char**)0, 0)), 0, 0, 0, 0));
        return 1;
    }
    printf("%s\n", drygon_pfmt("=== ALL PASS (%d checks) ===", 0, _run, 0, 0, 0, 0, 0));
    return 0;
}
int* call(int points, int colours, int n, int width, int height) {
    _wash_points_checks_out = (ctypes.c_ubyte * ((long long)((width * height)) * (long long)(3)))();
    _wash_points_checks_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    _wash_points_checks_rc = _wash_points_checks_lib.hnswge_wash_points(points, colours, 2.0, n, width, height, _wash_points_checks_out, _wash_points_checks_stats);
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = _wash_points_checks_rc;
    drygon_rl[1] = bytes(_wash_points_checks_out);
    drygon_rl[2] = _wash_points_checks_stats;
    return drygon_rl;
}
int render(int exposure, int threshold, int amount, int dither) {
    _output_stage_checks_lib.hnswge_wash_set_output(exposure, threshold, amount, dither);
    _output_stage_checks_out = (ctypes.c_ubyte * ((long long)((w * h)) * (long long)(3)))();
    _output_stage_checks_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    _output_stage_checks_lib.hnswge_wash_points(_output_stage_checks_xyz, _output_stage_checks_rgb_in, 3.0, n_points, w, h, _output_stage_checks_out, _output_stage_checks_stats);
    return bytes(_output_stage_checks_out);
}
double mean(double frame) {
    return drygon_pdiv((double)(sum(frame)), (double)((double)(drygon_bytes_len(frame))));
}
int* shoot(int radius, int taps, int energy, int absorb) {
    radii = (ctypes.c_float * n)();
    _wash_points_cam_out = (ctypes.c_ubyte * ((long long)(((long long)(128) * (long long)(72))) * (long long)(3)))();
    _wash_points_cam_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    ms = ((long long)(ctypes.c_double) * (long long)(2))();
    _wash_points_cam_rc = _wash_points_cam_lib.hnswge_wash_points_cam(_wash_points_cam_xyz, _wash_points_cam_rgb_in, radii, n, cam, tgt, 46.0, taps, energy, absorb, 64, 36, 128, 72, _wash_points_cam_out, _wash_points_cam_stats, ms);
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = _wash_points_cam_rc;
    drygon_rl[1] = bytes(_wash_points_cam_out);
    drygon_rl[2] = _wash_points_cam_stats;
    drygon_rl[3] = ms;
    return drygon_rl;
}
int shoot__0_1(double radius, int taps, int energy, int absorb) {
    radii = (ctypes.c_float * n)();
    _wash_points_cam_out = (ctypes.c_ubyte * ((long long)(((long long)(128) * (long long)(72))) * (long long)(3)))();
    _wash_points_cam_stats = ((long long)(ctypes.c_long) * (long long)(6))();
    ms = ((long long)(ctypes.c_double) * (long long)(2))();
    _wash_points_cam_rc = _wash_points_cam_lib.hnswge_wash_points_cam(_wash_points_cam_xyz, _wash_points_cam_rgb_in, radii, n, cam, tgt, 46.0, taps, energy, absorb, 64, 36, 128, 72, _wash_points_cam_out, _wash_points_cam_stats, ms);
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = _wash_points_cam_rc;
    drygon_rl[1] = bytes(_wash_points_cam_out);
    drygon_rl[2] = _wash_points_cam_stats;
    drygon_rl[3] = ms;
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_Path_suffixes_out = _Path_suffixes_out_buf; }
    {_Path_parts_out = _Path_parts_out_buf; }
    {_Path_iterdir_out = _Path_iterdir_out_buf; }
    {_Path_glob_out = _Path_glob_out_buf; }
    {_Path_rglob_out = _Path_rglob_out_buf; }
    {_failures = _failures_buf; }
    {defaults = defaults_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_Path_iterdir_parts = _Path_iterdir_parts_buf; }
    {_Path_glob_parts = _Path_glob_parts_buf; }
    {_Path_rglob_parts = _Path_rglob_parts_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Smoke test for the native wave wash C ABI and its ctypes binding.\n\nStdlib only (ctypes, array, importlib) -- no pytest, no numpy, no cygemm -- and it\nloads `src/rendering/wave_wash_native.py` BY PATH, so it exercises the binding\nwithout dragging in `src.rendering/__init__` and its Cython shims.\n\n    python3 src/native/wash_bridge_smoke.py\n    make -f src/native/Makefile bridge-test     # builds the library first\n\nWhy it exists: the Python wiring shipped without ever being run, and when it was\nrun the peak came back as 0.0 every frame (wash_bridge.c cast a float in 0..1 to\na `long`). These checks pin the buffer size, the stats keys and a non-zero peak,\nso a silent truncation -- or a stats-slot change -- fails here instead. They also\npin that nothing is dropped on the way in: the primitive list used to stop dead\nat 64 with no record of the loss.\n\nExit status: 0 all checks pass, 1 a check failed, 2 the library is not built\n(run `make -f src/native/Makefile`).\n";
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    ROOT = (Path___init__(&_gcs0, __file__), Path_resolve(&_gcs0)).parents[2];
    BINDING = drygon_pdiv((double)(drygon_pdiv((double)(drygon_pdiv((double)(ROOT), (double)("src"))), (double)("rendering"))), (double)("wave_wash_native.py"));
    EXPECTED_ABI = 4;
    STRINGS = 12;
        _failures_n = 0;
    _run = 0;
    if (drygon_streq(__name__, "__main__")) {
        sys_exit(main());
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
