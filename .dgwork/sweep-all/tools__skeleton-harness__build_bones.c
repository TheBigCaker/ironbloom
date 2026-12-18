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

char* _read_cloud_raw;
int _read_cloud_n;
int want;
double* _read_cloud_flat;
int _read_cloud_pts_n;
int _read_cloud_i;
char* _read_cloud_full_raw;
int _read_cloud_full_n;
double* _read_cloud_full_flat;
int _read_cloud_full_pts_n;
int _read_cloud_full_i;
char* _read_bone_ids_raw;
int x;
int y;
int z;
int _principal_axis_best;
int _principal_axis__;
int _closest_on_seg_l2;
int _closest_on_seg_k;
int _end_groups_e;
int _end_groups_o;
int _attach_end_g;
int par_g;
int _attach_end_k;
int _attach_end_e;
int _span_between_joints_i;
int _span_between_joints_k;
int _span_between_joints_near;
char* far;
int _span_between_joints_ax;
int _span_between_joints_pts;
int pj;
int _span_between_joints_ps;
int cj;
int _span_between_joints_d_n;
int _span_between_joints_v;
int _span_between_joints_p;
int _als_loose_near;
int n;
int _build_stem;
char* bone_path;
char* json_path;
int _build_ids;
int _build_i;
int _build_bid;
int _build_pts;
int _build_p;
int ax;
int ay;
int az;
int hardware;
char* part_path;
int all_parts;
int joints;
int _build_v;
int _group_depth_d;
int g;
int _point_seg_l2;
int _find_bridges_ids;
int _find_bridges_x;
int _find_bridges_y;
int _find_bridges_cell;
int o;
int _cap_part_between_near;
int _find_bridges_i;
int a;
int pa;
int pc;
int _find_bridges_m_n;
int _find_bridges_t;
int _find_bridges_v;
int _find_sharp_bridges_ids;
int _find_sharp_bridges_x;
int _find_sharp_bridges_y;
int h;
int _find_sharp_bridges_t;
int _find_sharp_bridges_d_n;
int _find_sharp_bridges_i;
int a_id;
int a_end;
int c_id;
int c_end;
int oa;
int oc;
int _dycp20_n;
int facing;
int _find_sharp_bridges_m_n;
char* _find_sharp_bridges_why;
int _dycp21_n;
int _find_sharp_bridges_v;
int __cov_p;
int __top__;
int _part_axes_m_n;
int _part_axes_k;
int _dycp22_n;
int _part_axes_p;
int _part_axes_best;
int l1;
int v1;
int l2;
int v2;
int l3;
int hi;
int lo;
int i;
int cut;
int a_n;
int __band_note_v;
int _type_joints_p;
int pid;
int cnt;
int _dycp24_n;
int _type_joints_k;
int _dycp23_n;
int ji;
int cands;
int _type_joints_c;
int from_hw;
int from_bone;
int _type_joints_at;
int _type_joints_c_n;
int _dycp25_n;
int long_ax;
int normal;
char* shape;
int _type_joints_bid;
int _dycp26_n;
int non_blob_n;
int _dycp27_n;
int _type_joints_v;
int same;
char* _type_joints_s;
int _build_hierarchy_ids;
int kind;
int _build_hierarchy_i;
int _build_hierarchy_k;
int _dycp28_n;
int torso;
int pelvis_n;
int ref;
int _build_hierarchy_c_n;
int _dycp29_n;
int _build_hierarchy_g;
int _build_hierarchy_members;
int pg;
int _dycp30_n;
int _build_hierarchy_a;
int same_n;
int _build_hierarchy_links;
int to_parent_n;
int to_same_n;
int pool;
int _build_hierarchy_e;
int connected;
int cur;
int base;
int cid;
int bridge_path;
int _dycp31_n;
int _dycp32_n;
int _dycp33_n;
int _dycp34_n;
int used;
int _find_joints_i;
int changed;
int gi;
int _find_joints_c_n;
int _find_joints_d;
int _dycp38_n;
int _dycp39_n;
int _find_joints_v;
int lens_n;
int thick_n;
int total;
int _dycp40_n;
int ratios;
int over_n;
int _report_k;
char* _report_worst;
int _dycp41_n;
int _dycp42_n;
int label;
int low_txt;
int high_txt;
int _report_joints;
int _dycp43_n;
int gaps;
int _dycp44_n;
int _dycp45_n;
int _dycp46_n;
int sock;
int _report_g;
int name;
int tot;
int _dycp47_n;
int tag;
int _dycp48_n;
int ids_n;
int _report_i;
int _dycp50_n;
int _report_p;
int _dycp51_n;
int _hex_rgb_i;
int _bone_rgb_i;
int r;
int _assign_hardware_stem;
int _assign_hardware_ids;
int _assign_hardware_c_n;
int _assign_hardware_k;
int _assign_hardware_i;
int _assign_hardware_p;
int bid;
int c;
int _assign_hardware_v;
int _dycp52_n;
int _;
int _dycp53_n;
int _dycp54_n;
int _dycp55_n;
int _dycp56_n;
int _dycp57_n;
int _dycp58_n;
int _link_points_p;
int _link_points_a;
int _link_points_q;
int _link_points_step;
int _link_points_k;
int _link_points_j;
int _dycp59_n;
int _link_points_i;
int _joint_points_t;
int _joint_points_c;
int th_n;
int _joint_points_r;
int _joint_points_at;
int _joint_points_ax;
int _joint_points_half;
int _joint_points_k;
int _joint_points_i;
int _dycp60_n;
int _joint_points_d;
int _socket_points_gap;
int _socket_points_near;
int _seg_count_r;
int _seg_count_step;
int _seg_count_k;
int _ex6;
int _write_segments_pts;
int _dycp61_n;
int _write_segments_r;
int _write_segments_k;
int _write_segments_j;
int _dycp62_n;
int _write_segments_d;
int bones_pts;
int _dycp63_n;
int jp;
int _write_segments_n;
int _dycp64_n;
int _write_segments_p;
int _dycp65_n;
int _dycp66_n;
int _write_segments_stem;
int cloud;
int _main_out;
int seg;
int _main_links;
int _main_joints;
int seg_samples;
int loose_tree;
int quiet;
int _main_i;
int _main_a;
int _main_stem;
int counts_n;
int _main_b;
char* extra;
int k;
int _find_bridges_r2;
int span;

int iterable_n;
int* iterable;

double _principal_axis_cxy;
double _principal_axis_cxz;
double _principal_axis_cyy;
double _principal_axis_cyz;
double _principal_axis_czz;
double _principal_axis_cxx;
double norm;
double _principal_axis_c;
double _closest_on_seg_t;
double _span_between_joints_gap;
double d0;
double _span_between_joints_d;
double d1;
double ln;
double _span_between_joints_worst;
double _span_between_joints_q;
double loose;
double sharp;
double bridge_cm;
double bridge_near_cm;
double sharp_near_cm;
double sharp_cos;
double _build_k;
double cx;
double cy;
double cz;
double tmin;
double tmax;
double _build_t;
double _build_half;
double length;
double thick;
double _build_worst;
double dx;
double dy;
double dz;
double px;
double py;
double pz;
double _build_tc;
double ex;
double ey;
double ez;
double _build_d;
double _build_c;
double _point_seg_t;
double _find_bridges_gap;
double _find_sharp_bridges_cell;
double _find_sharp_bridges_n;
double _find_sharp_bridges_gap;
double ta;
double tb;
double part;
double __cov_cxy;
double __cov_cxz;
double __cov_cyy;
double __cov_cyz;
double __cov_czz;
double __cov_cxx;
double __cov_n;
double lam;
double __top_nn;
double _part_axes_n;
double _part_axes_nn;
double _widest_gap_best;
double _type_joints_d;
double _type_joints_r2;
double r3;
double along;
double _type_joints_nn;
double _type_joints_i;
double fc;
double _type_joints_tc;
double ac;
double end_tol;
double _find_joints_k;
double s;
double v;
double _bone_rgb_h;
double f;
double p;
double q;
double t;
double reach;
double dc;
double _assign_hardware_d;
double step_ratio;
double _link_points_d;
double _link_points_u;
double _joint_points_u;
double dim;
double _write_segments_u;
double _write_segments_v;
double seg_step;
double joint_cm;
double cover;
double ok;
double _main_n;
double _find_sharp_bridges_r2;
double _build_hierarchy_d;
double LINK_RADIUS;
double JOINT_AXIS_RATIO;
double JOINT_MIN_RADIUS;

int _principal_axis_cols_buf[DRYGON_SLOT_CAP]; static int * _principal_axis_cols = _principal_axis_cols_buf;
static int _principal_axis_cols_cap = DRYGON_SLOT_CAP;
int _principal_axis_cols_n;
char* _principal_axis_cols_lx[DRYGON_SLOT_CAP];
int _principal_axis_cols_k0[DRYGON_SLOT_CAP];
int _principal_axis_cols_k1[DRYGON_SLOT_CAP];
char* _principal_axis_cols_s0[DRYGON_SLOT_CAP];
char* _principal_axis_cols_s1[DRYGON_SLOT_CAP];
int _principal_axis_v_buf[DRYGON_SLOT_CAP]; static int * _principal_axis_v = _principal_axis_v_buf;
static int _principal_axis_v_cap = DRYGON_SLOT_CAP;
int _principal_axis_v_n;
double _principal_axis_w_buf[DRYGON_SLOT_CAP]; static double * _principal_axis_w = _principal_axis_w_buf;
static int _principal_axis_w_cap = DRYGON_SLOT_CAP;
int _principal_axis_w_n;
int _closest_on_seg_ab_buf[DRYGON_SLOT_CAP]; static int * _closest_on_seg_ab = _closest_on_seg_ab_buf;
static int _closest_on_seg_ab_cap = DRYGON_SLOT_CAP;
int _closest_on_seg_ab_n;
int _closest_on_seg_ap_buf[DRYGON_SLOT_CAP]; static int * _closest_on_seg_ap = _closest_on_seg_ap_buf;
static int _closest_on_seg_ap_cap = DRYGON_SLOT_CAP;
int _closest_on_seg_ap_n;
int kids_g_buf[DRYGON_SLOT_CAP]; static int * kids_g = kids_g_buf;
static int kids_g_cap = DRYGON_SLOT_CAP;
int kids_g_n;
int _span_between_joints_a_buf[DRYGON_SLOT_CAP]; static int * _span_between_joints_a = _span_between_joints_a_buf;
static int _span_between_joints_a_cap = DRYGON_SLOT_CAP;
int _span_between_joints_a_n;
int _span_between_joints_c_buf[DRYGON_SLOT_CAP]; static int * _span_between_joints_c = _span_between_joints_c_buf;
static int _span_between_joints_c_cap = DRYGON_SLOT_CAP;
int _span_between_joints_c_n;
double _span_between_joints_best_buf[DRYGON_SLOT_CAP]; static double * _span_between_joints_best = _span_between_joints_best_buf;
static int _span_between_joints_best_cap = DRYGON_SLOT_CAP;
int _span_between_joints_best_n;
void* bones_buf[DRYGON_SLOT_CAP]; static void* * bones = bones_buf;
static int bones_cap = DRYGON_SLOT_CAP;
int bones_n;
double head_buf[DRYGON_SLOT_CAP]; static double * head = head_buf;
static int head_cap = DRYGON_SLOT_CAP;
int head_n;
double tail_buf[DRYGON_SLOT_CAP]; static double * tail = tail_buf;
static int tail_cap = DRYGON_SLOT_CAP;
int tail_n;
double mid_buf[DRYGON_SLOT_CAP]; static double * mid = mid_buf;
static int mid_cap = DRYGON_SLOT_CAP;
int mid_n;
int _group_depth_seen_buf[DRYGON_SLOT_CAP]; static int * _group_depth_seen = _group_depth_seen_buf;
static int _group_depth_seen_cap = DRYGON_SLOT_CAP;
int _group_depth_seen_n;
int _point_seg_ab_buf[DRYGON_SLOT_CAP]; static int * _point_seg_ab = _point_seg_ab_buf;
static int _point_seg_ab_cap = DRYGON_SLOT_CAP;
int _point_seg_ab_n;
int _point_seg_ap_buf[DRYGON_SLOT_CAP]; static int * _point_seg_ap = _point_seg_ap_buf;
static int _point_seg_ap_cap = DRYGON_SLOT_CAP;
int _point_seg_ap_n;
int _point_seg_q_buf[DRYGON_SLOT_CAP]; static int * _point_seg_q = _point_seg_q_buf;
static int _point_seg_q_cap = DRYGON_SLOT_CAP;
int _point_seg_q_n;
int _find_bridges_contact_pairs_buf[DRYGON_SLOT_CAP]; static int * _find_bridges_contact_pairs = _find_bridges_contact_pairs_buf;
static int _find_bridges_contact_pairs_cap = DRYGON_SLOT_CAP;
int _find_bridges_contact_pairs_n;
int _find_bridges_k_buf[DRYGON_SLOT_CAP]; static int * _find_bridges_k = _find_bridges_k_buf;
static int _find_bridges_k_cap = DRYGON_SLOT_CAP;
int _find_bridges_k_n;
int _find_bridges_ends_buf[DRYGON_SLOT_CAP]; static int * _find_bridges_ends = _find_bridges_ends_buf;
static int _find_bridges_ends_cap = DRYGON_SLOT_CAP;
int _find_bridges_ends_n;
int _find_bridges_ends_k0[DRYGON_SLOT_CAP];
int _find_bridges_ends_k1[DRYGON_SLOT_CAP];
char* _find_bridges_ends_s0[DRYGON_SLOT_CAP];
char* _find_bridges_ends_s1[DRYGON_SLOT_CAP];
int _find_bridges_key_buf[DRYGON_SLOT_CAP]; static int * _find_bridges_key = _find_bridges_key_buf;
static int _find_bridges_key_cap = DRYGON_SLOT_CAP;
int _find_bridges_key_n;
void* _find_bridges_out_buf[DRYGON_SLOT_CAP]; static void* * _find_bridges_out = _find_bridges_out_buf;
static int _find_bridges_out_cap = DRYGON_SLOT_CAP;
int _find_bridges_out_n;
int _find_sharp_bridges_contact_pairs_buf[DRYGON_SLOT_CAP]; static int * _find_sharp_bridges_contact_pairs = _find_sharp_bridges_contact_pairs_buf;
static int _find_sharp_bridges_contact_pairs_cap = DRYGON_SLOT_CAP;
int _find_sharp_bridges_contact_pairs_n;
int _find_sharp_bridges_k_buf[DRYGON_SLOT_CAP]; static int * _find_sharp_bridges_k = _find_sharp_bridges_k_buf;
static int _find_sharp_bridges_k_cap = DRYGON_SLOT_CAP;
int _find_sharp_bridges_k_n;
int _find_sharp_bridges_ends_buf[DRYGON_SLOT_CAP]; static int * _find_sharp_bridges_ends = _find_sharp_bridges_ends_buf;
static int _find_sharp_bridges_ends_cap = DRYGON_SLOT_CAP;
int _find_sharp_bridges_ends_n;
int _find_sharp_bridges_ends_k0[DRYGON_SLOT_CAP];
int _find_sharp_bridges_ends_k1[DRYGON_SLOT_CAP];
char* _find_sharp_bridges_ends_s0[DRYGON_SLOT_CAP];
char* _find_sharp_bridges_ends_s1[DRYGON_SLOT_CAP];
int _find_sharp_bridges_key_buf[DRYGON_SLOT_CAP]; static int * _find_sharp_bridges_key = _find_sharp_bridges_key_buf;
static int _find_sharp_bridges_key_cap = DRYGON_SLOT_CAP;
int _find_sharp_bridges_key_n;
double _find_sharp_bridges_u_buf[DRYGON_SLOT_CAP]; static double * _find_sharp_bridges_u = _find_sharp_bridges_u_buf;
static int _find_sharp_bridges_u_cap = DRYGON_SLOT_CAP;
int _find_sharp_bridges_u_n;
void* out_list_buf[DRYGON_SLOT_CAP]; static void* * out_list = out_list_buf;
static int out_list_cap = DRYGON_SLOT_CAP;
int out_list_n;
double __top_v_buf[DRYGON_SLOT_CAP]; static double * __top_v = __top_v_buf;
static int __top_v_cap = DRYGON_SLOT_CAP;
int __top_v_n;
double __top_w_buf[DRYGON_SLOT_CAP]; static double * __top_w = __top_w_buf;
static int __top_w_cap = DRYGON_SLOT_CAP;
int __top_w_n;
int _part_axes_cols_buf[DRYGON_SLOT_CAP]; static int * _part_axes_cols = _part_axes_cols_buf;
static int _part_axes_cols_cap = DRYGON_SLOT_CAP;
int _part_axes_cols_n;
char* _part_axes_cols_lx[DRYGON_SLOT_CAP];
int _part_axes_cols_k0[DRYGON_SLOT_CAP];
int _part_axes_cols_k1[DRYGON_SLOT_CAP];
char* _part_axes_cols_s0[DRYGON_SLOT_CAP];
char* _part_axes_cols_s1[DRYGON_SLOT_CAP];
int c2_buf[DRYGON_SLOT_CAP]; static int * c2 = c2_buf;
static int c2_cap = DRYGON_SLOT_CAP;
int c2_n;
double start_buf[DRYGON_SLOT_CAP]; static double * start = start_buf;
static int start_cap = DRYGON_SLOT_CAP;
int start_n;
int _part_axes_ax_buf[DRYGON_SLOT_CAP]; static int * _part_axes_ax = _part_axes_ax_buf;
static int _part_axes_ax_cap = DRYGON_SLOT_CAP;
int _part_axes_ax_n;
char* _type_joints_best_buf[DRYGON_SLOT_CAP]; static char* * _type_joints_best = _type_joints_best_buf;
static int _type_joints_best_cap = DRYGON_SLOT_CAP;
int _type_joints_best_n;
char _type_joints_best_t[DRYGON_SLOT_CAP];
int r2s_buf[DRYGON_SLOT_CAP]; static int * r2s = r2s_buf;
static int r2s_cap = DRYGON_SLOT_CAP;
int r2s_n;
int r3s_buf[DRYGON_SLOT_CAP]; static int * r3s = r3s_buf;
static int r3s_cap = DRYGON_SLOT_CAP;
int r3s_n;
int _type_joints_d_buf[DRYGON_SLOT_CAP]; static int * _type_joints_d = _type_joints_d_buf;
static int _type_joints_d_cap = DRYGON_SLOT_CAP;
int _type_joints_d_n;
int anchor_buf[DRYGON_SLOT_CAP]; static int * anchor = anchor_buf;
static int anchor_cap = DRYGON_SLOT_CAP;
int anchor_n;
char* _build_hierarchy_best_buf[DRYGON_SLOT_CAP]; static char* * _build_hierarchy_best = _build_hierarchy_best_buf;
static int _build_hierarchy_best_cap = DRYGON_SLOT_CAP;
int _build_hierarchy_best_n;
char _build_hierarchy_best_t[DRYGON_SLOT_CAP];
int chain_buf[DRYGON_SLOT_CAP]; static int * chain = chain_buf;
static int chain_cap = DRYGON_SLOT_CAP;
int chain_n;
int _build_hierarchy_seen_buf[DRYGON_SLOT_CAP]; static int * _build_hierarchy_seen = _build_hierarchy_seen_buf;
static int _build_hierarchy_seen_cap = DRYGON_SLOT_CAP;
int _build_hierarchy_seen_n;
int _find_joints_ends_buf[DRYGON_SLOT_CAP]; static int * _find_joints_ends = _find_joints_ends_buf;
static int _find_joints_ends_cap = DRYGON_SLOT_CAP;
int _find_joints_ends_n;
int _find_joints_ends_k0[DRYGON_SLOT_CAP];
int _find_joints_ends_k1[DRYGON_SLOT_CAP];
char* _find_joints_ends_s0[DRYGON_SLOT_CAP];
char* _find_joints_ends_s1[DRYGON_SLOT_CAP];
void* _find_joints_out_buf[DRYGON_SLOT_CAP]; static void* * _find_joints_out = _find_joints_out_buf;
static int _find_joints_out_cap = DRYGON_SLOT_CAP;
int _find_joints_out_n;
int group_buf[DRYGON_SLOT_CAP]; static int * group = group_buf;
static int group_cap = DRYGON_SLOT_CAP;
int group_n;
double LINK_RGB_buf[DRYGON_SLOT_CAP]; static double * LINK_RGB = LINK_RGB_buf;
static int LINK_RGB_cap = DRYGON_SLOT_CAP;
int LINK_RGB_n;
double SOCKET_RGB_buf[DRYGON_SLOT_CAP]; static double * SOCKET_RGB = SOCKET_RGB_buf;
static int SOCKET_RGB_cap = DRYGON_SLOT_CAP;
int SOCKET_RGB_n;
int _assign_hardware_segs_buf[DRYGON_SLOT_CAP]; static int * _assign_hardware_segs = _assign_hardware_segs_buf;
static int _assign_hardware_segs_cap = DRYGON_SLOT_CAP;
int _assign_hardware_segs_n;
int _assign_hardware_segs_k0[DRYGON_SLOT_CAP];
int _assign_hardware_segs_k1[DRYGON_SLOT_CAP];
char* _assign_hardware_segs_s0[DRYGON_SLOT_CAP];
char* _assign_hardware_segs_s1[DRYGON_SLOT_CAP];
int draws_buf[DRYGON_SLOT_CAP]; static int * draws = draws_buf;
static int draws_cap = DRYGON_SLOT_CAP;
int draws_n;
int draws_k0[DRYGON_SLOT_CAP];
int draws_k1[DRYGON_SLOT_CAP];
char* draws_s0[DRYGON_SLOT_CAP];
char* draws_s1[DRYGON_SLOT_CAP];
int owned_buf[DRYGON_SLOT_CAP]; static int * owned = owned_buf;
static int owned_cap = DRYGON_SLOT_CAP;
int owned_n;
int src_buf[DRYGON_SLOT_CAP]; static int * src = src_buf;
static int src_cap = DRYGON_SLOT_CAP;
int src_n;
int dists_buf[DRYGON_SLOT_CAP]; static int * dists = dists_buf;
static int dists_cap = DRYGON_SLOT_CAP;
int dists_n;
double _assign_hardware_best_buf[DRYGON_SLOT_CAP]; static double * _assign_hardware_best = _assign_hardware_best_buf;
static int _assign_hardware_best_cap = DRYGON_SLOT_CAP;
int _assign_hardware_best_n;
int _link_points_pts_buf[DRYGON_SLOT_CAP]; static int * _link_points_pts = _link_points_pts_buf;
static int _link_points_pts_cap = DRYGON_SLOT_CAP;
int _link_points_pts_n;
int _link_points_pts_k0[DRYGON_SLOT_CAP];
int _link_points_pts_k1[DRYGON_SLOT_CAP];
char* _link_points_pts_s0[DRYGON_SLOT_CAP];
char* _link_points_pts_s1[DRYGON_SLOT_CAP];
int _joint_points_pts_buf[DRYGON_SLOT_CAP]; static int * _joint_points_pts = _joint_points_pts_buf;
static int _joint_points_pts_cap = DRYGON_SLOT_CAP;
int _joint_points_pts_n;
int _joint_points_pts_k0[DRYGON_SLOT_CAP];
int _joint_points_pts_k1[DRYGON_SLOT_CAP];
char* _joint_points_pts_s0[DRYGON_SLOT_CAP];
char* _joint_points_pts_s1[DRYGON_SLOT_CAP];
int _socket_points_pts_buf[DRYGON_SLOT_CAP]; static int * _socket_points_pts = _socket_points_pts_buf;
static int _socket_points_pts_cap = DRYGON_SLOT_CAP;
int _socket_points_pts_n;
int _socket_points_pts_k0[DRYGON_SLOT_CAP];
int _socket_points_pts_k1[DRYGON_SLOT_CAP];
char* _socket_points_pts_s0[DRYGON_SLOT_CAP];
char* _socket_points_pts_s1[DRYGON_SLOT_CAP];
int _write_segments_c_buf[DRYGON_SLOT_CAP]; static int * _write_segments_c = _write_segments_c_buf;
static int _write_segments_c_cap = DRYGON_SLOT_CAP;
int _write_segments_c_n;
int _write_segments_out_buf[DRYGON_SLOT_CAP]; static int * _write_segments_out = _write_segments_out_buf;
static int _write_segments_out_cap = DRYGON_SLOT_CAP;
int _write_segments_out_n;
int _find_bridges_c_buf[DRYGON_SLOT_CAP]; static int * _find_bridges_c = _find_bridges_c_buf;
static int _find_bridges_c_cap = DRYGON_SLOT_CAP;
int _find_bridges_c_n;
int _find_sharp_bridges_c_buf[DRYGON_SLOT_CAP]; static int * _find_sharp_bridges_c = _find_sharp_bridges_c_buf;
static int _find_sharp_bridges_c_cap = DRYGON_SLOT_CAP;
int _find_sharp_bridges_c_n;
int pts_buf[DRYGON_SLOT_CAP]; static int * pts = pts_buf;
static int pts_cap = DRYGON_SLOT_CAP;
int pts_n;
int rgb_buf[DRYGON_SLOT_CAP]; static int * rgb = rgb_buf;
static int rgb_cap = DRYGON_SLOT_CAP;
int rgb_n;
int rad_buf[DRYGON_SLOT_CAP]; static int * rad = rad_buf;
static int rad_cap = DRYGON_SLOT_CAP;
int rad_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
double v_buf[DRYGON_SLOT_CAP]; static double * v = v_buf;
static int v_cap = DRYGON_SLOT_CAP;
int v_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int d_buf[DRYGON_SLOT_CAP]; static int * d = d_buf;
static int d_cap = DRYGON_SLOT_CAP;
int d_n;
double _dycp4_buf[DRYGON_SLOT_CAP]; static double * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
double _dycp5_buf[DRYGON_SLOT_CAP]; static double * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
int _dycp6_buf[DRYGON_SLOT_CAP]; static int * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
int _dycp7_buf[DRYGON_SLOT_CAP]; static int * _dycp7 = _dycp7_buf;
static int _dycp7_cap = DRYGON_SLOT_CAP;
int _dycp7_n;
int _dycp8_buf[DRYGON_SLOT_CAP]; static int * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
double _dycp9_buf[DRYGON_SLOT_CAP]; static double * _dycp9 = _dycp9_buf;
static int _dycp9_cap = DRYGON_SLOT_CAP;
int _dycp9_n;
double _dycp10_buf[DRYGON_SLOT_CAP]; static double * _dycp10 = _dycp10_buf;
static int _dycp10_cap = DRYGON_SLOT_CAP;
int _dycp10_n;
double _dycp11_buf[DRYGON_SLOT_CAP]; static double * _dycp11 = _dycp11_buf;
static int _dycp11_cap = DRYGON_SLOT_CAP;
int _dycp11_n;
double _dycp12_buf[DRYGON_SLOT_CAP]; static double * _dycp12 = _dycp12_buf;
static int _dycp12_cap = DRYGON_SLOT_CAP;
int _dycp12_n;
double _dycp13_buf[DRYGON_SLOT_CAP]; static double * _dycp13 = _dycp13_buf;
static int _dycp13_cap = DRYGON_SLOT_CAP;
int _dycp13_n;
int hw_pts_buf[DRYGON_SLOT_CAP]; static int * hw_pts = hw_pts_buf;
static int hw_pts_cap = DRYGON_SLOT_CAP;
int hw_pts_n;
int hw_part_buf[DRYGON_SLOT_CAP]; static int * hw_part = hw_part_buf;
static int hw_part_cap = DRYGON_SLOT_CAP;
int hw_part_n;
int _dycp14_buf[DRYGON_SLOT_CAP]; static int * _dycp14 = _dycp14_buf;
static int _dycp14_cap = DRYGON_SLOT_CAP;
int _dycp14_n;
int _dycp15_buf[DRYGON_SLOT_CAP]; static int * _dycp15 = _dycp15_buf;
static int _dycp15_cap = DRYGON_SLOT_CAP;
int _dycp15_n;
double m_buf[DRYGON_SLOT_CAP]; static double * m = m_buf;
static int m_cap = DRYGON_SLOT_CAP;
int m_n;
double _dycp16_buf[DRYGON_SLOT_CAP]; static double * _dycp16 = _dycp16_buf;
static int _dycp16_cap = DRYGON_SLOT_CAP;
int _dycp16_n;
double _dycp17_buf[DRYGON_SLOT_CAP]; static double * _dycp17 = _dycp17_buf;
static int _dycp17_cap = DRYGON_SLOT_CAP;
int _dycp17_n;
double _dycp18_buf[DRYGON_SLOT_CAP]; static double * _dycp18 = _dycp18_buf;
static int _dycp18_cap = DRYGON_SLOT_CAP;
int _dycp18_n;
double u_buf[DRYGON_SLOT_CAP]; static double * u = u_buf;
static int u_cap = DRYGON_SLOT_CAP;
int u_n;
double _dycp19_buf[DRYGON_SLOT_CAP]; static double * _dycp19 = _dycp19_buf;
static int _dycp19_cap = DRYGON_SLOT_CAP;
int _dycp19_n;
int contacts_buf[DRYGON_SLOT_CAP]; static int * contacts = contacts_buf;
static int contacts_cap = DRYGON_SLOT_CAP;
int contacts_n;
int _part_axes_c_buf[DRYGON_SLOT_CAP]; static int * _part_axes_c = _part_axes_c_buf;
static int _part_axes_c_cap = DRYGON_SLOT_CAP;
int _part_axes_c_n;
int _type_joints_flat_buf[DRYGON_SLOT_CAP]; static int * _type_joints_flat = _type_joints_flat_buf;
static int _type_joints_flat_cap = DRYGON_SLOT_CAP;
int _type_joints_flat_n;
int thin_buf[DRYGON_SLOT_CAP]; static int * thin = thin_buf;
static int thin_cap = DRYGON_SLOT_CAP;
int thin_n;
int across_buf[DRYGON_SLOT_CAP]; static int * across = across_buf;
static int across_cap = DRYGON_SLOT_CAP;
int across_n;
int sp_buf[DRYGON_SLOT_CAP]; static int * sp = sp_buf;
static int sp_cap = DRYGON_SLOT_CAP;
int sp_n;
int pts_all_buf[DRYGON_SLOT_CAP]; static int * pts_all = pts_all_buf;
static int pts_all_cap = DRYGON_SLOT_CAP;
int pts_all_n;
int hw_draws_buf[DRYGON_SLOT_CAP]; static int * hw_draws = hw_draws_buf;
static int hw_draws_cap = DRYGON_SLOT_CAP;
int hw_draws_n;
int hw_owner_buf[DRYGON_SLOT_CAP]; static int * hw_owner = hw_owner_buf;
static int hw_owner_cap = DRYGON_SLOT_CAP;
int hw_owner_n;
int hw_src_buf[DRYGON_SLOT_CAP]; static int * hw_src = hw_src_buf;
static int hw_src_cap = DRYGON_SLOT_CAP;
int hw_src_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
double _principal_axis_cols_th0_buf[DRYGON_SLOT_CAP]; static double * _principal_axis_cols_th0 = _principal_axis_cols_th0_buf;
static int _principal_axis_cols_th0_cap = DRYGON_SLOT_CAP;
int _principal_axis_cols_th0_n;
double _principal_axis_cols_th1_buf[DRYGON_SLOT_CAP]; static double * _principal_axis_cols_th1 = _principal_axis_cols_th1_buf;
static int _principal_axis_cols_th1_cap = DRYGON_SLOT_CAP;
int _principal_axis_cols_th1_n;
double _principal_axis_cols_th2_buf[DRYGON_SLOT_CAP]; static double * _principal_axis_cols_th2 = _principal_axis_cols_th2_buf;
static int _principal_axis_cols_th2_cap = DRYGON_SLOT_CAP;
int _principal_axis_cols_th2_n;
char* _ex0_buf[DRYGON_SLOT_CAP]; static char* * _ex0 = _ex0_buf;
static int _ex0_cap = DRYGON_SLOT_CAP;
int _ex0_n;
char* _dysq0_buf[DRYGON_SLOT_CAP]; static char* * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
int _ex1_buf[DRYGON_SLOT_CAP]; static int * _ex1 = _ex1_buf;
static int _ex1_cap = DRYGON_SLOT_CAP;
int _ex1_n;
int _dgitems0_buf[DRYGON_SLOT_CAP]; static int * _dgitems0 = _dgitems0_buf;
static int _dgitems0_cap = DRYGON_SLOT_CAP;
int _dgitems0_n;
char* _dgitems0_lx[DRYGON_SLOT_CAP];
int _dgitems0_k0[DRYGON_SLOT_CAP];
int _dgitems0_k1[DRYGON_SLOT_CAP];
char* _dgitems0_s0[DRYGON_SLOT_CAP];
char* _dgitems0_s1[DRYGON_SLOT_CAP];
int _dysq1_buf[DRYGON_SLOT_CAP]; static int * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
char* _dysq1_lx[DRYGON_SLOT_CAP];
int _dysq1_k0[DRYGON_SLOT_CAP];
int _dysq1_k1[DRYGON_SLOT_CAP];
char* _dysq1_s0[DRYGON_SLOT_CAP];
char* _dysq1_s1[DRYGON_SLOT_CAP];
char* _ex2_buf[DRYGON_SLOT_CAP]; static char* * _ex2 = _ex2_buf;
static int _ex2_cap = DRYGON_SLOT_CAP;
int _ex2_n;
char* _dylit22_buf[DRYGON_SLOT_CAP]; static char* * _dylit22 = _dylit22_buf;
static int _dylit22_cap = DRYGON_SLOT_CAP;
int _dylit22_n;
char _dylit22_t[DRYGON_SLOT_CAP];
char* _dylit23_buf[DRYGON_SLOT_CAP]; static char* * _dylit23 = _dylit23_buf;
static int _dylit23_cap = DRYGON_SLOT_CAP;
int _dylit23_n;
char _dylit23_t[DRYGON_SLOT_CAP];
int _dgitems1_buf[DRYGON_SLOT_CAP]; static int * _dgitems1 = _dgitems1_buf;
static int _dgitems1_cap = DRYGON_SLOT_CAP;
int _dgitems1_n;
char* _dgitems1_lx[DRYGON_SLOT_CAP];
int _dgitems1_k0[DRYGON_SLOT_CAP];
int _dgitems1_k1[DRYGON_SLOT_CAP];
char* _dgitems1_s0[DRYGON_SLOT_CAP];
char* _dgitems1_s1[DRYGON_SLOT_CAP];
int _dysq2_buf[DRYGON_SLOT_CAP]; static int * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
char* _dysq2_lx[DRYGON_SLOT_CAP];
int _dysq2_k0[DRYGON_SLOT_CAP];
int _dysq2_k1[DRYGON_SLOT_CAP];
char* _dysq2_s0[DRYGON_SLOT_CAP];
char* _dysq2_s1[DRYGON_SLOT_CAP];
char* _ex3_buf[DRYGON_SLOT_CAP]; static char* * _ex3 = _ex3_buf;
static int _ex3_cap = DRYGON_SLOT_CAP;
int _ex3_n;
double _dysq3_buf[DRYGON_SLOT_CAP]; static double * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;
int _part_axes_cols_th0_buf[DRYGON_SLOT_CAP]; static int * _part_axes_cols_th0 = _part_axes_cols_th0_buf;
static int _part_axes_cols_th0_cap = DRYGON_SLOT_CAP;
int _part_axes_cols_th0_n;
int _part_axes_cols_th1_buf[DRYGON_SLOT_CAP]; static int * _part_axes_cols_th1 = _part_axes_cols_th1_buf;
static int _part_axes_cols_th1_cap = DRYGON_SLOT_CAP;
int _part_axes_cols_th1_n;
int _part_axes_cols_th2_buf[DRYGON_SLOT_CAP]; static int * _part_axes_cols_th2 = _part_axes_cols_th2_buf;
static int _part_axes_cols_th2_cap = DRYGON_SLOT_CAP;
int _part_axes_cols_th2_n;
int _widest_gap_s_buf[DRYGON_SLOT_CAP]; static int * _widest_gap_s = _widest_gap_s_buf;
static int _widest_gap_s_cap = DRYGON_SLOT_CAP;
int _widest_gap_s_n;
int _dysq4_buf[DRYGON_SLOT_CAP]; static int * _dysq4 = _dysq4_buf;
static int _dysq4_cap = DRYGON_SLOT_CAP;
int _dysq4_n;
int _dysq5_buf[DRYGON_SLOT_CAP]; static int * _dysq5 = _dysq5_buf;
static int _dysq5_cap = DRYGON_SLOT_CAP;
int _dysq5_n;
int _type_joints_ps_buf[DRYGON_SLOT_CAP]; static int * _type_joints_ps = _type_joints_ps_buf;
static int _type_joints_ps_cap = DRYGON_SLOT_CAP;
int _type_joints_ps_n;
char* _dysq6_buf[DRYGON_SLOT_CAP]; static char* * _dysq6 = _dysq6_buf;
static int _dysq6_cap = DRYGON_SLOT_CAP;
int _dysq6_n;
int _ex4_buf[DRYGON_SLOT_CAP]; static int * _ex4 = _ex4_buf;
static int _ex4_cap = DRYGON_SLOT_CAP;
int _ex4_n;
int _dysq7_buf[DRYGON_SLOT_CAP]; static int * _dysq7 = _dysq7_buf;
static int _dysq7_cap = DRYGON_SLOT_CAP;
int _dysq7_n;
int _ex5_buf[DRYGON_SLOT_CAP]; static int * _ex5 = _ex5_buf;
static int _ex5_cap = DRYGON_SLOT_CAP;
int _ex5_n;
char* _dylit33_buf[DRYGON_SLOT_CAP]; static char* * _dylit33 = _dylit33_buf;
static int _dylit33_cap = DRYGON_SLOT_CAP;
int _dylit33_n;
char _dylit33_t[DRYGON_SLOT_CAP];
char* _dylit34_buf[DRYGON_SLOT_CAP]; static char* * _dylit34 = _dylit34_buf;
static int _dylit34_cap = DRYGON_SLOT_CAP;
int _dylit34_n;
char _dylit34_t[DRYGON_SLOT_CAP];
int _dysq8_buf[DRYGON_SLOT_CAP]; static int * _dysq8 = _dysq8_buf;
static int _dysq8_cap = DRYGON_SLOT_CAP;
int _dysq8_n;
int _find_joints_members_buf[DRYGON_SLOT_CAP]; static int * _find_joints_members = _find_joints_members_buf;
static int _find_joints_members_cap = DRYGON_SLOT_CAP;
int _find_joints_members_n;
int _dysq9_buf[DRYGON_SLOT_CAP]; static int * _dysq9 = _dysq9_buf;
static int _dysq9_cap = DRYGON_SLOT_CAP;
int _dysq9_n;
int _dysq10_buf[DRYGON_SLOT_CAP]; static int * _dysq10 = _dysq10_buf;
static int _dysq10_cap = DRYGON_SLOT_CAP;
int _dysq10_n;
int _dysq11_buf[DRYGON_SLOT_CAP]; static int * _dysq11 = _dysq11_buf;
static int _dysq11_cap = DRYGON_SLOT_CAP;
int _dysq11_n;
int tops_buf[DRYGON_SLOT_CAP]; static int * tops = tops_buf;
static int tops_cap = DRYGON_SLOT_CAP;
int tops_n;
int _dysq12_buf[DRYGON_SLOT_CAP]; static int * _dysq12 = _dysq12_buf;
static int _dysq12_cap = DRYGON_SLOT_CAP;
int _dysq12_n;
char* _dylit40_buf[DRYGON_SLOT_CAP]; static char* * _dylit40 = _dylit40_buf;
static int _dylit40_cap = DRYGON_SLOT_CAP;
int _dylit40_n;
char _dylit40_t[DRYGON_SLOT_CAP];
char* _dylit41_buf[DRYGON_SLOT_CAP]; static char* * _dylit41 = _dylit41_buf;
static int _dylit41_cap = DRYGON_SLOT_CAP;
int _dylit41_n;
char _dylit41_t[DRYGON_SLOT_CAP];
double _dysq13_buf[DRYGON_SLOT_CAP]; static double * _dysq13 = _dysq13_buf;
static int _dysq13_cap = DRYGON_SLOT_CAP;
int _dysq13_n;
double _dysq14_buf[DRYGON_SLOT_CAP]; static double * _dysq14 = _dysq14_buf;
static int _dysq14_cap = DRYGON_SLOT_CAP;
int _dysq14_n;

int _cap_part_between_near;

int _als_loose_near;

char* _end_groups_out_k[DRYGON_SLOT_CAP];
char* _end_groups_out_v[DRYGON_SLOT_CAP];
int _end_groups_out_n;
int _end_groups_out_kk[DRYGON_SLOT_CAP];
int _span_between_joints_byid_k[DRYGON_SLOT_CAP];
char* _span_between_joints_byid_v[DRYGON_SLOT_CAP];
int _span_between_joints_byid_n;
int _span_between_joints_byid_kk[DRYGON_SLOT_CAP];
int _span_between_joints_jof_k[DRYGON_SLOT_CAP];
int _span_between_joints_jof_v[DRYGON_SLOT_CAP];
int _span_between_joints_jof_n;
int _span_between_joints_jof_kk[DRYGON_SLOT_CAP];
char* kids_k[DRYGON_SLOT_CAP];
int kids_v[DRYGON_SLOT_CAP];
int kids_n;
int kids_kk[DRYGON_SLOT_CAP];
int group_pts_k[DRYGON_SLOT_CAP];
int group_pts_v[DRYGON_SLOT_CAP];
int group_pts_n;
int group_pts_kk[DRYGON_SLOT_CAP];
int new_k[DRYGON_SLOT_CAP];
int new_v[DRYGON_SLOT_CAP];
int new_n;
int new_kk[DRYGON_SLOT_CAP];
int _build_meta_k[DRYGON_SLOT_CAP];
int _build_meta_v[DRYGON_SLOT_CAP];
int _build_meta_n;
int _build_meta_kk[DRYGON_SLOT_CAP];
int _build_members_k[DRYGON_SLOT_CAP];
char* _build_members_v[DRYGON_SLOT_CAP];
int _build_members_n;
int _build_members_kk[DRYGON_SLOT_CAP];
char* bags_k[DRYGON_SLOT_CAP];
int bags_v[DRYGON_SLOT_CAP];
int bags_n;
int bags_kk[DRYGON_SLOT_CAP];
int touch_k[DRYGON_SLOT_CAP];
double touch_v[DRYGON_SLOT_CAP];
int touch_n;
int touch_kk[DRYGON_SLOT_CAP];
char* GROUP_PARENT_k[DRYGON_SLOT_CAP];
char* GROUP_PARENT_v[DRYGON_SLOT_CAP];
int GROUP_PARENT_n;
int GROUP_PARENT_kk[DRYGON_SLOT_CAP];
char* _find_bridges_grid_k[DRYGON_SLOT_CAP];
int _find_bridges_grid_v[DRYGON_SLOT_CAP];
int _find_bridges_grid_n;
int _find_bridges_grid_kk[DRYGON_SLOT_CAP];
int _find_bridges_best_k[DRYGON_SLOT_CAP];
int _find_bridges_best_v[DRYGON_SLOT_CAP];
int _find_bridges_best_n;
int _find_bridges_best_kk[DRYGON_SLOT_CAP];
char* _find_sharp_bridges_grid_k[DRYGON_SLOT_CAP];
int _find_sharp_bridges_grid_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_grid_n;
int _find_sharp_bridges_grid_kk[DRYGON_SLOT_CAP];
int _find_sharp_bridges_out_k[DRYGON_SLOT_CAP];
int _find_sharp_bridges_out_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_out_n;
int _find_sharp_bridges_out_kk[DRYGON_SLOT_CAP];
int _find_sharp_bridges_segs_k[DRYGON_SLOT_CAP];
int _find_sharp_bridges_segs_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_segs_n;
int _find_sharp_bridges_segs_kk[DRYGON_SLOT_CAP];
int _find_sharp_bridges_best_k[DRYGON_SLOT_CAP];
int _find_sharp_bridges_best_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_best_n;
int _find_sharp_bridges_best_kk[DRYGON_SLOT_CAP];
int _type_joints_byid_k[DRYGON_SLOT_CAP];
char* _type_joints_byid_v[DRYGON_SLOT_CAP];
int _type_joints_byid_n;
int _type_joints_byid_kk[DRYGON_SLOT_CAP];
char* part_pts_k[DRYGON_SLOT_CAP];
int part_pts_v[DRYGON_SLOT_CAP];
int part_pts_n;
int part_pts_kk[DRYGON_SLOT_CAP];
int part_own_k[DRYGON_SLOT_CAP];
int part_own_v[DRYGON_SLOT_CAP];
int part_own_n;
int part_own_kk[DRYGON_SLOT_CAP];
int part_bone_k[DRYGON_SLOT_CAP];
int part_bone_v[DRYGON_SLOT_CAP];
int part_bone_n;
int part_bone_kk[DRYGON_SLOT_CAP];
char* centroid_k[DRYGON_SLOT_CAP];
int centroid_v[DRYGON_SLOT_CAP];
int centroid_n;
int centroid_kk[DRYGON_SLOT_CAP];
char* _type_joints_jof_k[DRYGON_SLOT_CAP];
int _type_joints_jof_v[DRYGON_SLOT_CAP];
int _type_joints_jof_n;
int _type_joints_jof_kk[DRYGON_SLOT_CAP];
int mine_k[DRYGON_SLOT_CAP];
int mine_v[DRYGON_SLOT_CAP];
int mine_n;
int mine_kk[DRYGON_SLOT_CAP];
int chosen_k[DRYGON_SLOT_CAP];
int chosen_v[DRYGON_SLOT_CAP];
int chosen_n;
int chosen_kk[DRYGON_SLOT_CAP];
int shaped_k[DRYGON_SLOT_CAP];
int shaped_v[DRYGON_SLOT_CAP];
int shaped_n;
int shaped_kk[DRYGON_SLOT_CAP];
int axis_of_k[DRYGON_SLOT_CAP];
int axis_of_v[DRYGON_SLOT_CAP];
int axis_of_n;
int axis_of_kk[DRYGON_SLOT_CAP];
char* along_of_k[DRYGON_SLOT_CAP];
double along_of_v[DRYGON_SLOT_CAP];
int along_of_n;
int along_of_kk[DRYGON_SLOT_CAP];
char* _type_joints_counts_k[DRYGON_SLOT_CAP];
int _type_joints_counts_v[DRYGON_SLOT_CAP];
int _type_joints_counts_n;
int _type_joints_counts_kk[DRYGON_SLOT_CAP];
char* again_k[DRYGON_SLOT_CAP];
int again_v[DRYGON_SLOT_CAP];
int again_n;
int again_kk[DRYGON_SLOT_CAP];
int _build_hierarchy_byid_k[DRYGON_SLOT_CAP];
char* _build_hierarchy_byid_v[DRYGON_SLOT_CAP];
int _build_hierarchy_byid_n;
int _build_hierarchy_byid_kk[DRYGON_SLOT_CAP];
int jlink_k[DRYGON_SLOT_CAP];
int jlink_v[DRYGON_SLOT_CAP];
int jlink_n;
int jlink_kk[DRYGON_SLOT_CAP];
int jkind_k[DRYGON_SLOT_CAP];
int jkind_v[DRYGON_SLOT_CAP];
int jkind_n;
int jkind_kk[DRYGON_SLOT_CAP];
int parent_k[DRYGON_SLOT_CAP];
int parent_v[DRYGON_SLOT_CAP];
int parent_n;
int parent_kk[DRYGON_SLOT_CAP];
int how_k[DRYGON_SLOT_CAP];
char* how_v[DRYGON_SLOT_CAP];
int how_n;
int how_kk[DRYGON_SLOT_CAP];
int attach_k[DRYGON_SLOT_CAP];
int attach_v[DRYGON_SLOT_CAP];
int attach_n;
int attach_kk[DRYGON_SLOT_CAP];
char* _build_hierarchy_groups_k[DRYGON_SLOT_CAP];
int _build_hierarchy_groups_v[DRYGON_SLOT_CAP];
int _build_hierarchy_groups_n;
int _build_hierarchy_groups_kk[DRYGON_SLOT_CAP];
int depth_k[DRYGON_SLOT_CAP];
int depth_v[DRYGON_SLOT_CAP];
int depth_n;
int depth_kk[DRYGON_SLOT_CAP];
int _dycp36_k[DRYGON_SLOT_CAP];
int _dycp36_v[DRYGON_SLOT_CAP];
int _dycp36_n;
int _dycp36_kk[DRYGON_SLOT_CAP];
int _dycp37_k[DRYGON_SLOT_CAP];
int _dycp37_v[DRYGON_SLOT_CAP];
int _dycp37_n;
int _dycp37_kk[DRYGON_SLOT_CAP];
int _report_why_k[DRYGON_SLOT_CAP];
int _report_why_v[DRYGON_SLOT_CAP];
int _report_why_n;
int _report_why_kk[DRYGON_SLOT_CAP];
int _report_groups_k[DRYGON_SLOT_CAP];
int _report_groups_v[DRYGON_SLOT_CAP];
int _report_groups_n;
int _report_groups_kk[DRYGON_SLOT_CAP];
int _report_par_k[DRYGON_SLOT_CAP];
int _report_par_v[DRYGON_SLOT_CAP];
int _report_par_n;
int _report_par_kk[DRYGON_SLOT_CAP];
int _dycp49_k[DRYGON_SLOT_CAP];
int _dycp49_v[DRYGON_SLOT_CAP];
int _dycp49_n;
int _dycp49_kk[DRYGON_SLOT_CAP];
char* JOINT_RGB_k[DRYGON_SLOT_CAP];
char* JOINT_RGB_v[DRYGON_SLOT_CAP];
int JOINT_RGB_n;
int JOINT_RGB_kk[DRYGON_SLOT_CAP];
int per_k[DRYGON_SLOT_CAP];
int per_v[DRYGON_SLOT_CAP];
int per_n;
int per_kk[DRYGON_SLOT_CAP];
int _assign_hardware_counts_k[DRYGON_SLOT_CAP];
int _assign_hardware_counts_v[DRYGON_SLOT_CAP];
int _assign_hardware_counts_n;
int _assign_hardware_counts_kk[DRYGON_SLOT_CAP];
int _link_points_byid_k[DRYGON_SLOT_CAP];
char* _link_points_byid_v[DRYGON_SLOT_CAP];
int _link_points_byid_n;
int _link_points_byid_kk[DRYGON_SLOT_CAP];
int _joint_points_byid_k[DRYGON_SLOT_CAP];
char* _joint_points_byid_v[DRYGON_SLOT_CAP];
int _joint_points_byid_n;
int _joint_points_byid_kk[DRYGON_SLOT_CAP];
char* side_k[DRYGON_SLOT_CAP];
char* side_v[DRYGON_SLOT_CAP];
int side_n;
int side_kk[DRYGON_SLOT_CAP];
int _main_meta_k[DRYGON_SLOT_CAP];
int _main_meta_v[DRYGON_SLOT_CAP];
int _main_meta_n;
int _main_meta_kk[DRYGON_SLOT_CAP];
char* clean_k[DRYGON_SLOT_CAP];
double clean_v[DRYGON_SLOT_CAP];
int clean_n;
int clean_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* _end_groups_j_k[DRYGON_SLOT_CAP];
int _end_groups_j_v[DRYGON_SLOT_CAP];
int _end_groups_j_n;
int _end_groups_j_kk[DRYGON_SLOT_CAP];
char* have_k[DRYGON_SLOT_CAP];
char* have_v[DRYGON_SLOT_CAP];
int have_n;
int have_kk[DRYGON_SLOT_CAP];
char* _span_between_joints_b_k[DRYGON_SLOT_CAP];
char* _span_between_joints_b_v[DRYGON_SLOT_CAP];
int _span_between_joints_b_n;
int _span_between_joints_b_kk[DRYGON_SLOT_CAP];
char* _span_between_joints_j_k[DRYGON_SLOT_CAP];
int _span_between_joints_j_v[DRYGON_SLOT_CAP];
int _span_between_joints_j_n;
int _span_between_joints_j_kk[DRYGON_SLOT_CAP];
char* _span_between_joints_par_k[DRYGON_SLOT_CAP];
int _span_between_joints_par_v[DRYGON_SLOT_CAP];
int _span_between_joints_par_n;
int _span_between_joints_par_kk[DRYGON_SLOT_CAP];
char* ch_k[DRYGON_SLOT_CAP];
int ch_v[DRYGON_SLOT_CAP];
int ch_n;
int ch_kk[DRYGON_SLOT_CAP];
char* _find_all_joints_j_k[DRYGON_SLOT_CAP];
char* _find_all_joints_j_v[DRYGON_SLOT_CAP];
int _find_all_joints_j_n;
int _find_all_joints_j_kk[DRYGON_SLOT_CAP];
char* m_k[DRYGON_SLOT_CAP];
double m_v[DRYGON_SLOT_CAP];
int m_n;
int m_kk[DRYGON_SLOT_CAP];
char* _build_b_k[DRYGON_SLOT_CAP];
int _build_b_v[DRYGON_SLOT_CAP];
int _build_b_n;
int _build_b_kk[DRYGON_SLOT_CAP];
char* _find_bridges_j_k[DRYGON_SLOT_CAP];
int _find_bridges_j_v[DRYGON_SLOT_CAP];
int _find_bridges_j_n;
int _find_bridges_j_kk[DRYGON_SLOT_CAP];
char* _find_bridges_b_k[DRYGON_SLOT_CAP];
int _find_bridges_b_v[DRYGON_SLOT_CAP];
int _find_bridges_b_n;
int _find_bridges_b_kk[DRYGON_SLOT_CAP];
char* _find_sharp_bridges_j_k[DRYGON_SLOT_CAP];
int _find_sharp_bridges_j_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_j_n;
int _find_sharp_bridges_j_kk[DRYGON_SLOT_CAP];
char* _find_sharp_bridges_b_k[DRYGON_SLOT_CAP];
int _find_sharp_bridges_b_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_b_n;
int _find_sharp_bridges_b_kk[DRYGON_SLOT_CAP];
char* _type_joints_b_k[DRYGON_SLOT_CAP];
int _type_joints_b_v[DRYGON_SLOT_CAP];
int _type_joints_b_n;
int _type_joints_b_kk[DRYGON_SLOT_CAP];
char* _type_joints_j_k[DRYGON_SLOT_CAP];
char* _type_joints_j_v[DRYGON_SLOT_CAP];
int _type_joints_j_n;
int _type_joints_j_kk[DRYGON_SLOT_CAP];
char* _build_hierarchy_b_k[DRYGON_SLOT_CAP];
int _build_hierarchy_b_v[DRYGON_SLOT_CAP];
int _build_hierarchy_b_n;
int _build_hierarchy_b_kk[DRYGON_SLOT_CAP];
char* _build_hierarchy_j_k[DRYGON_SLOT_CAP];
int _build_hierarchy_j_v[DRYGON_SLOT_CAP];
int _build_hierarchy_j_n;
int _build_hierarchy_j_kk[DRYGON_SLOT_CAP];
char* root_k[DRYGON_SLOT_CAP];
int root_v[DRYGON_SLOT_CAP];
int root_n;
int root_kk[DRYGON_SLOT_CAP];
char* _build_hierarchy_o_k[DRYGON_SLOT_CAP];
int _build_hierarchy_o_v[DRYGON_SLOT_CAP];
int _build_hierarchy_o_n;
int _build_hierarchy_o_kk[DRYGON_SLOT_CAP];
char* _find_joints_b_k[DRYGON_SLOT_CAP];
int _find_joints_b_v[DRYGON_SLOT_CAP];
int _find_joints_b_n;
int _find_joints_b_kk[DRYGON_SLOT_CAP];
char* _find_joints_j_k[DRYGON_SLOT_CAP];
int _find_joints_j_v[DRYGON_SLOT_CAP];
int _find_joints_j_n;
int _find_joints_j_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* _report_b_k[DRYGON_SLOT_CAP];
int _report_b_v[DRYGON_SLOT_CAP];
int _report_b_n;
int _report_b_kk[DRYGON_SLOT_CAP];
char* longest_k[DRYGON_SLOT_CAP];
int longest_v[DRYGON_SLOT_CAP];
int longest_n;
int longest_kk[DRYGON_SLOT_CAP];
char* shortest_k[DRYGON_SLOT_CAP];
int shortest_v[DRYGON_SLOT_CAP];
int shortest_n;
int shortest_kk[DRYGON_SLOT_CAP];
char* js_k[DRYGON_SLOT_CAP];
int js_v[DRYGON_SLOT_CAP];
int js_n;
int js_kk[DRYGON_SLOT_CAP];
char* _report_j_k[DRYGON_SLOT_CAP];
int _report_j_v[DRYGON_SLOT_CAP];
int _report_j_n;
int _report_j_kk[DRYGON_SLOT_CAP];
char* _report_t_k[DRYGON_SLOT_CAP];
int _report_t_v[DRYGON_SLOT_CAP];
int _report_t_n;
int _report_t_kk[DRYGON_SLOT_CAP];
char* _report_c_k[DRYGON_SLOT_CAP];
int _report_c_v[DRYGON_SLOT_CAP];
int _report_c_n;
int _report_c_kk[DRYGON_SLOT_CAP];
char* hw_k[DRYGON_SLOT_CAP];
int hw_v[DRYGON_SLOT_CAP];
int hw_n;
int hw_kk[DRYGON_SLOT_CAP];
char* hh_k[DRYGON_SLOT_CAP];
int hh_v[DRYGON_SLOT_CAP];
int hh_n;
int hh_kk[DRYGON_SLOT_CAP];
char* _report_h_k[DRYGON_SLOT_CAP];
int _report_h_v[DRYGON_SLOT_CAP];
int _report_h_n;
int _report_h_kk[DRYGON_SLOT_CAP];
char* _assign_hardware_b_k[DRYGON_SLOT_CAP];
int _assign_hardware_b_v[DRYGON_SLOT_CAP];
int _assign_hardware_b_n;
int _assign_hardware_b_kk[DRYGON_SLOT_CAP];
char* _assign_hardware_worst_k[DRYGON_SLOT_CAP];
int _assign_hardware_worst_v[DRYGON_SLOT_CAP];
int _assign_hardware_worst_n;
int _assign_hardware_worst_kk[DRYGON_SLOT_CAP];
char* _link_points_b_k[DRYGON_SLOT_CAP];
int _link_points_b_v[DRYGON_SLOT_CAP];
int _link_points_b_n;
int _link_points_b_kk[DRYGON_SLOT_CAP];
char* _link_points_par_k[DRYGON_SLOT_CAP];
int _link_points_par_v[DRYGON_SLOT_CAP];
int _link_points_par_n;
int _link_points_par_kk[DRYGON_SLOT_CAP];
char* _joint_points_b_k[DRYGON_SLOT_CAP];
int _joint_points_b_v[DRYGON_SLOT_CAP];
int _joint_points_b_n;
int _joint_points_b_kk[DRYGON_SLOT_CAP];
char* _joint_points_j_k[DRYGON_SLOT_CAP];
int _joint_points_j_v[DRYGON_SLOT_CAP];
int _joint_points_j_n;
int _joint_points_j_kk[DRYGON_SLOT_CAP];
char* _socket_points_b_k[DRYGON_SLOT_CAP];
int _socket_points_b_v[DRYGON_SLOT_CAP];
int _socket_points_b_n;
int _socket_points_b_kk[DRYGON_SLOT_CAP];
char* _write_segments_b_k[DRYGON_SLOT_CAP];
int _write_segments_b_v[DRYGON_SLOT_CAP];
int _write_segments_b_n;
int _write_segments_b_kk[DRYGON_SLOT_CAP];
char* hierarchy_k[DRYGON_SLOT_CAP];
int hierarchy_v[DRYGON_SLOT_CAP];
int hierarchy_n;
int hierarchy_kk[DRYGON_SLOT_CAP];
char* h_loose_k[DRYGON_SLOT_CAP];
int h_loose_v[DRYGON_SLOT_CAP];
int h_loose_n;
int h_loose_kk[DRYGON_SLOT_CAP];
char* joint_types_k[DRYGON_SLOT_CAP];
int joint_types_v[DRYGON_SLOT_CAP];
int joint_types_n;
int joint_types_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _dycp0_k[DRYGON_SLOT_CAP];
double _dycp0_v[DRYGON_SLOT_CAP];
int _dycp0_n;
int _dycp0_kk[DRYGON_SLOT_CAP];
int _principal_axis_v_k[DRYGON_SLOT_CAP];
double _principal_axis_v_v[DRYGON_SLOT_CAP];
int _principal_axis_v_n;
int _principal_axis_v_kk[DRYGON_SLOT_CAP];
int _dycp1_k[DRYGON_SLOT_CAP];
double _dycp1_v[DRYGON_SLOT_CAP];
int _dycp1_n;
int _dycp1_kk[DRYGON_SLOT_CAP];
int _dycp2_k[DRYGON_SLOT_CAP];
double _dycp2_v[DRYGON_SLOT_CAP];
int _dycp2_n;
int _dycp2_kk[DRYGON_SLOT_CAP];
int _dycp4_k[DRYGON_SLOT_CAP];
double _dycp4_v[DRYGON_SLOT_CAP];
int _dycp4_n;
int _dycp4_kk[DRYGON_SLOT_CAP];
int _dycp5_k[DRYGON_SLOT_CAP];
double _dycp5_v[DRYGON_SLOT_CAP];
int _dycp5_n;
int _dycp5_kk[DRYGON_SLOT_CAP];
int _dycp9_k[DRYGON_SLOT_CAP];
double _dycp9_v[DRYGON_SLOT_CAP];
int _dycp9_n;
int _dycp9_kk[DRYGON_SLOT_CAP];
int _dycp10_k[DRYGON_SLOT_CAP];
double _dycp10_v[DRYGON_SLOT_CAP];
int _dycp10_n;
int _dycp10_kk[DRYGON_SLOT_CAP];
int _dycp11_k[DRYGON_SLOT_CAP];
double _dycp11_v[DRYGON_SLOT_CAP];
int _dycp11_n;
int _dycp11_kk[DRYGON_SLOT_CAP];
int _dycp12_k[DRYGON_SLOT_CAP];
double _dycp12_v[DRYGON_SLOT_CAP];
int _dycp12_n;
int _dycp12_kk[DRYGON_SLOT_CAP];
int _dycp13_k[DRYGON_SLOT_CAP];
double _dycp13_v[DRYGON_SLOT_CAP];
int _dycp13_n;
int _dycp13_kk[DRYGON_SLOT_CAP];
int _dycp16_k[DRYGON_SLOT_CAP];
double _dycp16_v[DRYGON_SLOT_CAP];
int _dycp16_n;
int _dycp16_kk[DRYGON_SLOT_CAP];
int _dycp17_k[DRYGON_SLOT_CAP];
double _dycp17_v[DRYGON_SLOT_CAP];
int _dycp17_n;
int _dycp17_kk[DRYGON_SLOT_CAP];
int _dycp18_k[DRYGON_SLOT_CAP];
double _dycp18_v[DRYGON_SLOT_CAP];
int _dycp18_n;
int _dycp18_kk[DRYGON_SLOT_CAP];
int _find_sharp_bridges_u_k[DRYGON_SLOT_CAP];
double _find_sharp_bridges_u_v[DRYGON_SLOT_CAP];
int _find_sharp_bridges_u_n;
int _find_sharp_bridges_u_kk[DRYGON_SLOT_CAP];
int _dycp19_k[DRYGON_SLOT_CAP];
double _dycp19_v[DRYGON_SLOT_CAP];
int _dycp19_n;
int _dycp19_kk[DRYGON_SLOT_CAP];
int _dycp20_k[DRYGON_SLOT_CAP];
double _dycp20_v[DRYGON_SLOT_CAP];
int _dycp20_n;
int _dycp20_kk[DRYGON_SLOT_CAP];
int _dycp21_k[DRYGON_SLOT_CAP];
double _dycp21_v[DRYGON_SLOT_CAP];
int _dycp21_n;
int _dycp21_kk[DRYGON_SLOT_CAP];
int start_k[DRYGON_SLOT_CAP];
double start_v[DRYGON_SLOT_CAP];
int start_n;
int start_kk[DRYGON_SLOT_CAP];
int _dycp24_k[DRYGON_SLOT_CAP];
double _dycp24_v[DRYGON_SLOT_CAP];
int _dycp24_n;
int _dycp24_kk[DRYGON_SLOT_CAP];
int _type_joints_c_k[DRYGON_SLOT_CAP];
double _type_joints_c_v[DRYGON_SLOT_CAP];
int _type_joints_c_n;
int _type_joints_c_kk[DRYGON_SLOT_CAP];
int non_blob_k[DRYGON_SLOT_CAP];
double non_blob_v[DRYGON_SLOT_CAP];
int non_blob_n;
int non_blob_kk[DRYGON_SLOT_CAP];
int _dycp27_k[DRYGON_SLOT_CAP];
double _dycp27_v[DRYGON_SLOT_CAP];
int _dycp27_n;
int _dycp27_kk[DRYGON_SLOT_CAP];
int c_k[DRYGON_SLOT_CAP];
double c_v[DRYGON_SLOT_CAP];
int c_n;
int c_kk[DRYGON_SLOT_CAP];
int _dycp39_k[DRYGON_SLOT_CAP];
double _dycp39_v[DRYGON_SLOT_CAP];
int _dycp39_n;
int _dycp39_kk[DRYGON_SLOT_CAP];
char* _dycp45_k[DRYGON_SLOT_CAP];
char* _dycp45_v[DRYGON_SLOT_CAP];
int _dycp45_n;
int _dycp45_kk[DRYGON_SLOT_CAP];
char* _dycp47_k[DRYGON_SLOT_CAP];
char* _dycp47_v[DRYGON_SLOT_CAP];
int _dycp47_n;
int _dycp47_kk[DRYGON_SLOT_CAP];
char* _dycp50_k[DRYGON_SLOT_CAP];
char* _dycp50_v[DRYGON_SLOT_CAP];
int _dycp50_n;
int _dycp50_kk[DRYGON_SLOT_CAP];
int _dycp51_k[DRYGON_SLOT_CAP];
double _dycp51_v[DRYGON_SLOT_CAP];
int _dycp51_n;
int _dycp51_kk[DRYGON_SLOT_CAP];
int _dycp59_k[DRYGON_SLOT_CAP];
double _dycp59_v[DRYGON_SLOT_CAP];
int _dycp59_n;
int _dycp59_kk[DRYGON_SLOT_CAP];
int _dycp60_k[DRYGON_SLOT_CAP];
double _dycp60_v[DRYGON_SLOT_CAP];
int _dycp60_n;
int _dycp60_kk[DRYGON_SLOT_CAP];
int _dycp61_k[DRYGON_SLOT_CAP];
double _dycp61_v[DRYGON_SLOT_CAP];
int _dycp61_n;
int _dycp61_kk[DRYGON_SLOT_CAP];
int _dycp62_k[DRYGON_SLOT_CAP];
double _dycp62_v[DRYGON_SLOT_CAP];
int _dycp62_n;
int _dycp62_kk[DRYGON_SLOT_CAP];
int _dycp63_k[DRYGON_SLOT_CAP];
double _dycp63_v[DRYGON_SLOT_CAP];
int _dycp63_n;
int _dycp63_kk[DRYGON_SLOT_CAP];

static int* kids_row[DRYGON_SLOT_CAP]; static int kids_len[DRYGON_SLOT_CAP]; static int kids_cap[DRYGON_SLOT_CAP];
static int kids_find(char* key) { int i = 0; while (i < kids_n) { if (drygon_strord(kids_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void kids_push(char* key, int val) { int i = kids_find(key); if (i < 0) { i = kids_n; kids_k[i] = key; kids_v[i] = 0; kids_row[i] = 0; kids_len[i] = 0; kids_cap[i] = 0; kids_n = kids_n + 1; } if (kids_len[i] >= kids_cap[i]) { int nc = kids_cap[i] ? kids_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < kids_len[i]) { np[j] = kids_row[i][j]; j = j + 1; } kids_row[i] = np; kids_cap[i] = nc; } kids_row[i][kids_len[i]] = val; kids_len[i] = kids_len[i] + 1; }
static int kids_lenof(char* key) { int i = kids_find(key); return i < 0 ? 0 : kids_len[i]; }
static int* kids_rowof(char* key) { int i = kids_find(key); return i < 0 ? 0 : kids_row[i]; }
static int* bags_row[DRYGON_SLOT_CAP]; static int bags_len[DRYGON_SLOT_CAP]; static int bags_cap[DRYGON_SLOT_CAP];
static int bags_find(char* key) { int i = 0; while (i < bags_n) { if (drygon_strord(bags_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void bags_push(char* key, int val) { int i = bags_find(key); if (i < 0) { i = bags_n; bags_k[i] = key; bags_v[i] = 0; bags_row[i] = 0; bags_len[i] = 0; bags_cap[i] = 0; bags_n = bags_n + 1; } if (bags_len[i] >= bags_cap[i]) { int nc = bags_cap[i] ? bags_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < bags_len[i]) { np[j] = bags_row[i][j]; j = j + 1; } bags_row[i] = np; bags_cap[i] = nc; } bags_row[i][bags_len[i]] = val; bags_len[i] = bags_len[i] + 1; }
static int bags_lenof(char* key) { int i = bags_find(key); return i < 0 ? 0 : bags_len[i]; }
static int* bags_rowof(char* key) { int i = bags_find(key); return i < 0 ? 0 : bags_row[i]; }
static int* _find_bridges_grid_row[DRYGON_SLOT_CAP]; static int _find_bridges_grid_len[DRYGON_SLOT_CAP]; static int _find_bridges_grid_cap[DRYGON_SLOT_CAP];
static int _find_bridges_grid_find(char* key) { int i = 0; while (i < _find_bridges_grid_n) { if (drygon_strord(_find_bridges_grid_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void _find_bridges_grid_push(char* key, int val) { int i = _find_bridges_grid_find(key); if (i < 0) { i = _find_bridges_grid_n; _find_bridges_grid_k[i] = key; _find_bridges_grid_v[i] = 0; _find_bridges_grid_row[i] = 0; _find_bridges_grid_len[i] = 0; _find_bridges_grid_cap[i] = 0; _find_bridges_grid_n = _find_bridges_grid_n + 1; } if (_find_bridges_grid_len[i] >= _find_bridges_grid_cap[i]) { int nc = _find_bridges_grid_cap[i] ? _find_bridges_grid_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < _find_bridges_grid_len[i]) { np[j] = _find_bridges_grid_row[i][j]; j = j + 1; } _find_bridges_grid_row[i] = np; _find_bridges_grid_cap[i] = nc; } _find_bridges_grid_row[i][_find_bridges_grid_len[i]] = val; _find_bridges_grid_len[i] = _find_bridges_grid_len[i] + 1; }
static int _find_bridges_grid_lenof(char* key) { int i = _find_bridges_grid_find(key); return i < 0 ? 0 : _find_bridges_grid_len[i]; }
static int* _find_bridges_grid_rowof(char* key) { int i = _find_bridges_grid_find(key); return i < 0 ? 0 : _find_bridges_grid_row[i]; }
static int* _find_sharp_bridges_grid_row[DRYGON_SLOT_CAP]; static int _find_sharp_bridges_grid_len[DRYGON_SLOT_CAP]; static int _find_sharp_bridges_grid_cap[DRYGON_SLOT_CAP];
static int _find_sharp_bridges_grid_find(char* key) { int i = 0; while (i < _find_sharp_bridges_grid_n) { if (drygon_strord(_find_sharp_bridges_grid_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void _find_sharp_bridges_grid_push(char* key, int val) { int i = _find_sharp_bridges_grid_find(key); if (i < 0) { i = _find_sharp_bridges_grid_n; _find_sharp_bridges_grid_k[i] = key; _find_sharp_bridges_grid_v[i] = 0; _find_sharp_bridges_grid_row[i] = 0; _find_sharp_bridges_grid_len[i] = 0; _find_sharp_bridges_grid_cap[i] = 0; _find_sharp_bridges_grid_n = _find_sharp_bridges_grid_n + 1; } if (_find_sharp_bridges_grid_len[i] >= _find_sharp_bridges_grid_cap[i]) { int nc = _find_sharp_bridges_grid_cap[i] ? _find_sharp_bridges_grid_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < _find_sharp_bridges_grid_len[i]) { np[j] = _find_sharp_bridges_grid_row[i][j]; j = j + 1; } _find_sharp_bridges_grid_row[i] = np; _find_sharp_bridges_grid_cap[i] = nc; } _find_sharp_bridges_grid_row[i][_find_sharp_bridges_grid_len[i]] = val; _find_sharp_bridges_grid_len[i] = _find_sharp_bridges_grid_len[i] + 1; }
static int _find_sharp_bridges_grid_lenof(char* key) { int i = _find_sharp_bridges_grid_find(key); return i < 0 ? 0 : _find_sharp_bridges_grid_len[i]; }
static int* _find_sharp_bridges_grid_rowof(char* key) { int i = _find_sharp_bridges_grid_find(key); return i < 0 ? 0 : _find_sharp_bridges_grid_row[i]; }
static int* part_pts_row[DRYGON_SLOT_CAP]; static int part_pts_len[DRYGON_SLOT_CAP]; static int part_pts_cap[DRYGON_SLOT_CAP];
static int part_pts_find(char* key) { int i = 0; while (i < part_pts_n) { if (drygon_strord(part_pts_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void part_pts_push(char* key, int val) { int i = part_pts_find(key); if (i < 0) { i = part_pts_n; part_pts_k[i] = key; part_pts_v[i] = 0; part_pts_row[i] = 0; part_pts_len[i] = 0; part_pts_cap[i] = 0; part_pts_n = part_pts_n + 1; } if (part_pts_len[i] >= part_pts_cap[i]) { int nc = part_pts_cap[i] ? part_pts_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < part_pts_len[i]) { np[j] = part_pts_row[i][j]; j = j + 1; } part_pts_row[i] = np; part_pts_cap[i] = nc; } part_pts_row[i][part_pts_len[i]] = val; part_pts_len[i] = part_pts_len[i] + 1; }
static int part_pts_lenof(char* key) { int i = part_pts_find(key); return i < 0 ? 0 : part_pts_len[i]; }
static int* part_pts_rowof(char* key) { int i = part_pts_find(key); return i < 0 ? 0 : part_pts_row[i]; }
static int* _type_joints_jof_row[DRYGON_SLOT_CAP]; static int _type_joints_jof_len[DRYGON_SLOT_CAP]; static int _type_joints_jof_cap[DRYGON_SLOT_CAP];
static int _type_joints_jof_find(char* key) { int i = 0; while (i < _type_joints_jof_n) { if (drygon_strord(_type_joints_jof_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void _type_joints_jof_push(char* key, int val) { int i = _type_joints_jof_find(key); if (i < 0) { i = _type_joints_jof_n; _type_joints_jof_k[i] = key; _type_joints_jof_v[i] = 0; _type_joints_jof_row[i] = 0; _type_joints_jof_len[i] = 0; _type_joints_jof_cap[i] = 0; _type_joints_jof_n = _type_joints_jof_n + 1; } if (_type_joints_jof_len[i] >= _type_joints_jof_cap[i]) { int nc = _type_joints_jof_cap[i] ? _type_joints_jof_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < _type_joints_jof_len[i]) { np[j] = _type_joints_jof_row[i][j]; j = j + 1; } _type_joints_jof_row[i] = np; _type_joints_jof_cap[i] = nc; } _type_joints_jof_row[i][_type_joints_jof_len[i]] = val; _type_joints_jof_len[i] = _type_joints_jof_len[i] + 1; }
static int _type_joints_jof_lenof(char* key) { int i = _type_joints_jof_find(key); return i < 0 ? 0 : _type_joints_jof_len[i]; }
static int* _type_joints_jof_rowof(char* key) { int i = _type_joints_jof_find(key); return i < 0 ? 0 : _type_joints_jof_row[i]; }
static int* _build_hierarchy_groups_row[DRYGON_SLOT_CAP]; static int _build_hierarchy_groups_len[DRYGON_SLOT_CAP]; static int _build_hierarchy_groups_cap[DRYGON_SLOT_CAP];
static int _build_hierarchy_groups_find(char* key) { int i = 0; while (i < _build_hierarchy_groups_n) { if (drygon_strord(_build_hierarchy_groups_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void _build_hierarchy_groups_push(char* key, int val) { int i = _build_hierarchy_groups_find(key); if (i < 0) { i = _build_hierarchy_groups_n; _build_hierarchy_groups_k[i] = key; _build_hierarchy_groups_v[i] = 0; _build_hierarchy_groups_row[i] = 0; _build_hierarchy_groups_len[i] = 0; _build_hierarchy_groups_cap[i] = 0; _build_hierarchy_groups_n = _build_hierarchy_groups_n + 1; } if (_build_hierarchy_groups_len[i] >= _build_hierarchy_groups_cap[i]) { int nc = _build_hierarchy_groups_cap[i] ? _build_hierarchy_groups_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < _build_hierarchy_groups_len[i]) { np[j] = _build_hierarchy_groups_row[i][j]; j = j + 1; } _build_hierarchy_groups_row[i] = np; _build_hierarchy_groups_cap[i] = nc; } _build_hierarchy_groups_row[i][_build_hierarchy_groups_len[i]] = val; _build_hierarchy_groups_len[i] = _build_hierarchy_groups_len[i] + 1; }
static int _build_hierarchy_groups_lenof(char* key) { int i = _build_hierarchy_groups_find(key); return i < 0 ? 0 : _build_hierarchy_groups_len[i]; }
static int* _build_hierarchy_groups_rowof(char* key) { int i = _build_hierarchy_groups_find(key); return i < 0 ? 0 : _build_hierarchy_groups_row[i]; }

int _dylit0[2];
int _dylit1[1];
int _dylit2[1];
int _dylit3[1];
int _dylit4[1];
int _dylit5[2];
int _dylit6[1];
int _dylit7[1];
int _dylit8[2];
int _dylit9[1];
int _dylit10[1];
int _dylit11[1];
int _dylit12[3];
int _dylit13[2];
int _dylit14[1];
int _dylit15[2];
int _dylit16[2];
int _dylit17[2];
int _dylit18[2];
int _dylit19[2];
int _dylit20[1];
int _dylit21[2];
int _dylit24[2];
int _dylit25[1];
int _dylit26[1];
int _dylit27[1];
int _dylit28[1];
int _dylit29[2];
int _dylit30[1];
int _dylit31[1];
int _dylit32[2];
double _dylit35[2];
double _dylit36[5];
double _dylit37[2];
double _dylit38[3];
int _dylit39[3];
int _dylit42[3];
int _dylit43[1];
int _dylit44[3];
int _dylit45[3];
int _dylit46[1];
int _dylit47[3];
int _dylit48[1];

int* read_cloud(int path) {
    "The dump's ABI: int32 n, then n triples x,y,z, then n triples r,g,b,\n    then n radii -- every one a float32. Every block is point-major, which is\n    what render_frame.py's `array('f')` slices read: the xyz block is n*3\n    floats in point order, not three planes of n.";
        f = dg_open(path, "rb");
{
        _read_cloud_raw = dg_fdread(f);
    }
    dg_fdclose(f);
    if ((drygon_bytes_len(_read_cloud_raw) < 4)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("build_bones: %s is too short to hold a count", 0, path, 0, 0, 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("build_bones: %s is too short to hold a count", 0, path, 0, 0, 0, 0, 0));
    }
    _read_cloud_n = drygon_struct_unpack("<i", drygon_substr(_read_cloud_raw, 0, 4))[0];
    want = (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0);
    if ((drygon_bytes_len(_read_cloud_raw) != want)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("build_bones: %s is %d bytes, %d points need %d", 160, path, drygon_bytes_len(_read_cloud_raw), (long)(_read_cloud_n), (long)(want), 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("build_bones: %s is %d bytes, %d points need %d", 160, path, drygon_bytes_len(_read_cloud_raw), (long)(_read_cloud_n), (long)(want), 0, 0));
    }
    _read_cloud_flat = drygon_struct_unpack(drygon_pfmt("<%df", 2, (long)(drygon_strrep(_read_cloud_n, 7)), 0, 0, 0, 0, 0), drygon_substr(_read_cloud_raw, 4, 2147483647));
        _read_cloud_pts_n = 0;
    for (_read_cloud_i = 0; (_read_cloud_i < _read_cloud_n); _read_cloud_i += 1) {
        pts[(_read_cloud_pts_n) < 0 ? pts_n + (_read_cloud_pts_n) : (_read_cloud_pts_n)] = ((int[]){_read_cloud_flat[((long long)(3) * (long long)(_read_cloud_i))], _read_cloud_flat[(((long long)(3) * (long long)(_read_cloud_i)) + 1)], _read_cloud_flat[(((long long)(3) * (long long)(_read_cloud_i)) + 2)]});
        _read_cloud_pts_n = (_read_cloud_pts_n + 1);
    }
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = _read_cloud_n;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = pts_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < pts_n) { drygon_rlX[drygon_rlXn + _drlj1] = pts[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + pts_n;
    drygon_rl[1] = 0;
    return drygon_rl;
}
int* read_cloud_full(char* path) {
    "The dump's points, colours and radii, in one pass.";
        f = dg_open(path, "rb");
{
        _read_cloud_full_raw = dg_fdread(f);
    }
    dg_fdclose(f);
    _read_cloud_full_n = drygon_struct_unpack("<i", drygon_substr(_read_cloud_full_raw, 0, 4))[0];
    _read_cloud_full_flat = drygon_struct_unpack(drygon_pfmt("<%df", 2, (long)(drygon_strrep(_read_cloud_full_n, 7)), 0, 0, 0, 0, 0), drygon_substr(_read_cloud_full_raw, 4, 2147483647));
        _read_cloud_full_pts_n = 0;
    for (_read_cloud_full_i = 0; (_read_cloud_full_i < _read_cloud_full_n); _read_cloud_full_i += 1) {
        pts[(_read_cloud_full_pts_n) < 0 ? pts_n + (_read_cloud_full_pts_n) : (_read_cloud_full_pts_n)] = ((int[]){_read_cloud_full_flat[((long long)(3) * (long long)(_read_cloud_full_i))], _read_cloud_full_flat[(((long long)(3) * (long long)(_read_cloud_full_i)) + 1)], _read_cloud_full_flat[(((long long)(3) * (long long)(_read_cloud_full_i)) + 2)]});
        _read_cloud_full_pts_n = (_read_cloud_full_pts_n + 1);
    }
        rgb_n = 0;
    for (_read_cloud_full_i = 0; (_read_cloud_full_i < _read_cloud_full_n); _read_cloud_full_i += 1) {
        rgb[(rgb_n) < 0 ? rgb_n + (rgb_n) : (rgb_n)] = ((int[]){_read_cloud_full_flat[str_concat(drygon_strrep(_read_cloud_full_n, 3), ((long long)(3) * (long long)(_read_cloud_full_i)))], _read_cloud_full_flat[(py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)], _read_cloud_full_flat[(py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)]});
        rgb_n = (rgb_n + 1);
    }
        rad_n = 0;
    for (_read_cloud_full_i = 0; (_read_cloud_full_i < _read_cloud_full_n); _read_cloud_full_i += 1) {
        rad[(rad_n) < 0 ? rad_n + (rad_n) : (rad_n)] = _read_cloud_full_flat[str_concat(drygon_strrep(_read_cloud_full_n, 6), _read_cloud_full_i)];
        rad_n = (rad_n + 1);
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = _read_cloud_full_n;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = pts_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < pts_n) { drygon_rlX[drygon_rlXn + _drlj1] = pts[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + pts_n;
    drygon_rl[1] = 0;
    drygon_rlK[2] = 2;
    drygon_rlL[2] = rgb_n;
    drygon_rlO[2] = drygon_rlXn;
    int _drlj2 = 0;
    while (_drlj2 < rgb_n) { drygon_rlX[drygon_rlXn + _drlj2] = rgb[_drlj2]; _drlj2 = _drlj2 + 1; }
    drygon_rlXn = drygon_rlXn + rgb_n;
    drygon_rl[2] = 0;
    drygon_rlK[3] = 2;
    drygon_rlL[3] = rad_n;
    drygon_rlO[3] = drygon_rlXn;
    int _drlj3 = 0;
    while (_drlj3 < rad_n) { drygon_rlX[drygon_rlXn + _drlj3] = rad[_drlj3]; _drlj3 = _drlj3 + 1; }
    drygon_rlXn = drygon_rlXn + rad_n;
    drygon_rl[3] = 0;
    return drygon_rl;
}
int read_cloud_full__0(int path) {
    "The dump's points, colours and radii, in one pass.";
        f = dg_open(path, "rb");
{
        _read_cloud_full_raw = dg_fdread(f);
    }
    dg_fdclose(f);
    _read_cloud_full_n = drygon_struct_unpack("<i", drygon_substr(_read_cloud_full_raw, 0, 4))[0];
    _read_cloud_full_flat = drygon_struct_unpack(drygon_pfmt("<%df", 2, (long)(drygon_strrep(_read_cloud_full_n, 7)), 0, 0, 0, 0, 0), drygon_substr(_read_cloud_full_raw, 4, 2147483647));
        _read_cloud_full_pts_n = 0;
    for (_read_cloud_full_i = 0; (_read_cloud_full_i < _read_cloud_full_n); _read_cloud_full_i += 1) {
        pts[(_read_cloud_full_pts_n) < 0 ? pts_n + (_read_cloud_full_pts_n) : (_read_cloud_full_pts_n)] = ((int[]){_read_cloud_full_flat[((long long)(3) * (long long)(_read_cloud_full_i))], _read_cloud_full_flat[(((long long)(3) * (long long)(_read_cloud_full_i)) + 1)], _read_cloud_full_flat[(((long long)(3) * (long long)(_read_cloud_full_i)) + 2)]});
        _read_cloud_full_pts_n = (_read_cloud_full_pts_n + 1);
    }
        rgb_n = 0;
    for (_read_cloud_full_i = 0; (_read_cloud_full_i < _read_cloud_full_n); _read_cloud_full_i += 1) {
        rgb[(rgb_n) < 0 ? rgb_n + (rgb_n) : (rgb_n)] = ((int[]){_read_cloud_full_flat[str_concat(drygon_strrep(_read_cloud_full_n, 3), ((long long)(3) * (long long)(_read_cloud_full_i)))], _read_cloud_full_flat[(py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)], _read_cloud_full_flat[(py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)]});
        rgb_n = (rgb_n + 1);
    }
        rad_n = 0;
    for (_read_cloud_full_i = 0; (_read_cloud_full_i < _read_cloud_full_n); _read_cloud_full_i += 1) {
        rad[(rad_n) < 0 ? rad_n + (rad_n) : (rad_n)] = _read_cloud_full_flat[str_concat(drygon_strrep(_read_cloud_full_n, 6), _read_cloud_full_i)];
        rad_n = (rad_n + 1);
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = _read_cloud_full_n;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = pts_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < pts_n) { drygon_rlX[drygon_rlXn + _drlj1] = pts[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + pts_n;
    drygon_rl[1] = 0;
    drygon_rlK[2] = 2;
    drygon_rlL[2] = rgb_n;
    drygon_rlO[2] = drygon_rlXn;
    int _drlj2 = 0;
    while (_drlj2 < rgb_n) { drygon_rlX[drygon_rlXn + _drlj2] = rgb[_drlj2]; _drlj2 = _drlj2 + 1; }
    drygon_rlXn = drygon_rlXn + rgb_n;
    drygon_rl[2] = 0;
    drygon_rlK[3] = 2;
    drygon_rlL[3] = rad_n;
    drygon_rlO[3] = drygon_rlXn;
    int _drlj3 = 0;
    while (_drlj3 < rad_n) { drygon_rlX[drygon_rlXn + _drlj3] = rad[_drlj3]; _drlj3 = _drlj3 + 1; }
    drygon_rlXn = drygon_rlXn + rad_n;
    drygon_rl[3] = 0;
    return drygon_rl;
}
int read_bone_ids(char* path, int n) {
        f = dg_open(path, "rb");
{
        _read_bone_ids_raw = dg_fdread(f);
    }
    dg_fdclose(f);
    if ((drygon_bytes_len(_read_bone_ids_raw) != ((long long)(n) * (long long)(4)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("build_bones: %s holds %d bytes, %d ids need %d", 2, (long)(path), drygon_bytes_len(_read_bone_ids_raw), n, ((long long)(n) * (long long)(4)), 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("build_bones: %s holds %d bytes, %d ids need %d", 2, (long)(path), drygon_bytes_len(_read_bone_ids_raw), n, ((long long)(n) * (long long)(4)), 0, 0));
    }
    return drygon_struct_unpack(drygon_pfmt("<%di", 0, n, 0, 0, 0, 0, 0), _read_bone_ids_raw);
}
int read_bone_ids__0(int path, int n) {
        f = dg_open(path, "rb");
{
        _read_bone_ids_raw = dg_fdread(f);
    }
    dg_fdclose(f);
    if ((drygon_bytes_len(_read_bone_ids_raw) != ((long long)(n) * (long long)(4)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("build_bones: %s holds %d bytes, %d ids need %d", 0, path, drygon_bytes_len(_read_bone_ids_raw), n, ((long long)(n) * (long long)(4)), 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("build_bones: %s holds %d bytes, %d ids need %d", 0, path, drygon_bytes_len(_read_bone_ids_raw), n, ((long long)(n) * (long long)(4)), 0, 0));
    }
    return drygon_struct_unpack(drygon_pfmt("<%di", 0, n, 0, 0, 0, 0, 0), _read_bone_ids_raw);
}
int* principal_axis(double pts, char** centroid_k, int* centroid_v, int centroid_n) {
    "Power iteration on the covariance of pts about centroid.";
        _principal_axis_cxy = 0.0;
    _principal_axis_cxz = 0.0;
    _principal_axis_cyy = 0.0;
    _principal_axis_cyz = 0.0;
    _principal_axis_czz = 0.0;
    _principal_axis_cxx = 0.0;
    {
        char* x;
        char* y;
        char* z;
                int _dyi1 = 0;
        while (_dyi1 < pts_n) {
            TUPLE = pts[_dyi1];
            dx = (x - drygon_dgeta_is(centroid_k, centroid_v, centroid_n, 0));
            dy = (y - drygon_dgeta_is(centroid_k, centroid_v, centroid_n, 1));
            dz = (z - drygon_dgeta_is(centroid_k, centroid_v, centroid_n, 2));
            _principal_axis_cxx += (dx * dx);
            _principal_axis_cxy += (dx * dy);
            _principal_axis_cxz += (dx * dz);
            _principal_axis_cyy += (dy * dy);
            _principal_axis_cyz += (dy * dz);
            _principal_axis_czz += (dz * dz);
            _dyi1 = _dyi1 + 1;
        }
    }
        _principal_axis_cols[0] = 0;
    _principal_axis_cols_lx[0] = "(_principal_axis_cxx, _principal_axis_cxy, _principal_axis_cxz)";
    _principal_axis_cols_k0[0] = _principal_axis_cxx;
    _principal_axis_cols_k1[0] = _principal_axis_cxy;
    _principal_axis_cols[1] = 0;
    _principal_axis_cols_lx[1] = "(_principal_axis_cxy, _principal_axis_cyy, _principal_axis_cyz)";
    _principal_axis_cols_k0[1] = _principal_axis_cxy;
    _principal_axis_cols_k1[1] = _principal_axis_cyy;
    _principal_axis_cols[2] = 0;
    _principal_axis_cols_lx[2] = "(_principal_axis_cxz, _principal_axis_cyz, _principal_axis_czz)";
    _principal_axis_cols_k0[2] = _principal_axis_cxz;
    _principal_axis_cols_k1[2] = _principal_axis_cyz;
    _principal_axis_cols_th0_n = 3;
    _principal_axis_cols_th0[0] = _principal_axis_cxx;
    _principal_axis_cols_th0[1] = _principal_axis_cxy;
    _principal_axis_cols_th0[2] = _principal_axis_cxz;
    _principal_axis_cols_th1_n = 3;
    _principal_axis_cols_th1[0] = _principal_axis_cxy;
    _principal_axis_cols_th1[1] = _principal_axis_cyy;
    _principal_axis_cols_th1[2] = _principal_axis_cyz;
    _principal_axis_cols_th2_n = 3;
    _principal_axis_cols_th2[0] = _principal_axis_cxz;
    _principal_axis_cols_th2[1] = _principal_axis_cyz;
    _principal_axis_cols_th2[2] = _principal_axis_czz;
    _principal_axis_cols_n = 3;
    _principal_axis_best = ((range(3) > key) ? range(3) : key);
    _principal_axis_v[0] = _principal_axis_cols[(_principal_axis_best) < 0 ? _principal_axis_cols_n + (_principal_axis_best) : (_principal_axis_best)];
            _dycp0_n = 0;
    {
        int _principal_axis_c;
        int _dyi2 = 0;
        while (_dyi2 < _principal_axis_v_n) {
            _principal_axis_c = _principal_axis_v[_dyi2];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (_principal_axis_c * _principal_axis_c);
            _dycp0_n = (_dycp0_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    norm = drygon_m_sqrt(drygon_sum_int(_dycp0, _dycp0_n));
    if ((norm <= 0.0)) {
        drygon_rl_n = 3;
        drygon_rlXn = 0;
        drygon_rl[0] = 0.0;
        drygon_rl[1] = 1.0;
        drygon_rl[2] = 0.0;
        return drygon_rl;
    }
        v_n = 0;
    {
        int _principal_axis_c;
        int _dyi3 = 0;
        while (_dyi3 < _principal_axis_v_n) {
            _principal_axis_c = _principal_axis_v[_dyi3];
            _principal_axis_v[(v_n) < 0 ? _principal_axis_v_n + (v_n) : (v_n)] = drygon_pdiv((double)(_principal_axis_c), (double)(norm));
            v_n = (v_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
    for (_principal_axis__ = (0 - 1); ((_principal_axis__ + 1) < 64); _principal_axis__ = _principal_axis__) {
        _principal_axis__ = _principal_axis__ + 1;
        if (1 > _principal_axis_w_cap) { _principal_axis_w = (void*)drygon_slot_grow((void*)_principal_axis_w, &_principal_axis_w_cap, 1, (int)sizeof(*_principal_axis_w)); }
        _principal_axis_w[0] = (((_principal_axis_cxx * _principal_axis_v[drygon_lidx(0, _principal_axis_v_n)]) + (_principal_axis_cxy * _principal_axis_v[drygon_lidx(1, _principal_axis_v_n)])) + (_principal_axis_cxz * _principal_axis_v[drygon_lidx(2, _principal_axis_v_n)]));
        if (2 > _principal_axis_w_cap) { _principal_axis_w = (void*)drygon_slot_grow((void*)_principal_axis_w, &_principal_axis_w_cap, 2, (int)sizeof(*_principal_axis_w)); }
        _principal_axis_w[1] = (((_principal_axis_cxy * _principal_axis_v[drygon_lidx(0, _principal_axis_v_n)]) + (_principal_axis_cyy * _principal_axis_v[drygon_lidx(1, _principal_axis_v_n)])) + (_principal_axis_cyz * _principal_axis_v[drygon_lidx(2, _principal_axis_v_n)]));
        if (3 > _principal_axis_w_cap) { _principal_axis_w = (void*)drygon_slot_grow((void*)_principal_axis_w, &_principal_axis_w_cap, 3, (int)sizeof(*_principal_axis_w)); }
        _principal_axis_w[2] = (((_principal_axis_cxz * _principal_axis_v[drygon_lidx(0, _principal_axis_v_n)]) + (_principal_axis_cyz * _principal_axis_v[drygon_lidx(1, _principal_axis_v_n)])) + (_principal_axis_czz * _principal_axis_v[drygon_lidx(2, _principal_axis_v_n)]));
        _principal_axis_w_n = 3;
                        _dycp1_n = 0;
        {
            double _principal_axis_c;
            int _dyi4 = 0;
            while (_dyi4 < _principal_axis_w_n) {
                _principal_axis_c = _principal_axis_w[_dyi4];
                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (_principal_axis_c * _principal_axis_c);
                _dycp1_n = (_dycp1_n + 1);
                _dyi4 = _dyi4 + 1;
            }
        }
        norm = drygon_m_sqrt(drygon_sum_int(_dycp1, _dycp1_n));
        if ((norm <= 1e-20)) {
            break;
        }
                v_n = 0;
        {
            double _principal_axis_c;
            int _dyi5 = 0;
            while (_dyi5 < _principal_axis_w_n) {
                _principal_axis_c = _principal_axis_w[_dyi5];
                _principal_axis_v[(v_n) < 0 ? _principal_axis_v_n + (v_n) : (v_n)] = drygon_pdiv((double)(_principal_axis_c), (double)(norm));
                v_n = (v_n + 1);
                _dyi5 = _dyi5 + 1;
            }
        }
    }
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = _principal_axis_v[drygon_lidx(0, _principal_axis_v_n)];
    drygon_rl[1] = _principal_axis_v[drygon_lidx(1, _principal_axis_v_n)];
    drygon_rl[2] = _principal_axis_v[drygon_lidx(2, _principal_axis_v_n)];
    return drygon_rl;
}
int* closest_on_seg(double p, double a, char** b_k, int* b_v, int b_n) {
    "The point on the segment a-b nearest p.";
    if (1 > _closest_on_seg_ab_cap) { _closest_on_seg_ab = (void*)drygon_slot_grow((void*)_closest_on_seg_ab, &_closest_on_seg_ab_cap, 1, (int)sizeof(*_closest_on_seg_ab)); }
    _closest_on_seg_ab[0] = (drygon_dgeta_is(b_k, b_v, b_n, 0) - a[0]);
    if (2 > _closest_on_seg_ab_cap) { _closest_on_seg_ab = (void*)drygon_slot_grow((void*)_closest_on_seg_ab, &_closest_on_seg_ab_cap, 2, (int)sizeof(*_closest_on_seg_ab)); }
    _closest_on_seg_ab[1] = (drygon_dgeta_is(b_k, b_v, b_n, 1) - a[1]);
    if (3 > _closest_on_seg_ab_cap) { _closest_on_seg_ab = (void*)drygon_slot_grow((void*)_closest_on_seg_ab, &_closest_on_seg_ab_cap, 3, (int)sizeof(*_closest_on_seg_ab)); }
    _closest_on_seg_ab[2] = (drygon_dgeta_is(b_k, b_v, b_n, 2) - a[2]);
    _closest_on_seg_ab_n = 3;
    if (1 > _closest_on_seg_ap_cap) { _closest_on_seg_ap = (void*)drygon_slot_grow((void*)_closest_on_seg_ap, &_closest_on_seg_ap_cap, 1, (int)sizeof(*_closest_on_seg_ap)); }
    _closest_on_seg_ap[0] = (p[0] - a[0]);
    if (2 > _closest_on_seg_ap_cap) { _closest_on_seg_ap = (void*)drygon_slot_grow((void*)_closest_on_seg_ap, &_closest_on_seg_ap_cap, 2, (int)sizeof(*_closest_on_seg_ap)); }
    _closest_on_seg_ap[1] = (p[1] - a[1]);
    if (3 > _closest_on_seg_ap_cap) { _closest_on_seg_ap = (void*)drygon_slot_grow((void*)_closest_on_seg_ap, &_closest_on_seg_ap_cap, 3, (int)sizeof(*_closest_on_seg_ap)); }
    _closest_on_seg_ap[2] = (p[2] - a[2]);
    _closest_on_seg_ap_n = 3;
    _closest_on_seg_l2 = (((_closest_on_seg_ab[drygon_lidx(0, _closest_on_seg_ab_n)] * _closest_on_seg_ab[drygon_lidx(0, _closest_on_seg_ab_n)]) + (_closest_on_seg_ab[drygon_lidx(1, _closest_on_seg_ab_n)] * _closest_on_seg_ab[drygon_lidx(1, _closest_on_seg_ab_n)])) + (_closest_on_seg_ab[drygon_lidx(2, _closest_on_seg_ab_n)] * _closest_on_seg_ab[drygon_lidx(2, _closest_on_seg_ab_n)]));
    if ((_closest_on_seg_l2 <= 1e-18)) {
        return a;
    }
    _closest_on_seg_t = drygon_pdiv((double)((((_closest_on_seg_ab[drygon_lidx(0, _closest_on_seg_ab_n)] * _closest_on_seg_ap[drygon_lidx(0, _closest_on_seg_ap_n)]) + (_closest_on_seg_ab[drygon_lidx(1, _closest_on_seg_ab_n)] * _closest_on_seg_ap[drygon_lidx(1, _closest_on_seg_ap_n)])) + (_closest_on_seg_ab[drygon_lidx(2, _closest_on_seg_ab_n)] * _closest_on_seg_ap[drygon_lidx(2, _closest_on_seg_ap_n)]))), (double)(_closest_on_seg_l2));
    _closest_on_seg_t = (((_closest_on_seg_t < 0.0)) ? (0.0) : ((((_closest_on_seg_t > 1.0)) ? (1.0) : (_closest_on_seg_t))));
            _dycp2_n = 0;
    for (_closest_on_seg_k = 0; (_closest_on_seg_k < 3); _closest_on_seg_k += 1) {
        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (a[_closest_on_seg_k] + (_closest_on_seg_ab[(_closest_on_seg_k) < 0 ? _closest_on_seg_ab_n + (_closest_on_seg_k) : (_closest_on_seg_k)] * _closest_on_seg_t));
        _dycp2_n = (_dycp2_n + 1);
    }
    drygon_rl_n = _dycp2_n;
    int _drlc = 0;
    while (_drlc < _dycp2_n) { drygon_rl[_drlc] = _dycp2[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
int end_groups(char** b_k, int* b_v, int b_n, int joints, int byid, int tol) {
    "The groups of the bones that share a joint with each of b's two ends.";
    _end_groups_out_k[0] = "head";
    _end_groups_out_v[0] = drygon_ilrepr(((int[]){0}), 0);
    _end_groups_out_kk[0] = 0;
    _end_groups_out_k[1] = "tail";
    _end_groups_out_v[1] = drygon_ilrepr(((int[]){0}), 0);
    _end_groups_out_kk[1] = 0;
    _end_groups_out_n = 2;
    {
        int _end_groups_j;
        int _dyi6 = 0;
        while (_dyi6 < joints_n) {
            _end_groups_j = joints[_dyi6];
            if ((!0)) {
                continue;
            }
            {
                char* _dyl7[2];
                _dyl7[0] = "head";
                _dyl7[1] = "tail";
                char* _end_groups_e;
                int _dyi7 = 0;
                while (_dyi7 < 2) {
                    _end_groups_e = _dyl7[_dyi7];
                    if ((dist3__0(drygon_dgeta_is(b_k, b_v, b_n, _end_groups_e), drygon_dgeta_is(_end_groups_j_k, _end_groups_j_v, _end_groups_j_n, "at")) <= tol)) {
                        {
                            int _end_groups_o;
                            int _dyi8 = 0;
                            while (_dyi8 < 0) {
                                _end_groups_o = drygon_dgeta_is(_end_groups_j_k, _end_groups_j_v, _end_groups_j_n, "bones")[_dyi8];
                                if ((_end_groups_o != drygon_dgeta_is(b_k, b_v, b_n, "id"))) {
                                    drygon_dgeta_ss(_end_groups_out_k, _end_groups_out_v, _end_groups_out_n, _end_groups_e).add(byid[_end_groups_o]["group"]);
                                }
                                _dyi8 = _dyi8 + 1;
                            }
                        }
                    }
                    _dyi7 = _dyi7 + 1;
                }
            }
            _dyi6 = _dyi6 + 1;
        }
    }
    drygon_rdn = _end_groups_out_n;
    int _drlc = 0;
    while (_drlc < _end_groups_out_n) { drygon_rdk[_drlc] = _end_groups_out_k[_drlc]; drygon_rdvsk[_drlc] = _end_groups_out_v[_drlc]; drygon_rdvs[_drlc] = _end_groups_out_v[_drlc]; _drlc = _drlc + 1; }
    return 0;
}
char* attach_end(char** b_k, int* b_v, int b_n, int joints, int byid, int tol) {
    "Which end of this bone hangs by its parent, read from the joint graph.\n\n    Not the end nearest the parent's body: an arm folded across the chest puts its\n    elbow nearer the ribs than its shoulder, and that read hung the upper arm off\n    the ribs at the elbow, so its line ran across the chest instead of down the\n    arm. The joints say it instead. A joint with a bone of the parent's group\n    names the parent's end. Failing that, a joint with a bone of a deeper group\n    names the children's end, so the other end is the parent's. Returns None when\n    the joints do not say, and the caller falls back to distance.\n    ";
    _attach_end_g = drygon_dgeta_is(b_k, b_v, b_n, "group");
    if ((!drygon_dhas_s(GROUP_PARENT_k, GROUP_PARENT_n, _attach_end_g))) {
        return itoa10(NULL);
    }
    par_g = drygon_dget_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, _attach_end_g);
        { int _dqi; for (_dqi = 0; _dqi < GROUP_PARENT_n && _dqi < 512; _dqi++) _ex0[_dqi] = GROUP_PARENT_k[_dqi]; _ex0_n = GROUP_PARENT_n; }
            _dycp3_n = 0;
    {
        char* _attach_end_k;
        int _dyi9 = 0;
        while (_dyi9 < _ex0_n) {
            _attach_end_k = _ex0[_dyi9];
            if ((drygon_dgeta_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, _attach_end_k) == _attach_end_g)) {
                _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = _attach_end_k;
                _dycp3_n = (_dycp3_n + 1);
            }
            _dyi9 = _dyi9 + 1;
        }
    }
    for (int _cpi = 0; _cpi < _dycp3_n; _cpi++) { kids_g[_cpi] = _dycp3[_cpi]; }
    kids_g_n = _dycp3_n;
        { int _drc = end_groups(b_k, b_v, b_n, joints, byid, tol); have_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { have_k[_drl] = drygon_rdk[_drl]; have_v[_drl] = drygon_rdvs[_drl]; _drl = _drl + 1; }
    }
    {
        char* _dyl10[2];
        _dyl10[0] = "head";
        _dyl10[1] = "tail";
        char* _attach_end_e;
        int _dyi10 = 0;
        while (_dyi10 < 2) {
            _attach_end_e = _dyl10[_dyi10];
            if (((par_g) ? (drygon_instr(drygon_dgeta_ss(have_k, have_v, have_n, _attach_end_e), par_g)) : (par_g))) {
                return _attach_end_e;
            }
            _dyi10 = _dyi10 + 1;
        }
    }
    if ((((kids_g & drygon_dgeta_ss(have_k, have_v, have_n, "head"))) ? ((!(kids_g & drygon_dgeta_ss(have_k, have_v, have_n, "tail")))) : ((kids_g & drygon_dgeta_ss(have_k, have_v, have_n, "head"))))) {
        return "tail";
    }
    if ((((kids_g & drygon_dgeta_ss(have_k, have_v, have_n, "tail"))) ? ((!(kids_g & drygon_dgeta_ss(have_k, have_v, have_n, "head")))) : ((kids_g & drygon_dgeta_ss(have_k, have_v, have_n, "tail"))))) {
        return "head";
    }
    return itoa10(NULL);
}
double span_between_joints(int* bones, int bones_n, char** bags_k, int* bags_v, int bags_n, double joints, double joint_tol) {
    "Rebuild every bone's segment from the joint it hangs by to the joint its\n    children hang by.\n\n    A bone's mesh stops short of its joints, or runs past them: the upper arm's\n    mesh ends 0.66 from the chest, the hand's 0.056 from the forearm. A segment\n    built from the mesh alone leaves the arm floating off the shoulder. A segment\n    aimed at the nearest piece of the parent's body hangs it off whatever is\n    nearest, and for an arm folded across the chest that is the ribs beside the\n    elbow -- the line then runs across the chest.\n\n    So both ends come from the joint graph. The near end is the joint this bone\n    shares with its parent, or, when the frame gives none, the bone's own hanging\n    end -- the mount the frame builds for it. The far end is the joint this bone\n    shares with the child whose joint is nearest that end. A bone with no joint\n    on a side keeps its own mesh end there. The mesh still gives the thickness:\n    it is measured from the new segment, so a bone whose mesh is a plate keeps\n    the plate's thickness.\n    ";
            _span_between_joints_byid_n = 0;
    {
        int _span_between_joints_b;
        int _dyi11 = 0;
        while (_dyi11 < bones_n) {
            _span_between_joints_b = bones[_dyi11];
                        _span_between_joints_byid_n = drygon_dset_si(_span_between_joints_byid_k, _span_between_joints_byid_v, _span_between_joints_byid_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id"), itoa10(_span_between_joints_b));
            _dyi11 = _dyi11 + 1;
        }
    }
        _span_between_joints_jof_n = 0;
    {
        int _span_between_joints_j;
        int _dyi12 = 0;
        while (_dyi12 < joints_n) {
            _span_between_joints_j = joints[_dyi12];
            {
                int _span_between_joints_i;
                int _dyi13 = 0;
                while (_dyi13 < 0) {
                    _span_between_joints_i = drygon_dgeta_is(_span_between_joints_j_k, _span_between_joints_j_v, _span_between_joints_j_n, "bones")[_dyi13];
                    {
                        int _span_between_joints_k;
                        int _dyi14 = 0;
                        while (_dyi14 < 0) {
                            _span_between_joints_k = drygon_dgeta_is(_span_between_joints_j_k, _span_between_joints_j_v, _span_between_joints_j_n, "bones")[_dyi14];
                            if ((_span_between_joints_i != _span_between_joints_k)) {
                                _dylit0[0] = _span_between_joints_i;
                                _dylit0[1] = _span_between_joints_k;
                                drygon_dsd_ii(_span_between_joints_jof_k, _span_between_joints_jof_v, &_span_between_joints_jof_n, itoa10((long)((_span_between_joints_i * 1000003 + _span_between_joints_k))), drygon_dgeta_is(_span_between_joints_j_k, _span_between_joints_j_v, _span_between_joints_j_n, "at"));
                            }
                            _dyi14 = _dyi14 + 1;
                        }
                    }
                    _dyi13 = _dyi13 + 1;
                }
            }
            _dyi12 = _dyi12 + 1;
        }
    }
        kids_n = 0;
    {
        int _span_between_joints_b;
        int _dyi15 = 0;
        while (_dyi15 < bones_n) {
            _span_between_joints_b = bones[_dyi15];
            if ((drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "parent") != 0)) {
                kids_push(drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "parent"), _span_between_joints_b);
            }
            _dyi15 = _dyi15 + 1;
        }
    }
        group_pts_n = 0;
    {
        int _span_between_joints_b;
        int _dyi16 = 0;
        while (_dyi16 < bones_n) {
            _span_between_joints_b = bones[_dyi16];
            drygon_dsd_ii(group_pts_k, group_pts_v, &group_pts_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "group"), ((int[]){0})).extend((drygon_dhas_s(bags_k, bags_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")) ? drygon_dget_is(bags_k, bags_v, bags_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")) : ((int[]){0})));
            _dyi16 = _dyi16 + 1;
        }
    }
        new_n = 0;
    {
        int _span_between_joints_b;
        int _dyi17 = 0;
        while (_dyi17 < bones_n) {
            _span_between_joints_b = bones[_dyi17];
            _span_between_joints_near = ((drygon_dget_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "attach")) ? (drygon_dget_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "attach")) : ("head"));
            far = (((_span_between_joints_near == "head")) ? ("tail") : ("head"));
            _span_between_joints_ax = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "axis");
            _span_between_joints_a[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, _span_between_joints_near);
            _span_between_joints_c[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, far);
            _span_between_joints_pts = (drygon_dhas_s(bags_k, bags_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")) ? drygon_dget_is(bags_k, bags_v, bags_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")) : ((int[]){0}));
            _span_between_joints_par = drygon_dget_si(_span_between_joints_byid_k, _span_between_joints_byid_v, _span_between_joints_byid_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "parent"));
            _span_between_joints_gap = NULL;
            if ((_span_between_joints_par != 0)) {
                _dylit5[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id");
                _dylit5[1] = drygon_dgeta_is(_span_between_joints_par_k, _span_between_joints_par_v, _span_between_joints_par_n, "id");
                pj = drygon_dget_ii(_span_between_joints_jof_k, _span_between_joints_jof_v, _span_between_joints_jof_n, itoa10((long)((drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id") * 1000003 + drygon_dgeta_is(_span_between_joints_par_k, _span_between_joints_par_v, _span_between_joints_par_n, "id")))));
                if ((pj != 0)) {
                    _span_between_joints_a[0] = pj;
                    _span_between_joints_gap = 0.0;
                }
                else {
                    if ((drygon_dgeta_is(_span_between_joints_par_k, _span_between_joints_par_v, _span_between_joints_par_n, "group") != drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "group"))) {
                        _span_between_joints_ps = (drygon_dhas_i(group_pts_k, group_pts_n, drygon_dgeta_is(_span_between_joints_par_k, _span_between_joints_par_v, _span_between_joints_par_n, "group")) ? drygon_dget_ii(group_pts_k, group_pts_v, group_pts_n, drygon_dgeta_is(_span_between_joints_par_k, _span_between_joints_par_v, _span_between_joints_par_n, "group")) : ((int[]){0}));
                        d0 = 9.9;
                        {
                            int _span_between_joints_q;
                            int _dyi18 = 0;
                            while (_dyi18 < _span_between_joints_ps_n) {
                                _span_between_joints_q = _span_between_joints_ps[_dyi18];
                                _span_between_joints_d = dist3__0(drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "head"), _span_between_joints_q);
                                if ((_span_between_joints_d < d0)) {
                                    d0 = _span_between_joints_d;
                                }
                                _dyi18 = _dyi18 + 1;
                            }
                        }
                        d1 = 9.9;
                        {
                            int _span_between_joints_q;
                            int _dyi19 = 0;
                            while (_dyi19 < _span_between_joints_ps_n) {
                                _span_between_joints_q = _span_between_joints_ps[_dyi19];
                                _span_between_joints_d = dist3__0(drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "tail"), _span_between_joints_q);
                                if ((_span_between_joints_d < d1)) {
                                    d1 = _span_between_joints_d;
                                }
                                _dyi19 = _dyi19 + 1;
                            }
                        }
                        if ((d1 < d0)) {
                                                        _span_between_joints_near = "tail";
                            far = "head";
                            _span_between_joints_a[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "tail");
                            _span_between_joints_c[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "head");
                        }
                        else {
                            _span_between_joints_a[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "head");
                            _span_between_joints_c[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "tail");
                        }
                        _span_between_joints_gap = (((d0 <= d1)) ? (d0) : (d1));
                    }
                }
            }
            _span_between_joints_best[0] = NULL;
            {
                int ch;
                int _dyi20 = 0;
                while (_dyi20 < 0) {
                    _dylit8[0] = drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id");
                    _dylit8[1] = drygon_dgeta_is(ch_k, ch_v, ch_n, "id");
                    cj = drygon_dget_ii(_span_between_joints_jof_k, _span_between_joints_jof_v, _span_between_joints_jof_n, itoa10((long)((drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id") * 1000003 + drygon_dgeta_is(ch_k, ch_v, ch_n, "id")))));
                    if ((cj == 0)) {
                        continue;
                    }
                    _span_between_joints_d = dist3(cj, _span_between_joints_c, _span_between_joints_c_n);
                    if ((((_span_between_joints_best == 0)) ? ((_span_between_joints_best == 0)) : ((_span_between_joints_d < _span_between_joints_best[drygon_lidx(0, _span_between_joints_best_n)])))) {
                        if (1 > _span_between_joints_best_cap) { _span_between_joints_best = (void*)drygon_slot_grow((void*)_span_between_joints_best, &_span_between_joints_best_cap, 1, (int)sizeof(*_span_between_joints_best)); }
                        _span_between_joints_best[0] = _span_between_joints_d;
                        if (2 > _span_between_joints_best_cap) { _span_between_joints_best = (void*)drygon_slot_grow((void*)_span_between_joints_best, &_span_between_joints_best_cap, 2, (int)sizeof(*_span_between_joints_best)); }
                        _span_between_joints_best[1] = (cj) + 0.0;
                        _span_between_joints_best_n = 2;
                    }
                    _dyi20 = _dyi20 + 1;
                }
            }
            if ((((_span_between_joints_best != 0)) ? ((dist3(_span_between_joints_best[drygon_lidx(1, _span_between_joints_best_n)], _span_between_joints_a, _span_between_joints_a_n) > joint_tol)) : ((_span_between_joints_best != 0)))) {
                _span_between_joints_c[0] = _span_between_joints_best[drygon_lidx(1, _span_between_joints_best_n)];
            }
            new_n = drygon_dset_ii(new_k, new_v, new_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id"), ((char*[]){_span_between_joints_a, _span_between_joints_c, _span_between_joints_near, _span_between_joints_gap}));
            _dyi17 = _dyi17 + 1;
        }
    }
    {
        int _span_between_joints_b;
        int _dyi21 = 0;
        while (_dyi21 < bones_n) {
            _span_between_joints_b = bones[_dyi21];
            long long* _tup1 = (long long*)(drygon_dgeta_ii(new_k, new_v, new_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")));
            _span_between_joints_a = _tup1[0];
            _span_between_joints_c = _tup1[1];
            _span_between_joints_near = _tup1[2];
            _span_between_joints_gap = _tup1[3];
                        int _sw2 = _span_between_joints_a[0];
            int _sw3 = _span_between_joints_c[0];
drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "head") = _sw2;
            drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "tail") = _sw3;
            _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "attach", "head");
                        _span_between_joints_d_n = 0;
            for (_span_between_joints_k = 0; (_span_between_joints_k < 3); _span_between_joints_k += 1) {
                _span_between_joints_d[_span_between_joints_d_n] = (_span_between_joints_c[(_span_between_joints_k) < 0 ? _span_between_joints_c_n + (_span_between_joints_k) : (_span_between_joints_k)] - _span_between_joints_a[(_span_between_joints_k) < 0 ? _span_between_joints_a_n + (_span_between_joints_k) : (_span_between_joints_k)]);
                _span_between_joints_d_n = (_span_between_joints_d_n + 1);
            }
            ln = drygon_m_sqrt((((_span_between_joints_d[0] * _span_between_joints_d[0]) + (_span_between_joints_d[1] * _span_between_joints_d[1])) + (_span_between_joints_d[2] * _span_between_joints_d[2])));
            _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "length", ftoa(drygon_dbits(drygon_round(ln, 6))));
            if ((ln > 1e-12)) {
                                                _dycp4_n = 0;
                {
                    int _span_between_joints_v;
                    int _dyi22 = 0;
                    while (_dyi22 < _span_between_joints_d_n) {
                        _span_between_joints_v = _span_between_joints_d[_dyi22];
                        _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = drygon_round(drygon_pdiv((double)(_span_between_joints_v), (double)(ln)), 6);
                        _dycp4_n = (_dycp4_n + 1);
                        _dyi22 = _dyi22 + 1;
                    }
                }
                _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "axis", drygon_ilrepr(_dycp4, _dycp4_n));
            }
                                    _dycp5_n = 0;
            for (_span_between_joints_k = 0; (_span_between_joints_k < 3); _span_between_joints_k += 1) {
                _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = drygon_round(((_span_between_joints_a[(_span_between_joints_k) < 0 ? _span_between_joints_a_n + (_span_between_joints_k) : (_span_between_joints_k)] + _span_between_joints_c[(_span_between_joints_k) < 0 ? _span_between_joints_c_n + (_span_between_joints_k) : (_span_between_joints_k)]) * 0.5), 6);
                _dycp5_n = (_dycp5_n + 1);
            }
            _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "mid", drygon_ilrepr(_dycp5, _dycp5_n));
            _span_between_joints_pts = (drygon_dhas_s(bags_k, bags_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")) ? drygon_dget_is(bags_k, bags_v, bags_n, drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "id")) : ((int[]){0}));
            if (_span_between_joints_pts) {
                _span_between_joints_worst = 0.0;
                {
                    int _span_between_joints_p;
                    int _dyi23 = 0;
                    while (_dyi23 < _span_between_joints_pts_n) {
                        _span_between_joints_p = _span_between_joints_pts[_dyi23];
                        _span_between_joints_q = point_seg(_span_between_joints_p, _span_between_joints_a, _span_between_joints_a_n, (char**)0, (int**)0, 0);
                        if ((_span_between_joints_q > _span_between_joints_worst)) {
                            _span_between_joints_worst = _span_between_joints_q;
                        }
                        _dyi23 = _dyi23 + 1;
                    }
                }
                _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "worst_from_segment", ftoa(drygon_dbits(drygon_round(_span_between_joints_worst, 6))));
                _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "stray_ratio", ftoa(drygon_dbits((((drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "thickness") > 1e-9)) ? (drygon_round(drygon_pdiv((double)(_span_between_joints_worst), (double)(drygon_dgeta_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "thickness"))), 4)) : (0.0)))));
            }
            _span_between_joints_b_n = drygon_dset_ss(_span_between_joints_b_k, _span_between_joints_b_v, _span_between_joints_b_n, "socket_gap", itoa10((((_span_between_joints_gap != 0)) ? (drygon_round(_span_between_joints_gap, 6)) : (NULL))));
            _dyi21 = _dyi21 + 1;
        }
    }
}
int* find_all_joints(int* bones, int bones_n, int* hw_pts, int hw_pts_n, int hw_owner, int joint_cm, int bridge_cm, int bridge_near_cm, int* touch_k, double* touch_v, int touch_n, int sharp_cos, char* loose_tree) {
    "The joints of the bones as they stand: contacts, then the two bridge rules.";
        { int* _lcp = find_joints(bones, bones_n, drygon_pdiv((double)(joint_cm), (double)(100.0))); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) contacts[_lci] = _lcp[_lci]; contacts_n = drygon_rl_n; }
    {
        int _find_all_joints_j;
        int _dyi24 = 0;
        while (_dyi24 < contacts_n) {
            _find_all_joints_j = contacts[_dyi24];
            _find_all_joints_j_n = drygon_dset_ss(_find_all_joints_j_k, _find_all_joints_j_v, _find_all_joints_j_n, "kind", "contact");
            _dyi24 = _dyi24 + 1;
        }
    }
    loose = find_bridges(bones, bones_n, hw_pts, hw_pts_n, hw_owner, drygon_pdiv((double)(bridge_cm), (double)(100.0)), drygon_pdiv((double)(bridge_near_cm), (double)(100.0)), contacts, contacts_n);
    _als_loose_near = _cap_part_between_near;
    sharp = find_sharp_bridges(bones, bones_n, hw_pts, hw_pts_n, hw_owner, drygon_pdiv((double)(bridge_cm), (double)(100.0)), touch_k, touch_v, touch_n, contacts, contacts_n, sharp_cos);
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rlK[0] = 2;
    drygon_rlL[0] = contacts_n;
    drygon_rlO[0] = drygon_rlXn;
    int _drlj0 = 0;
    while (_drlj0 < contacts_n) { drygon_rlX[drygon_rlXn + _drlj0] = contacts[_drlj0]; _drlj0 = _drlj0 + 1; }
    drygon_rlXn = drygon_rlXn + contacts_n;
    drygon_rl[0] = 0;
    drygon_rl[1] = loose;
    drygon_rl[2] = sharp;
    drygon_rl[3] = (contacts + (((drygon_slen(loose_tree) != 0)) ? (loose) : (sharp)));
    return drygon_rl;
}
double build(char* cloud_path, double joint_cm, double bridge_cm, double bridge_near_cm, double sharp_near_cm, double sharp_cos, double loose_tree) {
    int* _tup4 = read_cloud(cloud_path);
    n = _tup4[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { pts_all[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    pts_all_n = drygon_rlL[1];
    _build_stem = ((drygon_endswith(cloud_path, ".bin")) ? (drygon_substr(cloud_path, 0, (- 4))) : (cloud_path));
    bone_path = str_concat(_build_stem, ".bone.bin");
    json_path = str_concat(_build_stem, ".json");
    if ((!drygon_fs_exists(bone_path))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("build_bones: no %s beside the cloud; run dump_endoframe.mjs first", 2, (long)(bone_path), 0, 0, 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("build_bones: no %s beside the cloud; run dump_endoframe.mjs first", 2, (long)(bone_path), 0, 0, 0, 0, 0));
    }
    _build_ids = read_bone_ids(bone_path, n);
        _build_meta_n = 0;
    if (drygon_fs_exists(json_path)) {
                f = dg_open(json_path, "r");
{
            _build_meta = json.load(f);
        }
        dg_fdclose(f);
    }
            _build_members_n = 0;
    {
        int m;
        int _dyi25 = 0;
        while (_dyi25 < 0) {
                        _build_members_n = drygon_dset_si(_build_members_k, _build_members_v, _build_members_n, drygon_dgeta_ds(m_k, m_v, m_n, "bone"), drygon_ilrepr(m, m_n));
            _dyi25 = _dyi25 + 1;
        }
    }
        bags_n = 0;
    for (_build_i = (0 - 1); ((_build_i + 1) < n); _build_i = _build_i) {
        _build_i = _build_i + 1;
        _build_b = _build_ids[_build_i];
        if ((_build_b <= 0)) {
            continue;
        }
        bags_push(_build_b, pts_all[(_build_i) < 0 ? pts_all_n + (_build_i) : (_build_i)]);
    }
        bones_n = 0;
    int _dsk = 0; while (_dsk < bags_n) { _dysq0[_dsk] = bags_k[_dsk]; _dsk = _dsk + 1; }
    _dysq0_n = bags_n;
    int _dysq0_i = 1; while (_dysq0_i < _dysq0_n) {
        char* _dskey = _dysq0[_dysq0_i];
        int _dsj = _dysq0_i - 1;
        while (_dsj >= 0 && (drygon_strcmp2(_dysq0[_dsj], _dskey) > 0)) { _dysq0[_dsj + 1] = _dysq0[_dsj]; _dsj = _dsj - 1; }
        _dysq0[_dsj + 1] = _dskey;
        _dysq0_i = _dysq0_i + 1;
    }
    _dysq0_n = bags_n;
    {
        char* _build_bid;
        int _dyi26 = 0;
        while (_dyi26 < _dysq0_n) {
            _build_bid = _dysq0[_dyi26];
            _build_pts = drygon_dgeta_is(bags_k, bags_v, bags_n, _build_bid);
            _build_k = (double)(drygon_bytes_len(_build_pts));
                                    _dycp6_n = 0;
            {
                int _build_p;
                int _dyi27 = 0;
                while (_dyi27 < _build_pts_n) {
                    _build_p = _build_pts[_dyi27];
                    _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = _build_p[0];
                    _dycp6_n = (_dycp6_n + 1);
                    _dyi27 = _dyi27 + 1;
                }
            }
            cx = drygon_pdiv((double)(drygon_sum_int(_dycp6, _dycp6_n)), (double)(_build_k));
                                    _dycp7_n = 0;
            {
                int _build_p;
                int _dyi28 = 0;
                while (_dyi28 < _build_pts_n) {
                    _build_p = _build_pts[_dyi28];
                    _dycp7[(_dycp7_n) < 0 ? _dycp7_n + (_dycp7_n) : (_dycp7_n)] = _build_p[1];
                    _dycp7_n = (_dycp7_n + 1);
                    _dyi28 = _dyi28 + 1;
                }
            }
            cy = drygon_pdiv((double)(drygon_sum_int(_dycp7, _dycp7_n)), (double)(_build_k));
                                    _dycp8_n = 0;
            {
                int _build_p;
                int _dyi29 = 0;
                while (_dyi29 < _build_pts_n) {
                    _build_p = _build_pts[_dyi29];
                    _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = _build_p[2];
                    _dycp8_n = (_dycp8_n + 1);
                    _dyi29 = _dyi29 + 1;
                }
            }
            cz = drygon_pdiv((double)(drygon_sum_int(_dycp8, _dycp8_n)), (double)(_build_k));
            _dylit12[0] = cx;
            _dylit12[1] = cy;
            _dylit12[2] = cz;
            int* _tup5 = principal_axis(_build_pts, (char**)0, (int**)0, 0);
            ax = _tup5[0];
            ay = _tup5[1];
            az = _tup5[2];
            tmin = drygon_m_inf();
            tmax = (- drygon_m_inf());
            {
                char* x;
                char* y;
                char* z;
                                int _dyi30 = 0;
                while (_dyi30 < _build_pts_n) {
                    TUPLE = _build_pts[_dyi30];
                    _build_t = ((((x - cx) * ax) + ((y - cy) * ay)) + ((z - cz) * az));
                    if ((_build_t < tmin)) {
                        tmin = _build_t;
                    }
                    if ((_build_t > tmax)) {
                        tmax = _build_t;
                    }
                    _dyi30 = _dyi30 + 1;
                }
            }
            _build_half = (0.5 * (tmin + tmax));
            if (1 > head_cap) { head = (void*)drygon_slot_grow((void*)head, &head_cap, 1, (int)sizeof(*head)); }
            head[0] = (cx + (ax * tmin));
            if (2 > head_cap) { head = (void*)drygon_slot_grow((void*)head, &head_cap, 2, (int)sizeof(*head)); }
            head[1] = (cy + (ay * tmin));
            if (3 > head_cap) { head = (void*)drygon_slot_grow((void*)head, &head_cap, 3, (int)sizeof(*head)); }
            head[2] = (cz + (az * tmin));
            head_n = 3;
            if (1 > tail_cap) { tail = (void*)drygon_slot_grow((void*)tail, &tail_cap, 1, (int)sizeof(*tail)); }
            tail[0] = (cx + (ax * tmax));
            if (2 > tail_cap) { tail = (void*)drygon_slot_grow((void*)tail, &tail_cap, 2, (int)sizeof(*tail)); }
            tail[1] = (cy + (ay * tmax));
            if (3 > tail_cap) { tail = (void*)drygon_slot_grow((void*)tail, &tail_cap, 3, (int)sizeof(*tail)); }
            tail[2] = (cz + (az * tmax));
            tail_n = 3;
            if (1 > mid_cap) { mid = (void*)drygon_slot_grow((void*)mid, &mid_cap, 1, (int)sizeof(*mid)); }
            mid[0] = (cx + (ax * _build_half));
            if (2 > mid_cap) { mid = (void*)drygon_slot_grow((void*)mid, &mid_cap, 2, (int)sizeof(*mid)); }
            mid[1] = (cy + (ay * _build_half));
            if (3 > mid_cap) { mid = (void*)drygon_slot_grow((void*)mid, &mid_cap, 3, (int)sizeof(*mid)); }
            mid[2] = (cz + (az * _build_half));
            mid_n = 3;
            length = (tmax - tmin);
            thick = 0.0;
            _build_worst = 0.0;
            {
                char* x;
                char* y;
                char* z;
                                int _dyi31 = 0;
                while (_dyi31 < _build_pts_n) {
                    TUPLE = _build_pts[_dyi31];
                                        double _sw6 = (x - cx);
                    double _sw7 = (y - cy);
                    double _sw8 = (z - cz);
dx = _sw6;
                    dy = _sw7;
                    dz = _sw8;
                    _build_t = (((dx * ax) + (dy * ay)) + (dz * az));
                                        double _sw9 = (dx - (ax * _build_t));
                    double _sw10 = (dy - (ay * _build_t));
                    double _sw11 = (dz - (az * _build_t));
px = _sw9;
                    py = _sw10;
                    pz = _sw11;
                    thick += drygon_m_sqrt((((px * px) + (py * py)) + (pz * pz)));
                    _build_tc = _build_t;
                    if ((_build_tc < tmin)) {
                        _build_tc = tmin;
                    }
                    else {
                        if ((_build_tc > tmax)) {
                            _build_tc = tmax;
                        }
                    }
                                        double _sw12 = (dx - (ax * _build_tc));
                    double _sw13 = (dy - (ay * _build_tc));
                    double _sw14 = (dz - (az * _build_tc));
ex = _sw12;
                    ey = _sw13;
                    ez = _sw14;
                    _build_d = drygon_m_sqrt((((ex * ex) + (ey * ey)) + (ez * ez)));
                    if ((_build_d > _build_worst)) {
                        _build_worst = _build_d;
                    }
                    _dyi31 = _dyi31 + 1;
                }
            }
            thick /= _build_k;
            m[0] = (drygon_dhas_i(_build_members_k, _build_members_n, _build_bid) ? drygon_dget_si(_build_members_k, _build_members_v, _build_members_n, _build_bid) : 0);
                                    _dycp9_n = 0;
            {
                double _dyl32[3];
                _dyl32[0] = cx;
                _dyl32[1] = cy;
                _dyl32[2] = cz;
                double _build_c;
                int _dyi32 = 0;
                while (_dyi32 < 3) {
                    _build_c = _dyl32[_dyi32];
                    _dycp9[(_dycp9_n) < 0 ? _dycp9_n + (_dycp9_n) : (_dycp9_n)] = drygon_round(_build_c, 6);
                    _dycp9_n = (_dycp9_n + 1);
                    _dyi32 = _dyi32 + 1;
                }
            }
                        _dycp10_n = 0;
            {
                double _build_c;
                int _dyi33 = 0;
                while (_dyi33 < head_n) {
                    _build_c = head[_dyi33];
                    _dycp10[(_dycp10_n) < 0 ? _dycp10_n + (_dycp10_n) : (_dycp10_n)] = drygon_round(_build_c, 6);
                    _dycp10_n = (_dycp10_n + 1);
                    _dyi33 = _dyi33 + 1;
                }
            }
                        _dycp11_n = 0;
            {
                double _build_c;
                int _dyi34 = 0;
                while (_dyi34 < tail_n) {
                    _build_c = tail[_dyi34];
                    _dycp11[(_dycp11_n) < 0 ? _dycp11_n + (_dycp11_n) : (_dycp11_n)] = drygon_round(_build_c, 6);
                    _dycp11_n = (_dycp11_n + 1);
                    _dyi34 = _dyi34 + 1;
                }
            }
                        _dycp12_n = 0;
            {
                int _dyl35[3];
                _dyl35[0] = ax;
                _dyl35[1] = ay;
                _dyl35[2] = az;
                int _build_c;
                int _dyi35 = 0;
                while (_dyi35 < 3) {
                    _build_c = _dyl35[_dyi35];
                    _dycp12[(_dycp12_n) < 0 ? _dycp12_n + (_dycp12_n) : (_dycp12_n)] = drygon_round(_build_c, 6);
                    _dycp12_n = (_dycp12_n + 1);
                    _dyi35 = _dyi35 + 1;
                }
            }
                        _dycp13_n = 0;
            {
                double _build_c;
                int _dyi36 = 0;
                while (_dyi36 < mid_n) {
                    _build_c = mid[_dyi36];
                    _dycp13[(_dycp13_n) < 0 ? _dycp13_n + (_dycp13_n) : (_dycp13_n)] = drygon_round(_build_c, 6);
                    _dycp13_n = (_dycp13_n + 1);
                    _dyi36 = _dyi36 + 1;
                }
            }
            if (bones_n >= bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, bones_n + 1, (int)sizeof(*bones)); }
            bones[bones_n] = drygon_dd_make(13);
            drygon_dd_setk((char*)bones[bones_n], 0, "id");
            drygon_dd_setv((char*)bones[bones_n], 0, _build_bid);
            drygon_dd_setk((char*)bones[bones_n], 1, "group");
            drygon_dd_setv((char*)bones[bones_n], 1, itoa10((long)(drygon_dget_ds(m_k, m_v, m_n, "parent"))));
            drygon_dd_setk((char*)bones[bones_n], 2, "material");
            drygon_dd_setv((char*)bones[bones_n], 2, itoa10((long)(drygon_dget_ds(m_k, m_v, m_n, "material"))));
            drygon_dd_setk((char*)bones[bones_n], 3, "points");
            drygon_dd_setv((char*)bones[bones_n], 3, itoa10((long)(drygon_bytes_len(_build_pts))));
            drygon_dd_setk((char*)bones[bones_n], 4, "centroid");
            drygon_dd_setv((char*)bones[bones_n], 4, itoa10((long)(_dycp9)));
            drygon_dd_setk((char*)bones[bones_n], 5, "head");
            drygon_dd_setv((char*)bones[bones_n], 5, itoa10((long)(_dycp10)));
            drygon_dd_setk((char*)bones[bones_n], 6, "tail");
            drygon_dd_setv((char*)bones[bones_n], 6, itoa10((long)(_dycp11)));
            drygon_dd_setk((char*)bones[bones_n], 7, "axis");
            drygon_dd_setv((char*)bones[bones_n], 7, itoa10((long)(_dycp12)));
            drygon_dd_setk((char*)bones[bones_n], 8, "mid");
            drygon_dd_setv((char*)bones[bones_n], 8, itoa10((long)(_dycp13)));
            drygon_dd_setk((char*)bones[bones_n], 9, "length");
            drygon_dd_setv((char*)bones[bones_n], 9, ftoa(drygon_dbits(drygon_round(length, 6))));
            drygon_dd_setk((char*)bones[bones_n], 10, "thickness");
            drygon_dd_setv((char*)bones[bones_n], 10, ftoa(drygon_dbits(drygon_round(thick, 6))));
            drygon_dd_setk((char*)bones[bones_n], 11, "worst_from_segment");
            drygon_dd_setv((char*)bones[bones_n], 11, ftoa(drygon_dbits(drygon_round(_build_worst, 6))));
            drygon_dd_setk((char*)bones[bones_n], 12, "stray_ratio");
            drygon_dd_setv((char*)bones[bones_n], 12, ftoa(drygon_dbits((((thick > 1e-9)) ? (drygon_round(drygon_pdiv((double)(_build_worst), (double)(thick)), 4)) : (0.0)))));
            bones_n = bones_n + 1;
            _dyi26 = _dyi26 + 1;
        }
    }
    int* _tup15 = assign_hardware__512(cloud_path, bones, bones_n);
    hardware = _tup15[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { hw_draws[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    hw_draws_n = drygon_rlL[1];
    { int _drd = 0; while (_drd < drygon_rlL[2]) { hw_owner[_drd] = drygon_rlX[drygon_rlO[2] + _drd]; _drd = _drd + 1; } }
    hw_owner_n = drygon_rlL[2];
    { int _drd = 0; while (_drd < drygon_rlL[3]) { hw_src[_drd] = drygon_rlX[drygon_rlO[3] + _drd]; _drd = _drd + 1; } }
    hw_src_n = drygon_rlL[3];
        hw_pts_n = 0;
    {
        int _build_d;
        int _dyi37 = 0;
        while (_dyi37 < hw_draws_n) {
            _build_d = hw_draws[_dyi37];
            hw_pts[(hw_pts_n) < 0 ? hw_pts_n + (hw_pts_n) : (hw_pts_n)] = _build_d[0];
            hw_pts_n = (hw_pts_n + 1);
            _dyi37 = _dyi37 + 1;
        }
    }
    part_path = str_concat(((drygon_endswith(cloud_path, ".bin")) ? (drygon_substr(cloud_path, 0, (- 4))) : (cloud_path)), ".part.bin");
    hw_part[0] = NULL;
    if (drygon_fs_exists(part_path)) {
        all_parts = read_bone_ids(part_path, pts_all_n);
                hw_part_n = 0;
        {
            int _build_i;
            int _dyi38 = 0;
            while (_dyi38 < hw_src_n) {
                _build_i = hw_src[_dyi38];
                hw_part[(hw_part_n) < 0 ? hw_part_n + (hw_part_n) : (hw_part_n)] = all_parts[_build_i];
                hw_part_n = (hw_part_n + 1);
                _dyi38 = _dyi38 + 1;
            }
        }
    }
    if ((sharp_near_cm > 0)) {
                        touch_n = 0;
        {
            int _build_b;
            int _dyi39 = 0;
            while (_dyi39 < bones_n) {
                _build_b = bones[_dyi39];
                                touch_n = drygon_dset_di(touch_k, touch_v, touch_n, drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "id"), drygon_pdiv((double)(sharp_near_cm), (double)(100.0)));
                _dyi39 = _dyi39 + 1;
            }
        }
    }
    else {
                        touch_n = 0;
        {
            int _build_b;
            int _dyi40 = 0;
            while (_dyi40 < bones_n) {
                _build_b = bones[_dyi40];
                                touch_n = drygon_dset_di(touch_k, touch_v, touch_n, drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "id"), ((drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "thickness") > 0.005) ? drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "thickness") : 0.005));
                _dyi40 = _dyi40 + 1;
            }
        }
    }
    int* _tup16 = find_all_joints(bones, bones_n, hw_pts, hw_pts_n, hw_owner, joint_cm, bridge_cm, bridge_near_cm, touch_k, touch_v, touch_n, sharp_cos, loose_tree);
    { int _drd = 0; while (_drd < drygon_rlL[0]) { contacts[_drd] = drygon_rlX[drygon_rlO[0] + _drd]; _drd = _drd + 1; } }
    contacts_n = drygon_rlL[0];
    loose = _tup16[1];
    sharp = _tup16[2];
    joints = _tup16[3];
        { int _drc = build_hierarchy(bones, bones_n, joints, 0.06); hierarchy_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { hierarchy_k[_drl] = drygon_rdk[_drl]; hierarchy_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
    span_between_joints(bones, bones_n, bags_k, bags_v, bags_n, joints, drygon_pdiv((double)(joint_cm), (double)(100.0)));
            _dycp14_n = 0;
    {
        int _build_b;
        int _dyi41 = 0;
        while (_dyi41 < bones_n) {
            _build_b = bones[_dyi41];
            _dycp14[(_dycp14_n) < 0 ? _dycp14_n + (_dycp14_n) : (_dycp14_n)] = dict(_build_b_k, _build_b_v, _build_b_n);
            _dycp14_n = (_dycp14_n + 1);
            _dyi41 = _dyi41 + 1;
        }
    }
        { int _drc = build_hierarchy(_dycp14, _dycp14_n, (contacts + loose), 0.06); h_loose_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { h_loose_k[_drl] = drygon_rdk[_drl]; h_loose_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
        { int _drc = type_joints(bones, bones_n, joints, hw_pts, hw_pts_n, hw_owner, hw_part, hw_part_n, bags_k, bags_v, bags_n); joint_types_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { joint_types_k[_drl] = drygon_rdk[_drl]; joint_types_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
        { int _dqi; for (_dqi = 0; _dqi < bags_n && _dqi < 512; _dqi++) _ex1[_dqi] = bags_v[_dqi]; _ex1_n = bags_n; }
            _dycp15_n = 0;
    {
        int _build_v;
        int _dyi42 = 0;
        while (_dyi42 < _ex1_n) {
            _build_v = _ex1[_dyi42];
            _dycp15[(_dycp15_n) < 0 ? _dycp15_n + (_dycp15_n) : (_dycp15_n)] = drygon_bytes_len(_build_v);
            _dycp15_n = (_dycp15_n + 1);
            _dyi42 = _dyi42 + 1;
        }
    }
    drygon_rdn = 19;
    drygon_rdk[0] = "_hw_draws";
    drygon_rdv[0] = hw_draws;
    drygon_rdk[1] = "_hw_pts";
    drygon_rdv[1] = hw_pts;
    drygon_rdk[2] = "_hw_owner";
    drygon_rdv[2] = hw_owner;
    drygon_rdk[3] = "_hw_part";
    drygon_rdv[3] = hw_part;
    drygon_rdk[4] = "hardware";
    drygon_rdv[4] = hardware;
    drygon_rdk[5] = "joints_summary";
    drygon_rdv[5] = 0;
    drygon_rdk[6] = "hierarchy_loose";
    drygon_rdv[6] = h_loose;
    drygon_rdk[7] = "cloud";
    drygon_rdv[7] = drygon_path_name(cloud_path);
    drygon_rdk[8] = "points";
    drygon_rdv[8] = n;
    drygon_rdk[9] = "bone_points";
    drygon_rdv[9] = drygon_sum_int(_dycp15, _dycp15_n);
    drygon_rdk[10] = "bones";
    drygon_rdv[10] = bones_n;
    drygon_rdk[11] = "game_commit";
    drygon_rdv[11] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "game_commit");
    drygon_rdk[12] = "fighter_class";
    drygon_rdv[12] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "fighter_class");
    drygon_rdk[13] = "side";
    drygon_rdv[13] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "side");
    drygon_rdk[14] = "facing";
    drygon_rdv[14] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "facing");
    drygon_rdk[15] = "joint_tolerance";
    drygon_rdvd[15] = drygon_pdiv((double)(joint_cm), (double)(100.0));
    drygon_rdk[16] = "members";
    drygon_rdv[16] = bones;
    drygon_rdk[17] = "joints";
    drygon_rdv[17] = joints;
    drygon_rdk[18] = "hierarchy";
    drygon_rdv[18] = hierarchy;
    return 0;
}
double build__0(double cloud_path, double joint_cm, double bridge_cm, double bridge_near_cm, double sharp_near_cm, double sharp_cos, double loose_tree) {
    int* _tup17 = read_cloud(cloud_path);
    n = _tup17[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { pts_all[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    pts_all_n = drygon_rlL[1];
    _build_stem = ((cloud_path.endswith(".bin")) ? (drygon_substr(cloud_path, 0, (- 4))) : (cloud_path));
    bone_path = str_concat(_build_stem, ".bone.bin");
    json_path = str_concat(_build_stem, ".json");
    if ((!drygon_fs_exists(bone_path))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("build_bones: no %s beside the cloud; run dump_endoframe.mjs first", 2, (long)(bone_path), 0, 0, 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("build_bones: no %s beside the cloud; run dump_endoframe.mjs first", 2, (long)(bone_path), 0, 0, 0, 0, 0));
    }
    _build_ids = read_bone_ids(bone_path, n);
        _build_meta_n = 0;
    if (drygon_fs_exists(json_path)) {
                f = dg_open(json_path, "r");
{
            _build_meta = json.load(f);
        }
        dg_fdclose(f);
    }
            _build_members_n = 0;
    {
        int m;
        int _dyi43 = 0;
        while (_dyi43 < 0) {
                        _build_members_n = drygon_dset_si(_build_members_k, _build_members_v, _build_members_n, drygon_dgeta_ds(m_k, m_v, m_n, "bone"), drygon_ilrepr(m, m_n));
            _dyi43 = _dyi43 + 1;
        }
    }
        bags_n = 0;
    for (_build_i = (0 - 1); ((_build_i + 1) < n); _build_i = _build_i) {
        _build_i = _build_i + 1;
        _build_b = _build_ids[_build_i];
        if ((_build_b <= 0)) {
            continue;
        }
        bags_push(_build_b, pts_all[(_build_i) < 0 ? pts_all_n + (_build_i) : (_build_i)]);
    }
        bones_n = 0;
    {
        char* _build_bid;
        int _dyi44 = 0;
        while (_dyi44 < _dysq0_n) {
            _build_bid = _dysq0[_dyi44];
            _build_pts = drygon_dgeta_is(bags_k, bags_v, bags_n, _build_bid);
            _build_k = (double)(drygon_bytes_len(_build_pts));
                                    _dycp6_n = 0;
            {
                int _build_p;
                int _dyi45 = 0;
                while (_dyi45 < _build_pts_n) {
                    _build_p = _build_pts[_dyi45];
                    _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = _build_p[0];
                    _dycp6_n = (_dycp6_n + 1);
                    _dyi45 = _dyi45 + 1;
                }
            }
            cx = drygon_pdiv((double)(drygon_sum_int(_dycp6, _dycp6_n)), (double)(_build_k));
                                    _dycp7_n = 0;
            {
                int _build_p;
                int _dyi46 = 0;
                while (_dyi46 < _build_pts_n) {
                    _build_p = _build_pts[_dyi46];
                    _dycp7[(_dycp7_n) < 0 ? _dycp7_n + (_dycp7_n) : (_dycp7_n)] = _build_p[1];
                    _dycp7_n = (_dycp7_n + 1);
                    _dyi46 = _dyi46 + 1;
                }
            }
            cy = drygon_pdiv((double)(drygon_sum_int(_dycp7, _dycp7_n)), (double)(_build_k));
                                    _dycp8_n = 0;
            {
                int _build_p;
                int _dyi47 = 0;
                while (_dyi47 < _build_pts_n) {
                    _build_p = _build_pts[_dyi47];
                    _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = _build_p[2];
                    _dycp8_n = (_dycp8_n + 1);
                    _dyi47 = _dyi47 + 1;
                }
            }
            cz = drygon_pdiv((double)(drygon_sum_int(_dycp8, _dycp8_n)), (double)(_build_k));
            _dylit12[0] = cx;
            _dylit12[1] = cy;
            _dylit12[2] = cz;
            int* _tup18 = principal_axis(_build_pts, (char**)0, (int**)0, 0);
            ax = _tup18[0];
            ay = _tup18[1];
            az = _tup18[2];
            tmin = drygon_m_inf();
            tmax = (- drygon_m_inf());
            {
                char* x;
                char* y;
                char* z;
                                int _dyi48 = 0;
                while (_dyi48 < _build_pts_n) {
                    TUPLE = _build_pts[_dyi48];
                    _build_t = ((((x - cx) * ax) + ((y - cy) * ay)) + ((z - cz) * az));
                    if ((_build_t < tmin)) {
                        tmin = _build_t;
                    }
                    if ((_build_t > tmax)) {
                        tmax = _build_t;
                    }
                    _dyi48 = _dyi48 + 1;
                }
            }
            _build_half = (0.5 * (tmin + tmax));
            if (1 > head_cap) { head = (void*)drygon_slot_grow((void*)head, &head_cap, 1, (int)sizeof(*head)); }
            head[0] = (cx + (ax * tmin));
            if (2 > head_cap) { head = (void*)drygon_slot_grow((void*)head, &head_cap, 2, (int)sizeof(*head)); }
            head[1] = (cy + (ay * tmin));
            if (3 > head_cap) { head = (void*)drygon_slot_grow((void*)head, &head_cap, 3, (int)sizeof(*head)); }
            head[2] = (cz + (az * tmin));
            head_n = 3;
            if (1 > tail_cap) { tail = (void*)drygon_slot_grow((void*)tail, &tail_cap, 1, (int)sizeof(*tail)); }
            tail[0] = (cx + (ax * tmax));
            if (2 > tail_cap) { tail = (void*)drygon_slot_grow((void*)tail, &tail_cap, 2, (int)sizeof(*tail)); }
            tail[1] = (cy + (ay * tmax));
            if (3 > tail_cap) { tail = (void*)drygon_slot_grow((void*)tail, &tail_cap, 3, (int)sizeof(*tail)); }
            tail[2] = (cz + (az * tmax));
            tail_n = 3;
            if (1 > mid_cap) { mid = (void*)drygon_slot_grow((void*)mid, &mid_cap, 1, (int)sizeof(*mid)); }
            mid[0] = (cx + (ax * _build_half));
            if (2 > mid_cap) { mid = (void*)drygon_slot_grow((void*)mid, &mid_cap, 2, (int)sizeof(*mid)); }
            mid[1] = (cy + (ay * _build_half));
            if (3 > mid_cap) { mid = (void*)drygon_slot_grow((void*)mid, &mid_cap, 3, (int)sizeof(*mid)); }
            mid[2] = (cz + (az * _build_half));
            mid_n = 3;
            length = (tmax - tmin);
            thick = 0.0;
            _build_worst = 0.0;
            {
                char* x;
                char* y;
                char* z;
                                int _dyi49 = 0;
                while (_dyi49 < _build_pts_n) {
                    TUPLE = _build_pts[_dyi49];
                                        double _sw19 = (x - cx);
                    double _sw20 = (y - cy);
                    double _sw21 = (z - cz);
dx = _sw19;
                    dy = _sw20;
                    dz = _sw21;
                    _build_t = (((dx * ax) + (dy * ay)) + (dz * az));
                                        double _sw22 = (dx - (ax * _build_t));
                    double _sw23 = (dy - (ay * _build_t));
                    double _sw24 = (dz - (az * _build_t));
px = _sw22;
                    py = _sw23;
                    pz = _sw24;
                    thick += drygon_m_sqrt((((px * px) + (py * py)) + (pz * pz)));
                    _build_tc = _build_t;
                    if ((_build_tc < tmin)) {
                        _build_tc = tmin;
                    }
                    else {
                        if ((_build_tc > tmax)) {
                            _build_tc = tmax;
                        }
                    }
                                        double _sw25 = (dx - (ax * _build_tc));
                    double _sw26 = (dy - (ay * _build_tc));
                    double _sw27 = (dz - (az * _build_tc));
ex = _sw25;
                    ey = _sw26;
                    ez = _sw27;
                    _build_d = drygon_m_sqrt((((ex * ex) + (ey * ey)) + (ez * ez)));
                    if ((_build_d > _build_worst)) {
                        _build_worst = _build_d;
                    }
                    _dyi49 = _dyi49 + 1;
                }
            }
            thick /= _build_k;
            m[0] = (drygon_dhas_i(_build_members_k, _build_members_n, _build_bid) ? drygon_dget_si(_build_members_k, _build_members_v, _build_members_n, _build_bid) : 0);
                                    _dycp9_n = 0;
            {
                double _dyl50[3];
                _dyl50[0] = cx;
                _dyl50[1] = cy;
                _dyl50[2] = cz;
                double _build_c;
                int _dyi50 = 0;
                while (_dyi50 < 3) {
                    _build_c = _dyl50[_dyi50];
                    _dycp9[(_dycp9_n) < 0 ? _dycp9_n + (_dycp9_n) : (_dycp9_n)] = drygon_round(_build_c, 6);
                    _dycp9_n = (_dycp9_n + 1);
                    _dyi50 = _dyi50 + 1;
                }
            }
                        _dycp10_n = 0;
            {
                double _build_c;
                int _dyi51 = 0;
                while (_dyi51 < head_n) {
                    _build_c = head[_dyi51];
                    _dycp10[(_dycp10_n) < 0 ? _dycp10_n + (_dycp10_n) : (_dycp10_n)] = drygon_round(_build_c, 6);
                    _dycp10_n = (_dycp10_n + 1);
                    _dyi51 = _dyi51 + 1;
                }
            }
                        _dycp11_n = 0;
            {
                double _build_c;
                int _dyi52 = 0;
                while (_dyi52 < tail_n) {
                    _build_c = tail[_dyi52];
                    _dycp11[(_dycp11_n) < 0 ? _dycp11_n + (_dycp11_n) : (_dycp11_n)] = drygon_round(_build_c, 6);
                    _dycp11_n = (_dycp11_n + 1);
                    _dyi52 = _dyi52 + 1;
                }
            }
                        _dycp12_n = 0;
            {
                int _dyl53[3];
                _dyl53[0] = ax;
                _dyl53[1] = ay;
                _dyl53[2] = az;
                int _build_c;
                int _dyi53 = 0;
                while (_dyi53 < 3) {
                    _build_c = _dyl53[_dyi53];
                    _dycp12[(_dycp12_n) < 0 ? _dycp12_n + (_dycp12_n) : (_dycp12_n)] = drygon_round(_build_c, 6);
                    _dycp12_n = (_dycp12_n + 1);
                    _dyi53 = _dyi53 + 1;
                }
            }
                        _dycp13_n = 0;
            {
                double _build_c;
                int _dyi54 = 0;
                while (_dyi54 < mid_n) {
                    _build_c = mid[_dyi54];
                    _dycp13[(_dycp13_n) < 0 ? _dycp13_n + (_dycp13_n) : (_dycp13_n)] = drygon_round(_build_c, 6);
                    _dycp13_n = (_dycp13_n + 1);
                    _dyi54 = _dyi54 + 1;
                }
            }
            if (bones_n >= bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, bones_n + 1, (int)sizeof(*bones)); }
            bones[bones_n] = drygon_dd_make(13);
            drygon_dd_setk((char*)bones[bones_n], 0, "id");
            drygon_dd_setv((char*)bones[bones_n], 0, _build_bid);
            drygon_dd_setk((char*)bones[bones_n], 1, "group");
            drygon_dd_setv((char*)bones[bones_n], 1, itoa10((long)(drygon_dget_ds(m_k, m_v, m_n, "parent"))));
            drygon_dd_setk((char*)bones[bones_n], 2, "material");
            drygon_dd_setv((char*)bones[bones_n], 2, itoa10((long)(drygon_dget_ds(m_k, m_v, m_n, "material"))));
            drygon_dd_setk((char*)bones[bones_n], 3, "points");
            drygon_dd_setv((char*)bones[bones_n], 3, itoa10((long)(drygon_bytes_len(_build_pts))));
            drygon_dd_setk((char*)bones[bones_n], 4, "centroid");
            drygon_dd_setv((char*)bones[bones_n], 4, itoa10((long)(_dycp9)));
            drygon_dd_setk((char*)bones[bones_n], 5, "head");
            drygon_dd_setv((char*)bones[bones_n], 5, itoa10((long)(_dycp10)));
            drygon_dd_setk((char*)bones[bones_n], 6, "tail");
            drygon_dd_setv((char*)bones[bones_n], 6, itoa10((long)(_dycp11)));
            drygon_dd_setk((char*)bones[bones_n], 7, "axis");
            drygon_dd_setv((char*)bones[bones_n], 7, itoa10((long)(_dycp12)));
            drygon_dd_setk((char*)bones[bones_n], 8, "mid");
            drygon_dd_setv((char*)bones[bones_n], 8, itoa10((long)(_dycp13)));
            drygon_dd_setk((char*)bones[bones_n], 9, "length");
            drygon_dd_setv((char*)bones[bones_n], 9, ftoa(drygon_dbits(drygon_round(length, 6))));
            drygon_dd_setk((char*)bones[bones_n], 10, "thickness");
            drygon_dd_setv((char*)bones[bones_n], 10, ftoa(drygon_dbits(drygon_round(thick, 6))));
            drygon_dd_setk((char*)bones[bones_n], 11, "worst_from_segment");
            drygon_dd_setv((char*)bones[bones_n], 11, ftoa(drygon_dbits(drygon_round(_build_worst, 6))));
            drygon_dd_setk((char*)bones[bones_n], 12, "stray_ratio");
            drygon_dd_setv((char*)bones[bones_n], 12, ftoa(drygon_dbits((((thick > 1e-9)) ? (drygon_round(drygon_pdiv((double)(_build_worst), (double)(thick)), 4)) : (0.0)))));
            bones_n = bones_n + 1;
            _dyi44 = _dyi44 + 1;
        }
    }
    int* _tup28 = assign_hardware__512(cloud_path, bones, bones_n);
    hardware = _tup28[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { hw_draws[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    hw_draws_n = drygon_rlL[1];
    { int _drd = 0; while (_drd < drygon_rlL[2]) { hw_owner[_drd] = drygon_rlX[drygon_rlO[2] + _drd]; _drd = _drd + 1; } }
    hw_owner_n = drygon_rlL[2];
    { int _drd = 0; while (_drd < drygon_rlL[3]) { hw_src[_drd] = drygon_rlX[drygon_rlO[3] + _drd]; _drd = _drd + 1; } }
    hw_src_n = drygon_rlL[3];
        hw_pts_n = 0;
    {
        int _build_d;
        int _dyi55 = 0;
        while (_dyi55 < hw_draws_n) {
            _build_d = hw_draws[_dyi55];
            hw_pts[(hw_pts_n) < 0 ? hw_pts_n + (hw_pts_n) : (hw_pts_n)] = _build_d[0];
            hw_pts_n = (hw_pts_n + 1);
            _dyi55 = _dyi55 + 1;
        }
    }
    part_path = str_concat(((cloud_path.endswith(".bin")) ? (drygon_substr(cloud_path, 0, (- 4))) : (cloud_path)), ".part.bin");
    hw_part[0] = NULL;
    if (drygon_fs_exists(part_path)) {
        all_parts = read_bone_ids(part_path, pts_all_n);
                hw_part_n = 0;
        {
            int _build_i;
            int _dyi56 = 0;
            while (_dyi56 < hw_src_n) {
                _build_i = hw_src[_dyi56];
                hw_part[(hw_part_n) < 0 ? hw_part_n + (hw_part_n) : (hw_part_n)] = all_parts[_build_i];
                hw_part_n = (hw_part_n + 1);
                _dyi56 = _dyi56 + 1;
            }
        }
    }
    if ((sharp_near_cm > 0)) {
                        touch_n = 0;
        {
            int _build_b;
            int _dyi57 = 0;
            while (_dyi57 < bones_n) {
                _build_b = bones[_dyi57];
                                touch_n = drygon_dset_di(touch_k, touch_v, touch_n, drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "id"), drygon_pdiv((double)(sharp_near_cm), (double)(100.0)));
                _dyi57 = _dyi57 + 1;
            }
        }
    }
    else {
                        touch_n = 0;
        {
            int _build_b;
            int _dyi58 = 0;
            while (_dyi58 < bones_n) {
                _build_b = bones[_dyi58];
                                touch_n = drygon_dset_di(touch_k, touch_v, touch_n, drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "id"), ((drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "thickness") > 0.005) ? drygon_dgeta_is(_build_b_k, _build_b_v, _build_b_n, "thickness") : 0.005));
                _dyi58 = _dyi58 + 1;
            }
        }
    }
    int* _tup29 = find_all_joints(bones, bones_n, hw_pts, hw_pts_n, hw_owner, joint_cm, bridge_cm, bridge_near_cm, touch_k, touch_v, touch_n, sharp_cos, loose_tree);
    { int _drd = 0; while (_drd < drygon_rlL[0]) { contacts[_drd] = drygon_rlX[drygon_rlO[0] + _drd]; _drd = _drd + 1; } }
    contacts_n = drygon_rlL[0];
    loose = _tup29[1];
    sharp = _tup29[2];
    joints = _tup29[3];
        { int _drc = build_hierarchy(bones, bones_n, joints, 0.06); hierarchy_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { hierarchy_k[_drl] = drygon_rdk[_drl]; hierarchy_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
    span_between_joints(bones, bones_n, bags_k, bags_v, bags_n, joints, drygon_pdiv((double)(joint_cm), (double)(100.0)));
            _dycp14_n = 0;
    {
        int _build_b;
        int _dyi59 = 0;
        while (_dyi59 < bones_n) {
            _build_b = bones[_dyi59];
            _dycp14[(_dycp14_n) < 0 ? _dycp14_n + (_dycp14_n) : (_dycp14_n)] = dict(_build_b_k, _build_b_v, _build_b_n);
            _dycp14_n = (_dycp14_n + 1);
            _dyi59 = _dyi59 + 1;
        }
    }
        { int _drc = build_hierarchy(_dycp14, _dycp14_n, (contacts + loose), 0.06); h_loose_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { h_loose_k[_drl] = drygon_rdk[_drl]; h_loose_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
        { int _drc = type_joints(bones, bones_n, joints, hw_pts, hw_pts_n, hw_owner, hw_part, hw_part_n, bags_k, bags_v, bags_n); joint_types_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { joint_types_k[_drl] = drygon_rdk[_drl]; joint_types_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
        { int _dqi; for (_dqi = 0; _dqi < bags_n && _dqi < 512; _dqi++) _ex1[_dqi] = bags_v[_dqi]; _ex1_n = bags_n; }
            _dycp15_n = 0;
    {
        int _build_v;
        int _dyi60 = 0;
        while (_dyi60 < _ex1_n) {
            _build_v = _ex1[_dyi60];
            _dycp15[(_dycp15_n) < 0 ? _dycp15_n + (_dycp15_n) : (_dycp15_n)] = drygon_bytes_len(_build_v);
            _dycp15_n = (_dycp15_n + 1);
            _dyi60 = _dyi60 + 1;
        }
    }
    drygon_rdn = 19;
    drygon_rdk[0] = "_hw_draws";
    drygon_rdv[0] = hw_draws;
    drygon_rdk[1] = "_hw_pts";
    drygon_rdv[1] = hw_pts;
    drygon_rdk[2] = "_hw_owner";
    drygon_rdv[2] = hw_owner;
    drygon_rdk[3] = "_hw_part";
    drygon_rdv[3] = hw_part;
    drygon_rdk[4] = "hardware";
    drygon_rdv[4] = hardware;
    drygon_rdk[5] = "joints_summary";
    drygon_rdv[5] = 0;
    drygon_rdk[6] = "hierarchy_loose";
    drygon_rdv[6] = h_loose;
    drygon_rdk[7] = "cloud";
    drygon_rdv[7] = drygon_path_name(cloud_path);
    drygon_rdk[8] = "points";
    drygon_rdv[8] = n;
    drygon_rdk[9] = "bone_points";
    drygon_rdv[9] = drygon_sum_int(_dycp15, _dycp15_n);
    drygon_rdk[10] = "bones";
    drygon_rdv[10] = bones_n;
    drygon_rdk[11] = "game_commit";
    drygon_rdv[11] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "game_commit");
    drygon_rdk[12] = "fighter_class";
    drygon_rdv[12] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "fighter_class");
    drygon_rdk[13] = "side";
    drygon_rdv[13] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "side");
    drygon_rdk[14] = "facing";
    drygon_rdv[14] = drygon_dget_ii(_build_meta_k, _build_meta_v, _build_meta_n, "facing");
    drygon_rdk[15] = "joint_tolerance";
    drygon_rdvd[15] = drygon_pdiv((double)(joint_cm), (double)(100.0));
    drygon_rdk[16] = "members";
    drygon_rdv[16] = bones;
    drygon_rdk[17] = "joints";
    drygon_rdv[17] = joints;
    drygon_rdk[18] = "hierarchy";
    drygon_rdv[18] = hierarchy;
    return 0;
}
int group_depth(int g) {
    _group_depth_d = 0;
        _group_depth_seen_n = 0;
    while (((((drygon_dhas_s(GROUP_PARENT_k, GROUP_PARENT_n, g)) ? (drygon_dgeta_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, g)) : (drygon_dhas_s(GROUP_PARENT_k, GROUP_PARENT_n, g)))) ? ((!drygon_inlist_i(_group_depth_seen, _group_depth_seen_n, g))) : (((drygon_dhas_s(GROUP_PARENT_k, GROUP_PARENT_n, g)) ? (drygon_dgeta_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, g)) : (drygon_dhas_s(GROUP_PARENT_k, GROUP_PARENT_n, g)))))) {
        if (drygon_lindex_int(_group_depth_seen, _group_depth_seen_n, g) < 0) { _group_depth_seen[_group_depth_seen_n] = g; _group_depth_seen_n = _group_depth_seen_n + 1; };
        g = drygon_dgeta_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, g);
        _group_depth_d += 1;
    }
    return _group_depth_d;
}
int dist3(int p, int* q, int q_n) {
    return drygon_m_sqrt(((drygon_pow((p[0] - q[drygon_lidx(0, q_n)]), 2) + drygon_pow((p[1] - q[drygon_lidx(1, q_n)]), 2)) + drygon_pow((p[2] - q[drygon_lidx(2, q_n)]), 2)));
}
double dist3__0(int p, int q) {
    return drygon_m_sqrt(((drygon_pow((p[0] - q[0]), 2) + drygon_pow((p[1] - q[1]), 2)) + drygon_pow((p[2] - q[2]), 2)));
}
double point_seg(double p, int* a, int a_n, char** b_k, int* b_v, int b_n) {
    "Distance from p to the segment a-b.";
    if (1 > _point_seg_ab_cap) { _point_seg_ab = (void*)drygon_slot_grow((void*)_point_seg_ab, &_point_seg_ab_cap, 1, (int)sizeof(*_point_seg_ab)); }
    _point_seg_ab[0] = (drygon_dgeta_is(b_k, b_v, b_n, 0) - a[drygon_lidx(0, a_n)]);
    if (2 > _point_seg_ab_cap) { _point_seg_ab = (void*)drygon_slot_grow((void*)_point_seg_ab, &_point_seg_ab_cap, 2, (int)sizeof(*_point_seg_ab)); }
    _point_seg_ab[1] = (drygon_dgeta_is(b_k, b_v, b_n, 1) - a[drygon_lidx(1, a_n)]);
    if (3 > _point_seg_ab_cap) { _point_seg_ab = (void*)drygon_slot_grow((void*)_point_seg_ab, &_point_seg_ab_cap, 3, (int)sizeof(*_point_seg_ab)); }
    _point_seg_ab[2] = (drygon_dgeta_is(b_k, b_v, b_n, 2) - a[drygon_lidx(2, a_n)]);
    _point_seg_ab_n = 3;
    if (1 > _point_seg_ap_cap) { _point_seg_ap = (void*)drygon_slot_grow((void*)_point_seg_ap, &_point_seg_ap_cap, 1, (int)sizeof(*_point_seg_ap)); }
    _point_seg_ap[0] = (p[0] - a[drygon_lidx(0, a_n)]);
    if (2 > _point_seg_ap_cap) { _point_seg_ap = (void*)drygon_slot_grow((void*)_point_seg_ap, &_point_seg_ap_cap, 2, (int)sizeof(*_point_seg_ap)); }
    _point_seg_ap[1] = (p[1] - a[drygon_lidx(1, a_n)]);
    if (3 > _point_seg_ap_cap) { _point_seg_ap = (void*)drygon_slot_grow((void*)_point_seg_ap, &_point_seg_ap_cap, 3, (int)sizeof(*_point_seg_ap)); }
    _point_seg_ap[2] = (p[2] - a[drygon_lidx(2, a_n)]);
    _point_seg_ap_n = 3;
    _point_seg_l2 = (((_point_seg_ab[drygon_lidx(0, _point_seg_ab_n)] * _point_seg_ab[drygon_lidx(0, _point_seg_ab_n)]) + (_point_seg_ab[drygon_lidx(1, _point_seg_ab_n)] * _point_seg_ab[drygon_lidx(1, _point_seg_ab_n)])) + (_point_seg_ab[drygon_lidx(2, _point_seg_ab_n)] * _point_seg_ab[drygon_lidx(2, _point_seg_ab_n)]));
    if ((_point_seg_l2 <= 1e-18)) {
        return dist3(p, a, a_n);
    }
    _point_seg_t = drygon_pdiv((double)((((_point_seg_ab[drygon_lidx(0, _point_seg_ab_n)] * _point_seg_ap[drygon_lidx(0, _point_seg_ap_n)]) + (_point_seg_ab[drygon_lidx(1, _point_seg_ab_n)] * _point_seg_ap[drygon_lidx(1, _point_seg_ap_n)])) + (_point_seg_ab[drygon_lidx(2, _point_seg_ab_n)] * _point_seg_ap[drygon_lidx(2, _point_seg_ap_n)]))), (double)(_point_seg_l2));
    if ((_point_seg_t < 0.0)) {
        _point_seg_t = 0.0;
    }
    else {
        if ((_point_seg_t > 1.0)) {
            _point_seg_t = 1.0;
        }
    }
    if (1 > _point_seg_q_cap) { _point_seg_q = (void*)drygon_slot_grow((void*)_point_seg_q, &_point_seg_q_cap, 1, (int)sizeof(*_point_seg_q)); }
    _point_seg_q[0] = (a[drygon_lidx(0, a_n)] + (_point_seg_ab[drygon_lidx(0, _point_seg_ab_n)] * _point_seg_t));
    if (2 > _point_seg_q_cap) { _point_seg_q = (void*)drygon_slot_grow((void*)_point_seg_q, &_point_seg_q_cap, 2, (int)sizeof(*_point_seg_q)); }
    _point_seg_q[1] = (a[drygon_lidx(1, a_n)] + (_point_seg_ab[drygon_lidx(1, _point_seg_ab_n)] * _point_seg_t));
    if (3 > _point_seg_q_cap) { _point_seg_q = (void*)drygon_slot_grow((void*)_point_seg_q, &_point_seg_q_cap, 3, (int)sizeof(*_point_seg_q)); }
    _point_seg_q[2] = (a[drygon_lidx(2, a_n)] + (_point_seg_ab[drygon_lidx(2, _point_seg_ab_n)] * _point_seg_t));
    _point_seg_q_n = 3;
    return dist3(p, _point_seg_q, _point_seg_q_n);
}
double point_seg__0(double p, double a, char** b_k, int* b_v, int b_n) {
    "Distance from p to the segment a-b.";
    if (1 > _point_seg_ab_cap) { _point_seg_ab = (void*)drygon_slot_grow((void*)_point_seg_ab, &_point_seg_ab_cap, 1, (int)sizeof(*_point_seg_ab)); }
    _point_seg_ab[0] = (drygon_dgeta_is(b_k, b_v, b_n, 0) - a[0]);
    if (2 > _point_seg_ab_cap) { _point_seg_ab = (void*)drygon_slot_grow((void*)_point_seg_ab, &_point_seg_ab_cap, 2, (int)sizeof(*_point_seg_ab)); }
    _point_seg_ab[1] = (drygon_dgeta_is(b_k, b_v, b_n, 1) - a[1]);
    if (3 > _point_seg_ab_cap) { _point_seg_ab = (void*)drygon_slot_grow((void*)_point_seg_ab, &_point_seg_ab_cap, 3, (int)sizeof(*_point_seg_ab)); }
    _point_seg_ab[2] = (drygon_dgeta_is(b_k, b_v, b_n, 2) - a[2]);
    _point_seg_ab_n = 3;
    if (1 > _point_seg_ap_cap) { _point_seg_ap = (void*)drygon_slot_grow((void*)_point_seg_ap, &_point_seg_ap_cap, 1, (int)sizeof(*_point_seg_ap)); }
    _point_seg_ap[0] = (p[0] - a[0]);
    if (2 > _point_seg_ap_cap) { _point_seg_ap = (void*)drygon_slot_grow((void*)_point_seg_ap, &_point_seg_ap_cap, 2, (int)sizeof(*_point_seg_ap)); }
    _point_seg_ap[1] = (p[1] - a[1]);
    if (3 > _point_seg_ap_cap) { _point_seg_ap = (void*)drygon_slot_grow((void*)_point_seg_ap, &_point_seg_ap_cap, 3, (int)sizeof(*_point_seg_ap)); }
    _point_seg_ap[2] = (p[2] - a[2]);
    _point_seg_ap_n = 3;
    _point_seg_l2 = (((_point_seg_ab[drygon_lidx(0, _point_seg_ab_n)] * _point_seg_ab[drygon_lidx(0, _point_seg_ab_n)]) + (_point_seg_ab[drygon_lidx(1, _point_seg_ab_n)] * _point_seg_ab[drygon_lidx(1, _point_seg_ab_n)])) + (_point_seg_ab[drygon_lidx(2, _point_seg_ab_n)] * _point_seg_ab[drygon_lidx(2, _point_seg_ab_n)]));
    if ((_point_seg_l2 <= 1e-18)) {
        return dist3(p, (int*)0, 0);
    }
    _point_seg_t = drygon_pdiv((double)((((_point_seg_ab[drygon_lidx(0, _point_seg_ab_n)] * _point_seg_ap[drygon_lidx(0, _point_seg_ap_n)]) + (_point_seg_ab[drygon_lidx(1, _point_seg_ab_n)] * _point_seg_ap[drygon_lidx(1, _point_seg_ap_n)])) + (_point_seg_ab[drygon_lidx(2, _point_seg_ab_n)] * _point_seg_ap[drygon_lidx(2, _point_seg_ap_n)]))), (double)(_point_seg_l2));
    if ((_point_seg_t < 0.0)) {
        _point_seg_t = 0.0;
    }
    else {
        if ((_point_seg_t > 1.0)) {
            _point_seg_t = 1.0;
        }
    }
    if (1 > _point_seg_q_cap) { _point_seg_q = (void*)drygon_slot_grow((void*)_point_seg_q, &_point_seg_q_cap, 1, (int)sizeof(*_point_seg_q)); }
    _point_seg_q[0] = (a[0] + (_point_seg_ab[drygon_lidx(0, _point_seg_ab_n)] * _point_seg_t));
    if (2 > _point_seg_q_cap) { _point_seg_q = (void*)drygon_slot_grow((void*)_point_seg_q, &_point_seg_q_cap, 2, (int)sizeof(*_point_seg_q)); }
    _point_seg_q[1] = (a[1] + (_point_seg_ab[drygon_lidx(1, _point_seg_ab_n)] * _point_seg_t));
    if (3 > _point_seg_q_cap) { _point_seg_q = (void*)drygon_slot_grow((void*)_point_seg_q, &_point_seg_q_cap, 3, (int)sizeof(*_point_seg_q)); }
    _point_seg_q[2] = (a[2] + (_point_seg_ab[drygon_lidx(2, _point_seg_ab_n)] * _point_seg_t));
    _point_seg_q_n = 3;
    return dist3(p, _point_seg_q, _point_seg_q_n);
}
double find_bridges(int* bones, int bones_n, int* hw_pts, int hw_pts_n, double hw_owner, double max_gap, double near, int* contacts, int contacts_n) {
    "Joints the bone ends alone cannot see: two ends that face each other\n    across a gap, with one of their own parts inside the gap.\n\n    A member's own triangles stop at the member, so two bones that hinge on a\n    collar leave a gap between their ends and the end-cluster test misses it.\n    The collar is in the frame, but it carries no bone id. So: two ends within\n    --bridge-cm whose midpoint has hardware within --bridge-near of it, and that\n    hardware belongs to one of the two bones (the owner step 1 gave it). The\n    ownership test keeps a part that sits in a third bone's hand out of the\n    count.\n\n    A pair already joined by a contact is not counted twice.\n    ";
        _find_bridges_contact_pairs_n = 0;
    {
        int _find_bridges_j;
        int _dyi61 = 0;
        while (_dyi61 < contacts_n) {
            _find_bridges_j = contacts[_dyi61];
            _find_bridges_ids = drygon_dgeta_is(_find_bridges_j_k, _find_bridges_j_v, _find_bridges_j_n, "bones");
            {
                int _find_bridges_x;
                int _dyi62 = 0;
                while (_dyi62 < _find_bridges_ids_n) {
                    _find_bridges_x = _find_bridges_ids[_dyi62];
                    {
                        int _find_bridges_y;
                        int _dyi63 = 0;
                        while (_dyi63 < _find_bridges_ids_n) {
                            _find_bridges_y = _find_bridges_ids[_dyi63];
                            if ((_find_bridges_x != _find_bridges_y)) {
                                _dylit13[0] = ((_find_bridges_x < _find_bridges_y) ? _find_bridges_x : _find_bridges_y);
                                _dylit13[1] = ((_find_bridges_x > _find_bridges_y) ? _find_bridges_x : _find_bridges_y);
                                if (drygon_lindex_int(_find_bridges_contact_pairs, _find_bridges_contact_pairs_n, ((int[]){((_find_bridges_x < _find_bridges_y) ? _find_bridges_x : _find_bridges_y), ((_find_bridges_x > _find_bridges_y) ? _find_bridges_x : _find_bridges_y)})) < 0) { _find_bridges_contact_pairs[_find_bridges_contact_pairs_n] = ((int[]){((_find_bridges_x < _find_bridges_y) ? _find_bridges_x : _find_bridges_y), ((_find_bridges_x > _find_bridges_y) ? _find_bridges_x : _find_bridges_y)}); _find_bridges_contact_pairs_n = _find_bridges_contact_pairs_n + 1; };
                            }
                            _dyi63 = _dyi63 + 1;
                        }
                    }
                    _dyi62 = _dyi62 + 1;
                }
            }
            _dyi61 = _dyi61 + 1;
        }
    }
    _find_bridges_cell = ((near > 1e-3) ? near : 1e-3);
        _find_bridges_grid_n = 0;
    {
        char* p;
        char* o;
                int _dyi64 = 0;
        while (_dyi64 < 0) {
            if (1 > _find_bridges_k_cap) { _find_bridges_k = (void*)drygon_slot_grow((void*)_find_bridges_k, &_find_bridges_k_cap, 1, (int)sizeof(*_find_bridges_k)); }
            _find_bridges_k[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[0]), (double)(_find_bridges_cell)));
            if (2 > _find_bridges_k_cap) { _find_bridges_k = (void*)drygon_slot_grow((void*)_find_bridges_k, &_find_bridges_k_cap, 2, (int)sizeof(*_find_bridges_k)); }
            _find_bridges_k[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[1]), (double)(_find_bridges_cell)));
            if (3 > _find_bridges_k_cap) { _find_bridges_k = (void*)drygon_slot_grow((void*)_find_bridges_k, &_find_bridges_k_cap, 3, (int)sizeof(*_find_bridges_k)); }
            _find_bridges_k[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[2]), (double)(_find_bridges_cell)));
            _find_bridges_k_n = 3;
            _dylit15[0] = p;
            _dylit15[1] = o;
            _find_bridges_grid_push(_find_bridges_k, ((int[]){p, o}));
            _dyi64 = _dyi64 + 1;
        }
    }
    _cap_part_between_near = near;
        _find_bridges_ends_n = 0;
    {
        int _find_bridges_b;
        int _dyi65 = 0;
        while (_dyi65 < bones_n) {
            _find_bridges_b = bones[_dyi65];
            _dylit16[0] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "head");
            _dylit16[1] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "id");
            _find_bridges_ends_k0[_find_bridges_ends_n] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "head");
            _find_bridges_ends_k1[_find_bridges_ends_n] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "id");
            _find_bridges_ends[_find_bridges_ends_n] = 0;
            _find_bridges_ends_n = _find_bridges_ends_n + 1;
            _dylit17[0] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "tail");
            _dylit17[1] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "id");
            _find_bridges_ends_k0[_find_bridges_ends_n] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "tail");
            _find_bridges_ends_k1[_find_bridges_ends_n] = drygon_dgeta_is(_find_bridges_b_k, _find_bridges_b_v, _find_bridges_b_n, "id");
            _find_bridges_ends[_find_bridges_ends_n] = 0;
            _find_bridges_ends_n = _find_bridges_ends_n + 1;
            _dyi65 = _dyi65 + 1;
        }
    }
        _find_bridges_best_n = 0;
    for (_find_bridges_i = (0 - 1); ((_find_bridges_i + 1) < _find_bridges_ends_n); _find_bridges_i = _find_bridges_i) {
        _find_bridges_i = _find_bridges_i + 1;
        for (_find_bridges_k = ((_find_bridges_i + 1) - 1); ((_find_bridges_k + 1) < _find_bridges_ends_n); _find_bridges_k = _find_bridges_k) {
            _find_bridges_k = _find_bridges_k + 1;
                        int _sw30 = _find_bridges_ends[(_find_bridges_i) < 0 ? _find_bridges_ends_n + (_find_bridges_i) : (_find_bridges_i)];
            int _sw31 = _find_bridges_ends[(_find_bridges_k) < 0 ? _find_bridges_ends_n + (_find_bridges_k) : (_find_bridges_k)];
a = _sw30;
            _find_bridges_c[0] = _sw31;
            if ((a[1] == _find_bridges_c[drygon_lidx(1, _find_bridges_c_n)])) {
                continue;
            }
            if (1 > _find_bridges_key_cap) { _find_bridges_key = (void*)drygon_slot_grow((void*)_find_bridges_key, &_find_bridges_key_cap, 1, (int)sizeof(*_find_bridges_key)); }
            _find_bridges_key[0] = ((a[1] < _find_bridges_c[drygon_lidx(1, _find_bridges_c_n)]) ? a[1] : _find_bridges_c[drygon_lidx(1, _find_bridges_c_n)]);
            if (2 > _find_bridges_key_cap) { _find_bridges_key = (void*)drygon_slot_grow((void*)_find_bridges_key, &_find_bridges_key_cap, 2, (int)sizeof(*_find_bridges_key)); }
            _find_bridges_key[1] = ((a[1] > _find_bridges_c[drygon_lidx(1, _find_bridges_c_n)]) ? a[1] : _find_bridges_c[drygon_lidx(1, _find_bridges_c_n)]);
            _find_bridges_key_n = 2;
            if (drygon_inlist_i(_find_bridges_contact_pairs, _find_bridges_contact_pairs_n, _find_bridges_key)) {
                continue;
            }
                        int _sw32 = a[0];
            int _sw33 = _find_bridges_c[drygon_lidx(0, _find_bridges_c_n)];
pa = _sw32;
            pc = _sw33;
            _find_bridges_gap = dist3__0(pa, pc);
            if ((_find_bridges_gap > max_gap)) {
                continue;
            }
            if (((drygon_dhas_i(_find_bridges_best_k, _find_bridges_best_n, _find_bridges_key)) ? ((drygon_dgeta_ii(_find_bridges_best_k, _find_bridges_best_v, _find_bridges_best_n, _find_bridges_key)[0] <= _find_bridges_gap)) : (drygon_dhas_i(_find_bridges_best_k, _find_bridges_best_n, _find_bridges_key)))) {
                continue;
            }
                        _find_bridges_m_n = 0;
            for (_find_bridges_t = 0; (_find_bridges_t < 3); _find_bridges_t += 1) {
                m_n = drygon_dset_ds(m_k, m_v, m_n, _find_bridges_m_n, ((pa[_find_bridges_t] + pc[_find_bridges_t]) * 0.5));
                _find_bridges_m_n = (_find_bridges_m_n + 1);
            }
            if ((!part_between(m_k, m_v, m_n, _dylit18, 2))) {
                continue;
            }
            _find_bridges_best_n = drygon_dset_ii(_find_bridges_best_k, _find_bridges_best_v, _find_bridges_best_n, _find_bridges_key, ((int[]){_find_bridges_gap, m}));
        }
    }
        _find_bridges_out_n = 0;
    {
        int ;
        int _dyi66 = 0;
        while (_dyi66 < _find_bridges_x_n) {
             = _find_bridges_x[_dyi66];
            ;
            _dyi66 = _dyi66 + 1;
        }
    }
    ;
    _find_bridges_y;
    ;
    ;
        { int _iti; _dgitems0_n = _find_bridges_best_n; if (_dgitems0_n > 512) _dgitems0_n = 512;
    for (_iti = 0; _iti < _dgitems0_n; _iti++) { _dgitems0[_iti] = 0; _dgitems0_lx[_iti] = dg_pair_lx(itoa10(_find_bridges_best_k[_iti]), 0, itoa10(_find_bridges_best_v[_iti]), 0); _dgitems0_k0[_iti] = _find_bridges_best_k[_iti]; _dgitems0_k1[_iti] = _find_bridges_best_v[_iti]; }
    }
    _dysq1_n = _dgitems0_n;
    int _ti = 0; while (_ti < _dysq1_n) { _dysq1[_ti] = _ti; _dysq1_lx[_ti] = _dgitems0_lx[_ti]; _dysq1_k0[_ti] = _dgitems0_k0[_ti]; _dysq1_k1[_ti] = _dgitems0_k1[_ti]; _dysq1_s0[_ti] = _dgitems0_s0[_ti]; _dysq1_s1[_ti] = _dgitems0_s1[_ti]; _ti = _ti + 1; }
    int _ti = 1;
    while (_ti < _dysq1_n) {
        int _tk = _dysq1_k0[_ti];
        char* _tl = _dysq1_lx[_ti];
        int _tc1 = _dysq1_k1[_ti];
        char* _tc2 = _dysq1_s0[_ti];
        char* _tc3 = _dysq1_s1[_ti];
        int _tj = _ti - 1;
        while (_tj >= 0 && _dysq1_k0[_tj] > _tk) {
            _dysq1_k0[_tj + 1] = _dysq1_k0[_tj];
            _dysq1_lx[_tj + 1] = _dysq1_lx[_tj];
            _dysq1_k1[_tj + 1] = _dysq1_k1[_tj];
            _dysq1_s0[_tj + 1] = _dysq1_s0[_tj];
            _dysq1_s1[_tj + 1] = _dysq1_s1[_tj];
        _tj = _tj - 1; }
        _dysq1_k0[_tj + 1] = _tk;
        _dysq1_lx[_tj + 1] = _tl;
        _dysq1_k1[_tj + 1] = _tc1;
        _dysq1_s0[_tj + 1] = _tc2;
        _dysq1_s1[_tj + 1] = _tc3;
    _ti = _ti + 1;
    }
    drygon_rls_n = _dysq1_n;
    if (drygon_rls_n > DRYGON_SLOT_CAP) drygon_rls_n = DRYGON_SLOT_CAP;
    { int _srj = 0; while (_srj < drygon_rls_n) { drygon_rls[_srj] = _dysq1_lx[_srj]; _srj++; } }
    0;
    ;
    ;
        { int _dqi; for (_dqi = 0; _dqi < m_n && _dqi < 512; _dqi++) _ex2[_dqi] = m_k[_dqi]; _ex2_n = m_n; }
            _dycp16_n = 0;
    {
        char* _find_bridges_v;
        int _dyi67 = 0;
        while (_dyi67 < _ex2_n) {
            _find_bridges_v = _ex2[_dyi67];
            _dycp16[(_dycp16_n) < 0 ? _dycp16_n + (_dycp16_n) : (_dycp16_n)] = drygon_round(_find_bridges_v, 6);
            _dycp16_n = (_dycp16_n + 1);
            _dyi67 = _dyi67 + 1;
        }
    }
    if (_find_bridges_out_n >= _find_bridges_out_cap) { _find_bridges_out = (void*)drygon_slot_grow((void*)_find_bridges_out, &_find_bridges_out_cap, _find_bridges_out_n + 1, (int)sizeof(*_find_bridges_out)); }
    _find_bridges_out[_find_bridges_out_n] = drygon_dd_make(5);
    drygon_dd_setk((char*)_find_bridges_out[_find_bridges_out_n], 0, "at");
    drygon_dd_setv((char*)_find_bridges_out[_find_bridges_out_n], 0, itoa10((long)(_dycp16)));
    drygon_dd_setk((char*)_find_bridges_out[_find_bridges_out_n], 1, "bones");
    drygon_dd_setv((char*)_find_bridges_out[_find_bridges_out_n], 1, itoa10((long)(((int[]){_find_bridges_x, _find_bridges_y}))));
    drygon_dd_setk((char*)_find_bridges_out[_find_bridges_out_n], 2, "bones_meeting");
    drygon_dd_setv((char*)_find_bridges_out[_find_bridges_out_n], 2, itoa10((long)(2)));
    drygon_dd_setk((char*)_find_bridges_out[_find_bridges_out_n], 3, "kind");
    drygon_dd_setv((char*)_find_bridges_out[_find_bridges_out_n], 3, "bridge");
    drygon_dd_setk((char*)_find_bridges_out[_find_bridges_out_n], 4, "gap");
    drygon_dd_setv((char*)_find_bridges_out[_find_bridges_out_n], 4, ftoa(drygon_dbits(drygon_round(_find_bridges_gap, 6))));
    _find_bridges_out_n = _find_bridges_out_n + 1;
}
double find_sharp_bridges(int* bones, int bones_n, int* hw_pts, int hw_pts_n, double hw_owner, double max_gap, int* touch_k, double* touch_v, int touch_n, int* contacts, int contacts_n, double cos_min) {
    "The same bridge, with a test that a joint can fail.\n\n    The loose rule only asks for hardware somewhere in the gap, and the frame is\n    dense with hardware, so it passes almost any pair. This one asks for one of\n    two things a real joint has:\n\n      * a part that touches both bones -- one hardware point inside both bones'\n        own thickness of their axes (or within --sharp-near, if given), so the\n        part is on both sides of the gap;\n      * two ends that face each other -- each bone's outward end direction\n        points at the other within --sharp-cos of the line between them, so the\n        two ends are aimed at each other and not lying side by side.\n\n    Either is enough. A hinge passes both; a rib beside a rib passes neither.\n    ";
        _find_sharp_bridges_contact_pairs_n = 0;
    {
        int _find_sharp_bridges_j;
        int _dyi68 = 0;
        while (_dyi68 < contacts_n) {
            _find_sharp_bridges_j = contacts[_dyi68];
            _find_sharp_bridges_ids = drygon_dgeta_is(_find_sharp_bridges_j_k, _find_sharp_bridges_j_v, _find_sharp_bridges_j_n, "bones");
            {
                int _find_sharp_bridges_x;
                int _dyi69 = 0;
                while (_dyi69 < _find_sharp_bridges_ids_n) {
                    _find_sharp_bridges_x = _find_sharp_bridges_ids[_dyi69];
                    {
                        int _find_sharp_bridges_y;
                        int _dyi70 = 0;
                        while (_dyi70 < _find_sharp_bridges_ids_n) {
                            _find_sharp_bridges_y = _find_sharp_bridges_ids[_dyi70];
                            if ((_find_sharp_bridges_x != _find_sharp_bridges_y)) {
                                _dylit19[0] = ((_find_sharp_bridges_x < _find_sharp_bridges_y) ? _find_sharp_bridges_x : _find_sharp_bridges_y);
                                _dylit19[1] = ((_find_sharp_bridges_x > _find_sharp_bridges_y) ? _find_sharp_bridges_x : _find_sharp_bridges_y);
                                if (drygon_lindex_int(_find_sharp_bridges_contact_pairs, _find_sharp_bridges_contact_pairs_n, ((int[]){((_find_sharp_bridges_x < _find_sharp_bridges_y) ? _find_sharp_bridges_x : _find_sharp_bridges_y), ((_find_sharp_bridges_x > _find_sharp_bridges_y) ? _find_sharp_bridges_x : _find_sharp_bridges_y)})) < 0) { _find_sharp_bridges_contact_pairs[_find_sharp_bridges_contact_pairs_n] = ((int[]){((_find_sharp_bridges_x < _find_sharp_bridges_y) ? _find_sharp_bridges_x : _find_sharp_bridges_y), ((_find_sharp_bridges_x > _find_sharp_bridges_y) ? _find_sharp_bridges_x : _find_sharp_bridges_y)}); _find_sharp_bridges_contact_pairs_n = _find_sharp_bridges_contact_pairs_n + 1; };
                            }
                            _dyi70 = _dyi70 + 1;
                        }
                    }
                    _dyi69 = _dyi69 + 1;
                }
            }
            _dyi68 = _dyi68 + 1;
        }
    }
    _find_sharp_bridges_cell = 0.05;
        _find_sharp_bridges_grid_n = 0;
    {
        char* p;
        char* o;
                int _dyi71 = 0;
        while (_dyi71 < 0) {
            if (1 > _find_sharp_bridges_k_cap) { _find_sharp_bridges_k = (void*)drygon_slot_grow((void*)_find_sharp_bridges_k, &_find_sharp_bridges_k_cap, 1, (int)sizeof(*_find_sharp_bridges_k)); }
            _find_sharp_bridges_k[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[0]), (double)(_find_sharp_bridges_cell)));
            if (2 > _find_sharp_bridges_k_cap) { _find_sharp_bridges_k = (void*)drygon_slot_grow((void*)_find_sharp_bridges_k, &_find_sharp_bridges_k_cap, 2, (int)sizeof(*_find_sharp_bridges_k)); }
            _find_sharp_bridges_k[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[1]), (double)(_find_sharp_bridges_cell)));
            if (3 > _find_sharp_bridges_k_cap) { _find_sharp_bridges_k = (void*)drygon_slot_grow((void*)_find_sharp_bridges_k, &_find_sharp_bridges_k_cap, 3, (int)sizeof(*_find_sharp_bridges_k)); }
            _find_sharp_bridges_k[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[2]), (double)(_find_sharp_bridges_cell)));
            _find_sharp_bridges_k_n = 3;
            _dylit21[0] = p;
            _dylit21[1] = o;
            _find_sharp_bridges_grid_push(_find_sharp_bridges_k, ((int[]){p, o}));
            _dyi71 = _dyi71 + 1;
        }
    }
    drygon_rl_n = drygon_rl_n;
        _find_sharp_bridges_ends_n = 0;
        _find_sharp_bridges_out_n = 0;
        _find_sharp_bridges_segs_n = 0;
    {
        int _find_sharp_bridges_b;
        int _dyi72 = 0;
        while (_dyi72 < bones_n) {
            _find_sharp_bridges_b = bones[_dyi72];
            _find_sharp_bridges_segs_n = drygon_dset_ii(_find_sharp_bridges_segs_k, _find_sharp_bridges_segs_v, _find_sharp_bridges_segs_n, drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id"), ((int[]){drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "head"), drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "tail")}));
                        int _sw34 = drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "head");
            int _sw35 = drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "tail");
h = _sw34;
            _find_sharp_bridges_t = _sw35;
                        _find_sharp_bridges_d_n = 0;
            for (_find_sharp_bridges_k = 0; (_find_sharp_bridges_k[0] < 3); _find_sharp_bridges_k += 1) {
                d[(_find_sharp_bridges_d_n) < 0 ? d_n + (_find_sharp_bridges_d_n) : (_find_sharp_bridges_d_n)] = (_find_sharp_bridges_t[_find_sharp_bridges_k] - h[_find_sharp_bridges_k]);
                _find_sharp_bridges_d_n = (_find_sharp_bridges_d_n + 1);
            }
            _find_sharp_bridges_n = ((drygon_m_sqrt((((d[drygon_lidx(0, d_n)] * d[drygon_lidx(0, d_n)]) + (d[drygon_lidx(1, d_n)] * d[drygon_lidx(1, d_n)])) + (d[drygon_lidx(2, d_n)] * d[drygon_lidx(2, d_n)])))) ? ((double)(drygon_m_sqrt((((d[drygon_lidx(0, d_n)] * d[drygon_lidx(0, d_n)]) + (d[drygon_lidx(1, d_n)] * d[drygon_lidx(1, d_n)])) + (d[drygon_lidx(2, d_n)] * d[drygon_lidx(2, d_n)]))))) : ((double)(1.0)));
            _dylit22[0] = itoa10(h);
            _dylit22_t[0] = 0;
            _dylit22[1] = itoa10(drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id"));
            _dylit22_t[1] = 0;
            _dylit22[2] = "head";
            _dylit22_t[2] = 1;
            _find_sharp_bridges_ends_k0[_find_sharp_bridges_ends_n] = h;
            _find_sharp_bridges_ends_k1[_find_sharp_bridges_ends_n] = drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id");
            _find_sharp_bridges_ends[_find_sharp_bridges_ends_n] = 0;
            _find_sharp_bridges_ends_n = _find_sharp_bridges_ends_n + 1;
            _dylit23[0] = itoa10(_find_sharp_bridges_t);
            _dylit23_t[0] = 0;
            _dylit23[1] = itoa10(drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id"));
            _dylit23_t[1] = 0;
            _dylit23[2] = "tail";
            _dylit23_t[2] = 1;
            _find_sharp_bridges_ends_k0[_find_sharp_bridges_ends_n] = _find_sharp_bridges_t;
            _find_sharp_bridges_ends_k1[_find_sharp_bridges_ends_n] = drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id");
            _find_sharp_bridges_ends[_find_sharp_bridges_ends_n] = 0;
            _find_sharp_bridges_ends_n = _find_sharp_bridges_ends_n + 1;
                                    _dycp17_n = 0;
            {
                int _find_sharp_bridges_c;
                int _dyi73 = 0;
                while (_dyi73 < d_n) {
                    _find_sharp_bridges_c = d[_dyi73];
                    _dycp17[(_dycp17_n) < 0 ? _dycp17_n + (_dycp17_n) : (_dycp17_n)] = drygon_pdiv((double)((- _find_sharp_bridges_c)), (double)(_find_sharp_bridges_n));
                    _dycp17_n = (_dycp17_n + 1);
                    _dyi73 = _dyi73 + 1;
                }
            }
            _find_sharp_bridges_out_n = drygon_dset_ii(_find_sharp_bridges_out_k, _find_sharp_bridges_out_v, _find_sharp_bridges_out_n, itoa10((long)((drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id") * 1000003 + "head"))), _dycp17);
                                    _dycp18_n = 0;
            {
                int _find_sharp_bridges_c;
                int _dyi74 = 0;
                while (_dyi74 < d_n) {
                    _find_sharp_bridges_c = d[_dyi74];
                    _dycp18[(_dycp18_n) < 0 ? _dycp18_n + (_dycp18_n) : (_dycp18_n)] = drygon_pdiv((double)(_find_sharp_bridges_c), (double)(_find_sharp_bridges_n));
                    _dycp18_n = (_dycp18_n + 1);
                    _dyi74 = _dyi74 + 1;
                }
            }
            _find_sharp_bridges_out_n = drygon_dset_ii(_find_sharp_bridges_out_k, _find_sharp_bridges_out_v, _find_sharp_bridges_out_n, itoa10((long)((drygon_dgeta_is(_find_sharp_bridges_b_k, _find_sharp_bridges_b_v, _find_sharp_bridges_b_n, "id") * 1000003 + "tail"))), _dycp18);
            _dyi72 = _dyi72 + 1;
        }
    }
        _find_sharp_bridges_best_n = 0;
    for (_find_sharp_bridges_i = (0 - 1); ((_find_sharp_bridges_i + 1) < _find_sharp_bridges_ends_n); _find_sharp_bridges_i = _find_sharp_bridges_i) {
        _find_sharp_bridges_i = _find_sharp_bridges_i + 1;
        for (_find_sharp_bridges_k = ((_find_sharp_bridges_i + 1) - 1); ((_find_sharp_bridges_k + 1) < _find_sharp_bridges_ends_n); _find_sharp_bridges_k = _find_sharp_bridges_k) {
            _find_sharp_bridges_k = _find_sharp_bridges_k + 1;
            long long* _tup36 = (long long*)(_find_sharp_bridges_ends[(_find_sharp_bridges_i) < 0 ? _find_sharp_bridges_ends_n + (_find_sharp_bridges_i) : (_find_sharp_bridges_i)]);
            pa = _tup36[0];
            a_id = _tup36[1];
            a_end = _tup36[2];
            long long* _tup37 = (long long*)(_find_sharp_bridges_ends[(_find_sharp_bridges_k) < 0 ? _find_sharp_bridges_ends_n + (_find_sharp_bridges_k) : (_find_sharp_bridges_k)]);
            pc = _tup37[0];
            c_id = _tup37[1];
            c_end = _tup37[2];
            if ((a_id == c_id)) {
                continue;
            }
            if (1 > _find_sharp_bridges_key_cap) { _find_sharp_bridges_key = (void*)drygon_slot_grow((void*)_find_sharp_bridges_key, &_find_sharp_bridges_key_cap, 1, (int)sizeof(*_find_sharp_bridges_key)); }
            _find_sharp_bridges_key[0] = ((a_id < c_id) ? a_id : c_id);
            if (2 > _find_sharp_bridges_key_cap) { _find_sharp_bridges_key = (void*)drygon_slot_grow((void*)_find_sharp_bridges_key, &_find_sharp_bridges_key_cap, 2, (int)sizeof(*_find_sharp_bridges_key)); }
            _find_sharp_bridges_key[1] = ((a_id > c_id) ? a_id : c_id);
            _find_sharp_bridges_key_n = 2;
            if (drygon_inlist_i(_find_sharp_bridges_contact_pairs, _find_sharp_bridges_contact_pairs_n, _find_sharp_bridges_key)) {
                continue;
            }
            _find_sharp_bridges_gap = dist3__0(pa, pc);
            if ((_find_sharp_bridges_gap > max_gap)) {
                continue;
            }
            if (((drygon_dhas_i(_find_sharp_bridges_best_k, _find_sharp_bridges_best_n, _find_sharp_bridges_key)) ? ((drygon_dgeta_ii(_find_sharp_bridges_best_k, _find_sharp_bridges_best_v, _find_sharp_bridges_best_n, _find_sharp_bridges_key)[0] <= _find_sharp_bridges_gap)) : (drygon_dhas_i(_find_sharp_bridges_best_k, _find_sharp_bridges_best_n, _find_sharp_bridges_key)))) {
                continue;
            }
            if ((_find_sharp_bridges_gap > 1e-9)) {
                                u_n = 0;
                for (_find_sharp_bridges_t = 0; (_find_sharp_bridges_t < 3); _find_sharp_bridges_t += 1) {
                    _find_sharp_bridges_u[(u_n) < 0 ? _find_sharp_bridges_u_n + (u_n) : (u_n)] = drygon_pdiv((double)((pc[_find_sharp_bridges_t] - pa[_find_sharp_bridges_t])), (double)(_find_sharp_bridges_gap));
                    u_n = (u_n + 1);
                }
            }
            else {
                if (1 > _find_sharp_bridges_u_cap) { _find_sharp_bridges_u = (void*)drygon_slot_grow((void*)_find_sharp_bridges_u, &_find_sharp_bridges_u_cap, 1, (int)sizeof(*_find_sharp_bridges_u)); }
                _find_sharp_bridges_u[0] = 0.0;
                if (2 > _find_sharp_bridges_u_cap) { _find_sharp_bridges_u = (void*)drygon_slot_grow((void*)_find_sharp_bridges_u, &_find_sharp_bridges_u_cap, 2, (int)sizeof(*_find_sharp_bridges_u)); }
                _find_sharp_bridges_u[1] = 0.0;
                if (3 > _find_sharp_bridges_u_cap) { _find_sharp_bridges_u = (void*)drygon_slot_grow((void*)_find_sharp_bridges_u, &_find_sharp_bridges_u_cap, 3, (int)sizeof(*_find_sharp_bridges_u)); }
                _find_sharp_bridges_u[2] = 1.0;
                _find_sharp_bridges_u_n = 3;
            }
            oa = drygon_dgeta_ii(_find_sharp_bridges_out_k, _find_sharp_bridges_out_v, _find_sharp_bridges_out_n, itoa10((long)((a_id * 1000003 + a_end))));
            oc = drygon_dgeta_ii(_find_sharp_bridges_out_k, _find_sharp_bridges_out_v, _find_sharp_bridges_out_n, itoa10((long)((c_id * 1000003 + c_end))));
                                    _dycp19_n = 0;
            for (_find_sharp_bridges_t = 0; (_find_sharp_bridges_t < 3); _find_sharp_bridges_t += 1) {
                _dycp19[(_dycp19_n) < 0 ? _dycp19_n + (_dycp19_n) : (_dycp19_n)] = (oa[_find_sharp_bridges_t] * _find_sharp_bridges_u[(_find_sharp_bridges_t) < 0 ? _find_sharp_bridges_u_n + (_find_sharp_bridges_t) : (_find_sharp_bridges_t)]);
                _dycp19_n = (_dycp19_n + 1);
            }
                        _dycp20_n = 0;
            for (_find_sharp_bridges_t = 0; (_find_sharp_bridges_t < 3); _find_sharp_bridges_t += 1) {
                _dycp20[_dycp20_n] = (oc[_find_sharp_bridges_t] * (- _find_sharp_bridges_u[(_find_sharp_bridges_t) < 0 ? _find_sharp_bridges_u_n + (_find_sharp_bridges_t) : (_find_sharp_bridges_t)]));
                _dycp20_n = (_dycp20_n + 1);
            }
            facing = (((drygon_sum_dbl(_dycp19, _dycp19_n) >= cos_min)) ? ((sum(_dycp20) >= cos_min)) : ((drygon_sum_dbl(_dycp19, _dycp19_n) >= cos_min)));
                        _find_sharp_bridges_m_n = 0;
            for (_find_sharp_bridges_t = 0; (_find_sharp_bridges_t < 3); _find_sharp_bridges_t += 1) {
                m_n = drygon_dset_ds(m_k, m_v, m_n, _find_sharp_bridges_m_n, ((pa[_find_sharp_bridges_t] + pc[_find_sharp_bridges_t]) * 0.5));
                _find_sharp_bridges_m_n = (_find_sharp_bridges_m_n + 1);
            }
                        double _sw38 = drygon_dgeta_di(touch_k, touch_v, touch_n, a_id);
            double _sw39 = drygon_dgeta_di(touch_k, touch_v, touch_n, c_id);
ta = _sw38;
            tb = _sw39;
            _dylit24[0] = a_id;
            _dylit24[1] = c_id;
            part = part_touches_both(m_k, m_v, m_n, drygon_dgeta_ii(_find_sharp_bridges_segs_k, _find_sharp_bridges_segs_v, _find_sharp_bridges_segs_n, a_id), drygon_dgeta_ii(_find_sharp_bridges_segs_k, _find_sharp_bridges_segs_v, _find_sharp_bridges_segs_n, c_id), _dylit24, 2, (((_find_sharp_bridges_gap * 0.5) + ((ta > tb) ? ta : tb)) + 1e-6), ta, tb);
            if ((!((facing) ? ((double)(facing)) : ((double)(part))))) {
                continue;
            }
            _find_sharp_bridges_why = ((((facing) ? ((double)(part)) : ((double)(facing)))) ? ("both") : (((facing) ? ("facing") : ("part"))));
            _find_sharp_bridges_best_n = drygon_dset_ii(_find_sharp_bridges_best_k, _find_sharp_bridges_best_v, _find_sharp_bridges_best_n, _find_sharp_bridges_key, ((char*[]){_find_sharp_bridges_gap, m, _find_sharp_bridges_why}));
        }
    }
        out_list_n = 0;
    {
        int ;
        int _dyi75 = 0;
        while (_dyi75 < _find_sharp_bridges_x_n) {
             = _find_sharp_bridges_x[_dyi75];
            ;
            _dyi75 = _dyi75 + 1;
        }
    }
    ;
    _find_sharp_bridges_y;
    ;
    ;
        { int _iti; _dgitems1_n = _find_sharp_bridges_best_n; if (_dgitems1_n > 512) _dgitems1_n = 512;
    for (_iti = 0; _iti < _dgitems1_n; _iti++) { _dgitems1[_iti] = 0; _dgitems1_lx[_iti] = dg_pair_lx(itoa10(_find_sharp_bridges_best_k[_iti]), 0, itoa10(_find_sharp_bridges_best_v[_iti]), 0); _dgitems1_k0[_iti] = _find_sharp_bridges_best_k[_iti]; _dgitems1_k1[_iti] = _find_sharp_bridges_best_v[_iti]; }
    }
    _dysq2_n = _dgitems1_n;
    int _ti = 0; while (_ti < _dysq2_n) { _dysq2[_ti] = _ti; _dysq2_lx[_ti] = _dgitems1_lx[_ti]; _dysq2_k0[_ti] = _dgitems1_k0[_ti]; _dysq2_k1[_ti] = _dgitems1_k1[_ti]; _dysq2_s0[_ti] = _dgitems1_s0[_ti]; _dysq2_s1[_ti] = _dgitems1_s1[_ti]; _ti = _ti + 1; }
    int _ti = 1;
    while (_ti < _dysq2_n) {
        int _tk = _dysq2_k0[_ti];
        char* _tl = _dysq2_lx[_ti];
        int _tc1 = _dysq2_k1[_ti];
        char* _tc2 = _dysq2_s0[_ti];
        char* _tc3 = _dysq2_s1[_ti];
        int _tj = _ti - 1;
        while (_tj >= 0 && _dysq2_k0[_tj] > _tk) {
            _dysq2_k0[_tj + 1] = _dysq2_k0[_tj];
            _dysq2_lx[_tj + 1] = _dysq2_lx[_tj];
            _dysq2_k1[_tj + 1] = _dysq2_k1[_tj];
            _dysq2_s0[_tj + 1] = _dysq2_s0[_tj];
            _dysq2_s1[_tj + 1] = _dysq2_s1[_tj];
        _tj = _tj - 1; }
        _dysq2_k0[_tj + 1] = _tk;
        _dysq2_lx[_tj + 1] = _tl;
        _dysq2_k1[_tj + 1] = _tc1;
        _dysq2_s0[_tj + 1] = _tc2;
        _dysq2_s1[_tj + 1] = _tc3;
    _ti = _ti + 1;
    }
    drygon_rls_n = _dysq2_n;
    if (drygon_rls_n > DRYGON_SLOT_CAP) drygon_rls_n = DRYGON_SLOT_CAP;
    { int _srj = 0; while (_srj < drygon_rls_n) { drygon_rls[_srj] = _dysq2_lx[_srj]; _srj++; } }
    0;
    ;
    ;
        { int _dqi; for (_dqi = 0; _dqi < m_n && _dqi < 512; _dqi++) _ex3[_dqi] = m_k[_dqi]; _ex3_n = m_n; }
            _dycp21_n = 0;
    {
        char* _find_sharp_bridges_v;
        int _dyi76 = 0;
        while (_dyi76 < _ex3_n) {
            _find_sharp_bridges_v = _ex3[_dyi76];
            _dycp21[_dycp21_n] = drygon_round(_find_sharp_bridges_v, 6);
            _dycp21_n = (_dycp21_n + 1);
            _dyi76 = _dyi76 + 1;
        }
    }
    if (out_list_n >= out_list_cap) { out_list = (void*)drygon_slot_grow((void*)out_list, &out_list_cap, out_list_n + 1, (int)sizeof(*out_list)); }
    out_list[out_list_n] = drygon_dd_make(6);
    drygon_dd_setk((char*)out_list[out_list_n], 0, "at");
    drygon_dd_setv((char*)out_list[out_list_n], 0, itoa10((long)(_dycp21)));
    drygon_dd_setk((char*)out_list[out_list_n], 1, "bones");
    drygon_dd_setv((char*)out_list[out_list_n], 1, itoa10((long)(((int[]){_find_sharp_bridges_x, _find_sharp_bridges_y}))));
    drygon_dd_setk((char*)out_list[out_list_n], 2, "bones_meeting");
    drygon_dd_setv((char*)out_list[out_list_n], 2, itoa10((long)(2)));
    drygon_dd_setk((char*)out_list[out_list_n], 3, "kind");
    drygon_dd_setv((char*)out_list[out_list_n], 3, "bridge");
    drygon_dd_setk((char*)out_list[out_list_n], 4, "gap");
    drygon_dd_setv((char*)out_list[out_list_n], 4, ftoa(drygon_dbits(drygon_round(_find_sharp_bridges_gap, 6))));
    drygon_dd_setk((char*)out_list[out_list_n], 5, "why");
    drygon_dd_setv((char*)out_list[out_list_n], 5, _find_sharp_bridges_why);
    out_list_n = out_list_n + 1;
}
int* _cov(double pts, char** m_k, double* m_v, int m_n) {
        __cov_cxy = 0.0;
    __cov_cxz = 0.0;
    __cov_cyy = 0.0;
    __cov_cyz = 0.0;
    __cov_czz = 0.0;
    __cov_cxx = 0.0;
    {
        int __cov_p;
        int _dyi77 = 0;
        while (_dyi77 < pts_n) {
            __cov_p = pts[_dyi77];
                        double _sw40 = (__cov_p[0] - drygon_dgeta_ds(m_k, m_v, m_n, 0));
            double _sw41 = (__cov_p[1] - drygon_dgeta_ds(m_k, m_v, m_n, 1));
            double _sw42 = (__cov_p[2] - drygon_dgeta_ds(m_k, m_v, m_n, 2));
dx = _sw40;
            dy = _sw41;
            dz = _sw42;
            __cov_cxx += (dx * dx);
            __cov_cxy += (dx * dy);
            __cov_cxz += (dx * dz);
            __cov_cyy += (dy * dy);
            __cov_cyz += (dy * dz);
            __cov_czz += (dz * dz);
            _dyi77 = _dyi77 + 1;
        }
    }
    __cov_n = (double)(pts_n);
    drygon_rl_n = 6;
    drygon_rlXn = 0;
    drygon_rl[0] = drygon_pdiv((double)(__cov_cxx), (double)(__cov_n));
    drygon_rl[1] = drygon_pdiv((double)(__cov_cxy), (double)(__cov_n));
    drygon_rl[2] = drygon_pdiv((double)(__cov_cxz), (double)(__cov_n));
    drygon_rl[3] = drygon_pdiv((double)(__cov_cyy), (double)(__cov_n));
    drygon_rl[4] = drygon_pdiv((double)(__cov_cyz), (double)(__cov_n));
    drygon_rl[5] = drygon_pdiv((double)(__cov_czz), (double)(__cov_n));
    return drygon_rl;
}
double _top(int* c, int c_n, double* start, int start_n, double iters) {
    "Power iteration: the largest eigenvalue of the 3x3 (xx,xy,xz,yy,yz,zz)\n    and its direction.";
    __top_v_n = drygon_lslice_d(__top_v, start, start_n, 0, 2147483647);
    int _dysq3[64]; int _dysq3_n;
    _dysq3_n = drygon_lslice_d(_dysq3, start, start_n, 0, 2147483647);
    for (int _cpi = 0; _cpi < start_n; _cpi++) { __top_v[_cpi] = start[_cpi]; }
    __top_v_n = start_n;
    lam = 0.0;
    for (__top__ = (0 - 1); ((__top__ + 1) < iters); __top__ = __top__) {
        __top__ = __top__ + 1;
        if (1 > __top_w_cap) { __top_w = (void*)drygon_slot_grow((void*)__top_w, &__top_w_cap, 1, (int)sizeof(*__top_w)); }
        __top_w[0] = (((c[drygon_lidx(0, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(2, __top_v_n)]));
        if (2 > __top_w_cap) { __top_w = (void*)drygon_slot_grow((void*)__top_w, &__top_w_cap, 2, (int)sizeof(*__top_w)); }
        __top_w[1] = (((c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(3, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(2, __top_v_n)]));
        if (3 > __top_w_cap) { __top_w = (void*)drygon_slot_grow((void*)__top_w, &__top_w_cap, 3, (int)sizeof(*__top_w)); }
        __top_w[2] = (((c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(5, c_n)] * __top_v[drygon_lidx(2, __top_v_n)]));
        __top_w_n = 3;
        __top_nn = drygon_m_sqrt((((__top_w[drygon_lidx(0, __top_w_n)] * __top_w[drygon_lidx(0, __top_w_n)]) + (__top_w[drygon_lidx(1, __top_w_n)] * __top_w[drygon_lidx(1, __top_w_n)])) + (__top_w[drygon_lidx(2, __top_w_n)] * __top_w[drygon_lidx(2, __top_w_n)])));
        if ((__top_nn <= 1e-20)) {
            break;
        }
        if (1 > __top_v_cap) { __top_v = (void*)drygon_slot_grow((void*)__top_v, &__top_v_cap, 1, (int)sizeof(*__top_v)); }
        __top_v[0] = drygon_pdiv((double)(__top_w[drygon_lidx(0, __top_w_n)]), (double)(__top_nn));
        if (2 > __top_v_cap) { __top_v = (void*)drygon_slot_grow((void*)__top_v, &__top_v_cap, 2, (int)sizeof(*__top_v)); }
        __top_v[1] = drygon_pdiv((double)(__top_w[drygon_lidx(1, __top_w_n)]), (double)(__top_nn));
        if (3 > __top_v_cap) { __top_v = (void*)drygon_slot_grow((void*)__top_v, &__top_v_cap, 3, (int)sizeof(*__top_v)); }
        __top_v[2] = drygon_pdiv((double)(__top_w[drygon_lidx(2, __top_w_n)]), (double)(__top_nn));
        __top_v_n = 3;
        lam = (__top_v[drygon_lidx(0, __top_v_n)] * (((c[drygon_lidx(0, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(2, __top_v_n)])));
        ;
        ;
        (__top_v[drygon_lidx(1, __top_v_n)] * (((c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(3, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(2, __top_v_n)])));
        ;
        (__top_v[drygon_lidx(2, __top_v_n)] * (((c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(5, c_n)] * __top_v[drygon_lidx(2, __top_v_n)])));
    }
}
double _top__256(int* c, int c_n, double start, double iters) {
    "Power iteration: the largest eigenvalue of the 3x3 (xx,xy,xz,yy,yz,zz)\n    and its direction.";
    __top_v_n = drygon_lslice_d(__top_v, start, start_n, 0, 2147483647);
    _dysq3_n = drygon_lslice_d(_dysq3, start, start_n, 0, 2147483647);
    for (int _cpi = 0; _cpi < start_n; _cpi++) { __top_v[_cpi] = start[_cpi]; }
    __top_v_n = start_n;
    lam = 0.0;
    for (__top__ = (0 - 1); ((__top__ + 1) < iters); __top__ = __top__) {
        __top__ = __top__ + 1;
        if (1 > __top_w_cap) { __top_w = (void*)drygon_slot_grow((void*)__top_w, &__top_w_cap, 1, (int)sizeof(*__top_w)); }
        __top_w[0] = (((c[drygon_lidx(0, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(2, __top_v_n)]));
        if (2 > __top_w_cap) { __top_w = (void*)drygon_slot_grow((void*)__top_w, &__top_w_cap, 2, (int)sizeof(*__top_w)); }
        __top_w[1] = (((c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(3, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(2, __top_v_n)]));
        if (3 > __top_w_cap) { __top_w = (void*)drygon_slot_grow((void*)__top_w, &__top_w_cap, 3, (int)sizeof(*__top_w)); }
        __top_w[2] = (((c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(5, c_n)] * __top_v[drygon_lidx(2, __top_v_n)]));
        __top_w_n = 3;
        __top_nn = drygon_m_sqrt((((__top_w[drygon_lidx(0, __top_w_n)] * __top_w[drygon_lidx(0, __top_w_n)]) + (__top_w[drygon_lidx(1, __top_w_n)] * __top_w[drygon_lidx(1, __top_w_n)])) + (__top_w[drygon_lidx(2, __top_w_n)] * __top_w[drygon_lidx(2, __top_w_n)])));
        if ((__top_nn <= 1e-20)) {
            break;
        }
        if (1 > __top_v_cap) { __top_v = (void*)drygon_slot_grow((void*)__top_v, &__top_v_cap, 1, (int)sizeof(*__top_v)); }
        __top_v[0] = drygon_pdiv((double)(__top_w[drygon_lidx(0, __top_w_n)]), (double)(__top_nn));
        if (2 > __top_v_cap) { __top_v = (void*)drygon_slot_grow((void*)__top_v, &__top_v_cap, 2, (int)sizeof(*__top_v)); }
        __top_v[1] = drygon_pdiv((double)(__top_w[drygon_lidx(1, __top_w_n)]), (double)(__top_nn));
        if (3 > __top_v_cap) { __top_v = (void*)drygon_slot_grow((void*)__top_v, &__top_v_cap, 3, (int)sizeof(*__top_v)); }
        __top_v[2] = drygon_pdiv((double)(__top_w[drygon_lidx(2, __top_w_n)]), (double)(__top_nn));
        __top_v_n = 3;
        lam = (__top_v[drygon_lidx(0, __top_v_n)] * (((c[drygon_lidx(0, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(2, __top_v_n)])));
        ;
        ;
        (__top_v[drygon_lidx(1, __top_v_n)] * (((c[drygon_lidx(1, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(3, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(2, __top_v_n)])));
        ;
        (__top_v[drygon_lidx(2, __top_v_n)] * (((c[drygon_lidx(2, c_n)] * __top_v[drygon_lidx(0, __top_v_n)]) + (c[drygon_lidx(4, c_n)] * __top_v[drygon_lidx(1, __top_v_n)])) + (c[drygon_lidx(5, c_n)] * __top_v[drygon_lidx(2, __top_v_n)])));
    }
}
int* part_axes(double pts) {
    "One part, whole: its three spreads largest first, and the axes.\n\n    The spreads are the eigenvalues of the part's own covariance and the axes\n    are the directions they belong to. The normal is the cross of the two\n    biggest axes, so it is the direction the part is flat about -- the way a\n    washer lies.\n    ";
    _part_axes_n = (double)(pts_n);
        _part_axes_m_n = 0;
    for (_part_axes_k = 0; (_part_axes_k < 3); _part_axes_k += 1) {
                _dycp22_n = 0;
        {
            int _part_axes_p;
            int _dyi78 = 0;
            while (_dyi78 < pts_n) {
                _part_axes_p = pts[_dyi78];
                _dycp22[_dycp22_n] = _part_axes_p[_part_axes_k];
                _dycp22_n = (_dycp22_n + 1);
                _dyi78 = _dyi78 + 1;
            }
        }
        m_n = drygon_dset_ds(m_k, m_v, m_n, _part_axes_m_n, drygon_pdiv((double)(sum(_dycp22)), (double)(_part_axes_n)));
        _part_axes_m_n = (_part_axes_m_n + 1);
    }
        { int* _lcp = _cov(pts, m_k, m_v, m_n); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) _part_axes_c[_lci] = _lcp[_lci]; _part_axes_c_n = drygon_rl_n; }
        _part_axes_cols[0] = 0;
    _part_axes_cols_lx[0] = "(, , )";
    _part_axes_cols_k0[0] = _part_axes_c[drygon_lidx(0, _part_axes_c_n)];
    _part_axes_cols_k1[0] = _part_axes_c[drygon_lidx(1, _part_axes_c_n)];
    _part_axes_cols[1] = 0;
    _part_axes_cols_lx[1] = "(, , )";
    _part_axes_cols_k0[1] = _part_axes_c[drygon_lidx(1, _part_axes_c_n)];
    _part_axes_cols_k1[1] = _part_axes_c[drygon_lidx(3, _part_axes_c_n)];
    _part_axes_cols[2] = 0;
    _part_axes_cols_lx[2] = "(, , )";
    _part_axes_cols_k0[2] = _part_axes_c[drygon_lidx(2, _part_axes_c_n)];
    _part_axes_cols_k1[2] = _part_axes_c[drygon_lidx(4, _part_axes_c_n)];
    _part_axes_cols_th0_n = 3;
    _part_axes_cols_th0[0] = _part_axes_c[drygon_lidx(0, _part_axes_c_n)];
    _part_axes_cols_th0[1] = _part_axes_c[drygon_lidx(1, _part_axes_c_n)];
    _part_axes_cols_th0[2] = _part_axes_c[drygon_lidx(2, _part_axes_c_n)];
    _part_axes_cols[0] = (int)_part_axes_cols_th0;
    _part_axes_cols_th1_n = 3;
    _part_axes_cols_th1[0] = _part_axes_c[drygon_lidx(1, _part_axes_c_n)];
    _part_axes_cols_th1[1] = _part_axes_c[drygon_lidx(3, _part_axes_c_n)];
    _part_axes_cols_th1[2] = _part_axes_c[drygon_lidx(4, _part_axes_c_n)];
    _part_axes_cols[1] = (int)_part_axes_cols_th1;
    _part_axes_cols_th2_n = 3;
    _part_axes_cols_th2[0] = _part_axes_c[drygon_lidx(2, _part_axes_c_n)];
    _part_axes_cols_th2[1] = _part_axes_c[drygon_lidx(4, _part_axes_c_n)];
    _part_axes_cols_th2[2] = _part_axes_c[drygon_lidx(5, _part_axes_c_n)];
    _part_axes_cols[2] = (int)_part_axes_cols_th2;
    _part_axes_cols_n = 3;
    _part_axes_best = ((range(3) > key) ? range(3) : key);
    long long* _tup43 = (long long*)(_top__256(_part_axes_c, _part_axes_c_n, _part_axes_cols[(_part_axes_best) < 0 ? _part_axes_cols_n + (_part_axes_best) : (_part_axes_best)], 64));
    l1 = _tup43[0];
    v1 = _tup43[1];
    if ((l1 <= 1e-15)) {
        drygon_rl_n = 5;
        drygon_rlXn = 0;
        drygon_rl[0] = 0.0;
        drygon_rl[1] = 0.0;
        drygon_rl[2] = 0.0;
        drygon_rl[3] = ((int[]){0.0, 1.0, 0.0});
        drygon_rl[4] = ((int[]){0.0, 0.0, 1.0});
        return drygon_rl;
    }
    if (1 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 1, (int)sizeof(*c2)); }
    c2[0] = (_part_axes_c[drygon_lidx(0, _part_axes_c_n)] - ((l1 * v1[0]) * v1[0]));
    if (2 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 2, (int)sizeof(*c2)); }
    c2[1] = (_part_axes_c[drygon_lidx(1, _part_axes_c_n)] - ((l1 * v1[0]) * v1[1]));
    if (3 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 3, (int)sizeof(*c2)); }
    c2[2] = (_part_axes_c[drygon_lidx(2, _part_axes_c_n)] - ((l1 * v1[0]) * v1[2]));
    if (4 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 4, (int)sizeof(*c2)); }
    c2[3] = (_part_axes_c[drygon_lidx(3, _part_axes_c_n)] - ((l1 * v1[1]) * v1[1]));
    if (5 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 5, (int)sizeof(*c2)); }
    c2[4] = (_part_axes_c[drygon_lidx(4, _part_axes_c_n)] - ((l1 * v1[1]) * v1[2]));
    if (6 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 6, (int)sizeof(*c2)); }
    c2[5] = (_part_axes_c[drygon_lidx(5, _part_axes_c_n)] - ((l1 * v1[2]) * v1[2]));
    c2_n = 6;
    if (1 > start_cap) { start = (void*)drygon_slot_grow((void*)start, &start_cap, 1, (int)sizeof(*start)); }
    start[0] = 0.0;
    if (2 > start_cap) { start = (void*)drygon_slot_grow((void*)start, &start_cap, 2, (int)sizeof(*start)); }
    start[1] = 0.0;
    if (3 > start_cap) { start = (void*)drygon_slot_grow((void*)start, &start_cap, 3, (int)sizeof(*start)); }
    start[2] = 0.0;
    start_n = 3;
    _part_axes_k = ((range(3) < key) ? range(3) : key);
    start[(_part_axes_k) < 0 ? start_n + (_part_axes_k) : (_part_axes_k)] = 1.0;
    long long* _tup44 = (long long*)(_top(c2, c2_n, start, start_n, 64));
    l2 = _tup44[0];
    v2 = _tup44[1];
    l3 = ((0.0 > ((((_part_axes_c[drygon_lidx(0, _part_axes_c_n)] + _part_axes_c[drygon_lidx(3, _part_axes_c_n)]) + _part_axes_c[drygon_lidx(5, _part_axes_c_n)]) - l1) - l2)) ? 0.0 : ((((_part_axes_c[drygon_lidx(0, _part_axes_c_n)] + _part_axes_c[drygon_lidx(3, _part_axes_c_n)]) + _part_axes_c[drygon_lidx(5, _part_axes_c_n)]) - l1) - l2));
    if (1 > _part_axes_ax_cap) { _part_axes_ax = (void*)drygon_slot_grow((void*)_part_axes_ax, &_part_axes_ax_cap, 1, (int)sizeof(*_part_axes_ax)); }
    _part_axes_ax[0] = ((v1[1] * v2[2]) - (v1[2] * v2[1]));
    if (2 > _part_axes_ax_cap) { _part_axes_ax = (void*)drygon_slot_grow((void*)_part_axes_ax, &_part_axes_ax_cap, 2, (int)sizeof(*_part_axes_ax)); }
    _part_axes_ax[1] = ((v1[2] * v2[0]) - (v1[0] * v2[2]));
    if (3 > _part_axes_ax_cap) { _part_axes_ax = (void*)drygon_slot_grow((void*)_part_axes_ax, &_part_axes_ax_cap, 3, (int)sizeof(*_part_axes_ax)); }
    _part_axes_ax[2] = ((v1[0] * v2[1]) - (v1[1] * v2[0]));
    _part_axes_ax_n = 3;
    _part_axes_nn = ((drygon_m_sqrt((((_part_axes_ax[drygon_lidx(0, _part_axes_ax_n)] * _part_axes_ax[drygon_lidx(0, _part_axes_ax_n)]) + (_part_axes_ax[drygon_lidx(1, _part_axes_ax_n)] * _part_axes_ax[drygon_lidx(1, _part_axes_ax_n)])) + (_part_axes_ax[drygon_lidx(2, _part_axes_ax_n)] * _part_axes_ax[drygon_lidx(2, _part_axes_ax_n)])))) ? ((double)(drygon_m_sqrt((((_part_axes_ax[drygon_lidx(0, _part_axes_ax_n)] * _part_axes_ax[drygon_lidx(0, _part_axes_ax_n)]) + (_part_axes_ax[drygon_lidx(1, _part_axes_ax_n)] * _part_axes_ax[drygon_lidx(1, _part_axes_ax_n)])) + (_part_axes_ax[drygon_lidx(2, _part_axes_ax_n)] * _part_axes_ax[drygon_lidx(2, _part_axes_ax_n)]))))) : ((double)(1.0)));
    drygon_rl_n = 5;
    drygon_rlXn = 0;
    drygon_rl[0] = l1;
    drygon_rl[1] = l2;
    drygon_rl[2] = l3;
    drygon_rl[3] = v1;
    drygon_rl[4] = ((int[]){drygon_pdiv((double)(_part_axes_ax[drygon_lidx(0, _part_axes_ax_n)]), (double)(_part_axes_nn)), drygon_pdiv((double)(_part_axes_ax[drygon_lidx(1, _part_axes_ax_n)]), (double)(_part_axes_nn)), drygon_pdiv((double)(_part_axes_ax[drygon_lidx(2, _part_axes_ax_n)]), (double)(_part_axes_nn))});
    return drygon_rl;
}
int* widest_gap(int* vals, int vals_n) {
    "Where to cut a measure: the widest empty band in the measure's own values.\n\n    A cut has to sit somewhere, so it sits where nothing was measured. If the\n    parts really fall into two kinds, their values leave a band that no part\n    lands in, and every cut inside that band sorts them the same way -- so the\n    number is read off the parts, not picked. Returns (low edge, high edge,\n    middle), or None when there are fewer than two values to cut between.\n    ";
    _widest_gap_s_n = drygon_lslice_i(_widest_gap_s, vals, vals_n, 0, 2147483647);
    _widest_gap_s_n = drygon_sort_i(_widest_gap_s, _widest_gap_s_n);
    int _dysq4[64]; int _dysq4_n;
    _dysq4_n = drygon_lslice_i(_dysq4, vals, vals_n, 0, 2147483647);
    _dysq4_n = drygon_sort_i(_dysq4, _dysq4_n);
        if ((_widest_gap_s_n < 4)) {
        return NULL;
    }
        hi = NULL;
    lo = NULL;
    _widest_gap_best = 0.0;
    _dysq5_n = drygon_lslice_i(_dysq5, _widest_gap_s, _widest_gap_s_n, 1, 2147483647);
    {
        char* i;
                int _dyi79 = 0;
        while (_dyi79 < in_n) {
            TUPLE = 0[_dyi79];
            if (((((i + 1) < 2)) ? (((i + 1) < 2)) : ((((_widest_gap_s_n - i) - 1) < 2)))) {
                continue;
            }
            if (((b - a) > _widest_gap_best)) {
                _widest_gap_best = (b - a);
                                int _sw45 = a;
                int _sw46 = b;
lo = _sw45;
                hi = _sw46;
            }
            _dyi79 = _dyi79 + 1;
        }
    }
    if ((lo == 0)) {
        return NULL;
    }
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = lo;
    drygon_rl[1] = hi;
    drygon_rl[2] = (0.5 * (lo + hi));
    return drygon_rl;
}
double widest_gap__0(double vals) {
    "Where to cut a measure: the widest empty band in the measure's own values.\n\n    A cut has to sit somewhere, so it sits where nothing was measured. If the\n    parts really fall into two kinds, their values leave a band that no part\n    lands in, and every cut inside that band sorts them the same way -- so the\n    number is read off the parts, not picked. Returns (low edge, high edge,\n    middle), or None when there are fewer than two values to cut between.\n    ";
    _widest_gap_s[0] = _dysq4;
    if ((_widest_gap_s_n < 4)) {
        return NULL;
    }
        hi = NULL;
    lo = NULL;
    _widest_gap_best = 0.0;
    _dysq5_n = drygon_lslice_i(_dysq5, _widest_gap_s, _widest_gap_s_n, 1, 2147483647);
    {
        char* i;
                int _dyi80 = 0;
        while (_dyi80 < in_n) {
            TUPLE = 0[_dyi80];
            if (((((i + 1) < 2)) ? (((i + 1) < 2)) : ((((_widest_gap_s_n - i) - 1) < 2)))) {
                continue;
            }
            if (((b - a) > _widest_gap_best)) {
                _widest_gap_best = (b - a);
                                int _sw47 = a;
                int _sw48 = b;
lo = _sw47;
                hi = _sw48;
            }
            _dyi80 = _dyi80 + 1;
        }
    }
    if ((lo == 0)) {
        return NULL;
    }
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = lo;
    drygon_rl[1] = hi;
    drygon_rl[2] = (0.5 * (lo + hi));
    return drygon_rl;
}
int _band_note(int* vals, int vals_n, int* band, int band_n) {
    "A band, plus the range and the count on each side of it: what the cut\n    separates, so the report can show both sides instead of the number alone.";
    if ((((band == 0)) ? ((band == 0)) : ((band[drygon_lidx(0, band_n)] == 0)))) {
        return NULL;
    }
    lo = band[0];
    hi = band[1];
    cut = band[2];
        a_n = 0;
    {
        int __band_note_v;
        int _dyi81 = 0;
        while (_dyi81 < vals_n) {
            __band_note_v = vals[_dyi81];
            if ((__band_note_v <= lo)) {
                a.append(__band_note_v);
            }
            _dyi81 = _dyi81 + 1;
        }
    }
        b_n = 0;
    {
        int __band_note_v;
        int _dyi82 = 0;
        while (_dyi82 < vals_n) {
            __band_note_v = vals[_dyi82];
            if ((__band_note_v >= hi)) {
                b.append(__band_note_v);
            }
            _dyi82 = _dyi82 + 1;
        }
    }
    drygon_rdn = 6;
    drygon_rdk[0] = "cut";
    drygon_rdvd[0] = drygon_round(cut, 4);
    drygon_rdk[1] = "gap";
    drygon_rdv[1] = ((int[]){drygon_round(lo, 4), drygon_round(hi, 4)});
    drygon_rdk[2] = "low_n";
    drygon_rdv[2] = drygon_bytes_len(a);
    drygon_rdk[3] = "low";
    drygon_rdv[3] = ((a) ? (((int[]){min(a), max(a)})) : (NULL));
    drygon_rdk[4] = "high_n";
    drygon_rdv[4] = b_n;
    drygon_rdk[5] = "high";
    drygon_rdv[5] = (((b_n != 0)) ? (((int[]){min(b_k, b_v, b_n), max(b_k, b_v, b_n)})) : (NULL));
    return 0;
}
int _band_note__512(int vals, int* band, int band_n) {
    "A band, plus the range and the count on each side of it: what the cut\n    separates, so the report can show both sides instead of the number alone.";
    if ((((band == 0)) ? ((band == 0)) : ((band[drygon_lidx(0, band_n)] == 0)))) {
        return NULL;
    }
    lo = band[0];
    hi = band[1];
    cut = band[2];
        a_n = 0;
    {
        int __band_note_v;
        int _dyi83 = 0;
        while (_dyi83 < vals_n) {
            __band_note_v = vals[_dyi83];
            if ((__band_note_v <= lo)) {
                a.append(__band_note_v);
            }
            _dyi83 = _dyi83 + 1;
        }
    }
        b_n = 0;
    {
        int __band_note_v;
        int _dyi84 = 0;
        while (_dyi84 < vals_n) {
            __band_note_v = vals[_dyi84];
            if ((__band_note_v >= hi)) {
                b.append(__band_note_v);
            }
            _dyi84 = _dyi84 + 1;
        }
    }
    drygon_rdn = 6;
    drygon_rdk[0] = "cut";
    drygon_rdvd[0] = drygon_round(cut, 4);
    drygon_rdk[1] = "gap";
    drygon_rdv[1] = ((int[]){drygon_round(lo, 4), drygon_round(hi, 4)});
    drygon_rdk[2] = "low_n";
    drygon_rdv[2] = drygon_bytes_len(a);
    drygon_rdk[3] = "low";
    drygon_rdv[3] = ((a) ? (((int[]){min(a), max(a)})) : (NULL));
    drygon_rdk[4] = "high_n";
    drygon_rdv[4] = b_n;
    drygon_rdk[5] = "high";
    drygon_rdv[5] = (((b_n != 0)) ? (((int[]){min(b_k, b_v, b_n), max(b_k, b_v, b_n)})) : (NULL));
    return 0;
}
char* _shape_of(int r2, int r3, int flat, int thin) {
    "The shape of one part from its two spreads and the two cuts.";
    if ((((thin != 0)) ? ((r3 >= thin[0])) : ((thin != 0)))) {
        return "blob";
    }
    if ((((flat != 0)) ? ((r2 >= flat)) : ((flat != 0)))) {
        return "disc";
    }
    return "rod";
}
char* _type_of(char* shape, int along, int across) {
    "The joint's type from its part's shape and that part's axis against the\n    bones. A blob has no axis to compare, so it is a ball.";
    if (drygon_streq(shape, "blob")) {
        return "ball";
    }
    if ((((across != 0)) ? ((along >= across[0])) : ((across != 0)))) {
        return "pivot";
    }
    return "hinge";
}
char* _type_of__0(int shape, int along, int across) {
    "The joint's type from its part's shape and that part's axis against the\n    bones. A blob has no axis to compare, so it is a ball.";
    if ((shape == "blob")) {
        return "ball";
    }
    if ((((across != 0)) ? ((along >= across[0])) : ((across != 0)))) {
        return "pivot";
    }
    return "hinge";
}
double type_joints(int* bones, int bones_n, double joints, int* hw_pts, int hw_pts_n, double hw_owner, int* hw_part, int hw_part_n, double bone_pts) {
    "Give each joint a type from its own parts, with the cuts read off them.\n\n    A joint is made of parts, and the dump names every one (`.part.bin`), so a\n    collar or a pin keeps its own points and its own whole shape. Which part\n    belongs to which joint is nearest, with no radius: a part belongs to the\n    joint of its own bone that it sits nearest, and a joint reads the nearest of\n    the parts it owns. The earlier rule cut the parts off at 3 cm and 4 points,\n    which left 23 joints with nothing to read -- a joint was bare because of the\n    radius, not because the frame had no part there.\n\n    A joint whose bones own no hardware at all is made of the bones themselves,\n    so it reads its own bone's mesh: the nearest of the bones meeting there. The\n    report counts how many joints did that, so the two reads stay apart.\n\n    Each part, whole, is reduced to three spreads l1 >= l2 >= l3. Then:\n\n      * a part with no flat face (l3 near l1) says nothing about which way the\n        joint turns: a ball;\n      * a flat part (l3 small, l2 near l1) turns about its normal, so the\n        normal is the joint's axis: a disc;\n      * a part flat in two directions and long in one (l2 and l3 small) runs on\n        its long axis: a rod.\n\n    The joint's type then comes from that axis against its bones: along a bone is\n    a pivot (the part is a sleeve on that bone), across the bones is a hinge (the\n    part is an axle through the joint).\n\n    The three cuts (l2/l1, l3/l1, |axis . bone|) are not fixed numbers. Each is\n    the middle of the widest band that no part measured, so every cut inside\n    that band sorts the parts the same way. The report prints the band and the\n    range and count on each side.\n    ";
            _type_joints_byid_n = 0;
    {
        int _type_joints_b;
        int _dyi85 = 0;
        while (_dyi85 < bones_n) {
            _type_joints_b = bones[_dyi85];
                        _type_joints_byid_n = drygon_dset_si(_type_joints_byid_k, _type_joints_byid_v, _type_joints_byid_n, drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "id"), itoa10(_type_joints_b));
            _dyi85 = _dyi85 + 1;
        }
    }
        part_pts_n = 0;
        part_own_n = 0;
    {
        int _type_joints_p;
        int _type_joints_i;
        int _dyi86 = 0;
        while (_dyi86 < hw_pts_n) {
            _type_joints_i = _dyi86;
            _type_joints_p = hw_pts[_dyi86];
            pid = (((hw_part != 0)) ? (hw_part[(_type_joints_i) < 0 ? hw_part_n + (_type_joints_i) : (_type_joints_i)]) : (0));
            part_pts_push(pid, _type_joints_p);
            cnt = drygon_dsd_ii(part_own_k, part_own_v, &part_own_n, pid, 0);
            cnt[hw_owner[(_type_joints_i) < 0 ? hw_owner_n + (_type_joints_i) : (_type_joints_i)]] = (cnt.get(hw_owner[(_type_joints_i) < 0 ? hw_owner_n + (_type_joints_i) : (_type_joints_i)], 0) + 1);
            _dyi86 = _dyi86 + 1;
        }
    }
        part_bone_n = 0;
    {
        int pid;
        int cnt;
                int _dyi87 = 0;
        while (_dyi87 < part_own_n) {
            pid = part_own_k[_dyi87];
            cnt = part_own_v[_dyi87];
            part_bone_n = drygon_dset_ii(part_bone_k, part_bone_v, part_bone_n, pid, ((cnt.items() > key) ? cnt.items() : key)[0]);
            _dyi87 = _dyi87 + 1;
        }
    }
            _dycp24_n = 0;
    for (_type_joints_k = 0; (_type_joints_k < 3); _type_joints_k += 1) {
                _dycp23_n = 0;
        {
            int _type_joints_p;
            int _dyi88 = 0;
            while (_dyi88 < _type_joints_ps_n) {
                _type_joints_p = _type_joints_ps[_dyi88];
                _dycp23[_dycp23_n] = _type_joints_p[_type_joints_k];
                _dycp23_n = (_dycp23_n + 1);
                _dyi88 = _dyi88 + 1;
            }
        }
        _dycp24[_dycp24_n] = drygon_pdiv((double)(sum(_dycp23)), (double)(drygon_bytes_len(_type_joints_ps)));
        _dycp24_n = (_dycp24_n + 1);
    }
            centroid_n = 0;
        {
        int _si[DRYGON_SLOT_CAP]; int _sn = part_pts_n; int _i = 0;
        while (_i < _sn) { _si[_i] = _i; _i = _i + 1; }
        _i = 1; while (_i < _sn) { int _v = _si[_i]; int _j = _i - 1; int _done = 0;
        while (_done == 0) { if (_j >= 0) { if (drygon_strord(part_pts_k[_si[_j]], part_pts_k[_v]) > 0) { _si[_j + 1] = _si[_j]; _j = _j - 1; } else { _done = 1; } } else { _done = 1; } }
        _si[_j + 1] = _v; _i = _i + 1; }
        char* pid;
        int _type_joints_ps[DRYGON_SLOT_CAP]; int _type_joints_ps_n;
        _i = 0; while (_i < _sn) {
            pid = part_pts_k[_si[_i]];
            _type_joints_ps_n = part_pts_len[_si[_i]]; { int _j = 0; while (_j < _type_joints_ps_n) { _type_joints_ps[_j] = part_pts_row[_si[_i]][_j]; _j = _j + 1; } }
{
                                centroid_n = drygon_dset_is(centroid_k, centroid_v, centroid_n, pid, _dycp24);
            }
            _i = _i + 1;
        }
    }
        _type_joints_jof_n = 0;
    {
        int _type_joints_j;
        int ji;
        int _dyi90 = 0;
        while (_dyi90 < joints_n) {
            ji = _dyi90;
            _type_joints_j = joints[_dyi90];
            {
                char* _dyst91 = drygon_dgeta_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "bones");
                char* _type_joints_b;
                int _dyi91 = 0;
                while (_dyst91[_dyi91] != 0) {
                    _type_joints_b = drygon_substr(_dyst91, _dyi91, _dyi91 + 1);
                    _type_joints_jof_push(_type_joints_b, ji);
                    _dyi91 = _dyi91 + 1;
                }
            }
            _dyi90 = _dyi90 + 1;
        }
    }
            mine_n = 0;
    for (ji = 0; (ji < drygon_bytes_len(joints)); ji += 1) {
                mine_n = drygon_dset_ii(mine_k, mine_v, mine_n, ji, ((int[]){0}));
    }
    int _dsk = 0; while (_dsk < part_pts_n) { _dysq6[_dsk] = part_pts_k[_dsk]; _dsk = _dsk + 1; }
    _dysq6_n = part_pts_n;
    int _dysq6_i = 1; while (_dysq6_i < _dysq6_n) {
        char* _dskey = _dysq6[_dysq6_i];
        int _dsj = _dysq6_i - 1;
        while (_dsj >= 0 && (drygon_strcmp2(_dysq6[_dsj], _dskey) > 0)) { _dysq6[_dsj + 1] = _dysq6[_dsj]; _dsj = _dsj - 1; }
        _dysq6[_dsj + 1] = _dskey;
        _dysq6_i = _dysq6_i + 1;
    }
    _dysq6_n = part_pts_n;
    {
        char* pid;
        int _dyi92 = 0;
        while (_dyi92 < _dysq6_n) {
            pid = _dysq6[_dyi92];
            cands = (drygon_dhas_s(_type_joints_jof_k, _type_joints_jof_n, drygon_dgeta_ii(part_bone_k, part_bone_v, part_bone_n, pid)) ? drygon_dget_is(_type_joints_jof_k, _type_joints_jof_v, _type_joints_jof_n, drygon_dgeta_ii(part_bone_k, part_bone_v, part_bone_n, pid)) : ((int[]){0}));
            if ((!cands)) {
                continue;
            }
            _type_joints_c = drygon_dgeta_is(centroid_k, centroid_v, centroid_n, pid);
            ((void)0);
            _dyi92 = _dyi92 + 1;
        }
    }
        chosen_n = 0;
    from_hw = 0;
    from_bone = 0;
    {
        int _type_joints_j;
        int ji;
        int _dyi93 = 0;
        while (_dyi93 < joints_n) {
            ji = _dyi93;
            _type_joints_j = joints[_dyi93];
            _type_joints_at = drygon_dgeta_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "at");
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "parts", itoa10(drygon_bytes_len(drygon_dgeta_ii(mine_k, mine_v, mine_n, ji))));
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "type", "bare");
            if (drygon_dgeta_ii(mine_k, mine_v, mine_n, ji)) {
                pid = ((drygon_dgeta_ii(mine_k, mine_v, mine_n, ji) < key) ? drygon_dgeta_ii(mine_k, mine_v, mine_n, ji) : key);
                chosen_n = drygon_dset_ii(chosen_k, chosen_v, chosen_n, ji, ((char*[]){pid, drygon_dgeta_is(part_pts_k, part_pts_v, part_pts_n, pid), "hardware"}));
                from_hw += 1;
                continue;
            }
            _type_joints_best[0] = NULL;
            {
                char* _dyst94 = drygon_dgeta_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "bones");
                char* _type_joints_b;
                int _dyi94 = 0;
                while (_dyst94[_dyi94] != 0) {
                    _type_joints_b = drygon_substr(_dyst94, _dyi94, _dyi94 + 1);
                    _type_joints_ps[0] = ((bone_pts) ? (bone_pts) : (0)).get(_type_joints_b);
                    if ((!(_type_joints_ps_n != 0))) {
                        continue;
                    }
                                        _type_joints_c_n = 0;
                    for (_type_joints_k = 0; (_type_joints_k < 3); _type_joints_k += 1) {
                                                _dycp25_n = 0;
                        {
                            int _type_joints_p;
                            int _dyi95 = 0;
                            while (_dyi95 < _type_joints_ps_n) {
                                _type_joints_p = _type_joints_ps[_dyi95];
                                _dycp25[_dycp25_n] = _type_joints_p[_type_joints_k];
                                _dycp25_n = (_dycp25_n + 1);
                                _dyi95 = _dyi95 + 1;
                            }
                        }
                        _type_joints_c[_type_joints_c_n] = drygon_pdiv((double)(sum(_dycp25)), (double)(_type_joints_ps_n));
                        _type_joints_c_n = (_type_joints_c_n + 1);
                    }
                    _type_joints_d[0] = dist3__0(_type_joints_c, _type_joints_at);
                    if ((((_type_joints_best == 0)) ? ((_type_joints_best == 0)) : ((_type_joints_d[0] < _type_joints_best[drygon_lidx(0, _type_joints_best_n)])))) {
                        if (1 > _type_joints_best_cap) { _type_joints_best = (void*)drygon_slot_grow((void*)_type_joints_best, &_type_joints_best_cap, 1, (int)sizeof(*_type_joints_best)); }
                        _type_joints_best[0] = ftoa(drygon_dbits(_type_joints_d));
                        if (2 > _type_joints_best_cap) { _type_joints_best = (void*)drygon_slot_grow((void*)_type_joints_best, &_type_joints_best_cap, 2, (int)sizeof(*_type_joints_best)); }
                        _type_joints_best[1] = _type_joints_b;
                        if (3 > _type_joints_best_cap) { _type_joints_best = (void*)drygon_slot_grow((void*)_type_joints_best, &_type_joints_best_cap, 3, (int)sizeof(*_type_joints_best)); }
                        _type_joints_best[2] = drygon_ilrepr(_type_joints_ps, _type_joints_ps_n);
                        _type_joints_best_t[0] = 0;
                        _type_joints_best_t[1] = 1;
                        _type_joints_best_t[2] = 0;
                        _type_joints_best_n = 3;
                    }
                    _dyi94 = _dyi94 + 1;
                }
            }
            if ((_type_joints_best == 0)) {
                _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "part", itoa10(NULL));
                continue;
            }
            chosen_n = drygon_dset_ii(chosen_k, chosen_v, chosen_n, ji, ((char*[]){_type_joints_best[drygon_lidx(1, _type_joints_best_n)], _type_joints_best[drygon_lidx(2, _type_joints_best_n)], "bone"}));
            from_bone += 1;
            _dyi93 = _dyi93 + 1;
        }
    }
        shaped_n = 0;
        r2s_n = 0;
        r3s_n = 0;
    {
        char* ji;
                int _dyi96 = 0;
        while (_dyi96 < in_n) {
            TUPLE = 0[_dyi96];
            int* _tup49 = part_axes(_type_joints_ps);
            l1 = _tup49[0];
            l2 = _tup49[1];
            l3 = _tup49[2];
            long_ax = _tup49[3];
            normal = _tup49[4];
            _type_joints_r2 = (((l1 > 1e-15)) ? (drygon_pdiv((double)(l2), (double)(l1))) : (0.0));
            r3 = (((l1 > 1e-15)) ? (drygon_pdiv((double)(l3), (double)(l1))) : (0.0));
            shaped_n = drygon_dset_ii(shaped_k, shaped_v, shaped_n, ji, ((int[]){pid, _type_joints_ps, src, _type_joints_r2, r3, long_ax, normal}));
            if (r2s_n >= r2s_cap) { r2s = (void*)drygon_slot_grow((void*)r2s, &r2s_cap, r2s_n + 1, (int)sizeof(*r2s)); }
            r2s[r2s_n] = _type_joints_r2;
            r2s_n = r2s_n + 1;
            if (r3s_n >= r3s_cap) { r3s = (void*)drygon_slot_grow((void*)r3s, &r3s_cap, r3s_n + 1, (int)sizeof(*r3s)); }
            r3s[r3s_n] = r3;
            r3s_n = r3s_n + 1;
            _dyi96 = _dyi96 + 1;
        }
    }
        { int* _lcp = widest_gap(r2s, r2s_n); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) _type_joints_flat[_lci] = _lcp[_lci]; _type_joints_flat_n = drygon_rl_n; }
        { int* _lcp = widest_gap(r3s, r3s_n); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) thin[_lci] = _lcp[_lci]; thin_n = drygon_rl_n; }
        axis_of_n = 0;
        along_of_n = 0;
    {
        char* ji;
                int _dyi97 = 0;
        while (_dyi97 < in_n) {
            TUPLE = 0[_dyi97];
            shape = _shape_of(_type_joints_r2, r3, (((_type_joints_flat_n != 0)) ? (_type_joints_flat[drygon_lidx(2, _type_joints_flat_n)]) : (NULL)), (((thin_n != 0)) ? (thin[drygon_lidx(2, thin_n)]) : (NULL)));
            axis_of_n = drygon_dset_ii(axis_of_k, axis_of_v, axis_of_n, ji, ((drygon_streq(shape, "disc")) ? (normal) : (long_ax)));
            along = 0.0;
            {
                int _type_joints_bid;
                int _dyi98 = 0;
                while (_dyi98 < 0) {
                    _type_joints_bid = joints[ji]["bones"][_dyi98];
                    _type_joints_b = drygon_dgeta_si(_type_joints_byid_k, _type_joints_byid_v, _type_joints_byid_n, _type_joints_bid);
                    if (1 > _type_joints_d_cap) { _type_joints_d = (void*)drygon_slot_grow((void*)_type_joints_d, &_type_joints_d_cap, 1, (int)sizeof(*_type_joints_d)); }
                    _type_joints_d[0] = (((char*)(drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "tail")))[0] - ((char*)(drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "head")))[0]);
                    if (2 > _type_joints_d_cap) { _type_joints_d = (void*)drygon_slot_grow((void*)_type_joints_d, &_type_joints_d_cap, 2, (int)sizeof(*_type_joints_d)); }
                    _type_joints_d[1] = (((char*)(drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "tail")))[1] - ((char*)(drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "head")))[1]);
                    if (3 > _type_joints_d_cap) { _type_joints_d = (void*)drygon_slot_grow((void*)_type_joints_d, &_type_joints_d_cap, 3, (int)sizeof(*_type_joints_d)); }
                    _type_joints_d[2] = (((char*)(drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "tail")))[2] - ((char*)(drygon_dgeta_is(_type_joints_b_k, _type_joints_b_v, _type_joints_b_n, "head")))[2]);
                    _type_joints_d_n = 3;
                    _type_joints_nn = ((drygon_m_sqrt((((_type_joints_d[drygon_lidx(0, _type_joints_d_n)] * _type_joints_d[drygon_lidx(0, _type_joints_d_n)]) + (_type_joints_d[drygon_lidx(1, _type_joints_d_n)] * _type_joints_d[drygon_lidx(1, _type_joints_d_n)])) + (_type_joints_d[drygon_lidx(2, _type_joints_d_n)] * _type_joints_d[drygon_lidx(2, _type_joints_d_n)])))) ? ((double)(drygon_m_sqrt((((_type_joints_d[drygon_lidx(0, _type_joints_d_n)] * _type_joints_d[drygon_lidx(0, _type_joints_d_n)]) + (_type_joints_d[drygon_lidx(1, _type_joints_d_n)] * _type_joints_d[drygon_lidx(1, _type_joints_d_n)])) + (_type_joints_d[drygon_lidx(2, _type_joints_d_n)] * _type_joints_d[drygon_lidx(2, _type_joints_d_n)]))))) : ((double)(1.0)));
                                                            _dycp26_n = 0;
                    for (_type_joints_k = 0; (_type_joints_k < 3); _type_joints_k += 1) {
                        _dycp26[_dycp26_n] = (drygon_dgeta_ii(axis_of_k, axis_of_v, axis_of_n, ji)[_type_joints_k] * _type_joints_d[(_type_joints_k) < 0 ? _type_joints_d_n + (_type_joints_k) : (_type_joints_k)]);
                        _dycp26_n = (_dycp26_n + 1);
                    }
                    along = ((along > drygon_pdiv((double)(drygon_abs(sum(_dycp26))), (double)(_type_joints_nn))) ? along : drygon_pdiv((double)(drygon_abs(sum(_dycp26))), (double)(_type_joints_nn)));
                    _dyi98 = _dyi98 + 1;
                }
            }
            along_of_n = drygon_dset_di(along_of_k, along_of_v, along_of_n, ji, along);
            _dyi97 = _dyi97 + 1;
        }
    }
        { int _dqi; for (_dqi = 0; _dqi < along_of_n && _dqi < 512; _dqi++) _ex4[_dqi] = along_of_k[_dqi]; _ex4_n = along_of_n; }
        non_blob_n = 0;
    {
        int ji;
        int _dyi99 = 0;
        while (_dyi99 < _ex4_n) {
            ji = _ex4[_dyi99];
            if ((!drygon_streq(_shape_of(drygon_dgeta_ii(shaped_k, shaped_v, shaped_n, ji)[3], drygon_dgeta_ii(shaped_k, shaped_v, shaped_n, ji)[4], (((_type_joints_flat_n != 0)) ? (_type_joints_flat[drygon_lidx(2, _type_joints_flat_n)]) : (NULL)), (((thin_n != 0)) ? (thin[drygon_lidx(2, thin_n)]) : (NULL))), "blob"))) {
                non_blob[non_blob_n] = drygon_dgeta_ii(along_of_k, along_of_v, along_of_n, ji);
                non_blob_n = (non_blob_n + 1);
            }
            _dyi99 = _dyi99 + 1;
        }
    }
        { int* _lcp = widest_gap__0(non_blob); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) across[_lci] = _lcp[_lci]; across_n = drygon_rl_n; }
    {
        char* ji;
                int _dyi100 = 0;
        while (_dyi100 < in_n) {
            TUPLE = 0[_dyi100];
            _type_joints_j = joints[ji];
            shape = _shape_of(_type_joints_r2, r3, (((_type_joints_flat_n != 0)) ? (_type_joints_flat[drygon_lidx(2, _type_joints_flat_n)]) : (NULL)), (((thin_n != 0)) ? (thin[drygon_lidx(2, thin_n)]) : (NULL)));
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "part", itoa10(0));
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "part_shape", shape);
                                    _dycp27_n = 0;
            {
                int _type_joints_v;
                int _dyi101 = 0;
                while (_dyi101 < 0) {
                    _type_joints_v = drygon_dgeta_ii(axis_of_k, axis_of_v, axis_of_n, ji)[_dyi101];
                    _dycp27[_dycp27_n] = drygon_round(_type_joints_v, 4);
                    _dycp27_n = (_dycp27_n + 1);
                    _dyi101 = _dyi101 + 1;
                }
            }
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "axis", itoa10(_dycp27));
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "along", itoa10((((!drygon_streq(shape, "blob"))) ? (drygon_round(drygon_dgeta_ii(along_of_k, along_of_v, along_of_n, ji), 4)) : (NULL))));
            _type_joints_j_n = drygon_dset_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "type", _type_of(shape, drygon_dgeta_ii(along_of_k, along_of_v, along_of_n, ji), (((across_n != 0)) ? (across[drygon_lidx(2, across_n)]) : (NULL))));
            _dyi100 = _dyi100 + 1;
        }
    }
    _type_joints_counts_k[0] = "hinge";
    _type_joints_counts_v[0] = 0;
    _type_joints_counts_kk[0] = 0;
    _type_joints_counts_k[1] = "pivot";
    _type_joints_counts_v[1] = 0;
    _type_joints_counts_kk[1] = 0;
    _type_joints_counts_k[2] = "ball";
    _type_joints_counts_v[2] = 0;
    _type_joints_counts_kk[2] = 0;
    _type_joints_counts_k[3] = "bare";
    _type_joints_counts_v[3] = 0;
    _type_joints_counts_kk[3] = 0;
    _type_joints_counts_n = 4;
    {
        int _type_joints_j;
        int _dyi102 = 0;
        while (_dyi102 < joints_n) {
            _type_joints_j = joints[_dyi102];
            _type_joints_counts_n = drygon_dset_is(_type_joints_counts_k, _type_joints_counts_v, _type_joints_counts_n, (drygon_dhas_s(_type_joints_j_k, _type_joints_j_n, "type") ? drygon_dget_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "type") : "bare"), drygon_dget_is(_type_joints_counts_k, _type_joints_counts_v, _type_joints_counts_n, (drygon_dhas_s(_type_joints_j_k, _type_joints_j_n, "type") ? drygon_dget_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "type") : "bare"), 0) + 1);
            _dyi102 = _dyi102 + 1;
        }
    }
    same = NULL;
    if (((((_type_joints_flat) ? (thin) : (_type_joints_flat))) ? (across) : (((_type_joints_flat) ? (thin) : (_type_joints_flat))))) {
        same = 1;
        {
            double _dyl103[2];
            _dyl103[0] = 0.02;
            _dyl103[1] = 0.98;
            double _type_joints_i;
            int _dyi103 = 0;
            while (_dyi103 < 2) {
                _type_joints_i = _dyl103[_dyi103];
                fc = (_type_joints_flat[drygon_lidx(0, _type_joints_flat_n)] + ((_type_joints_flat[drygon_lidx(1, _type_joints_flat_n)] - _type_joints_flat[drygon_lidx(0, _type_joints_flat_n)]) * _type_joints_i));
                _type_joints_tc = (thin[drygon_lidx(0, thin_n)] + ((thin[drygon_lidx(1, thin_n)] - thin[drygon_lidx(0, thin_n)]) * _type_joints_i));
                ac = (across[drygon_lidx(0, across_n)] + ((across[drygon_lidx(1, across_n)] - across[drygon_lidx(0, across_n)]) * _type_joints_i));
                again_k[0] = "hinge";
                again_v[0] = 0;
                again_kk[0] = 0;
                again_k[1] = "pivot";
                again_v[1] = 0;
                again_kk[1] = 0;
                again_k[2] = "ball";
                again_v[2] = 0;
                again_kk[2] = 0;
                again_k[3] = "bare";
                again_v[3] = 0;
                again_kk[3] = 0;
                again_n = 4;
                {
                    char* ji;
                                        int _dyi104 = 0;
                    while (_dyi104 < in_n) {
                        TUPLE = 0[_dyi104];
                        _type_joints_s = _shape_of(_type_joints_r2, r3, fc, _type_joints_tc);
                        again_n = drygon_dset_is(again_k, again_v, again_n, _type_of(_type_joints_s, drygon_dgeta_ii(along_of_k, along_of_v, along_of_n, ji), ac), drygon_dget_is(again_k, again_v, again_n, _type_of(_type_joints_s, drygon_dgeta_ii(along_of_k, along_of_v, along_of_n, ji), ac), 0) + 1);
                        _dyi104 = _dyi104 + 1;
                    }
                }
                {
                    int _type_joints_j;
                    int _dyi105 = 0;
                    while (_dyi105 < joints_n) {
                        _type_joints_j = joints[_dyi105];
                        if ((drygon_dget_ss(_type_joints_j_k, _type_joints_j_v, _type_joints_j_n, "type") == "bare")) {
                            again_n = drygon_dset_is(again_k, again_v, again_n, "bare", drygon_dget_is(again_k, again_v, again_n, "bare", 0) + 1);
                        }
                        _dyi105 = _dyi105 + 1;
                    }
                }
                if ((!drygon_deq_si(again_k, again_v, again_n, _type_joints_counts_k, _type_joints_counts_v, _type_joints_counts_n))) {
                    same = 0;
                }
                _dyi103 = _dyi103 + 1;
            }
        }
    }
    drygon_rdn = 7;
    drygon_rdk[0] = "counts";
    drygon_rdv[0] = _type_joints_counts;
    drygon_rdk[1] = "from_hardware";
    drygon_rdv[1] = from_hw;
    drygon_rdk[2] = "from_bone";
    drygon_rdv[2] = from_bone;
    drygon_rdk[3] = "flat";
    drygon_rdv[3] = _band_note(r2s, r2s_n, _type_joints_flat, _type_joints_flat_n);
    drygon_rdk[4] = "thin";
    drygon_rdv[4] = _band_note(r3s, r3s_n, thin, thin_n);
    drygon_rdk[5] = "along";
    drygon_rdv[5] = _band_note__512(non_blob, across, across_n);
    drygon_rdk[6] = "same_types";
    drygon_rdv[6] = same;
    return 0;
}
double build_hierarchy(int* bones, int bones_n, double joints, double end_tol) {
    "Give every bone a parent, from the joint clusters and the group names.\n\n    The root is the torso bone nearest the pelvis group's centre -- the base of\n    the spine. Groups are taken in chain order, so a parent is always assigned\n    before its children. A bone takes the nearest bone it shares a joint with\n    when there is one (that is a real contact, and it may be in its own group),\n    and otherwise the nearest bone of its parent group.\n    ";
            _build_hierarchy_byid_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi106 = 0;
        while (_dyi106 < bones_n) {
            _build_hierarchy_b = bones[_dyi106];
                        _build_hierarchy_byid_n = drygon_dset_si(_build_hierarchy_byid_k, _build_hierarchy_byid_v, _build_hierarchy_byid_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"), itoa10(_build_hierarchy_b));
            _dyi106 = _dyi106 + 1;
        }
    }
        jlink_n = 0;
        jkind_n = 0;
    {
        int _build_hierarchy_j;
        int _dyi107 = 0;
        while (_dyi107 < joints_n) {
            _build_hierarchy_j = joints[_dyi107];
            _build_hierarchy_ids = drygon_dgeta_is(_build_hierarchy_j_k, _build_hierarchy_j_v, _build_hierarchy_j_n, "bones");
            kind = (drygon_dhas_s(_build_hierarchy_j_k, _build_hierarchy_j_n, "kind") ? drygon_dget_is(_build_hierarchy_j_k, _build_hierarchy_j_v, _build_hierarchy_j_n, "kind") : "contact");
            {
                int _build_hierarchy_i;
                int _dyi108 = 0;
                while (_dyi108 < _build_hierarchy_ids_n) {
                    _build_hierarchy_i = _build_hierarchy_ids[_dyi108];
                    {
                        int _build_hierarchy_k;
                        int _dyi109 = 0;
                        while (_dyi109 < _build_hierarchy_ids_n) {
                            _build_hierarchy_k = _build_hierarchy_ids[_dyi109];
                            if ((_build_hierarchy_i != _build_hierarchy_k)) {
                                drygon_dsd_ii(jlink_k, jlink_v, &jlink_n, _build_hierarchy_i, ((int[]){0})).add(_build_hierarchy_k);
                                if ((drygon_dget_ii(jkind_k, jkind_v, jkind_n, itoa10((long)((_build_hierarchy_i * 1000003 + _build_hierarchy_k)))) != "contact")) {
                                    jkind_n = drygon_dset_ii(jkind_k, jkind_v, jkind_n, itoa10((long)((_build_hierarchy_i * 1000003 + _build_hierarchy_k))), kind);
                                }
                            }
                            _dyi109 = _dyi109 + 1;
                        }
                    }
                    _dyi108 = _dyi108 + 1;
                }
            }
            _dyi107 = _dyi107 + 1;
        }
    }
    drygon_rl_n = drygon_rl_n;
            _dycp28_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi110 = 0;
        while (_dyi110 < bones_n) {
            _build_hierarchy_b = bones[_dyi110];
            if ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "group") == "torso")) {
                _dycp28[_dycp28_n] = _build_hierarchy_b;
                _dycp28_n = (_dycp28_n + 1);
            }
            _dyi110 = _dyi110 + 1;
        }
    }
    torso = ((_dycp28) ? (_dycp28) : (bones));
        pelvis_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi111 = 0;
        while (_dyi111 < bones_n) {
            _build_hierarchy_b = bones[_dyi111];
            if ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "group") == "pelvis")) {
                pelvis[pelvis_n] = _build_hierarchy_b;
                pelvis_n = (pelvis_n + 1);
            }
            _dyi111 = _dyi111 + 1;
        }
    }
    ref = ((pelvis) ? (pelvis) : (bones));
        _build_hierarchy_c_n = 0;
    for (_build_hierarchy_k = 0; (_build_hierarchy_k < 3); _build_hierarchy_k += 1) {
                _dycp29_n = 0;
        {
            int _build_hierarchy_b;
            int _dyi112 = 0;
            while (_dyi112 < ref_n) {
                _build_hierarchy_b = ref[_dyi112];
                _dycp29[_dycp29_n] = drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "centroid")[_build_hierarchy_k];
                _dycp29_n = (_dycp29_n + 1);
                _dyi112 = _dyi112 + 1;
            }
        }
        c[_build_hierarchy_c_n] = drygon_pdiv((double)(sum(_dycp29)), (double)(drygon_bytes_len(ref)));
        _build_hierarchy_c_n = (_build_hierarchy_c_n + 1);
    }
    root = ((torso < key) ? torso : key);
    parent_k[0] = drygon_dgeta_is(root_k, root_v, root_n, "id");
    parent_v[0] = NULL;
    parent_kk[0] = 0;
    parent_n = 1;
    how_k[0] = drygon_dgeta_is(root_k, root_v, root_n, "id");
    how_v[0] = "root";
    how_kk[0] = 2;
    how_n = 1;
    attach_k[0] = drygon_dgeta_is(root_k, root_v, root_n, "id");
    attach_v[0] = NULL;
    attach_kk[0] = 0;
    attach_n = 1;
        _build_hierarchy_groups_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi113 = 0;
        while (_dyi113 < bones_n) {
            _build_hierarchy_b = bones[_dyi113];
            _build_hierarchy_groups_push(drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "group"), _build_hierarchy_b);
            _dyi113 = _dyi113 + 1;
        }
    }
    {
        int _build_hierarchy_g;
        int _dyi114 = 0;
        while (_dyi114 < 0) {
            _build_hierarchy_members = drygon_dgeta_is(_build_hierarchy_groups_k, _build_hierarchy_groups_v, _build_hierarchy_groups_n, _build_hierarchy_g);
            if ((_build_hierarchy_g == drygon_dgeta_is(root_k, root_v, root_n, "group"))) {
                if (1 > anchor_cap) { anchor = (void*)drygon_slot_grow((void*)anchor, &anchor_cap, 1, (int)sizeof(*anchor)); }
                anchor[0] = root;
                anchor_n = 1;
            }
            else {
                pg = ((drygon_dget_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, _build_hierarchy_g)) ? (drygon_dget_ss(GROUP_PARENT_k, GROUP_PARENT_v, GROUP_PARENT_n, _build_hierarchy_g)) : ("torso"));
                                anchor_n = 0;
                {
                    int _build_hierarchy_b;
                    int _dyi115 = 0;
                    while (_dyi115 < bones_n) {
                        _build_hierarchy_b = bones[_dyi115];
                        if ((((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "group") == pg)) ? (drygon_dhas_i(parent_k, parent_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"))) : ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "group") == pg)))) {
                            anchor[(anchor_n) < 0 ? anchor_n + (anchor_n) : (anchor_n)] = _build_hierarchy_b;
                            anchor_n = (anchor_n + 1);
                        }
                        _dyi115 = _dyi115 + 1;
                    }
                }
                if ((!(anchor_n != 0))) {
                                        anchor_n = 0;
                    {
                        int _build_hierarchy_b;
                        int _dyi116 = 0;
                        while (_dyi116 < bones_n) {
                            _build_hierarchy_b = bones[_dyi116];
                            if (drygon_dhas_i(parent_k, parent_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"))) {
                                anchor[(anchor_n) < 0 ? anchor_n + (anchor_n) : (anchor_n)] = _build_hierarchy_b;
                                anchor_n = (anchor_n + 1);
                            }
                            _dyi116 = _dyi116 + 1;
                        }
                    }
                }
            }
                                    _dycp30_n = 0;
            {
                int _build_hierarchy_a;
                int _dyi117 = 0;
                while (_dyi117 < anchor_n) {
                    _build_hierarchy_a = anchor[_dyi117];
                    _dycp30[_dycp30_n] = end_dist(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, _build_hierarchy_a)[0];
                    _dycp30_n = (_dycp30_n + 1);
                    _dyi117 = _dyi117 + 1;
                }
            }
            _build_hierarchy_members = sorted(_build_hierarchy_members);
            {
                int _build_hierarchy_b;
                int _dyi118 = 0;
                while (_dyi118 < _build_hierarchy_members_n) {
                    _build_hierarchy_b = _build_hierarchy_members[_dyi118];
                    if (drygon_dhas_i(parent_k, parent_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"))) {
                        continue;
                    }
                                        same_n = 0;
                    {
                        int _build_hierarchy_o;
                        int _dyi119 = 0;
                        while (_dyi119 < _build_hierarchy_members_n) {
                            _build_hierarchy_o = _build_hierarchy_members[_dyi119];
                            if (((drygon_dhas_i(parent_k, parent_n, drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id"))) ? ((drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id") != drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"))) : (drygon_dhas_i(parent_k, parent_n, drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id"))))) {
                                same[same_n] = _build_hierarchy_o;
                                same_n = (same_n + 1);
                            }
                            _dyi119 = _dyi119 + 1;
                        }
                    }
                    _build_hierarchy_links = (drygon_dhas_i(jlink_k, jlink_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")) ? drygon_dget_ii(jlink_k, jlink_v, jlink_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")) : ((int[]){0}));
                                        to_parent_n = 0;
                    {
                        int _build_hierarchy_o;
                        int _dyi120 = 0;
                        while (_dyi120 < anchor_n) {
                            _build_hierarchy_o = anchor[_dyi120];
                            if (0) {
                                to_parent[to_parent_n] = _build_hierarchy_o;
                                to_parent_n = (to_parent_n + 1);
                            }
                            _dyi120 = _dyi120 + 1;
                        }
                    }
                                        to_same_n = 0;
                    {
                        int _build_hierarchy_o;
                        int _dyi121 = 0;
                        while (_dyi121 < same_n) {
                            _build_hierarchy_o = same[_dyi121];
                            if (0) {
                                to_same[to_same_n] = _build_hierarchy_o;
                                to_same_n = (to_same_n + 1);
                            }
                            _dyi121 = _dyi121 + 1;
                        }
                    }
                    if (to_parent) {
                                                int _sw50 = to_parent;
                        char* _sw51 = "joint";
pool = _sw50;
                        kind = _sw51;
                    }
                    else {
                        if (to_same) {
                                                        int _sw52 = to_same;
                            char* _sw53 = "joint";
pool = _sw52;
                            kind = _sw53;
                        }
                        else {
                                                        int _sw54 = anchor[0];
                            char* _sw55 = "group";
pool = _sw54;
                            kind = _sw55;
                        }
                    }
                    _build_hierarchy_best[0] = NULL;
                    {
                        int _build_hierarchy_o;
                        int _dyi122 = 0;
                        while (_dyi122 < pool_n) {
                            _build_hierarchy_o = pool[_dyi122];
                            int* _tup56 = end_dist(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, _build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n);
                            _build_hierarchy_d = _tup56[0];
                            _build_hierarchy_e = _tup56[1];
                            if ((((_build_hierarchy_best == 0)) ? ((_build_hierarchy_best == 0)) : ((_build_hierarchy_d < _build_hierarchy_best[drygon_lidx(0, _build_hierarchy_best_n)])))) {
                                if (1 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 1, (int)sizeof(*_build_hierarchy_best)); }
                                _build_hierarchy_best[0] = _build_hierarchy_d;
                                if (2 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 2, (int)sizeof(*_build_hierarchy_best)); }
                                _build_hierarchy_best[1] = _build_hierarchy_e;
                                if (3 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 3, (int)sizeof(*_build_hierarchy_best)); }
                                _build_hierarchy_best[2] = _build_hierarchy_o;
                                _build_hierarchy_best_n = 3;
                            }
                            _dyi122 = _dyi122 + 1;
                        }
                    }
                    _build_hierarchy_d = _build_hierarchy_best[0];
                    _build_hierarchy_e = _build_hierarchy_best[1];
                    _build_hierarchy_o = _build_hierarchy_best[2];
                    _build_hierarchy_e = ((drygon_slen(attach_end(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, joints, _build_hierarchy_byid_k, _build_hierarchy_byid_v, _build_hierarchy_byid_n, end_tol)) != 0) ? (attach_end(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, joints, _build_hierarchy_byid_k, _build_hierarchy_byid_v, _build_hierarchy_byid_n, end_tol)) : (_build_hierarchy_e));
                    parent_n = drygon_dset_ii(parent_k, parent_v, parent_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"), drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id"));
                    _dylit32[0] = drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id");
                    _dylit32[1] = drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id");
                    how_n = drygon_dset_si(how_k, how_v, how_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"), itoa10(((drygon_streq(kind, "joint")) ? ((drygon_dhas_i(jkind_k, jkind_n, itoa10((long)((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id") * 1000003 + drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id"))))) ? drygon_dget_ii(jkind_k, jkind_v, jkind_n, itoa10((long)((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id") * 1000003 + drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "id"))))) : "contact")) : ("group"))));
                    attach_n = drygon_dset_ii(attach_k, attach_v, attach_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"), _build_hierarchy_e);
                    _dyi118 = _dyi118 + 1;
                }
            }
            _dyi114 = _dyi114 + 1;
        }
    }
    depth_k[0] = drygon_dgeta_is(root_k, root_v, root_n, "id");
    depth_v[0] = 0;
    depth_kk[0] = 0;
    depth_n = 1;
    connected = 0;
    _dysq7_n = drygon_lslice_i(_dysq7, chain, chain_n, 0, 2147483647);
    drygon_lrev_int(_dysq7, _dysq7_n);
    {
        int _build_hierarchy_b;
        int _dyi123 = 0;
        while (_dyi123 < bones_n) {
            _build_hierarchy_b = bones[_dyi123];
                        chain_n = 0;
            cur = drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id");
                        _build_hierarchy_seen_n = 0;
            while ((((((cur != 0)) ? ((!drygon_dhas_i(depth_k, depth_n, cur))) : ((cur != 0)))) ? ((!drygon_inlist_i(_build_hierarchy_seen, _build_hierarchy_seen_n, cur))) : ((((cur != 0)) ? ((!drygon_dhas_i(depth_k, depth_n, cur))) : ((cur != 0)))))) {
                if (drygon_lindex_int(_build_hierarchy_seen, _build_hierarchy_seen_n, cur) < 0) { _build_hierarchy_seen[_build_hierarchy_seen_n] = cur; _build_hierarchy_seen_n = _build_hierarchy_seen_n + 1; };
                if (chain_n >= chain_cap) { chain = (void*)drygon_slot_grow((void*)chain, &chain_cap, chain_n + 1, (int)sizeof(*chain)); }
                chain[chain_n] = cur;
                chain_n = chain_n + 1;
                cur = drygon_dget_ii(parent_k, parent_v, parent_n, cur);
            }
            base = (((cur != 0)) ? ((drygon_dhas_i(depth_k, depth_n, cur) ? drygon_dget_ii(depth_k, depth_v, depth_n, cur) : (- 1))) : ((- 1)));
            {
                int cid;
                int _build_hierarchy_i;
                int _dyi124 = 0;
                while (_dyi124 < _dysq7_n) {
                    _build_hierarchy_i = _dyi124;
                    cid = _dysq7[_dyi124];
                    depth_n = drygon_dset_ii(depth_k, depth_v, depth_n, cid, ((base + 1) + _build_hierarchy_i));
                    _dyi124 = _dyi124 + 1;
                }
            }
            if (((drygon_dhas_i(depth_k, depth_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"))) ? ((drygon_dgeta_ii(depth_k, depth_v, depth_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")) >= 0)) : (drygon_dhas_i(depth_k, depth_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id"))))) {
                connected += 1;
            }
            _dyi123 = _dyi123 + 1;
        }
    }
    {
        int _build_hierarchy_b;
        int _dyi125 = 0;
        while (_dyi125 < bones_n) {
            _build_hierarchy_b = bones[_dyi125];
            _build_hierarchy_b_n = drygon_dset_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "parent", drygon_dget_ii(parent_k, parent_v, parent_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")));
            _build_hierarchy_b_n = drygon_dset_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "parent_group", ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "parent")) ? (((char*)(drygon_dgeta_si(_build_hierarchy_byid_k, _build_hierarchy_byid_v, _build_hierarchy_byid_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "parent"))))["group"]) : (NULL)));
            _build_hierarchy_b_n = drygon_dset_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "link", drygon_dget_si(how_k, how_v, how_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")));
            _build_hierarchy_b_n = drygon_dset_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "attach", drygon_dget_ii(attach_k, attach_v, attach_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")));
            _build_hierarchy_b_n = drygon_dset_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "depth", (drygon_dhas_i(depth_k, depth_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")) ? drygon_dget_ii(depth_k, depth_v, depth_n, drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id")) : (- 1)));
            _dyi125 = _dyi125 + 1;
        }
    }
    bridge_path = 0;
    {
        int _build_hierarchy_b;
        int _dyi126 = 0;
        while (_dyi126 < bones_n) {
            _build_hierarchy_b = bones[_dyi126];
            cur = drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "id");
                        _build_hierarchy_seen_n = 0;
            while ((((cur != 0)) ? ((!drygon_inlist_i(_build_hierarchy_seen, _build_hierarchy_seen_n, cur))) : ((cur != 0)))) {
                if (drygon_lindex_int(_build_hierarchy_seen, _build_hierarchy_seen_n, cur) < 0) { _build_hierarchy_seen[_build_hierarchy_seen_n] = cur; _build_hierarchy_seen_n = _build_hierarchy_seen_n + 1; };
                if ((drygon_dget_si(how_k, how_v, how_n, cur) == "bridge")) {
                    bridge_path += 1;
                    break;
                }
                cur = drygon_dget_ii(parent_k, parent_v, parent_n, cur);
            }
            _dyi126 = _dyi126 + 1;
        }
    }
        { int _dqi; for (_dqi = 0; _dqi < depth_n && _dqi < 512; _dqi++) _ex5[_dqi] = depth_v[_dqi]; _ex5_n = depth_n; }
            _dycp31_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi127 = 0;
        while (_dyi127 < bones_n) {
            _build_hierarchy_b = bones[_dyi127];
            if ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "link") == "contact")) {
                _dycp31[_dycp31_n] = _build_hierarchy_b;
                _dycp31_n = (_dycp31_n + 1);
            }
            _dyi127 = _dyi127 + 1;
        }
    }
        _dycp32_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi128 = 0;
        while (_dyi128 < bones_n) {
            _build_hierarchy_b = bones[_dyi128];
            if ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "link") == "bridge")) {
                _dycp32[_dycp32_n] = _build_hierarchy_b;
                _dycp32_n = (_dycp32_n + 1);
            }
            _dyi128 = _dyi128 + 1;
        }
    }
        _dycp33_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi129 = 0;
        while (_dyi129 < bones_n) {
            _build_hierarchy_b = bones[_dyi129];
            if (((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "link") == "contact") || (drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "link") == "bridge"))) {
                _dycp33[_dycp33_n] = _build_hierarchy_b;
                _dycp33_n = (_dycp33_n + 1);
            }
            _dyi129 = _dyi129 + 1;
        }
    }
        _dycp34_n = 0;
    {
        int _build_hierarchy_b;
        int _dyi130 = 0;
        while (_dyi130 < bones_n) {
            _build_hierarchy_b = bones[_dyi130];
            if ((drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, "link") == "group")) {
                _dycp34[_dycp34_n] = _build_hierarchy_b;
                _dycp34_n = (_dycp34_n + 1);
            }
            _dyi130 = _dyi130 + 1;
        }
    }
            _dycp36_n = 0;
    {
        int _build_hierarchy_d;
        int _dyi131 = 0;
        while (_dyi131 < 0) {
                        _dycp36_n = drygon_dset_ii(_dycp36_k, _dycp36_v, _dycp36_n, _build_hierarchy_d, drygon_bytes_len(_dycp35));
            _dyi131 = _dyi131 + 1;
        }
    }
    drygon_rdn = 11;
    drygon_rdk[0] = "root";
    drygon_rdv[0] = drygon_dgeta_is(root_k, root_v, root_n, "id");
    drygon_rdk[1] = "root_group";
    drygon_rdv[1] = drygon_dgeta_is(root_k, root_v, root_n, "group");
    drygon_rdk[2] = "bones";
    drygon_rdv[2] = bones_n;
    drygon_rdk[3] = "connected";
    drygon_rdv[3] = connected;
    drygon_rdk[4] = "from_contact";
    drygon_rdv[4] = drygon_bytes_len(_dycp31);
    drygon_rdk[5] = "from_bridge";
    drygon_rdv[5] = drygon_bytes_len(_dycp32);
    drygon_rdk[6] = "from_joint";
    drygon_rdv[6] = drygon_bytes_len(_dycp33);
    drygon_rdk[7] = "from_group";
    drygon_rdv[7] = drygon_bytes_len(_dycp34);
    drygon_rdk[8] = "bridge_path";
    drygon_rdv[8] = bridge_path;
    drygon_rdk[9] = "max_depth";
    drygon_rdv[9] = (((depth_n != 0)) ? (drygon_lmax_int(_ex5, _ex5_n)) : (0));
    drygon_rdk[10] = "depth_hist";
    drygon_rdv[10] = _dycp36;
    return 0;
}
int* find_joints(int* bones, int bones_n, double tol) {
    "Cluster every bone end; a joint is a cluster where 2 or more bones meet.";
        _find_joints_ends_n = 0;
    {
        int _find_joints_b;
        int _dyi132 = 0;
        while (_dyi132 < bones_n) {
            _find_joints_b = bones[_dyi132];
            _dylit33[0] = itoa10(drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "head"));
            _dylit33_t[0] = 0;
            _dylit33[1] = itoa10(drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "id"));
            _dylit33_t[1] = 0;
            _dylit33[2] = "head";
            _dylit33_t[2] = 1;
            _find_joints_ends_k0[_find_joints_ends_n] = drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "head");
            _find_joints_ends_k1[_find_joints_ends_n] = drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "id");
            _find_joints_ends[_find_joints_ends_n] = 0;
            _find_joints_ends_n = _find_joints_ends_n + 1;
            _dylit34[0] = itoa10(drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "tail"));
            _dylit34_t[0] = 0;
            _dylit34[1] = itoa10(drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "id"));
            _dylit34_t[1] = 0;
            _dylit34[2] = "tail";
            _dylit34_t[2] = 1;
            _find_joints_ends_k0[_find_joints_ends_n] = drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "tail");
            _find_joints_ends_k1[_find_joints_ends_n] = drygon_dgeta_is(_find_joints_b_k, _find_joints_b_v, _find_joints_b_n, "id");
            _find_joints_ends[_find_joints_ends_n] = 0;
            _find_joints_ends_n = _find_joints_ends_n + 1;
            _dyi132 = _dyi132 + 1;
        }
    }
    used = ((int)drygon_alloc(256));
        _find_joints_out_n = 0;
            _dycp37_n = 0;
    {
        int gi;
        int _dyi133 = 0;
        while (_dyi133 < group_n) {
            gi = group[_dyi133];
                        _dycp37_n = drygon_dset_ii(_dycp37_k, _dycp37_v, _dycp37_n, _find_joints_ends_k1[gi], 1);
            _dyi133 = _dyi133 + 1;
        }
    }
    int _dsk = 0; while (_dsk < _dycp37_n) { _dysq8[_dsk] = _dycp37_k[_dsk]; _dsk = _dsk + 1; }
    _dysq8_n = _dycp37_n;
    int _dysq8_i = 1; while (_dysq8_i < _dysq8_n) {
        int _dskey = _dysq8[_dysq8_i];
        int _dsj = _dysq8_i - 1;
        while (_dsj >= 0 && (_dysq8[_dsj] > _dskey)) { _dysq8[_dsj + 1] = _dysq8[_dsj]; _dsj = _dsj - 1; }
        _dysq8[_dsj + 1] = _dskey;
        _dysq8_i = _dysq8_i + 1;
    }
    _dysq8_n = _dycp37_n;
    _find_joints_members_n = 0;
    int _dsi = 0; while (_dsi < _dysq8_n) { _find_joints_members[_dsi] = _dysq8[_dsi]; _dsi = _dsi + 1; }
    _find_joints_members_n = _dysq8_n;
    for (_find_joints_i = (0 - 1); ((_find_joints_i + 1) < _find_joints_ends_n); _find_joints_i = _find_joints_i) {
        _find_joints_i = _find_joints_i + 1;
        if (used[_find_joints_i]) {
            continue;
        }
        if (1 > group_cap) { group = (void*)drygon_slot_grow((void*)group, &group_cap, 1, (int)sizeof(*group)); }
        group[0] = _find_joints_i;
        group_n = 1;
        used[_find_joints_i] = 1;
        changed = 1;
        while (changed) {
            changed = 0;
            for (_find_joints_j = (0 - 1); ((_find_joints_j + 1) < _find_joints_ends_n); _find_joints_j = _find_joints_j) {
                _find_joints_j = _find_joints_j + 1;
                if (used[_find_joints_j]) {
                    continue;
                }
                {
                    int gi;
                    int _dyi134 = 0;
                    while (_dyi134 < group_n) {
                        gi = group[_dyi134];
                                                int _sw57 = _find_joints_ends_k0[gi];
                        int _sw58 = _find_joints_ends_k0[_find_joints_j];
p = _sw57;
                        q = _sw58;
                        if ((((drygon_pow((p[0] - q[0]), 2) + drygon_pow((p[1] - q[1]), 2)) + drygon_pow((p[2] - q[2]), 2)) <= (tol * tol))) {
                            if (group_n >= group_cap) { group = (void*)drygon_slot_grow((void*)group, &group_cap, group_n + 1, (int)sizeof(*group)); }
                            group[group_n] = _find_joints_j;
                            group_n = group_n + 1;
                            used[_find_joints_j] = 1;
                            changed = 1;
                            break;
                        }
                        _dyi134 = _dyi134 + 1;
                    }
                }
            }
        }
        _find_joints_members_n = 0;
        int _dsi = 0; while (_dsi < _dysq8_n) { _find_joints_members[_dsi] = _dysq8[_dsi]; _dsi = _dsi + 1; }
        _find_joints_members_n = _dysq8_n;
        _find_joints_members_n = 0;
        int _dsi = 0; while (_dsi < _dysq8_n) { _find_joints_members[_dsi] = _dysq8[_dsi]; _dsi = _dsi + 1; }
        _find_joints_members_n = _dysq8_n;
        _find_joints_members_n = 0;
        int _dsi = 0; while (_dsi < _dysq8_n) { _find_joints_members[_dsi] = _dysq8[_dsi]; _dsi = _dsi + 1; }
        _find_joints_members_n = _dysq8_n;
                                _dycp37_n = 0;
        {
            int gi;
            int _dyi135 = 0;
            while (_dyi135 < group_n) {
                gi = group[_dyi135];
                                _dycp37_n = drygon_dset_ii(_dycp37_k, _dycp37_v, _dycp37_n, _find_joints_ends_k1[gi], 1);
                _dyi135 = _dyi135 + 1;
            }
        }
        _find_joints_members_n = 0;
        int _dsi = 0; while (_dsi < _dysq8_n) { _find_joints_members[_dsi] = _dysq8[_dsi]; _dsi = _dsi + 1; }
        _find_joints_members_n = _dysq8_n;
        _find_joints_members_n = 0;
        int _dsi = 0; while (_dsi < _dysq8_n) { _find_joints_members[_dsi] = _dysq8[_dsi]; _dsi = _dsi + 1; }
        _find_joints_members_n = _dysq8_n;
                if ((_find_joints_members_n < 2)) {
            continue;
        }
        _find_joints_k = (double)(group_n);
                _find_joints_c_n = 0;
        for (_find_joints_d = 0; (_find_joints_d < 3); _find_joints_d += 1) {
                        _dycp38_n = 0;
            {
                int gi;
                int _dyi136 = 0;
                while (_dyi136 < group_n) {
                    gi = group[_dyi136];
                    _dycp38[_dycp38_n] = _find_joints_ends_k0[gi][_find_joints_d];
                    _dycp38_n = (_dycp38_n + 1);
                    _dyi136 = _dyi136 + 1;
                }
            }
            c[_find_joints_c_n] = drygon_pdiv((double)(sum(_dycp38)), (double)(_find_joints_k));
            _find_joints_c_n = (_find_joints_c_n + 1);
        }
                        _dycp39_n = 0;
        {
            int _find_joints_v;
            int _dyi137 = 0;
            while (_dyi137 < c_n) {
                _find_joints_v = c[_dyi137];
                _dycp39[_dycp39_n] = drygon_round(_find_joints_v, 6);
                _dycp39_n = (_dycp39_n + 1);
                _dyi137 = _dyi137 + 1;
            }
        }
        if (_find_joints_out_n >= _find_joints_out_cap) { _find_joints_out = (void*)drygon_slot_grow((void*)_find_joints_out, &_find_joints_out_cap, _find_joints_out_n + 1, (int)sizeof(*_find_joints_out)); }
        _find_joints_out[_find_joints_out_n] = drygon_dd_make(3);
        drygon_dd_setk((char*)_find_joints_out[_find_joints_out_n], 0, "at");
        drygon_dd_setv((char*)_find_joints_out[_find_joints_out_n], 0, itoa10((long)(_dycp39)));
        drygon_dd_setk((char*)_find_joints_out[_find_joints_out_n], 1, "bones");
        drygon_dd_setv((char*)_find_joints_out[_find_joints_out_n], 1, itoa10((long)(_find_joints_members)));
        drygon_dd_setk((char*)_find_joints_out[_find_joints_out_n], 2, "bones_meeting");
        drygon_dd_setv((char*)_find_joints_out[_find_joints_out_n], 2, itoa10((long)(_find_joints_members_n)));
        _find_joints_out_n = _find_joints_out_n + 1;
    }
    drygon_lsort_int(_find_joints_out, _find_joints_out_n);
    drygon_rl_n = _find_joints_out_n;
    int _drlc = 0;
    while (_drlc < _find_joints_out_n) { drygon_rl[_drlc] = _find_joints_out[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
double report(char** res_k, int* res_v, int res_n, double cover_limit) {
    printf("%s\n", drygon_pfmt("cloud %s  %d points  %d bone points  %d bones", 0, drygon_dgeta_is(res_k, res_v, res_n, "cloud"), drygon_dgeta_is(res_k, res_v, res_n, "points"), drygon_dgeta_is(res_k, res_v, res_n, "bone_points"), drygon_dgeta_is(res_k, res_v, res_n, "bones"), 0, 0));
        lens_n = 0;
    {
        int _report_b;
        int _dyi138 = 0;
        while (_dyi138 < 0) {
            _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi138];
            lens[lens_n] = drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "length");
            lens_n = (lens_n + 1);
            _dyi138 = _dyi138 + 1;
        }
    }
        thick_n = 0;
    {
        int _report_b;
        int _dyi139 = 0;
        while (_dyi139 < 0) {
            _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi139];
            thick[thick_n] = drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "thickness");
            thick_n = (thick_n + 1);
            _dyi139 = _dyi139 + 1;
        }
    }
    total = sum(lens);
    longest = ((drygon_dgeta_is(res_k, res_v, res_n, "members") > key) ? drygon_dgeta_is(res_k, res_v, res_n, "members") : key);
    shortest = ((drygon_dgeta_is(res_k, res_v, res_n, "members") < key) ? drygon_dgeta_is(res_k, res_v, res_n, "members") : key);
    printf("%s\n", drygon_pfmt("total bone length %.3f world units, mean %.4f, longest %.4f (bone %d, %s), shortest %.4f (bone %d, %s)", 4, total, drygon_dbits(drygon_pdiv((double)(total), (double)(drygon_bytes_len(lens)))), drygon_dgeta_is(longest_k, longest_v, longest_n, "length"), drygon_dgeta_is(longest_k, longest_v, longest_n, "id"), drygon_dgeta_is(longest_k, longest_v, longest_n, "group"), drygon_dgeta_is(shortest_k, shortest_v, shortest_n, "length")));
    printf("%s\n", drygon_pfmt("mean thickness %.4f, thickest %.4f (bone %d)", 1, drygon_dbits(drygon_pdiv((double)(sum(thick)), (double)(drygon_bytes_len(thick)))), max(thick), ((drygon_dgeta_is(res_k, res_v, res_n, "members") > key) ? drygon_dgeta_is(res_k, res_v, res_n, "members") : key)["id"], 0, 0, 0));
            _dycp40_n = 0;
    {
        int _report_b;
        int _dyi140 = 0;
        while (_dyi140 < 0) {
            _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi140];
            _dycp40[_dycp40_n] = drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "stray_ratio");
            _dycp40_n = (_dycp40_n + 1);
            _dyi140 = _dyi140 + 1;
        }
    }
    ratios = sorted(_dycp40);
        over_n = 0;
    {
        int _report_b;
        int _dyi141 = 0;
        while (_dyi141 < 0) {
            _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi141];
            if ((drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "stray_ratio") > cover_limit)) {
                over[over_n] = _report_b;
                over_n = (over_n + 1);
            }
            _dyi141 = _dyi141 + 1;
        }
    }
    _report_k = drygon_bytes_len(ratios);
    printf("%s\n", drygon_pfmt("stray ratio (worst point / thickness): p50 %.2f  p90 %.2f  max %.2f (bone %d)", 0, ratios[drygon_floordiv(_report_k, 2)], ratios[(((_report_k - 1) < (int)((_report_k * 0.9))) ? (_report_k - 1) : (int)((_report_k * 0.9)))], ratios[(- 1)], ((drygon_dgeta_is(res_k, res_v, res_n, "members") > key) ? drygon_dgeta_is(res_k, res_v, res_n, "members") : key)["id"], 0, 0));
    printf("%s\n", drygon_pfmt("how many members stay within %.1fx: %d of %d;  the rest are plates or bent pieces, not tubes", 0, cover_limit, (drygon_bytes_len(drygon_dgeta_is(res_k, res_v, res_n, "members")) - drygon_bytes_len(over)), drygon_bytes_len(drygon_dgeta_is(res_k, res_v, res_n, "members")), 0, 0, 0));
    if (over) {
        _report_worst = drygon_substr(sorted_r(over), 0, 5);
                        _dycp41_n = 0;
        {
            char* _report_b;
            int _dyi142 = 0;
            while (_report_worst[_dyi142] != 0) {
                _report_b = drygon_substr(_report_worst, _dyi142, _dyi142 + 1);
                _dycp41[_dycp41_n] = drygon_pfmt("%d(%s) %.1fx", 0, drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "id"), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "group"), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "stray_ratio"), 0, 0, 0);
                _dycp41_n = (_dycp41_n + 1);
                _dyi142 = _dyi142 + 1;
            }
        }
        printf("%s\n", str_concat("  worst: ", drygon_join(", ", (char**)0, 0)));
    }
    js = drygon_dgeta_is(res_k, res_v, res_n, "joints_summary");
    printf("%s\n", drygon_pfmt("joints: %d -- %d where two ends meet within %.3f units, plus %d bridged", 0, drygon_dgeta_is(js_k, js_v, js_n, "total"), drygon_dgeta_is(js_k, js_v, js_n, "contacts"), drygon_dgeta_is(res_k, res_v, res_n, "joint_tolerance"), drygon_dgeta_is(js_k, js_v, js_n, "bridges"), 0, 0));
    printf("%s\n", drygon_pfmt("  loose rule: %d bridges -- two ends within %.3f with a part within %.3f of the middle that one of them owns", 20, drygon_dgeta_is(js_k, js_v, js_n, "loose_bridges"), drygon_dbits(drygon_pdiv((double)(drygon_dgeta_is(js_k, js_v, js_n, "bridge_cm")), (double)(100.0))), drygon_dbits(drygon_pdiv((double)(drygon_dgeta_is(js_k, js_v, js_n, "bridge_near_cm")), (double)(100.0))), 0, 0, 0));
    printf("%s\n", drygon_pfmt("  sharp rule: %d bridges -- a part that touches both bones (%s), or two ends within %.3f facing each other within %.0f deg", 80, drygon_dgeta_is(js_k, js_v, js_n, "sharp_bridges"), drygon_dgeta_is(js_k, js_v, js_n, "sharp_touch"), drygon_dbits(drygon_pdiv((double)(drygon_dgeta_is(js_k, js_v, js_n, "bridge_cm")), (double)(100.0))), drygon_dbits(drygon_m_degrees(drygon_m_acos((((- 1.0) > ((1.0 < drygon_dgeta_is(js_k, js_v, js_n, "sharp_cos")) ? 1.0 : drygon_dgeta_is(js_k, js_v, js_n, "sharp_cos"))) ? (- 1.0) : ((1.0 < drygon_dgeta_is(js_k, js_v, js_n, "sharp_cos")) ? 1.0 : drygon_dgeta_is(js_k, js_v, js_n, "sharp_cos")))))), 0, 0));
        _report_why_n = 0;
    {
        int _report_j;
        int _dyi143 = 0;
        while (_dyi143 < 0) {
            _report_j = drygon_dgeta_is(res_k, res_v, res_n, "joints")[_dyi143];
            if (drygon_dget_is(_report_j_k, _report_j_v, _report_j_n, "why")) {
                _report_why_n = drygon_dset_ii(_report_why_k, _report_why_v, _report_why_n, drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "why"), ((drygon_dhas_i(_report_why_k, _report_why_n, drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "why")) ? drygon_dget_ii(_report_why_k, _report_why_v, _report_why_n, drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "why")) : 0) + 1));
            }
            _dyi143 = _dyi143 + 1;
        }
    }
    int _dsk = 0; while (_dsk < _report_why_n) { _dysq9[_dsk] = _report_why_k[_dsk]; _dsk = _dsk + 1; }
    _dysq9_n = _report_why_n;
    int _dysq9_i = 1; while (_dysq9_i < _dysq9_n) {
        int _dskey = _dysq9[_dysq9_i];
        int _dsj = _dysq9_i - 1;
        while (_dsj >= 0 && (_dysq9[_dsj] > _dskey)) { _dysq9[_dsj + 1] = _dysq9[_dsj]; _dsj = _dsj - 1; }
        _dysq9[_dsj + 1] = _dskey;
        _dysq9_i = _dysq9_i + 1;
    }
    _dysq9_n = _report_why_n;
    if ((_report_why_n != 0)) {
                        _dycp42_n = 0;
        {
            int _report_k;
            int _dyi144 = 0;
            while (_dyi144 < _dysq9_n) {
                _report_k = _dysq9[_dyi144];
                _dycp42[_dycp42_n] = drygon_pfmt("%s %d", 0, _report_k, drygon_dgeta_ii(_report_why_k, _report_why_v, _report_why_n, _report_k), 0, 0, 0, 0);
                _dycp42_n = (_dycp42_n + 1);
                _dyi144 = _dyi144 + 1;
            }
        }
        printf("%s\n", str_concat("  sharp bridges by why: ", drygon_join("  ", (char**)0, 0)));
    }
    _report_t = drygon_dgeta_is(js_k, js_v, js_n, "types");
    _report_c = drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "counts");
    printf("%s\n", drygon_pfmt("  joint type from its own parts: pivot %d  hinge %d  ball %d  bare %d;  %d joints read a hardware part, %d read a bone's own mesh", 0, drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "pivot"), drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "hinge"), drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "ball"), drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "bare"), drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "from_hardware"), drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "from_bone")));
    {
        char* _dyt145_0[3];
        int _dyt145_1[3];
        char* _dyt145_2[3];
        char* _dyt145_3[3];
        _dyt145_0[0] = "l2/l1";
        _dyt145_1[0] = drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "flat");
        _dyt145_2[0] = "rod";
        _dyt145_3[0] = "disc";
        _dyt145_0[1] = "l3/l1";
        _dyt145_1[1] = drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "thin");
        _dyt145_2[1] = "a flat part";
        _dyt145_3[1] = "no flat face, so a ball";
        _dyt145_0[2] = "|axis . bone|";
        _dyt145_1[2] = drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "along");
        _dyt145_2[2] = "hinge";
        _dyt145_3[2] = "pivot";
        char* label = 0;
        int _report_b = 0;
        char* low_txt = 0;
        char* high_txt = 0;
        char* label;
        int _report_b;
        char* low_txt;
        char* high_txt;
                int _dyi145 = 0;
        while (_dyi145 < 3) {
            TUPLE = _dyt145_0[_dyi145];
            label = _dyt145_0[_dyi145];
            _report_b = _dyt145_1[_dyi145];
            low_txt = _dyt145_2[_dyi145];
            high_txt = _dyt145_3[_dyi145];
            if ((!(_report_b_n != 0))) {
                printf("%s\n", drygon_pfmt("  %s cut: no band to cut", 2, (long)(label), 0, 0, 0, 0, 0));
                continue;
            }
            printf("%s\n", drygon_pfmt("  %s cut %.3f: %s below, %s above -- %d measure %.3f..%.3f, %d measure %.3f..%.3f, none in between", 162, (long)(label), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "cut"), (long)(low_txt), (long)(high_txt), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "low_n"), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "low")[0]));
            _dyi145 = _dyi145 + 1;
        }
    }
    if (drygon_dgeta_is(_report_t_k, _report_t_v, _report_t_n, "same_types")) {
        printf("%s\n", drygon_pfmt("  a cut anywhere inside those bands keeps every type: pivot %d  hinge %d  ball %d", 0, drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "pivot"), drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "hinge"), drygon_dgeta_is(_report_c_k, _report_c_v, _report_c_n, "ball"), 0, 0, 0));
    }
    _report_joints = drygon_dgeta_is(res_k, res_v, res_n, "joints");
            _dycp43_n = 0;
    {
        int _report_j;
        int _dyi146 = 0;
        while (_dyi146 < _report_joints_n) {
            _report_j = _report_joints[_dyi146];
            if ((((drygon_dget_is(_report_j_k, _report_j_v, _report_j_n, "kind") == "bridge")) ? (drygon_dhas_s(_report_j_k, _report_j_n, "gap")) : ((drygon_dget_is(_report_j_k, _report_j_v, _report_j_n, "kind") == "bridge")))) {
                _dycp43[_dycp43_n] = drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "gap");
                _dycp43_n = (_dycp43_n + 1);
            }
            _dyi146 = _dyi146 + 1;
        }
    }
    gaps = sorted(_dycp43);
    if (gaps) {
        _report_k = drygon_bytes_len(gaps);
        printf("%s\n", drygon_pfmt("  bridge gap: p50 %.3f  p90 %.3f  max %.3f", 0, gaps[drygon_floordiv(_report_k, 2)], gaps[(((_report_k - 1) < (int)((_report_k * 0.9))) ? (_report_k - 1) : (int)((_report_k * 0.9)))], gaps[(- 1)], 0, 0, 0));
    }
            _dycp44_n = 0;
    {
        int _report_j;
        int _dyi147 = 0;
        while (_dyi147 < _report_joints_n) {
            _report_j = _report_joints[_dyi147];
            if ((drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "bones_meeting") >= 3)) {
                _dycp44[_dycp44_n] = _report_j;
                _dycp44_n = (_dycp44_n + 1);
            }
            _dyi147 = _dyi147 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("  of which %d have 3 or more bones", 0, drygon_bytes_len(_dycp44), 0, 0, 0, 0, 0));
    {
        char* _dyst148 = drygon_substr(sorted_r(_report_joints), 0, 8);
        char* _report_j;
        int _dyi148 = 0;
        while (_dyst148[_dyi148] != 0) {
            _report_j = drygon_substr(_dyst148, _dyi148, _dyi148 + 1);
                                    _dycp45_n = 0;
            {
                char* _dyst149 = drygon_substr(drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "bones"), 0, 12);
                char* _report_b;
                int _dyi149 = 0;
                while (_dyst149[_dyi149] != 0) {
                    _report_b = drygon_substr(_dyst149, _dyi149, _dyi149 + 1);
                    _dycp45[_dycp45_n] = _report_b;
                    _dycp45_n = (_dycp45_n + 1);
                    _dyi149 = _dyi149 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("  %2d bones meet at [%.3f %.3f %.3f]  ids %s", 512, drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "bones_meeting"), ((char*)(drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "at")))[0], ((char*)(drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "at")))[1], ((char*)(drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "at")))[2], (long)(str_concat(drygon_join(" ", (char**)0, 0), (((drygon_bytes_len(drygon_dgeta_is(_report_j_k, _report_j_v, _report_j_n, "bones")) > 12)) ? (" ...") : ("")))), 0));
            _dyi148 = _dyi148 + 1;
        }
    }
            _dycp46_n = 0;
    {
        int _report_b;
        int _dyi150 = 0;
        while (_dyi150 < 0) {
            _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi150];
            if ((((drygon_dget_is(_report_b_k, _report_b_v, _report_b_n, "socket_gap") != 0)) ? ((drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "socket_gap") > 1e-9)) : ((drygon_dget_is(_report_b_k, _report_b_v, _report_b_n, "socket_gap") != 0)))) {
                _dycp46[_dycp46_n] = ((char*[]){drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "socket_gap"), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "id"), itoa10(drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "group"))});
                _dycp46_n = (_dycp46_n + 1);
            }
            _dyi150 = _dyi150 + 1;
        }
    }
    sock = sorted(_dycp46);
    if (sock) {
        _report_k = drygon_bytes_len(sock);
        printf("%s\n", drygon_pfmt("sockets: %d bones hang by a parent the frame gives no joint for;  gap to the parent's surface p50 %.3f  p90 %.3f  max %.3f (bone %d, %s)", 0, _report_k, sock[drygon_floordiv(_report_k, 2)][0], sock[(((_report_k - 1) < (int)((_report_k * 0.9))) ? (_report_k - 1) : (int)((_report_k * 0.9)))][0], sock[(- 1)][0], sock[(- 1)][1], sock[(- 1)][2]));
    }
        _report_groups_n = 0;
    {
        int _report_b;
        int _dyi151 = 0;
        while (_dyi151 < 0) {
            _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi151];
            _dylit35[0] = 0;
            _dylit35[1] = 0.0;
            _report_g = drygon_dsd_ii(_report_groups_k, _report_groups_v, &_report_groups_n, drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "group"), ((int[]){0, 0.0}));
            _report_g[0] += 1;
            _report_g[1] += drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "length");
            _dyi151 = _dyi151 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("%-8s %6s %12s %10s", 170, (long)("group"), (long)("bones"), (long)("total len"), (long)("mean len"), 0, 0));
    int _dsk = 0; while (_dsk < _report_groups_n) { _dysq10[_dsk] = _report_groups_k[_dsk]; _dsk = _dsk + 1; }
    _dysq10_n = _report_groups_n;
    int _dysq10_i = 1; while (_dysq10_i < _dysq10_n) {
        int _dskey = _dysq10[_dysq10_i];
        int _dsj = _dysq10_i - 1;
        while (_dsj >= 0 && (_dysq10[_dsj] > _dskey)) { _dysq10[_dsj + 1] = _dysq10[_dsj]; _dsj = _dsj - 1; }
        _dysq10[_dsj + 1] = _dskey;
        _dysq10_i = _dysq10_i + 1;
    }
    _dysq10_n = _report_groups_n;
    {
        int name;
        int _dyi152 = 0;
        while (_dyi152 < _dysq10_n) {
            name = _dysq10[_dyi152];
            long long* _tup59 = (long long*)(drygon_dgeta_ii(_report_groups_k, _report_groups_v, _report_groups_n, name));
            cnt = _tup59[0];
            tot = _tup59[1];
            printf("%s\n", drygon_pfmt("%-8s %6d %12.3f %10.4f", 66, name, cnt, tot, drygon_dbits(drygon_pdiv((double)(tot), (double)(cnt))), 0, 0));
            _dyi152 = _dyi152 + 1;
        }
    }
    hw = drygon_dgeta_is(res_k, res_v, res_n, "hardware");
    printf("%s\n", drygon_pfmt("hardware: %d points with no bone id, given to %d bones;  nearest-bone distance p50 %.3f, p90 %.3f, max %.3f", 0, drygon_dgeta_is(hw_k, hw_v, hw_n, "points"), drygon_dgeta_is(hw_k, hw_v, hw_n, "bones"), drygon_dgeta_is(hw_k, hw_v, hw_n, "p50"), drygon_dgeta_is(hw_k, hw_v, hw_n, "p90"), drygon_dgeta_is(hw_k, hw_v, hw_n, "max"), 0));
    printf("%s\n", drygon_pfmt("  within 1 cm: %d (%.1f%%);  2 cm: %d (%.1f%%);  5 cm: %d (%.1f%%)", 1092, drygon_dgeta_is(hw_k, hw_v, hw_n, "within_1cm"), drygon_dbits(drygon_pdiv((double)((100.0 * drygon_dgeta_is(hw_k, hw_v, hw_n, "within_1cm"))), (double)(drygon_dgeta_is(hw_k, hw_v, hw_n, "points")))), drygon_dgeta_is(hw_k, hw_v, hw_n, "within_2cm"), drygon_dbits(drygon_pdiv((double)((100.0 * drygon_dgeta_is(hw_k, hw_v, hw_n, "within_2cm"))), (double)(drygon_dgeta_is(hw_k, hw_v, hw_n, "points")))), drygon_dgeta_is(hw_k, hw_v, hw_n, "within_5cm"), drygon_dbits(drygon_pdiv((double)((100.0 * drygon_dgeta_is(hw_k, hw_v, hw_n, "within_5cm"))), (double)(drygon_dgeta_is(hw_k, hw_v, hw_n, "points"))))));
            _dycp47_n = 0;
    {
        int _report_b;
        int _dyi153 = 0;
        while (_dyi153 < 0) {
            _report_b = drygon_dgeta_is(hw_k, hw_v, hw_n, "empty_bones")[_dyi153];
            _dycp47[_dycp47_n] = _report_b;
            _dycp47_n = (_dycp47_n + 1);
            _dyi153 = _dyi153 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("  busiest bone %d (%s) with %d points;  bones with none: %s", 128, drygon_dgeta_is(hw_k, hw_v, hw_n, "busiest")["bone"], drygon_dgeta_is(hw_k, hw_v, hw_n, "busiest")["group"], drygon_dgeta_is(hw_k, hw_v, hw_n, "busiest")["points"], (long)((((!drygon_dgeta_is(hw_k, hw_v, hw_n, "empty_bones"))) ? ("none") : (drygon_join(" ", (char**)0, 0)))), 0, 0));
    {
        char* _dyt154_0[2];
        int _dyt154_1[2];
        _dyt154_0[0] = "sharp";
        _dyt154_1[0] = drygon_dgeta_is(res_k, res_v, res_n, "hierarchy");
        _dyt154_0[1] = "loose";
        _dyt154_1[1] = drygon_dgeta_is(res_k, res_v, res_n, "hierarchy_loose");
        char* tag = 0;
        int hh = 0;
        char* tag;
        int hh;
                int _dyi154 = 0;
        while (_dyi154 < 2) {
            TUPLE = _dyt154_0[_dyi154];
            tag = _dyt154_0[_dyi154];
            hh = _dyt154_1[_dyi154];
            printf("%s\n", drygon_pfmt("hierarchy (%s): root bone %d (%s), %d of %d bones connected to the root, max depth %d", 2, (long)(tag), drygon_dgeta_is(hh_k, hh_v, hh_n, "root"), drygon_dgeta_is(hh_k, hh_v, hh_n, "root_group"), drygon_dgeta_is(hh_k, hh_v, hh_n, "connected"), drygon_dgeta_is(hh_k, hh_v, hh_n, "bones"), drygon_dgeta_is(hh_k, hh_v, hh_n, "max_depth")));
            printf("%s\n", drygon_pfmt("  links from a tight contact: %d;  from a bridged joint: %d;  from the parent group: %d, of %d", 0, drygon_dgeta_is(hh_k, hh_v, hh_n, "from_contact"), drygon_dgeta_is(hh_k, hh_v, hh_n, "from_bridge"), drygon_dgeta_is(hh_k, hh_v, hh_n, "from_group"), (drygon_dgeta_is(hh_k, hh_v, hh_n, "bones") - 1), 0, 0));
            printf("%s\n", drygon_pfmt("  bones with a bridge on their path to the root: %d of %d", 0, drygon_dgeta_is(hh_k, hh_v, hh_n, "bridge_path"), drygon_dgeta_is(hh_k, hh_v, hh_n, "bones"), 0, 0, 0, 0));
            _dyi154 = _dyi154 + 1;
        }
    }
    _report_h = drygon_dgeta_is(res_k, res_v, res_n, "hierarchy");
            _dycp48_n = 0;
    {
        int d;
        int n;
                int _dyi155 = 0;
        while (_dyi155 < 0) {
            _dycp48[_dycp48_n] = drygon_pfmt("%d:%d", 2, (long)drygon_ilrepr(d, d_n), n, 0, 0, 0, 0);
            _dycp48_n = (_dycp48_n + 1);
            _dyi155 = _dyi155 + 1;
        }
    }
    printf("%s\n", str_concat("  depth: ", drygon_join("  ", (char**)0, 0)));
            _dycp49_n = 0;
    {
        int _report_i;
        int _dyi156 = 0;
        while (_dyi156 < ids_n) {
            _report_i = ids[_dyi156];
                        _dycp49_n = drygon_dset_ii(_dycp49_k, _dycp49_v, _dycp49_n, drygon_dgeta_ii(_report_par_k, _report_par_v, _report_par_n, _report_i), 1);
            _dyi156 = _dyi156 + 1;
        }
    }
    int _dsk = 0; while (_dsk < _dycp49_n) { _dysq11[_dsk] = _dycp49_k[_dsk]; _dsk = _dsk + 1; }
    _dysq11_n = _dycp49_n;
    int _dysq11_i = 1; while (_dysq11_i < _dysq11_n) {
        int _dskey = _dysq11[_dysq11_i];
        int _dsj = _dysq11_i - 1;
        while (_dsj >= 0 && (_dysq11[_dsj] > _dskey)) { _dysq11[_dsj + 1] = _dysq11[_dsj]; _dsj = _dsj - 1; }
        _dysq11[_dsj + 1] = _dskey;
        _dysq11_i = _dysq11_i + 1;
    }
    _dysq11_n = _dycp49_n;
    tops_n = 0;
    int _dsi = 0; while (_dsi < _dysq11_n) { tops[_dsi] = _dysq11[_dsi]; _dsi = _dsi + 1; }
    tops_n = _dysq11_n;
    _dysq12_n = drygon_lslice_i(_dysq12, tops, tops_n, 0, 8);
    {
        char* _dyl157[10];
        _dyl157[0] = "upper";
        _dyl157[1] = "fore";
        _dyl157[2] = "hand";
        _dyl157[3] = "pelvis";
        _dyl157[4] = "thigh";
        _dyl157[5] = "knee";
        _dyl157[6] = "shin";
        _dyl157[7] = "foot";
        _dyl157[8] = "neck";
        _dyl157[9] = "head";
        char* _report_g;
        int _dyi157 = 0;
        while (_dyi157 < 10) {
            _report_g = _dyl157[_dyi157];
                        ids_n = 0;
            {
                int _report_b;
                int _dyi158 = 0;
                while (_dyi158 < 0) {
                    _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi158];
                    if (drygon_chreq(drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "group"), _report_g)) {
                        ids[ids_n] = drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "id");
                        ids_n = (ids_n + 1);
                    }
                    _dyi158 = _dyi158 + 1;
                }
            }
            if ((!ids)) {
                continue;
            }
                                    _report_par_n = 0;
            {
                int _report_b;
                int _dyi159 = 0;
                while (_dyi159 < 0) {
                    _report_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi159];
                                        _report_par_n = drygon_dset_ii(_report_par_k, _report_par_v, _report_par_n, drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "id"), drygon_dgeta_is(_report_b_k, _report_b_v, _report_b_n, "parent"));
                    _dyi159 = _dyi159 + 1;
                }
            }
            tops_n = 0;
            int _dsi = 0; while (_dsi < _dysq11_n) { tops[_dsi] = _dysq11[_dsi]; _dsi = _dsi + 1; }
            tops_n = _dysq11_n;
            tops_n = 0;
            int _dsi = 0; while (_dsi < _dysq11_n) { tops[_dsi] = _dysq11[_dsi]; _dsi = _dsi + 1; }
            tops_n = _dysq11_n;
            tops_n = 0;
            int _dsi = 0; while (_dsi < _dysq11_n) { tops[_dsi] = _dysq11[_dsi]; _dsi = _dsi + 1; }
            tops_n = _dysq11_n;
                                                _dycp49_n = 0;
            {
                int _report_i;
                int _dyi160 = 0;
                while (_dyi160 < ids_n) {
                    _report_i = ids[_dyi160];
                                        _dycp49_n = drygon_dset_ii(_dycp49_k, _dycp49_v, _dycp49_n, drygon_dgeta_ii(_report_par_k, _report_par_v, _report_par_n, _report_i), 1);
                    _dyi160 = _dyi160 + 1;
                }
            }
            tops_n = 0;
            int _dsi = 0; while (_dsi < _dysq11_n) { tops[_dsi] = _dysq11[_dsi]; _dsi = _dsi + 1; }
            tops_n = _dysq11_n;
            tops_n = 0;
            int _dsi = 0; while (_dsi < _dysq11_n) { tops[_dsi] = _dysq11[_dsi]; _dsi = _dsi + 1; }
            tops_n = _dysq11_n;
                                                _dycp50_n = 0;
            {
                int _report_p;
                int _dyi161 = 0;
                while (_dyi161 < _dysq12_n) {
                    _report_p = _dysq12[_dyi161];
                    _dycp50[_dycp50_n] = itoa10(_report_p);
                    _dycp50_n = (_dycp50_n + 1);
                    _dyi161 = _dyi161 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("  %-6s %3d bones, parents %s", 34, (long)(_report_g), drygon_bytes_len(ids), (long)(str_concat(drygon_join(" ", (char**)0, 0), (((tops_n > 8)) ? (" ...") : ("")))), 0, 0, 0));
            _dyi157 = _dyi157 + 1;
        }
    }
    return 1;
}
int* hex_rgb(char* s) {
    "'#39424d' -> (0.224, 0.259, 0.302) in the cloud's 0..1 space.";
    if ((((!(drygon_slen(s) != 0))) ? ((!(drygon_slen(s) != 0))) : ((drygon_bytes_len(s) != 7)))) {
        drygon_rl_n = 3;
        drygon_rlXn = 0;
        drygon_rl[0] = 0.8;
        drygon_rl[1] = 0.8;
        drygon_rl[2] = 0.85;
        return drygon_rl;
    }
            _dycp51_n = 0;
    for (_hex_rgb_i = 0; (_hex_rgb_i < 3); _hex_rgb_i += 1) {
        _dycp51[_dycp51_n] = drygon_pdiv((double)(drygon_atoi_base(drygon_substr(s, (1 + ((long long)(2) * (long long)(_hex_rgb_i))), (3 + ((long long)(2) * (long long)(_hex_rgb_i)))), (int)(16))), (double)(255.0));
        _dycp51_n = (_dycp51_n + 1);
    }
    return _dycp51;
}
double hex_rgb__0(double s) {
    "'#39424d' -> (0.224, 0.259, 0.302) in the cloud's 0..1 space.";
    if ((((!s)) ? ((!s)) : ((drygon_bytes_len(s) != 7)))) {
        drygon_rl_n = 3;
        drygon_rlXn = 0;
        drygon_rl[0] = 0.8;
        drygon_rl[1] = 0.8;
        drygon_rl[2] = 0.85;
        return drygon_rl;
    }
            _dycp51_n = 0;
    for (_hex_rgb_i = 0; (_hex_rgb_i < 3); _hex_rgb_i += 1) {
        _dycp51[_dycp51_n] = drygon_pdiv((double)(drygon_atoi_base(drygon_substr(s, (1 + ((long long)(2) * (long long)(_hex_rgb_i))), (3 + ((long long)(2) * (long long)(_hex_rgb_i)))), (int)(16))), (double)(255.0));
        _dycp51_n = (_dycp51_n + 1);
    }
    return _dycp51;
}
int* bone_rgb(double bid, double s, double v) {
    "One steady colour per bone: the golden step keeps neighbours apart.";
    _bone_rgb_h = ((bid * 0.618033988749895) % 1.0);
    _bone_rgb_i = drygon_mod((int)((_bone_rgb_h * 6.0)), 6);
    f = ((_bone_rgb_h * 6.0) - (int)((_bone_rgb_h * 6.0)));
        double _sw60 = (v * (1 - s));
    double _sw61 = (v * (1 - (s * f)));
    double _sw62 = (v * (1 - (s * (1 - f))));
p = _sw60;
    q = _sw61;
    t = _sw62;
    long long* _tup63 = (long long*)(((int[]){((int[]){v, t, p}), ((int[]){q, v, p}), ((int[]){p, v, t}), ((int[]){p, q, v}), ((int[]){t, p, v}), ((int[]){v, p, q})})[drygon_lidx(_bone_rgb_i, 6)]);
    r = _tup63[0];
    g = _tup63[1];
    b = _tup63[2];
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = r;
    drygon_rl[1] = g;
    drygon_rlK[2] = 3;
    drygon_rlDn[2] = b_n;
    drygon_rlDo[2] = drygon_rlDc;
    int _drld2 = 0;
    while (_drld2 < drygon_rlDn[2]) { drygon_rlD_k[drygon_rlDc + _drld2] = b_k[_drld2]; drygon_rlD_v[drygon_rlDc + _drld2] = b_v[_drld2]; _drld2 = _drld2 + 1; }
    drygon_rlDc = drygon_rlDc + drygon_rlDn[2];
    drygon_rl[2] = 0;
    return drygon_rl;
}
int* assign_hardware(char* cloud_path, int* bones, int bones_n) {
    "Give every point the frame did not label a bone: the nearest bone's\n    segment owns it.\n\n    The 50,004 points that carry no bone id are the frame's hardware -- collars,\n    clevises, ram sleeves, pistons, pins. They are the parts that mount a bone\n    and join it to the next, so a bone without them is a bare stick. Nearest\n    segment is the honest rule: a part that sits between two bones belongs to\n    the one it is closer to, and the split shows where a joint is shared.\n    ";
    int* _tup64 = read_cloud_full(cloud_path);
    n = _tup64[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { pts[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    pts_n = drygon_rlL[1];
    { int _drd = 0; while (_drd < drygon_rlL[2]) { rgb[_drd] = drygon_rlX[drygon_rlO[2] + _drd]; _drd = _drd + 1; } }
    rgb_n = drygon_rlL[2];
    { int _drd = 0; while (_drd < drygon_rlL[3]) { rad[_drd] = drygon_rlX[drygon_rlO[3] + _drd]; _drd = _drd + 1; } }
    rad_n = drygon_rlL[3];
    _assign_hardware_stem = ((drygon_endswith(cloud_path, ".bin")) ? (drygon_substr(cloud_path, 0, (- 4))) : (cloud_path));
    _assign_hardware_ids = read_bone_ids(str_concat(_assign_hardware_stem, ".bone.bin"), n);
        _assign_hardware_segs_n = 0;
    {
        int _assign_hardware_b;
        int _dyi162 = 0;
        while (_dyi162 < bones_n) {
            _assign_hardware_b = bones[_dyi162];
                        int _sw65 = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "head");
            int _sw66 = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "tail");
h = _sw65;
            t = _sw66;
                        _assign_hardware_c_n = 0;
            for (_assign_hardware_k = 0; (_assign_hardware_k < 3); _assign_hardware_k += 1) {
                c[_assign_hardware_c_n] = ((h[_assign_hardware_k] + t[_assign_hardware_k]) * 0.5);
                _assign_hardware_c_n = (_assign_hardware_c_n + 1);
            }
            reach = ((0.5 * drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "length")) + drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "thickness"));
            _dylit36[0] = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id");
            _dylit36[1] = h;
            _dylit36[2] = t;
            _dylit36[3] = c;
            _dylit36[4] = reach;
            _assign_hardware_segs_k0[_assign_hardware_segs_n] = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id");
            _assign_hardware_segs_k1[_assign_hardware_segs_n] = h;
            _assign_hardware_segs[_assign_hardware_segs_n] = 0;
            _assign_hardware_segs_n = _assign_hardware_segs_n + 1;
            _dyi162 = _dyi162 + 1;
        }
    }
            per_n = 0;
    {
        int _assign_hardware_b;
        int _dyi163 = 0;
        while (_dyi163 < bones_n) {
            _assign_hardware_b = bones[_dyi163];
                        per_n = drygon_dset_ii(per_k, per_v, per_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id"), ((int[]){0}));
            _dyi163 = _dyi163 + 1;
        }
    }
        draws_n = 0;
        owned_n = 0;
        src_n = 0;
        dists_n = 0;
    for (_assign_hardware_i = (0 - 1); ((_assign_hardware_i + 1) < n); _assign_hardware_i = _assign_hardware_i) {
        _assign_hardware_i = _assign_hardware_i + 1;
        if ((_assign_hardware_ids[_assign_hardware_i] != 0)) {
            continue;
        }
        _assign_hardware_p = pts[(_assign_hardware_i) < 0 ? pts_n + (_assign_hardware_i) : (_assign_hardware_i)];
        _assign_hardware_best[0] = NULL;
        {
            int bid = 0;
            int h = 0;
            char* bid;
            char* h;
            char* t;
            char* c;
            char* reach;
                        int _dyi164 = 0;
            while (_dyi164 < _assign_hardware_segs_n) {
                bid = _assign_hardware_segs_k0[_dyi164];
                h = _assign_hardware_segs_k1[_dyi164];
                if ((_assign_hardware_best != 0)) {
                    dc = dist3__0(_assign_hardware_p, c);
                    if (((dc - reach) > _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)])) {
                        continue;
                    }
                }
                _assign_hardware_d = point_seg__0(_assign_hardware_p, h, (char**)0, (int**)0, 0);
                if ((((_assign_hardware_best == 0)) ? ((_assign_hardware_best == 0)) : ((_assign_hardware_d < _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)])))) {
                    if (1 > _assign_hardware_best_cap) { _assign_hardware_best = (void*)drygon_slot_grow((void*)_assign_hardware_best, &_assign_hardware_best_cap, 1, (int)sizeof(*_assign_hardware_best)); }
                    _assign_hardware_best[0] = _assign_hardware_d;
                    if (2 > _assign_hardware_best_cap) { _assign_hardware_best = (void*)drygon_slot_grow((void*)_assign_hardware_best, &_assign_hardware_best_cap, 2, (int)sizeof(*_assign_hardware_best)); }
                    _assign_hardware_best[1] = (bid) + 0.0;
                    _assign_hardware_best_n = 2;
                }
                _dyi164 = _dyi164 + 1;
            }
        }
        _dylit37[0] = _assign_hardware_i;
        _dylit37[1] = _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)];
        ((void)0);
        _dylit38[0] = _assign_hardware_p;
        _dylit38[1] = bone_rgb(_assign_hardware_best[drygon_lidx(1, _assign_hardware_best_n)], 0.75, 0.42);
        _dylit38[2] = (((rad[(_assign_hardware_i) < 0 ? rad_n + (_assign_hardware_i) : (_assign_hardware_i)] > 0.0035) ? rad[(_assign_hardware_i) < 0 ? rad_n + (_assign_hardware_i) : (_assign_hardware_i)] : 0.0035) * 0.8);
        draws_k0[draws_n] = _assign_hardware_p;
        draws_k1[draws_n] = bone_rgb(_assign_hardware_best[drygon_lidx(1, _assign_hardware_best_n)], 0.75, 0.42);
        draws[draws_n] = 0;
        draws_n = draws_n + 1;
        if (owned_n >= owned_cap) { owned = (void*)drygon_slot_grow((void*)owned, &owned_cap, owned_n + 1, (int)sizeof(*owned)); }
        owned[owned_n] = _assign_hardware_best[drygon_lidx(1, _assign_hardware_best_n)];
        owned_n = owned_n + 1;
        if (src_n >= src_cap) { src = (void*)drygon_slot_grow((void*)src, &src_cap, src_n + 1, (int)sizeof(*src)); }
        src[src_n] = _assign_hardware_i;
        src_n = src_n + 1;
        if (dists_n >= dists_cap) { dists = (void*)drygon_slot_grow((void*)dists, &dists_cap, dists_n + 1, (int)sizeof(*dists)); }
        dists[dists_n] = _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)];
        dists_n = dists_n + 1;
    }
    drygon_lsort_int(dists, dists_n);
    _assign_hardware_k = dists_n;
            _assign_hardware_counts_n = 0;
    {
        int bid;
        int _assign_hardware_v;
                int _dyi165 = 0;
        while (_dyi165 < per_n) {
            bid = per_k[_dyi165];
            _assign_hardware_v = per_v[_dyi165];
                        _assign_hardware_counts_n = drygon_dset_ii(_assign_hardware_counts_k, _assign_hardware_counts_v, _assign_hardware_counts_n, bid, drygon_bytes_len(_assign_hardware_v));
            _dyi165 = _dyi165 + 1;
        }
    }
    {
        int _assign_hardware_b;
        int _dyi166 = 0;
        while (_dyi166 < bones_n) {
            _assign_hardware_b = bones[_dyi166];
            _assign_hardware_v = drygon_dgeta_ii(per_k, per_v, per_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id"));
            _assign_hardware_b_n = drygon_dset_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "hardware_points", drygon_bytes_len(_assign_hardware_v));
                                    _dycp52_n = 0;
            {
                char* _;
                char* _assign_hardware_d;
                                int _dyi167 = 0;
                while (_dyi167 < _assign_hardware_v_n) {
                    TUPLE = _assign_hardware_v[_dyi167];
                    _dycp52.append(_assign_hardware_d);
                    _dyi167 = _dyi167 + 1;
                }
            }
            _assign_hardware_b_n = drygon_dset_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "hardware_mean_dist", ((_assign_hardware_v) ? (drygon_round(drygon_pdiv((double)(sum(_dycp52)), (double)(drygon_bytes_len(_assign_hardware_v))), 6)) : (NULL)));
                                    _dycp53_n = 0;
            {
                char* _;
                char* _assign_hardware_d;
                                int _dyi168 = 0;
                while (_dyi168 < _assign_hardware_v_n) {
                    TUPLE = _assign_hardware_v[_dyi168];
                    _dycp53.append(_assign_hardware_d);
                    _dyi168 = _dyi168 + 1;
                }
            }
            _assign_hardware_b_n = drygon_dset_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "hardware_max_dist", ((_assign_hardware_v) ? (drygon_round(max(_dycp53), 6)) : (NULL)));
            _dyi166 = _dyi166 + 1;
        }
    }
    _assign_hardware_worst = max(bones);
            _dycp54_n = 0;
    {
        int _assign_hardware_b;
        int _dyi169 = 0;
        while (_dyi169 < bones_n) {
            _assign_hardware_b = bones[_dyi169];
            if ((drygon_dgeta_ii(_assign_hardware_counts_k, _assign_hardware_counts_v, _assign_hardware_counts_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id")) > 0)) {
                _dycp54[_dycp54_n] = _assign_hardware_b;
                _dycp54_n = (_dycp54_n + 1);
            }
            _dyi169 = _dyi169 + 1;
        }
    }
        _dycp55_n = 0;
    {
        int _assign_hardware_b;
        int _dyi170 = 0;
        while (_dyi170 < bones_n) {
            _assign_hardware_b = bones[_dyi170];
            if ((drygon_dgeta_ii(_assign_hardware_counts_k, _assign_hardware_counts_v, _assign_hardware_counts_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id")) == 0)) {
                _dycp55[_dycp55_n] = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id");
                _dycp55_n = (_dycp55_n + 1);
            }
            _dyi170 = _dyi170 + 1;
        }
    }
        _dycp56_n = 0;
    {
        int _assign_hardware_d;
        int _dyi171 = 0;
        while (_dyi171 < dists_n) {
            _assign_hardware_d = dists[_dyi171];
            if ((_assign_hardware_d <= 0.01)) {
                _dycp56.append(_assign_hardware_d);
            }
            _dyi171 = _dyi171 + 1;
        }
    }
        _dycp57_n = 0;
    {
        int _assign_hardware_d;
        int _dyi172 = 0;
        while (_dyi172 < dists_n) {
            _assign_hardware_d = dists[_dyi172];
            if ((_assign_hardware_d <= 0.02)) {
                _dycp57.append(_assign_hardware_d);
            }
            _dyi172 = _dyi172 + 1;
        }
    }
        _dycp58_n = 0;
    {
        int _assign_hardware_d;
        int _dyi173 = 0;
        while (_dyi173 < dists_n) {
            _assign_hardware_d = dists[_dyi173];
            if ((_assign_hardware_d <= 0.05)) {
                _dycp58.append(_assign_hardware_d);
            }
            _dyi173 = _dyi173 + 1;
        }
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = 0;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = draws_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < draws_n) { drygon_rlX[drygon_rlXn + _drlj1] = draws[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + draws_n;
    drygon_rl[1] = 0;
    drygon_rlK[2] = 2;
    drygon_rlL[2] = owned_n;
    drygon_rlO[2] = drygon_rlXn;
    int _drlj2 = 0;
    while (_drlj2 < owned_n) { drygon_rlX[drygon_rlXn + _drlj2] = owned[_drlj2]; _drlj2 = _drlj2 + 1; }
    drygon_rlXn = drygon_rlXn + owned_n;
    drygon_rl[2] = 0;
    drygon_rlK[3] = 2;
    drygon_rlL[3] = src_n;
    drygon_rlO[3] = drygon_rlXn;
    int _drlj3 = 0;
    while (_drlj3 < src_n) { drygon_rlX[drygon_rlXn + _drlj3] = src[_drlj3]; _drlj3 = _drlj3 + 1; }
    drygon_rlXn = drygon_rlXn + src_n;
    drygon_rl[3] = 0;
    return drygon_rl;
}
double assign_hardware__512(double cloud_path, int* bones, int bones_n) {
    "Give every point the frame did not label a bone: the nearest bone's\n    segment owns it.\n\n    The 50,004 points that carry no bone id are the frame's hardware -- collars,\n    clevises, ram sleeves, pistons, pins. They are the parts that mount a bone\n    and join it to the next, so a bone without them is a bare stick. Nearest\n    segment is the honest rule: a part that sits between two bones belongs to\n    the one it is closer to, and the split shows where a joint is shared.\n    ";
    int* _tup67 = read_cloud_full__0(cloud_path);
    n = _tup67[0];
    { int _drd = 0; while (_drd < drygon_rlL[1]) { pts[_drd] = drygon_rlX[drygon_rlO[1] + _drd]; _drd = _drd + 1; } }
    pts_n = drygon_rlL[1];
    { int _drd = 0; while (_drd < drygon_rlL[2]) { rgb[_drd] = drygon_rlX[drygon_rlO[2] + _drd]; _drd = _drd + 1; } }
    rgb_n = drygon_rlL[2];
    { int _drd = 0; while (_drd < drygon_rlL[3]) { rad[_drd] = drygon_rlX[drygon_rlO[3] + _drd]; _drd = _drd + 1; } }
    rad_n = drygon_rlL[3];
    _assign_hardware_stem = ((cloud_path.endswith(".bin")) ? (drygon_substr(cloud_path, 0, (- 4))) : (cloud_path));
    _assign_hardware_ids = read_bone_ids(str_concat(_assign_hardware_stem, ".bone.bin"), n);
        _assign_hardware_segs_n = 0;
    {
        int _assign_hardware_b;
        int _dyi174 = 0;
        while (_dyi174 < bones_n) {
            _assign_hardware_b = bones[_dyi174];
                        int _sw68 = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "head");
            int _sw69 = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "tail");
h = _sw68;
            t = _sw69;
                        _assign_hardware_c_n = 0;
            for (_assign_hardware_k = 0; (_assign_hardware_k < 3); _assign_hardware_k += 1) {
                c[_assign_hardware_c_n] = ((h[_assign_hardware_k] + t[_assign_hardware_k]) * 0.5);
                _assign_hardware_c_n = (_assign_hardware_c_n + 1);
            }
            reach = ((0.5 * drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "length")) + drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "thickness"));
            _dylit36[0] = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id");
            _dylit36[1] = h;
            _dylit36[2] = t;
            _dylit36[3] = c;
            _dylit36[4] = reach;
            _assign_hardware_segs_k0[_assign_hardware_segs_n] = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id");
            _assign_hardware_segs_k1[_assign_hardware_segs_n] = h;
            _assign_hardware_segs[_assign_hardware_segs_n] = 0;
            _assign_hardware_segs_n = _assign_hardware_segs_n + 1;
            _dyi174 = _dyi174 + 1;
        }
    }
            per_n = 0;
    {
        int _assign_hardware_b;
        int _dyi175 = 0;
        while (_dyi175 < bones_n) {
            _assign_hardware_b = bones[_dyi175];
                        per_n = drygon_dset_ii(per_k, per_v, per_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id"), ((int[]){0}));
            _dyi175 = _dyi175 + 1;
        }
    }
        draws_n = 0;
        owned_n = 0;
        src_n = 0;
        dists_n = 0;
    for (_assign_hardware_i = (0 - 1); ((_assign_hardware_i + 1) < n); _assign_hardware_i = _assign_hardware_i) {
        _assign_hardware_i = _assign_hardware_i + 1;
        if ((_assign_hardware_ids[_assign_hardware_i] != 0)) {
            continue;
        }
        _assign_hardware_p = pts[(_assign_hardware_i) < 0 ? pts_n + (_assign_hardware_i) : (_assign_hardware_i)];
        _assign_hardware_best[0] = NULL;
        {
            int bid = 0;
            int h = 0;
            char* bid;
            char* h;
            char* t;
            char* c;
            char* reach;
                        int _dyi176 = 0;
            while (_dyi176 < _assign_hardware_segs_n) {
                bid = _assign_hardware_segs_k0[_dyi176];
                h = _assign_hardware_segs_k1[_dyi176];
                if ((_assign_hardware_best != 0)) {
                    dc = dist3__0(_assign_hardware_p, c);
                    if (((dc - reach) > _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)])) {
                        continue;
                    }
                }
                _assign_hardware_d = point_seg__0(_assign_hardware_p, h, (char**)0, (int**)0, 0);
                if ((((_assign_hardware_best == 0)) ? ((_assign_hardware_best == 0)) : ((_assign_hardware_d < _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)])))) {
                    if (1 > _assign_hardware_best_cap) { _assign_hardware_best = (void*)drygon_slot_grow((void*)_assign_hardware_best, &_assign_hardware_best_cap, 1, (int)sizeof(*_assign_hardware_best)); }
                    _assign_hardware_best[0] = _assign_hardware_d;
                    if (2 > _assign_hardware_best_cap) { _assign_hardware_best = (void*)drygon_slot_grow((void*)_assign_hardware_best, &_assign_hardware_best_cap, 2, (int)sizeof(*_assign_hardware_best)); }
                    _assign_hardware_best[1] = (bid) + 0.0;
                    _assign_hardware_best_n = 2;
                }
                _dyi176 = _dyi176 + 1;
            }
        }
        _dylit37[0] = _assign_hardware_i;
        _dylit37[1] = _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)];
        ((void)0);
        _dylit38[0] = _assign_hardware_p;
        _dylit38[1] = bone_rgb(_assign_hardware_best[drygon_lidx(1, _assign_hardware_best_n)], 0.75, 0.42);
        _dylit38[2] = (((rad[(_assign_hardware_i) < 0 ? rad_n + (_assign_hardware_i) : (_assign_hardware_i)] > 0.0035) ? rad[(_assign_hardware_i) < 0 ? rad_n + (_assign_hardware_i) : (_assign_hardware_i)] : 0.0035) * 0.8);
        draws_k0[draws_n] = _assign_hardware_p;
        draws_k1[draws_n] = bone_rgb(_assign_hardware_best[drygon_lidx(1, _assign_hardware_best_n)], 0.75, 0.42);
        draws[draws_n] = 0;
        draws_n = draws_n + 1;
        if (owned_n >= owned_cap) { owned = (void*)drygon_slot_grow((void*)owned, &owned_cap, owned_n + 1, (int)sizeof(*owned)); }
        owned[owned_n] = _assign_hardware_best[drygon_lidx(1, _assign_hardware_best_n)];
        owned_n = owned_n + 1;
        if (src_n >= src_cap) { src = (void*)drygon_slot_grow((void*)src, &src_cap, src_n + 1, (int)sizeof(*src)); }
        src[src_n] = _assign_hardware_i;
        src_n = src_n + 1;
        if (dists_n >= dists_cap) { dists = (void*)drygon_slot_grow((void*)dists, &dists_cap, dists_n + 1, (int)sizeof(*dists)); }
        dists[dists_n] = _assign_hardware_best[drygon_lidx(0, _assign_hardware_best_n)];
        dists_n = dists_n + 1;
    }
    drygon_lsort_int(dists, dists_n);
    _assign_hardware_k = dists_n;
            _assign_hardware_counts_n = 0;
    {
        int bid;
        int _assign_hardware_v;
                int _dyi177 = 0;
        while (_dyi177 < per_n) {
            bid = per_k[_dyi177];
            _assign_hardware_v = per_v[_dyi177];
                        _assign_hardware_counts_n = drygon_dset_ii(_assign_hardware_counts_k, _assign_hardware_counts_v, _assign_hardware_counts_n, bid, drygon_bytes_len(_assign_hardware_v));
            _dyi177 = _dyi177 + 1;
        }
    }
    {
        int _assign_hardware_b;
        int _dyi178 = 0;
        while (_dyi178 < bones_n) {
            _assign_hardware_b = bones[_dyi178];
            _assign_hardware_v = drygon_dgeta_ii(per_k, per_v, per_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id"));
            _assign_hardware_b_n = drygon_dset_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "hardware_points", drygon_bytes_len(_assign_hardware_v));
                                    _dycp52_n = 0;
            {
                char* _;
                char* _assign_hardware_d;
                                int _dyi179 = 0;
                while (_dyi179 < _assign_hardware_v_n) {
                    TUPLE = _assign_hardware_v[_dyi179];
                    _dycp52.append(_assign_hardware_d);
                    _dyi179 = _dyi179 + 1;
                }
            }
            _assign_hardware_b_n = drygon_dset_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "hardware_mean_dist", ((_assign_hardware_v) ? (drygon_round(drygon_pdiv((double)(sum(_dycp52)), (double)(drygon_bytes_len(_assign_hardware_v))), 6)) : (NULL)));
                                    _dycp53_n = 0;
            {
                char* _;
                char* _assign_hardware_d;
                                int _dyi180 = 0;
                while (_dyi180 < _assign_hardware_v_n) {
                    TUPLE = _assign_hardware_v[_dyi180];
                    _dycp53.append(_assign_hardware_d);
                    _dyi180 = _dyi180 + 1;
                }
            }
            _assign_hardware_b_n = drygon_dset_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "hardware_max_dist", ((_assign_hardware_v) ? (drygon_round(max(_dycp53), 6)) : (NULL)));
            _dyi178 = _dyi178 + 1;
        }
    }
    _assign_hardware_worst = max(bones);
            _dycp54_n = 0;
    {
        int _assign_hardware_b;
        int _dyi181 = 0;
        while (_dyi181 < bones_n) {
            _assign_hardware_b = bones[_dyi181];
            if ((drygon_dgeta_ii(_assign_hardware_counts_k, _assign_hardware_counts_v, _assign_hardware_counts_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id")) > 0)) {
                _dycp54[_dycp54_n] = _assign_hardware_b;
                _dycp54_n = (_dycp54_n + 1);
            }
            _dyi181 = _dyi181 + 1;
        }
    }
        _dycp55_n = 0;
    {
        int _assign_hardware_b;
        int _dyi182 = 0;
        while (_dyi182 < bones_n) {
            _assign_hardware_b = bones[_dyi182];
            if ((drygon_dgeta_ii(_assign_hardware_counts_k, _assign_hardware_counts_v, _assign_hardware_counts_n, drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id")) == 0)) {
                _dycp55[_dycp55_n] = drygon_dgeta_is(_assign_hardware_b_k, _assign_hardware_b_v, _assign_hardware_b_n, "id");
                _dycp55_n = (_dycp55_n + 1);
            }
            _dyi182 = _dyi182 + 1;
        }
    }
        _dycp56_n = 0;
    {
        int _assign_hardware_d;
        int _dyi183 = 0;
        while (_dyi183 < dists_n) {
            _assign_hardware_d = dists[_dyi183];
            if ((_assign_hardware_d <= 0.01)) {
                _dycp56.append(_assign_hardware_d);
            }
            _dyi183 = _dyi183 + 1;
        }
    }
        _dycp57_n = 0;
    {
        int _assign_hardware_d;
        int _dyi184 = 0;
        while (_dyi184 < dists_n) {
            _assign_hardware_d = dists[_dyi184];
            if ((_assign_hardware_d <= 0.02)) {
                _dycp57.append(_assign_hardware_d);
            }
            _dyi184 = _dyi184 + 1;
        }
    }
        _dycp58_n = 0;
    {
        int _assign_hardware_d;
        int _dyi185 = 0;
        while (_dyi185 < dists_n) {
            _assign_hardware_d = dists[_dyi185];
            if ((_assign_hardware_d <= 0.05)) {
                _dycp58.append(_assign_hardware_d);
            }
            _dyi185 = _dyi185 + 1;
        }
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = 0;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = draws_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < draws_n) { drygon_rlX[drygon_rlXn + _drlj1] = draws[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + draws_n;
    drygon_rl[1] = 0;
    drygon_rlK[2] = 2;
    drygon_rlL[2] = owned_n;
    drygon_rlO[2] = drygon_rlXn;
    int _drlj2 = 0;
    while (_drlj2 < owned_n) { drygon_rlX[drygon_rlXn + _drlj2] = owned[_drlj2]; _drlj2 = _drlj2 + 1; }
    drygon_rlXn = drygon_rlXn + owned_n;
    drygon_rl[2] = 0;
    drygon_rlK[3] = 2;
    drygon_rlL[3] = src_n;
    drygon_rlO[3] = drygon_rlXn;
    int _drlj3 = 0;
    while (_drlj3 < src_n) { drygon_rlX[drygon_rlXn + _drlj3] = src[_drlj3]; _drlj3 = _drlj3 + 1; }
    drygon_rlXn = drygon_rlXn + src_n;
    drygon_rl[3] = 0;
    return drygon_rl;
}
int* link_points(char** res_k, int* res_v, int res_n, double radius, double step_ratio, double* rgb, int rgb_n) {
    "One line per bone, from its centre to its parent's centre.\n\n    The attachment point is where a bone really hangs, but it is on the parent\n    already, so a line drawn there is a dot and the tree stays invisible. Centre\n    to centre draws the tree itself: every bone shows the one link it hangs by,\n    and the root shows none.\n    ";
            _link_points_byid_n = 0;
    {
        int _link_points_b;
        int _dyi186 = 0;
        while (_dyi186 < 0) {
            _link_points_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi186];
                        _link_points_byid_n = drygon_dset_si(_link_points_byid_k, _link_points_byid_v, _link_points_byid_n, drygon_dgeta_is(_link_points_b_k, _link_points_b_v, _link_points_b_n, "id"), itoa10(_link_points_b));
            _dyi186 = _dyi186 + 1;
        }
    }
        _link_points_pts_n = 0;
    {
        int _link_points_b;
        int _dyi187 = 0;
        while (_dyi187 < 0) {
            _link_points_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi187];
            _link_points_p = drygon_dget_is(_link_points_b_k, _link_points_b_v, _link_points_b_n, "parent");
            if ((((_link_points_p == 0)) ? ((_link_points_p == 0)) : ((!drygon_dhas_i(_link_points_byid_k, _link_points_byid_n, _link_points_p))))) {
                continue;
            }
            _link_points_par = drygon_dgeta_si(_link_points_byid_k, _link_points_byid_v, _link_points_byid_n, _link_points_p);
            _link_points_a = drygon_dgeta_is(_link_points_b_k, _link_points_b_v, _link_points_b_n, "centroid");
            _link_points_q = drygon_dgeta_is(_link_points_par_k, _link_points_par_v, _link_points_par_n, "centroid");
            _link_points_d = dist3__0(_link_points_a, _link_points_q);
            _link_points_step = (((radius * step_ratio) > 1e-4) ? (radius * step_ratio) : 1e-4);
            _link_points_k = ((2 > ((((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) < 512) ? ((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) : 512)) ? 2 : ((((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) < 512) ? ((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) : 512));
            for (_link_points_j = (0 - 1); ((_link_points_j + 1) < _link_points_k); _link_points_j = _link_points_j) {
                _link_points_j = _link_points_j + 1;
                _link_points_u = drygon_pdiv((double)(_link_points_j), (double)((double)((_link_points_k - 1))));
                _dylit39[0] = _dycp59;
                _dylit39[1] = rgb;
                _dylit39[2] = radius;
                                                _dycp59_n = 0;
                for (_link_points_i = 0; (_link_points_i < 3); _link_points_i += 1) {
                    _dycp59[_dycp59_n] = (_link_points_a[_link_points_i] + ((_link_points_q[_link_points_i] - _link_points_a[_link_points_i]) * _link_points_u));
                    _dycp59_n = (_dycp59_n + 1);
                }
                _link_points_pts_k0[_link_points_pts_n] = _dycp59;
                _link_points_pts_k1[_link_points_pts_n] = rgb;
                _link_points_pts[_link_points_pts_n] = 0;
                _link_points_pts_n = _link_points_pts_n + 1;
            }
            _dyi187 = _dyi187 + 1;
        }
    }
    drygon_rl_n = _link_points_pts_n;
    int _drlc = 0;
    while (_drlc < _link_points_pts_n) { drygon_rl[_drlc] = _link_points_pts[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
double link_points__0(char** res_k, int* res_v, int res_n, double radius, double step_ratio, double rgb) {
    "One line per bone, from its centre to its parent's centre.\n\n    The attachment point is where a bone really hangs, but it is on the parent\n    already, so a line drawn there is a dot and the tree stays invisible. Centre\n    to centre draws the tree itself: every bone shows the one link it hangs by,\n    and the root shows none.\n    ";
            _link_points_byid_n = 0;
    {
        int _link_points_b;
        int _dyi188 = 0;
        while (_dyi188 < 0) {
            _link_points_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi188];
                        _link_points_byid_n = drygon_dset_si(_link_points_byid_k, _link_points_byid_v, _link_points_byid_n, drygon_dgeta_is(_link_points_b_k, _link_points_b_v, _link_points_b_n, "id"), itoa10(_link_points_b));
            _dyi188 = _dyi188 + 1;
        }
    }
        _link_points_pts_n = 0;
    {
        int _link_points_b;
        int _dyi189 = 0;
        while (_dyi189 < 0) {
            _link_points_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi189];
            _link_points_p = drygon_dget_is(_link_points_b_k, _link_points_b_v, _link_points_b_n, "parent");
            if ((((_link_points_p == 0)) ? ((_link_points_p == 0)) : ((!drygon_dhas_i(_link_points_byid_k, _link_points_byid_n, _link_points_p))))) {
                continue;
            }
            _link_points_par = drygon_dgeta_si(_link_points_byid_k, _link_points_byid_v, _link_points_byid_n, _link_points_p);
            _link_points_a = drygon_dgeta_is(_link_points_b_k, _link_points_b_v, _link_points_b_n, "centroid");
            _link_points_q = drygon_dgeta_is(_link_points_par_k, _link_points_par_v, _link_points_par_n, "centroid");
            _link_points_d = dist3__0(_link_points_a, _link_points_q);
            _link_points_step = (((radius * step_ratio) > 1e-4) ? (radius * step_ratio) : 1e-4);
            _link_points_k = ((2 > ((((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) < 512) ? ((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) : 512)) ? 2 : ((((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) < 512) ? ((int)drygon_m_ceil(drygon_pdiv((double)(_link_points_d), (double)(_link_points_step))) + 1) : 512));
            for (_link_points_j = (0 - 1); ((_link_points_j + 1) < _link_points_k); _link_points_j = _link_points_j) {
                _link_points_j = _link_points_j + 1;
                _link_points_u = drygon_pdiv((double)(_link_points_j), (double)((double)((_link_points_k - 1))));
                _dylit39[0] = _dycp59;
                _dylit39[1] = rgb;
                _dylit39[2] = radius;
                                                _dycp59_n = 0;
                for (_link_points_i = 0; (_link_points_i < 3); _link_points_i += 1) {
                    _dycp59[_dycp59_n] = (_link_points_a[_link_points_i] + ((_link_points_q[_link_points_i] - _link_points_a[_link_points_i]) * _link_points_u));
                    _dycp59_n = (_dycp59_n + 1);
                }
                _link_points_pts_k0[_link_points_pts_n] = _dycp59;
                _link_points_pts_k1[_link_points_pts_n] = rgb;
                _link_points_pts[_link_points_pts_n] = 0;
                _link_points_pts_n = _link_points_pts_n + 1;
            }
            _dyi189 = _dyi189 + 1;
        }
    }
    drygon_rl_n = _link_points_pts_n;
    int _drlc = 0;
    while (_drlc < _link_points_pts_n) { drygon_rl[_drlc] = _link_points_pts[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
int* joint_points(char** res_k, int* res_v, int res_n, double step_ratio) {
    "One dot per joint in its type's colour, and a short line on the axis of\n    every joint that has one.\n\n    The dot's radius is the mean thickness of the bones that meet there, so the\n    marker is the joint's own size and nothing is added for the picture. The\n    line runs JOINT_AXIS_RATIO marker radii each way along the axis the type was\n    read from, so a hinge shows the axle it turns on and a pivot shows the bone\n    it turns about. A ball has no axis to draw, so it is a dot alone: that is\n    the difference the picture is for.\n    ";
            _joint_points_byid_n = 0;
    {
        int _joint_points_b;
        int _dyi190 = 0;
        while (_dyi190 < 0) {
            _joint_points_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi190];
                        _joint_points_byid_n = drygon_dset_si(_joint_points_byid_k, _joint_points_byid_v, _joint_points_byid_n, drygon_dgeta_is(_joint_points_b_k, _joint_points_b_v, _joint_points_b_n, "id"), itoa10(_joint_points_b));
            _dyi190 = _dyi190 + 1;
        }
    }
        _joint_points_pts_n = 0;
    {
        int _joint_points_j;
        int _dyi191 = 0;
        while (_dyi191 < 0) {
            _joint_points_j = drygon_dgeta_is(res_k, res_v, res_n, "joints")[_dyi191];
            _joint_points_t = drygon_dget_is(_joint_points_j_k, _joint_points_j_v, _joint_points_j_n, "type");
            if ((!drygon_dhas_s(JOINT_RGB_k, JOINT_RGB_n, _joint_points_t))) {
                continue;
            }
            _joint_points_c = drygon_dgeta_ss(JOINT_RGB_k, JOINT_RGB_v, JOINT_RGB_n, _joint_points_t);
                        th_n = 0;
            {
                int _joint_points_b;
                int _dyi192 = 0;
                while (_dyi192 < 0) {
                    _joint_points_b = drygon_dgeta_is(_joint_points_j_k, _joint_points_j_v, _joint_points_j_n, "bones")[_dyi192];
                    if (drygon_dhas_i(_joint_points_byid_k, _joint_points_byid_n, _joint_points_b)) {
                        th[th_n] = ((char*)(drygon_dgeta_si(_joint_points_byid_k, _joint_points_byid_v, _joint_points_byid_n, _joint_points_b)))["thickness"];
                        th_n = (th_n + 1);
                    }
                    _dyi192 = _dyi192 + 1;
                }
            }
            _joint_points_r = ((th) ? (((drygon_pdiv((double)(sum(th)), (double)(drygon_bytes_len(th))) > JOINT_MIN_RADIUS) ? drygon_pdiv((double)(sum(th)), (double)(drygon_bytes_len(th))) : JOINT_MIN_RADIUS)) : (JOINT_MIN_RADIUS));
            _joint_points_at = drygon_dgeta_is(_joint_points_j_k, _joint_points_j_v, _joint_points_j_n, "at");
            _dylit40[0] = itoa10(_joint_points_at);
            _dylit40_t[0] = 0;
            _dylit40[1] = _joint_points_c;
            _dylit40_t[1] = 1;
            _dylit40[2] = itoa10(_joint_points_r);
            _dylit40_t[2] = 0;
            _joint_points_pts_k0[_joint_points_pts_n] = _joint_points_at;
            _joint_points_pts_s1[_joint_points_pts_n] = _joint_points_c;
            _joint_points_pts[_joint_points_pts_n] = 0;
            _joint_points_pts_n = _joint_points_pts_n + 1;
            _joint_points_ax = drygon_dget_is(_joint_points_j_k, _joint_points_j_v, _joint_points_j_n, "axis");
            if ((((_joint_points_t == "ball")) ? ((_joint_points_t == "ball")) : ((!_joint_points_ax)))) {
                continue;
            }
            _joint_points_half = (_joint_points_r * JOINT_AXIS_RATIO);
            _joint_points_k = ((2 > ((int)drygon_m_ceil(drygon_pdiv((double)((2.0 * _joint_points_half)), (double)((((_joint_points_r * 0.4) > 1e-4) ? (_joint_points_r * 0.4) : 1e-4)))) + 1)) ? 2 : ((int)drygon_m_ceil(drygon_pdiv((double)((2.0 * _joint_points_half)), (double)((((_joint_points_r * 0.4) > 1e-4) ? (_joint_points_r * 0.4) : 1e-4)))) + 1));
            for (_joint_points_i = (0 - 1); ((_joint_points_i + 1) < _joint_points_k); _joint_points_i = _joint_points_i) {
                _joint_points_i = _joint_points_i + 1;
                _joint_points_u = ((- _joint_points_half) + drygon_pdiv((double)(((2.0 * _joint_points_half) * _joint_points_i)), (double)((double)((_joint_points_k - 1)))));
                _dylit41[0] = itoa10(_dycp60);
                _dylit41_t[0] = 0;
                _dylit41[1] = _joint_points_c;
                _dylit41_t[1] = 1;
                _dylit41[2] = ftoa(drygon_dbits((_joint_points_r * 0.6)));
                _dylit41_t[2] = 0;
                                                _dycp60_n = 0;
                for (_joint_points_d = 0; (_joint_points_d < 3); _joint_points_d += 1) {
                    _dycp60[_dycp60_n] = (_joint_points_at[_joint_points_d] + (_joint_points_ax[_joint_points_d] * _joint_points_u));
                    _dycp60_n = (_dycp60_n + 1);
                }
                _joint_points_pts_k0[_joint_points_pts_n] = _dycp60;
                _joint_points_pts_s1[_joint_points_pts_n] = _joint_points_c;
                _joint_points_pts[_joint_points_pts_n] = 0;
                _joint_points_pts_n = _joint_points_pts_n + 1;
            }
            _dyi191 = _dyi191 + 1;
        }
    }
    drygon_rl_n = _joint_points_pts_n;
    int _drlc = 0;
    while (_drlc < _joint_points_pts_n) { drygon_rl[_drlc] = _joint_points_pts[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
int* socket_points(char** res_k, int* res_v, int res_n) {
    "One dot at the mount a bone hangs by.\n\n    The frame gives no joint at these ends, so without a dot the bone looks like\n    it stops in mid-air -- which is what the shoulder looked like. The dot is at\n    the end the bone hangs by, at the bone's own thickness, so it is the same\n    size as the joint it stands for.\n    ";
        _socket_points_pts_n = 0;
    {
        int _socket_points_b;
        int _dyi193 = 0;
        while (_dyi193 < 0) {
            _socket_points_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi193];
            _socket_points_gap = drygon_dget_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, "socket_gap");
            if ((((_socket_points_gap == 0)) ? ((_socket_points_gap == 0)) : ((_socket_points_gap <= 1e-9)))) {
                continue;
            }
            _socket_points_near = ((drygon_dget_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, "attach")) ? (drygon_dget_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, "attach")) : ("head"));
            _dylit42[0] = drygon_dgeta_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, _socket_points_near);
            _dylit42[1] = SOCKET_RGB;
            _dylit42[2] = ((drygon_dgeta_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, "thickness") > JOINT_MIN_RADIUS) ? drygon_dgeta_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, "thickness") : JOINT_MIN_RADIUS);
            _socket_points_pts_k0[_socket_points_pts_n] = drygon_dgeta_is(_socket_points_b_k, _socket_points_b_v, _socket_points_b_n, _socket_points_near);
            _socket_points_pts_k1[_socket_points_pts_n] = SOCKET_RGB;
            _socket_points_pts[_socket_points_pts_n] = 0;
            _socket_points_pts_n = _socket_points_pts_n + 1;
            _dyi193 = _dyi193 + 1;
        }
    }
    drygon_rl_n = _socket_points_pts_n;
    int _drlc = 0;
    while (_drlc < _socket_points_pts_n) { drygon_rl[_drlc] = _socket_points_pts[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}
int seg_count(char** b_k, int* b_v, int b_n, int min_samples, int step_ratio) {
    "How many discs a bone needs so the chain reads as one stick.\n\n    A disc of radius r covers 2r along the bone, so discs spaced r apart\n    overlap. A fixed count cannot do that: 6 discs over a 1.08-unit thigh with\n    a 0.03 radius leave 0.2-unit gaps, which is why the limbs came out as\n    dotted lines while the short torso members read solid. The count follows\n    the bone's own length and thickness instead.\n    ";
    _seg_count_r = ((drygon_dgeta_is(b_k, b_v, b_n, "thickness") > 0.0035) ? drygon_dgeta_is(b_k, b_v, b_n, "thickness") : 0.0035);
    _seg_count_step = (((_seg_count_r * step_ratio) > 1e-4) ? (_seg_count_r * step_ratio) : 1e-4);
    _seg_count_k = ((int)drygon_m_ceil(drygon_pdiv((double)(drygon_dgeta_is(b_k, b_v, b_n, "length")), (double)(_seg_count_step))) + 1);
    return ((min_samples > ((_seg_count_k < 512) ? _seg_count_k : 512)) ? min_samples : ((_seg_count_k < 512) ? _seg_count_k : 512));
}
double write_segments(char* path, char** res_k, int* res_v, int res_n, int* meta_k, int* meta_v, int meta_n, double samples, double step_ratio, double links, double hardware, double joints, double dim) {
    "Write the skeleton as a drawable cloud: each bone a capsule, sampled\n    from head to tail at a spacing of `step_ratio` times its own radius (and at\n    least `samples` times), radius = the member's own thickness, colour = the\n    member's own material. The samples add no surface, they only fill the\n    segment the member already has. The sidecar carries the dump's camera, so\n    the same camera draws both.";
    _ex6 = (drygon_dhas_s(res_k, res_n, "_hw_draws") ? drygon_dget_is(res_k, res_v, res_n, "_hw_draws") : ((int[]){0}));
    _write_segments_pts = ((hardware) ? (_ex6) : (((int[]){0})));
    hw_pts[0] = drygon_bytes_len(_write_segments_pts);
    {
        int _write_segments_b;
        int _dyi194 = 0;
        while (_dyi194 < 0) {
            _write_segments_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi194];
                                    _dycp61_n = 0;
            hex_rgb__0(drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "material"));
            { int _write_segments_v; int _gi = 0;
                while (_gi < drygon_rl_n) { _write_segments_v = drygon_rl[_gi];
{
                    _dycp61[_dycp61_n] = (_write_segments_v * dim);
                    _dycp61_n = (_dycp61_n + 1);
                }
                _gi = _gi + 1; }
            }
            _write_segments_c[0] = _dycp61;
            _write_segments_r = ((drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "thickness") > 0.0035) ? drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "thickness") : 0.0035);
                        int _sw70 = drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "head");
            int _sw71 = drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "tail");
h = _sw70;
            t = _sw71;
            _write_segments_k = seg_count(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, samples, step_ratio);
            for (_write_segments_j = (0 - 1); ((_write_segments_j + 1) < _write_segments_k); _write_segments_j = _write_segments_j) {
                _write_segments_j = _write_segments_j + 1;
                _write_segments_u = drygon_pdiv((double)(_write_segments_j), (double)((double)((_write_segments_k - 1))));
                _dylit44[0] = _dycp62;
                _dylit44[1] = _write_segments_c;
                _dylit44[2] = _write_segments_r;
                                                _dycp62_n = 0;
                for (_write_segments_d = 0; (_write_segments_d < 3); _write_segments_d += 1) {
                    _dycp62[_dycp62_n] = (h[_write_segments_d] + ((t[_write_segments_d] - h[_write_segments_d]) * _write_segments_u));
                    _dycp62_n = (_dycp62_n + 1);
                }
                _write_segments_pts.append(((int[]){_dycp62, _write_segments_c, _write_segments_r}));
            }
            _dyi194 = _dyi194 + 1;
        }
    }
    bones_pts = (drygon_bytes_len(_write_segments_pts) - hw_pts);
    if (links) {
                        _dycp63_n = 0;
        {
            double _write_segments_v;
            int _dyi196 = 0;
            while (_dyi196 < LINK_RGB_n) {
                _write_segments_v = LINK_RGB[_dyi196];
                _dycp63[_dycp63_n] = (_write_segments_v * dim);
                _dycp63_n = (_dycp63_n + 1);
                _dyi196 = _dyi196 + 1;
            }
        }
        _write_segments_pts.extend(link_points__0(res_k, res_v, res_n, LINK_RADIUS, 0.75, _dycp63));
    }
    jp = ((joints) ? (joint_points(res_k, res_v, res_n, step_ratio)) : (((int[]){0})));
    _write_segments_pts.extend(jp);
        { int* _lcp = socket_points(res_k, res_v, res_n); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) sp[_lci] = _lcp[_lci]; sp_n = drygon_rl_n; }
    _write_segments_pts.extend(sp);
    _write_segments_n = drygon_bytes_len(_write_segments_pts);
    if (1 > _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[0] = drygon_struct_pack("<i", _write_segments_n);
    _write_segments_out_n = 1;
            _dycp64_n = 0;
    {
        int _write_segments_p;
        int _dyi197 = 0;
        while (_dyi197 < _write_segments_pts_n) {
            _write_segments_p = _write_segments_pts[_dyi197];
            _dycp64[_dycp64_n] = drygon_struct_pack("<3f", _write_segments_p[0][0]);
            _dycp64_n = (_dycp64_n + 1);
            _dyi197 = _dyi197 + 1;
        }
    }
    if (_write_segments_out_n >= _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, _write_segments_out_n + 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[_write_segments_out_n] = drygon_join("", (char**)0, 0);
    _write_segments_out_n = _write_segments_out_n + 1;
            _dycp65_n = 0;
    {
        int _write_segments_p;
        int _dyi198 = 0;
        while (_dyi198 < _write_segments_pts_n) {
            _write_segments_p = _write_segments_pts[_dyi198];
            _dycp65[_dycp65_n] = drygon_struct_pack("<3f", _write_segments_p[1][0]);
            _dycp65_n = (_dycp65_n + 1);
            _dyi198 = _dyi198 + 1;
        }
    }
    if (_write_segments_out_n >= _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, _write_segments_out_n + 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[_write_segments_out_n] = drygon_join("", (char**)0, 0);
    _write_segments_out_n = _write_segments_out_n + 1;
            _dycp66_n = 0;
    {
        int _write_segments_p;
        int _dyi199 = 0;
        while (_dyi199 < _write_segments_pts_n) {
            _write_segments_p = _write_segments_pts[_dyi199];
            _dycp66[_dycp66_n] = drygon_struct_pack("<f", _write_segments_p[2]);
            _dycp66_n = (_dycp66_n + 1);
            _dyi199 = _dyi199 + 1;
        }
    }
    if (_write_segments_out_n >= _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, _write_segments_out_n + 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[_write_segments_out_n] = drygon_join("", (char**)0, 0);
    _write_segments_out_n = _write_segments_out_n + 1;
        f = dg_open(path, "wb");
{
        dg_fdwrite(f, drygon_join("", (char**)0, 0));
    }
    dg_fdclose(f);
    _write_segments_stem = ((drygon_endswith(path, ".bin")) ? (drygon_substr(path, 0, (- 4))) : (path));
    _dysq13_n = drygon_lslice_d(_dysq13, LINK_RGB, LINK_RGB_n, 0, 2147483647);
    _dysq14_n = drygon_lslice_d(_dysq14, SOCKET_RGB, SOCKET_RGB_n, 0, 2147483647);
    side_k[0] = "points";
    side_v[0] = itoa10(_write_segments_n);
    side_kk[0] = 0;
    side_k[1] = "bones";
    side_v[1] = itoa10(drygon_dgeta_is(res_k, res_v, res_n, "bones"));
    side_kk[1] = 0;
    side_k[2] = "seg_step_ratio";
    side_v[2] = ftoa(drygon_dbits(step_ratio));
    side_kk[2] = 1;
    side_k[3] = "hierarchy";
    side_v[3] = itoa10(drygon_dgeta_is(res_k, res_v, res_n, "hierarchy"));
    side_kk[3] = 0;
    side_k[4] = "cam_pos";
    side_v[4] = itoa10(meta.get("cam_pos"));
    side_kk[4] = 0;
    side_k[5] = "cam_target";
    side_v[5] = itoa10(meta.get("cam_target"));
    side_kk[5] = 0;
    side_k[6] = "fov_deg";
    side_v[6] = itoa10(meta.get("fov_deg"));
    side_kk[6] = 0;
    side_k[7] = "fighter_class";
    side_v[7] = itoa10(drygon_dget_is(res_k, res_v, res_n, "fighter_class"));
    side_kk[7] = 0;
    side_k[8] = "side";
    side_v[8] = itoa10(drygon_dget_is(res_k, res_v, res_n, "side"));
    side_kk[8] = 0;
    side_k[9] = "kind";
    side_v[9] = "skeleton-segments";
    side_kk[9] = 2;
    side_k[10] = "source";
    side_v[10] = itoa10(drygon_dgeta_is(res_k, res_v, res_n, "cloud"));
    side_kk[10] = 0;
    side_k[11] = "link_points";
    side_v[11] = itoa10(((links) ? (((void)link_points(res_k, res_v, res_n, LINK_RADIUS, 0.75, LINK_RGB, LINK_RGB_n), drygon_rl_n)) : (0)));
    side_kk[11] = 0;
    side_k[12] = "link_rgb";
    side_v[12] = itoa10(LINK_RGB);
    side_kk[12] = 0;
    side_k[13] = "link_radius";
    side_v[13] = itoa10(LINK_RADIUS);
    side_kk[13] = 0;
    side_k[14] = "hardware_points";
    side_v[14] = drygon_ilrepr(hw_pts, hw_pts_n);
    side_kk[14] = 0;
    side_k[15] = "joint_points";
    side_v[15] = itoa10(drygon_bytes_len(jp));
    side_kk[15] = 0;
    side_k[16] = "socket_points";
    side_v[16] = itoa10(sp_n);
    side_kk[16] = 0;
    side_k[17] = "socket_rgb";
    side_v[17] = itoa10(SOCKET_RGB);
    side_kk[17] = 0;
    side_k[18] = "joint_rgb";
    side_v[18] = itoa10(((joints) ? (JOINT_RGB) : (NULL)));
    side_kk[18] = 0;
    side_k[19] = "joint_axis_ratio";
    side_v[19] = itoa10(JOINT_AXIS_RATIO);
    side_kk[19] = 0;
    side_k[20] = "dim";
    side_v[20] = ftoa(drygon_dbits(dim));
    side_kk[20] = 1;
    side_n = 21;
        f = dg_open(str_concat(_write_segments_stem, ".json"), "w");
{
        drygon_json_dump_keys(side_k, side_v, side_n, f);
        dg_fdwrite(f, "\n");
    }
    dg_fdclose(f);
    return _write_segments_n;
}
double write_segments__0(double path, char** res_k, int* res_v, int res_n, int* meta_k, int* meta_v, int meta_n, double samples, double step_ratio, double links, double hardware, double joints, double dim) {
    "Write the skeleton as a drawable cloud: each bone a capsule, sampled\n    from head to tail at a spacing of `step_ratio` times its own radius (and at\n    least `samples` times), radius = the member's own thickness, colour = the\n    member's own material. The samples add no surface, they only fill the\n    segment the member already has. The sidecar carries the dump's camera, so\n    the same camera draws both.";
    _ex6 = (drygon_dhas_s(res_k, res_n, "_hw_draws") ? drygon_dget_is(res_k, res_v, res_n, "_hw_draws") : ((int[]){0}));
    _write_segments_pts = ((hardware) ? (_ex6) : (((int[]){0})));
    hw_pts[0] = drygon_bytes_len(_write_segments_pts);
    {
        int _write_segments_b;
        int _dyi200 = 0;
        while (_dyi200 < 0) {
            _write_segments_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi200];
                                    _dycp61_n = 0;
            hex_rgb__0(drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "material"));
            { int _write_segments_v; int _gi = 0;
                while (_gi < drygon_rl_n) { _write_segments_v = drygon_rl[_gi];
{
                    _dycp61[_dycp61_n] = (_write_segments_v * dim);
                    _dycp61_n = (_dycp61_n + 1);
                }
                _gi = _gi + 1; }
            }
            _write_segments_c[0] = _dycp61;
            _write_segments_r = ((drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "thickness") > 0.0035) ? drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "thickness") : 0.0035);
                        int _sw72 = drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "head");
            int _sw73 = drygon_dgeta_is(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, "tail");
h = _sw72;
            t = _sw73;
            _write_segments_k = seg_count(_write_segments_b_k, _write_segments_b_v, _write_segments_b_n, samples, step_ratio);
            for (_write_segments_j = (0 - 1); ((_write_segments_j + 1) < _write_segments_k); _write_segments_j = _write_segments_j) {
                _write_segments_j = _write_segments_j + 1;
                _write_segments_u = drygon_pdiv((double)(_write_segments_j), (double)((double)((_write_segments_k - 1))));
                _dylit44[0] = _dycp62;
                _dylit44[1] = _write_segments_c;
                _dylit44[2] = _write_segments_r;
                                                _dycp62_n = 0;
                for (_write_segments_d = 0; (_write_segments_d < 3); _write_segments_d += 1) {
                    _dycp62[_dycp62_n] = (h[_write_segments_d] + ((t[_write_segments_d] - h[_write_segments_d]) * _write_segments_u));
                    _dycp62_n = (_dycp62_n + 1);
                }
                _write_segments_pts.append(((int[]){_dycp62, _write_segments_c, _write_segments_r}));
            }
            _dyi200 = _dyi200 + 1;
        }
    }
    bones_pts = (drygon_bytes_len(_write_segments_pts) - hw_pts);
    if (links) {
                        _dycp63_n = 0;
        {
            double _write_segments_v;
            int _dyi202 = 0;
            while (_dyi202 < LINK_RGB_n) {
                _write_segments_v = LINK_RGB[_dyi202];
                _dycp63[_dycp63_n] = (_write_segments_v * dim);
                _dycp63_n = (_dycp63_n + 1);
                _dyi202 = _dyi202 + 1;
            }
        }
        _write_segments_pts.extend(link_points__0(res_k, res_v, res_n, LINK_RADIUS, 0.75, _dycp63));
    }
    jp = ((joints) ? (joint_points(res_k, res_v, res_n, step_ratio)) : (((int[]){0})));
    _write_segments_pts.extend(jp);
        { int* _lcp = socket_points(res_k, res_v, res_n); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) sp[_lci] = _lcp[_lci]; sp_n = drygon_rl_n; }
    _write_segments_pts.extend(sp);
    _write_segments_n = drygon_bytes_len(_write_segments_pts);
    if (1 > _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[0] = drygon_struct_pack("<i", _write_segments_n);
    _write_segments_out_n = 1;
            _dycp64_n = 0;
    {
        int _write_segments_p;
        int _dyi203 = 0;
        while (_dyi203 < _write_segments_pts_n) {
            _write_segments_p = _write_segments_pts[_dyi203];
            _dycp64[_dycp64_n] = drygon_struct_pack("<3f", _write_segments_p[0][0]);
            _dycp64_n = (_dycp64_n + 1);
            _dyi203 = _dyi203 + 1;
        }
    }
    if (_write_segments_out_n >= _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, _write_segments_out_n + 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[_write_segments_out_n] = drygon_join("", (char**)0, 0);
    _write_segments_out_n = _write_segments_out_n + 1;
            _dycp65_n = 0;
    {
        int _write_segments_p;
        int _dyi204 = 0;
        while (_dyi204 < _write_segments_pts_n) {
            _write_segments_p = _write_segments_pts[_dyi204];
            _dycp65[_dycp65_n] = drygon_struct_pack("<3f", _write_segments_p[1][0]);
            _dycp65_n = (_dycp65_n + 1);
            _dyi204 = _dyi204 + 1;
        }
    }
    if (_write_segments_out_n >= _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, _write_segments_out_n + 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[_write_segments_out_n] = drygon_join("", (char**)0, 0);
    _write_segments_out_n = _write_segments_out_n + 1;
            _dycp66_n = 0;
    {
        int _write_segments_p;
        int _dyi205 = 0;
        while (_dyi205 < _write_segments_pts_n) {
            _write_segments_p = _write_segments_pts[_dyi205];
            _dycp66[_dycp66_n] = drygon_struct_pack("<f", _write_segments_p[2]);
            _dycp66_n = (_dycp66_n + 1);
            _dyi205 = _dyi205 + 1;
        }
    }
    if (_write_segments_out_n >= _write_segments_out_cap) { _write_segments_out = (void*)drygon_slot_grow((void*)_write_segments_out, &_write_segments_out_cap, _write_segments_out_n + 1, (int)sizeof(*_write_segments_out)); }
    _write_segments_out[_write_segments_out_n] = drygon_join("", (char**)0, 0);
    _write_segments_out_n = _write_segments_out_n + 1;
        f = dg_open(path, "wb");
{
        dg_fdwrite(f, drygon_join("", (char**)0, 0));
    }
    dg_fdclose(f);
    _write_segments_stem = ((path.endswith(".bin")) ? (drygon_substr(path, 0, (- 4))) : (path));
    _dysq13_n = drygon_lslice_d(_dysq13, LINK_RGB, LINK_RGB_n, 0, 2147483647);
    _dysq14_n = drygon_lslice_d(_dysq14, SOCKET_RGB, SOCKET_RGB_n, 0, 2147483647);
    side_k[0] = "points";
    side_v[0] = itoa10(_write_segments_n);
    side_kk[0] = 0;
    side_k[1] = "bones";
    side_v[1] = itoa10(drygon_dgeta_is(res_k, res_v, res_n, "bones"));
    side_kk[1] = 0;
    side_k[2] = "seg_step_ratio";
    side_v[2] = ftoa(drygon_dbits(step_ratio));
    side_kk[2] = 1;
    side_k[3] = "hierarchy";
    side_v[3] = itoa10(drygon_dgeta_is(res_k, res_v, res_n, "hierarchy"));
    side_kk[3] = 0;
    side_k[4] = "cam_pos";
    side_v[4] = itoa10(meta.get("cam_pos"));
    side_kk[4] = 0;
    side_k[5] = "cam_target";
    side_v[5] = itoa10(meta.get("cam_target"));
    side_kk[5] = 0;
    side_k[6] = "fov_deg";
    side_v[6] = itoa10(meta.get("fov_deg"));
    side_kk[6] = 0;
    side_k[7] = "fighter_class";
    side_v[7] = itoa10(drygon_dget_is(res_k, res_v, res_n, "fighter_class"));
    side_kk[7] = 0;
    side_k[8] = "side";
    side_v[8] = itoa10(drygon_dget_is(res_k, res_v, res_n, "side"));
    side_kk[8] = 0;
    side_k[9] = "kind";
    side_v[9] = "skeleton-segments";
    side_kk[9] = 2;
    side_k[10] = "source";
    side_v[10] = itoa10(drygon_dgeta_is(res_k, res_v, res_n, "cloud"));
    side_kk[10] = 0;
    side_k[11] = "link_points";
    side_v[11] = itoa10(((links) ? (((void)link_points(res_k, res_v, res_n, LINK_RADIUS, 0.75, LINK_RGB, LINK_RGB_n), drygon_rl_n)) : (0)));
    side_kk[11] = 0;
    side_k[12] = "link_rgb";
    side_v[12] = itoa10(LINK_RGB);
    side_kk[12] = 0;
    side_k[13] = "link_radius";
    side_v[13] = itoa10(LINK_RADIUS);
    side_kk[13] = 0;
    side_k[14] = "hardware_points";
    side_v[14] = drygon_ilrepr(hw_pts, hw_pts_n);
    side_kk[14] = 0;
    side_k[15] = "joint_points";
    side_v[15] = itoa10(drygon_bytes_len(jp));
    side_kk[15] = 0;
    side_k[16] = "socket_points";
    side_v[16] = itoa10(sp_n);
    side_kk[16] = 0;
    side_k[17] = "socket_rgb";
    side_v[17] = itoa10(SOCKET_RGB);
    side_kk[17] = 0;
    side_k[18] = "joint_rgb";
    side_v[18] = itoa10(((joints) ? (JOINT_RGB) : (NULL)));
    side_kk[18] = 0;
    side_k[19] = "joint_axis_ratio";
    side_v[19] = itoa10(JOINT_AXIS_RATIO);
    side_kk[19] = 0;
    side_k[20] = "dim";
    side_v[20] = ftoa(drygon_dbits(dim));
    side_kk[20] = 1;
    side_n = 21;
        f = dg_open(str_concat(_write_segments_stem, ".json"), "w");
{
        drygon_json_dump_keys(side_k, side_v, side_n, f);
        dg_fdwrite(f, "\n");
    }
    dg_fdclose(f);
    return _write_segments_n;
}
double main(double argv) {
    if ((drygon_bytes_len(argv) < 2)) {
                char* _pra0 = drygon_splitlines(drygon_strip(__doc__))[0];
if (!pyx_pendq()) printf("%s\n", _pra0);
        printf("usage: build_bones.py <dump.bin> [--out FILE] [--seg FILE] [--links] [--hardware] [--joints]\n");
        printf("       [--seg-samples N] [--seg-step X] [--joint-cm N] [--bridge-cm N] [--bridge-near N]\n");
        printf("       [--sharp-near N] [--sharp-cos X] [--loose-bridge] [--dim X] [--cover X] [--quiet]\n");
        return 2;
    }
    cloud = argv[1];
    _main_out = NULL;
    seg = NULL;
    _main_links = 0;
    hardware = 0;
    _main_joints = 0;
    dim = 1.0;
    seg_samples = 2;
    seg_step = 0.75;
    joint_cm = 2.0;
    bridge_cm = 5.0;
    bridge_near_cm = 2.0;
    sharp_near_cm = 0.0;
    sharp_cos = 0.5;
    loose_tree = 0;
    cover = 2.0;
    quiet = 0;
    _main_i = 2;
    while ((_main_i < drygon_bytes_len(argv))) {
        _main_a = argv[_main_i];
        if ((((_main_a == "--out")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--out")))) {
            _main_out = argv[(_main_i + 1)];
            _main_i += 2;
        }
        else {
            if ((((_main_a == "--seg")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--seg")))) {
                seg = argv[(_main_i + 1)];
                _main_i += 2;
            }
            else {
                if ((((_main_a == "--seg-samples")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--seg-samples")))) {
                    seg_samples = argv[(_main_i + 1)];
                    _main_i += 2;
                }
                else {
                    if ((((_main_a == "--seg-step")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--seg-step")))) {
                        seg_step = (double)(argv[(_main_i + 1)]);
                        _main_i += 2;
                    }
                    else {
                        if ((_main_a == "--links")) {
                            _main_links = 1;
                            _main_i += 1;
                        }
                        else {
                            if ((_main_a == "--hardware")) {
                                hardware = 1;
                                _main_i += 1;
                            }
                            else {
                                if ((_main_a == "--joints")) {
                                    _main_joints = 1;
                                    _main_i += 1;
                                }
                                else {
                                    if ((((_main_a == "--dim")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--dim")))) {
                                        dim = (double)(argv[(_main_i + 1)]);
                                        _main_i += 2;
                                    }
                                    else {
                                        if ((((_main_a == "--joint-cm")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--joint-cm")))) {
                                            joint_cm = (double)(argv[(_main_i + 1)]);
                                            _main_i += 2;
                                        }
                                        else {
                                            if ((((_main_a == "--bridge-cm")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--bridge-cm")))) {
                                                bridge_cm = (double)(argv[(_main_i + 1)]);
                                                _main_i += 2;
                                            }
                                            else {
                                                if ((((_main_a == "--bridge-near")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--bridge-near")))) {
                                                    bridge_near_cm = (double)(argv[(_main_i + 1)]);
                                                    _main_i += 2;
                                                }
                                                else {
                                                    if ((((_main_a == "--sharp-near")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--sharp-near")))) {
                                                        sharp_near_cm = (double)(argv[(_main_i + 1)]);
                                                        _main_i += 2;
                                                    }
                                                    else {
                                                        if ((((_main_a == "--sharp-cos")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--sharp-cos")))) {
                                                            sharp_cos = (double)(argv[(_main_i + 1)]);
                                                            _main_i += 2;
                                                        }
                                                        else {
                                                            if ((_main_a == "--loose-bridge")) {
                                                                loose_tree = 1;
                                                                _main_i += 1;
                                                            }
                                                            else {
                                                                if ((((_main_a == "--cover")) ? (((_main_i + 1) < drygon_bytes_len(argv))) : ((_main_a == "--cover")))) {
                                                                    cover = (double)(argv[(_main_i + 1)]);
                                                                    _main_i += 2;
                                                                }
                                                                else {
                                                                    if ((_main_a == "--quiet")) {
                                                                        quiet = 1;
                                                                        _main_i += 1;
                                                                    }
                                                                    else {
                                                                        printf("%s\n", drygon_pfmt("build_bones: unknown argument %s", 0, _main_a, 0, 0, 0, 0, 0));
                                                                        return 2;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
        { int _drc = build__0(cloud, joint_cm, bridge_cm, bridge_near_cm, sharp_near_cm, sharp_cos, loose_tree); res_n = drygon_rdn; int _drl = 0;
        while (_drl < drygon_rdn) { res_k[_drl] = drygon_rdk[_drl]; res_v[_drl] = drygon_rdv[_drl]; _drl = _drl + 1; }
    }
    if ((!quiet)) {
        ok = report(res_k, res_v, res_n, cover);
    }
    else {
        ok = 1;
    }
    if (seg) {
                _main_meta_n = 0;
        _main_stem = ((cloud.endswith(".bin")) ? (drygon_substr(cloud, 0, (- 4))) : (cloud));
        if (drygon_fs_exists(str_concat(_main_stem, ".json"))) {
                        f = dg_open(str_concat(_main_stem, ".json"), "r");
{
                _main_meta = json.load(f);
            }
            dg_fdclose(f);
        }
        _main_n = write_segments__0(seg, res_k, res_v, res_n, _main_meta_k, _main_meta_v, _main_meta_n, seg_samples, seg_step, _main_links, hardware, _main_joints, dim);
        if ((!quiet)) {
                        counts_n = 0;
            {
                int _main_b;
                int _dyi206 = 0;
                while (_dyi206 < 0) {
                    _main_b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi206];
                    counts[counts_n] = seg_count((char**)0, (int**)0, 0, seg_samples, seg_step);
                    counts_n = (counts_n + 1);
                    _dyi206 = _dyi206 + 1;
                }
            }
            extra = "";
            if (hardware) {
                extra = str_concat(extra, drygon_pfmt(", plus %d hardware points", 0, drygon_bytes_len(drygon_dgeta_is(res_k, res_v, res_n, "_hw_draws")), 0, 0, 0, 0, 0));
            }
            if (_main_links) {
                extra = str_concat(extra, drygon_pfmt(", plus %d parent links", 0, ((void)link_points(res_k, res_v, res_n, LINK_RADIUS, 0.75, LINK_RGB, LINK_RGB_n), drygon_rl_n), 0, 0, 0, 0, 0));
            }
            if (_main_joints) {
                extra = str_concat(extra, drygon_pfmt(", plus %d joint markers and axis discs", 0, ((void)joint_points(res_k, res_v, res_n, seg_step), drygon_rl_n), 0, 0, 0, 0, 0));
            }
            extra = str_concat(extra, drygon_pfmt(", plus %d socket dots", 0, ((void)socket_points(res_k, res_v, res_n), drygon_rl_n), 0, 0, 0, 0, 0));
            printf("%s\n", drygon_pfmt("wrote %s (%d points: %d..%d per bone, spaced %.2f x its radius%s)", 2308, seg, drygon_dbits(_main_n), min(counts), max(counts), drygon_dbits(seg_step), (long)(extra)));
        }
    }
    if (_main_out) {
                        clean_n = 0;
        {
            char* k;
            int v;
                        int _dyi207 = 0;
            while (_dyi207 < res_n) {
                k = res_k[_dyi207];
                v = res_v[_dyi207];
                if ((!drygon_startswith(k, "_"))) {
                                        clean_n = drygon_dset_ds(clean_k, clean_v, clean_n, k, v);
                }
                _dyi207 = _dyi207 + 1;
            }
        }
                f = dg_open(_main_out, "w");
{
            drygon_json_dump_file(clean_k, clean_v, clean_n, "s", "i", f);
            dg_fdwrite(f, "\n");
        }
        dg_fdclose(f);
        if ((!quiet)) {
            printf("%s\n", drygon_pfmt("wrote %s", 0, _main_out, 0, 0, 0, 0, 0));
        }
    }
    return ((ok) ? (0) : (1));
}
int part_between(char** m_k, double* m_v, int m_n, int* owners, int owners_n) {
    if (1 > _find_bridges_c_cap) { _find_bridges_c = (void*)drygon_slot_grow((void*)_find_bridges_c, &_find_bridges_c_cap, 1, (int)sizeof(*_find_bridges_c)); }
    _find_bridges_c[0] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 0)), (double)(_find_bridges_cell)));
    if (2 > _find_bridges_c_cap) { _find_bridges_c = (void*)drygon_slot_grow((void*)_find_bridges_c, &_find_bridges_c_cap, 2, (int)sizeof(*_find_bridges_c)); }
    _find_bridges_c[1] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 1)), (double)(_find_bridges_cell)));
    if (3 > _find_bridges_c_cap) { _find_bridges_c = (void*)drygon_slot_grow((void*)_find_bridges_c, &_find_bridges_c_cap, 3, (int)sizeof(*_find_bridges_c)); }
    _find_bridges_c[2] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 2)), (double)(_find_bridges_cell)));
    _find_bridges_c_n = 3;
    _find_bridges_r2 = (_cap_part_between_near * _cap_part_between_near);
    for (_find_bridges_i = ((_find_bridges_c[drygon_lidx(0, _find_bridges_c_n)] - 1) - 1); ((_find_bridges_i + 1) < (_find_bridges_c[drygon_lidx(0, _find_bridges_c_n)] + 2)); _find_bridges_i = _find_bridges_i) {
        _find_bridges_i = _find_bridges_i + 1;
        for (_find_bridges_j = ((_find_bridges_c[drygon_lidx(1, _find_bridges_c_n)] - 1) - 1); ((_find_bridges_j + 1) < (_find_bridges_c[drygon_lidx(1, _find_bridges_c_n)] + 2)); _find_bridges_j = _find_bridges_j) {
            _find_bridges_j = _find_bridges_j + 1;
            for (_find_bridges_k = ((_find_bridges_c[drygon_lidx(2, _find_bridges_c_n)] - 1) - 1); ((_find_bridges_k + 1) < (_find_bridges_c[drygon_lidx(2, _find_bridges_c_n)] + 2)); _find_bridges_k = _find_bridges_k) {
                _find_bridges_k = _find_bridges_k + 1;
                {
                    char* q;
                    char* o;
                                        int _dyi208 = 0;
                    while (_dyi208 < 0) {
                        if ((!drygon_inlist_i(owners, owners_n, o))) {
                            continue;
                        }
                        if ((((drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 0) - q[0]), 2) + drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 1) - q[1]), 2)) + drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 2) - q[2]), 2)) <= _find_bridges_r2)) {
                            return 1;
                        }
                        _dyi208 = _dyi208 + 1;
                    }
                }
            }
        }
    }
    return 0;
}
int part_between__0(char** m_k, double* m_v, int m_n, int owners) {
    if (1 > _find_bridges_c_cap) { _find_bridges_c = (void*)drygon_slot_grow((void*)_find_bridges_c, &_find_bridges_c_cap, 1, (int)sizeof(*_find_bridges_c)); }
    _find_bridges_c[0] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 0)), (double)(_find_bridges_cell)));
    if (2 > _find_bridges_c_cap) { _find_bridges_c = (void*)drygon_slot_grow((void*)_find_bridges_c, &_find_bridges_c_cap, 2, (int)sizeof(*_find_bridges_c)); }
    _find_bridges_c[1] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 1)), (double)(_find_bridges_cell)));
    if (3 > _find_bridges_c_cap) { _find_bridges_c = (void*)drygon_slot_grow((void*)_find_bridges_c, &_find_bridges_c_cap, 3, (int)sizeof(*_find_bridges_c)); }
    _find_bridges_c[2] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 2)), (double)(_find_bridges_cell)));
    _find_bridges_c_n = 3;
    _find_bridges_r2 = (_cap_part_between_near * _cap_part_between_near);
    for (_find_bridges_i = ((_find_bridges_c[drygon_lidx(0, _find_bridges_c_n)] - 1) - 1); ((_find_bridges_i + 1) < (_find_bridges_c[drygon_lidx(0, _find_bridges_c_n)] + 2)); _find_bridges_i = _find_bridges_i) {
        _find_bridges_i = _find_bridges_i + 1;
        for (_find_bridges_j = ((_find_bridges_c[drygon_lidx(1, _find_bridges_c_n)] - 1) - 1); ((_find_bridges_j + 1) < (_find_bridges_c[drygon_lidx(1, _find_bridges_c_n)] + 2)); _find_bridges_j = _find_bridges_j) {
            _find_bridges_j = _find_bridges_j + 1;
            for (_find_bridges_k = ((_find_bridges_c[drygon_lidx(2, _find_bridges_c_n)] - 1) - 1); ((_find_bridges_k + 1) < (_find_bridges_c[drygon_lidx(2, _find_bridges_c_n)] + 2)); _find_bridges_k = _find_bridges_k) {
                _find_bridges_k = _find_bridges_k + 1;
                {
                    char* q;
                    char* o;
                                        int _dyi209 = 0;
                    while (_dyi209 < 0) {
                        if ((!0)) {
                            continue;
                        }
                        if ((((drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 0) - q[0]), 2) + drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 1) - q[1]), 2)) + drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 2) - q[2]), 2)) <= _find_bridges_r2)) {
                            return 1;
                        }
                        _dyi209 = _dyi209 + 1;
                    }
                }
            }
        }
    }
    return 0;
}
double part_touches_both(char** m_k, double* m_v, int m_n, double seg_a, double seg_b, int* owners, int owners_n, double reach, double ta, double tb) {
    _find_sharp_bridges_r2 = (reach * reach);
    if (1 > _find_sharp_bridges_c_cap) { _find_sharp_bridges_c = (void*)drygon_slot_grow((void*)_find_sharp_bridges_c, &_find_sharp_bridges_c_cap, 1, (int)sizeof(*_find_sharp_bridges_c)); }
    _find_sharp_bridges_c[0] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 0)), (double)(_find_sharp_bridges_cell)));
    if (2 > _find_sharp_bridges_c_cap) { _find_sharp_bridges_c = (void*)drygon_slot_grow((void*)_find_sharp_bridges_c, &_find_sharp_bridges_c_cap, 2, (int)sizeof(*_find_sharp_bridges_c)); }
    _find_sharp_bridges_c[1] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 1)), (double)(_find_sharp_bridges_cell)));
    if (3 > _find_sharp_bridges_c_cap) { _find_sharp_bridges_c = (void*)drygon_slot_grow((void*)_find_sharp_bridges_c, &_find_sharp_bridges_c_cap, 3, (int)sizeof(*_find_sharp_bridges_c)); }
    _find_sharp_bridges_c[2] = (int)drygon_m_floor(drygon_pdiv((double)(drygon_dgeta_ds(m_k, m_v, m_n, 2)), (double)(_find_sharp_bridges_cell)));
    _find_sharp_bridges_c_n = 3;
    span = ((int)drygon_m_ceil(drygon_pdiv((double)(reach), (double)(_find_sharp_bridges_cell))) + 1);
    for (_find_sharp_bridges_i = ((_find_sharp_bridges_c[drygon_lidx(0, _find_sharp_bridges_c_n)] - span) - 1); ((_find_sharp_bridges_i + 1) < ((_find_sharp_bridges_c[drygon_lidx(0, _find_sharp_bridges_c_n)] + span) + 1)); _find_sharp_bridges_i = _find_sharp_bridges_i) {
        _find_sharp_bridges_i = _find_sharp_bridges_i + 1;
        for (_find_sharp_bridges_j = ((_find_sharp_bridges_c[drygon_lidx(1, _find_sharp_bridges_c_n)] - span) - 1); ((_find_sharp_bridges_j + 1) < ((_find_sharp_bridges_c[drygon_lidx(1, _find_sharp_bridges_c_n)] + span) + 1)); _find_sharp_bridges_j = _find_sharp_bridges_j) {
            _find_sharp_bridges_j = _find_sharp_bridges_j + 1;
            for (_find_sharp_bridges_k = ((_find_sharp_bridges_c[drygon_lidx(2, _find_sharp_bridges_c_n)] - span) - 1); ((_find_sharp_bridges_k + 1) < ((_find_sharp_bridges_c[drygon_lidx(2, _find_sharp_bridges_c_n)] + span) + 1)); _find_sharp_bridges_k = _find_sharp_bridges_k) {
                _find_sharp_bridges_k = _find_sharp_bridges_k + 1;
                {
                    char* q;
                    char* o;
                                        int _dyi210 = 0;
                    while (_dyi210 < 0) {
                        if ((!drygon_inlist_i(owners, owners_n, o))) {
                            continue;
                        }
                        if ((((drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 0) - q[0]), 2) + drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 1) - q[1]), 2)) + drygon_powf((drygon_dgeta_ds(m_k, m_v, m_n, 2) - q[2]), 2)) > _find_sharp_bridges_r2)) {
                            continue;
                        }
                        if ((((point_seg__0(q, seg_a[0], (char**)0, (int**)0, 0) <= ta)) ? ((point_seg__0(q, seg_b[0], (char**)0, (int**)0, 0) <= tb)) : ((point_seg__0(q, seg_a[0], (char**)0, (int**)0, 0) <= ta)))) {
                            return 1;
                        }
                        _dyi210 = _dyi210 + 1;
                    }
                }
            }
        }
    }
    return 0;
}
int* end_dist(char** b_k, int* b_v, int b_n, double o) {
    "Nearest end of b to o's segment, and which end it is.";
    if (1 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 1, (int)sizeof(*_build_hierarchy_best)); }
    _build_hierarchy_best[0] = ftoa(drygon_dbits(1e9));
    if (2 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 2, (int)sizeof(*_build_hierarchy_best)); }
    _build_hierarchy_best[1] = "head";
    _build_hierarchy_best_t[0] = 0;
    _build_hierarchy_best_t[1] = 1;
    _build_hierarchy_best_n = 2;
    {
        char* _dyl211[2];
        _dyl211[0] = "head";
        _dyl211[1] = "tail";
        char* _build_hierarchy_e;
        int _dyi211 = 0;
        while (_dyi211 < 2) {
            _build_hierarchy_e = _dyl211[_dyi211];
            _build_hierarchy_d = point_seg__0(drygon_dgeta_is(_build_hierarchy_b_k, _build_hierarchy_b_v, _build_hierarchy_b_n, _build_hierarchy_e), drygon_dgeta_is(_build_hierarchy_o_k, _build_hierarchy_o_v, _build_hierarchy_o_n, "head"), (char**)0, (int**)0, 0);
            if ((_build_hierarchy_d < _build_hierarchy_best[drygon_lidx(0, _build_hierarchy_best_n)])) {
                if (1 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 1, (int)sizeof(*_build_hierarchy_best)); }
                _build_hierarchy_best[0] = ftoa(drygon_dbits(_build_hierarchy_d));
                if (2 > _build_hierarchy_best_cap) { _build_hierarchy_best = (void*)drygon_slot_grow((void*)_build_hierarchy_best, &_build_hierarchy_best_cap, 2, (int)sizeof(*_build_hierarchy_best)); }
                _build_hierarchy_best[1] = _build_hierarchy_e;
                _build_hierarchy_best_t[0] = 0;
                _build_hierarchy_best_t[1] = 1;
                _build_hierarchy_best_n = 2;
            }
            _dyi211 = _dyi211 + 1;
        }
    }
    drygon_rls_n = _build_hierarchy_best_n;
    int _drlc = 0;
    while (_drlc < _build_hierarchy_best_n) { drygon_rls[_drlc] = _build_hierarchy_best[_drlc]; _drlc = _drlc + 1; }
    return drygon_rls;
}
int _alsfn_loose_part_between(char** m_k, double* m_v, int m_n, int owners) {
    _cap_part_between_near = _als_loose_near;
    return part_between__0(m_k, m_v, m_n, owners);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_principal_axis_cols = _principal_axis_cols_buf; }
    {_principal_axis_v = _principal_axis_v_buf; }
    {_principal_axis_w = _principal_axis_w_buf; }
    {_closest_on_seg_ab = _closest_on_seg_ab_buf; }
    {_closest_on_seg_ap = _closest_on_seg_ap_buf; }
    {kids_g = kids_g_buf; }
    {_span_between_joints_a = _span_between_joints_a_buf; }
    {_span_between_joints_c = _span_between_joints_c_buf; }
    {_span_between_joints_best = _span_between_joints_best_buf; }
    {bones = bones_buf; }
    {head = head_buf; }
    {tail = tail_buf; }
    {mid = mid_buf; }
    {_group_depth_seen = _group_depth_seen_buf; }
    {_point_seg_ab = _point_seg_ab_buf; }
    {_point_seg_ap = _point_seg_ap_buf; }
    {_point_seg_q = _point_seg_q_buf; }
    {_find_bridges_contact_pairs = _find_bridges_contact_pairs_buf; }
    {_find_bridges_k = _find_bridges_k_buf; }
    {_find_bridges_ends = _find_bridges_ends_buf; }
    {_find_bridges_key = _find_bridges_key_buf; }
    {_find_bridges_out = _find_bridges_out_buf; }
    {_find_sharp_bridges_contact_pairs = _find_sharp_bridges_contact_pairs_buf; }
    {_find_sharp_bridges_k = _find_sharp_bridges_k_buf; }
    {_find_sharp_bridges_ends = _find_sharp_bridges_ends_buf; }
    {_find_sharp_bridges_key = _find_sharp_bridges_key_buf; }
    {_find_sharp_bridges_u = _find_sharp_bridges_u_buf; }
    {out_list = out_list_buf; }
    {__top_v = __top_v_buf; }
    {__top_w = __top_w_buf; }
    {_part_axes_cols = _part_axes_cols_buf; }
    {c2 = c2_buf; }
    {start = start_buf; }
    {_part_axes_ax = _part_axes_ax_buf; }
    {_type_joints_best = _type_joints_best_buf; }
    {r2s = r2s_buf; }
    {r3s = r3s_buf; }
    {_type_joints_d = _type_joints_d_buf; }
    {anchor = anchor_buf; }
    {_build_hierarchy_best = _build_hierarchy_best_buf; }
    {chain = chain_buf; }
    {_build_hierarchy_seen = _build_hierarchy_seen_buf; }
    {_find_joints_ends = _find_joints_ends_buf; }
    {_find_joints_out = _find_joints_out_buf; }
    {group = group_buf; }
    {LINK_RGB = LINK_RGB_buf; }
    {SOCKET_RGB = SOCKET_RGB_buf; }
    {_assign_hardware_segs = _assign_hardware_segs_buf; }
    {draws = draws_buf; }
    {owned = owned_buf; }
    {src = src_buf; }
    {dists = dists_buf; }
    {_assign_hardware_best = _assign_hardware_best_buf; }
    {_link_points_pts = _link_points_pts_buf; }
    {_joint_points_pts = _joint_points_pts_buf; }
    {_socket_points_pts = _socket_points_pts_buf; }
    {_write_segments_c = _write_segments_c_buf; }
    {_write_segments_out = _write_segments_out_buf; }
    {_find_bridges_c = _find_bridges_c_buf; }
    {_find_sharp_bridges_c = _find_sharp_bridges_c_buf; }
    {pts = pts_buf; }
    {rgb = rgb_buf; }
    {rad = rad_buf; }
    {_dycp0 = _dycp0_buf; }
    {v = v_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {d = d_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {_dycp6 = _dycp6_buf; }
    {_dycp7 = _dycp7_buf; }
    {_dycp8 = _dycp8_buf; }
    {_dycp9 = _dycp9_buf; }
    {_dycp10 = _dycp10_buf; }
    {_dycp11 = _dycp11_buf; }
    {_dycp12 = _dycp12_buf; }
    {_dycp13 = _dycp13_buf; }
    {hw_pts = hw_pts_buf; }
    {hw_part = hw_part_buf; }
    {_dycp14 = _dycp14_buf; }
    {_dycp15 = _dycp15_buf; }
    {m = m_buf; }
    {_dycp16 = _dycp16_buf; }
    {_dycp17 = _dycp17_buf; }
    {_dycp18 = _dycp18_buf; }
    {u = u_buf; }
    {_dycp19 = _dycp19_buf; }
    {contacts = contacts_buf; }
    {_part_axes_c = _part_axes_c_buf; }
    {_type_joints_flat = _type_joints_flat_buf; }
    {thin = thin_buf; }
    {across = across_buf; }
    {sp = sp_buf; }
    {pts_all = pts_all_buf; }
    {hw_draws = hw_draws_buf; }
    {hw_owner = hw_owner_buf; }
    {hw_src = hw_src_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_principal_axis_cols_th0 = _principal_axis_cols_th0_buf; }
    {_principal_axis_cols_th1 = _principal_axis_cols_th1_buf; }
    {_principal_axis_cols_th2 = _principal_axis_cols_th2_buf; }
    {_ex0 = _ex0_buf; }
    {_dysq0 = _dysq0_buf; }
    {_ex1 = _ex1_buf; }
    {_dgitems0 = _dgitems0_buf; }
    {_dysq1 = _dysq1_buf; }
    {_ex2 = _ex2_buf; }
    {_dylit22 = _dylit22_buf; }
    {_dylit23 = _dylit23_buf; }
    {_dgitems1 = _dgitems1_buf; }
    {_dysq2 = _dysq2_buf; }
    {_ex3 = _ex3_buf; }
    {_dysq3 = _dysq3_buf; }
    {_part_axes_cols_th0 = _part_axes_cols_th0_buf; }
    {_part_axes_cols_th1 = _part_axes_cols_th1_buf; }
    {_part_axes_cols_th2 = _part_axes_cols_th2_buf; }
    {_widest_gap_s = _widest_gap_s_buf; }
    {_dysq4 = _dysq4_buf; }
    {_dysq5 = _dysq5_buf; }
    {_type_joints_ps = _type_joints_ps_buf; }
    {_dysq6 = _dysq6_buf; }
    {_ex4 = _ex4_buf; }
    {_dysq7 = _dysq7_buf; }
    {_ex5 = _ex5_buf; }
    {_dylit33 = _dylit33_buf; }
    {_dylit34 = _dylit34_buf; }
    {_dysq8 = _dysq8_buf; }
    {_find_joints_members = _find_joints_members_buf; }
    {_dysq9 = _dysq9_buf; }
    {_dysq10 = _dysq10_buf; }
    {_dysq11 = _dysq11_buf; }
    {tops = tops_buf; }
    {_dysq12 = _dysq12_buf; }
    {_dylit40 = _dylit40_buf; }
    {_dylit41 = _dylit41_buf; }
    {_dysq13 = _dysq13_buf; }
    {_dysq14 = _dysq14_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "build_bones.py -- turn a dumped endoframe into the skeleton itself.\n\n`dump_endoframe.mjs` gives a point cloud and, per point, the bone member that\nemitted it: 206 members of the game's endoframe, each a bag of triangle\ncentroids. A bag of points is not a skeleton. A skeleton is a set of SEGMENTS --\na head, a tail, a length and a thickness -- and a joint graph over those ends.\n\nThis tool builds that, from the dump, with no new geometry invented:\n\n  * the axis of a member is the principal axis of its own points (power\n    iteration on the 3x3 covariance, 64 steps, deterministic start), so it is\n    the direction the member is actually long in;\n  * a bone's segment runs from the joint it hangs by to the joint its children\n    hang by: the frame's own joint where it shows one, and otherwise the bone's\n    own hanging end, which is the mount the frame builds for it;\n  * the thickness is the mean distance of the member's points from its axis;\n  * the joints are clusters of bone ends (head or tail) that meet within\n    --joint-cm, and the count beside each one is how many distinct bones meet\n    there; two ends further apart than that are still a joint when one of the\n    two bones' own parts sits in the gap between them (--bridge-cm);\n  * the hierarchy hangs every bone off a parent: the sidecar's group names give\n    the limb chain (torso -> upper -> fore -> hand, torso -> pelvis -> thigh ->\n    knee -> shin -> foot, torso -> neck -> head), a joint cluster decides which\n    bone of the parent group a bone hangs off, and a bone with no joint takes\n    the nearest bone that is already closer to the root;\n  * every point the frame did not label -- the hardware, 81.5% of the frame --\n    is given to the nearest bone segment, so each bone owns the collars, pins\n    and pistons that mount it;\n  * every joint is typed from its own parts: a part that runs along a bone is a\n    sleeve (pivot), a part that runs across the bones is an axle (hinge), a part\n    with no flat face is a ball -- and the three cuts between those are the\n    widest band no part measured, printed with the range on each side.\n\nUsage:\n\n    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin\n    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin --out /tmp/b.bones.json\n    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin --seg /tmp/b.seg.bin --links\n    python3 tools/skeleton-harness/build_bones.py /tmp/ib/frame.bin --seg /tmp/b.seg.bin --joints\n    python3 tools/skeleton-harness/build_bones.py /tmp/ib/both.side0.bin --quiet\n\nExit status: 0 when the skeleton was built and every member's points lie within\n--cover times the member's thickness of its own segment (a check the tool\nreports rather than assumes), 1 when the dump is unreadable or that test fails.\n\nStandard library only: no numpy, so the file runs anywhere the harness does.\n";
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    GROUP_PARENT_k[0] = "torso";
    GROUP_PARENT_v[0] = itoa10(NULL);
    GROUP_PARENT_kk[0] = 0;
    GROUP_PARENT_k[1] = "pelvis";
    GROUP_PARENT_v[1] = "torso";
    GROUP_PARENT_kk[1] = 2;
    GROUP_PARENT_k[2] = "neck";
    GROUP_PARENT_v[2] = "torso";
    GROUP_PARENT_kk[2] = 2;
    GROUP_PARENT_k[3] = "head";
    GROUP_PARENT_v[3] = "neck";
    GROUP_PARENT_kk[3] = 2;
    GROUP_PARENT_k[4] = "upper";
    GROUP_PARENT_v[4] = "torso";
    GROUP_PARENT_kk[4] = 2;
    GROUP_PARENT_k[5] = "fore";
    GROUP_PARENT_v[5] = "upper";
    GROUP_PARENT_kk[5] = 2;
    GROUP_PARENT_k[6] = "hand";
    GROUP_PARENT_v[6] = "fore";
    GROUP_PARENT_kk[6] = 2;
    GROUP_PARENT_k[7] = "thigh";
    GROUP_PARENT_v[7] = "pelvis";
    GROUP_PARENT_kk[7] = 2;
    GROUP_PARENT_k[8] = "knee";
    GROUP_PARENT_v[8] = "thigh";
    GROUP_PARENT_kk[8] = 2;
    GROUP_PARENT_k[9] = "shin";
    GROUP_PARENT_v[9] = "knee";
    GROUP_PARENT_kk[9] = 2;
    GROUP_PARENT_k[10] = "foot";
    GROUP_PARENT_v[10] = "shin";
    GROUP_PARENT_kk[10] = 2;
    GROUP_PARENT_n = 11;
    return out;
    drygon_rl_n = out_list_n;
    int _drlc = 0;
    while (_drlc < out_list_n) { drygon_rl[_drlc] = out_list[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = lam;
    drygon_rlK[1] = 2;
    drygon_rlL[1] = v_n;
    drygon_rlO[1] = drygon_rlXn;
    int _drlj1 = 0;
    while (_drlj1 < v_n) { drygon_rlX[drygon_rlXn + _drlj1] = v[_drlj1]; _drlj1 = _drlj1 + 1; }
    drygon_rlXn = drygon_rlXn + v_n;
    drygon_rl[1] = 0;
    return drygon_rl;
    if (1 > LINK_RGB_cap) { LINK_RGB = (void*)drygon_slot_grow((void*)LINK_RGB, &LINK_RGB_cap, 1, (int)sizeof(*LINK_RGB)); }
    LINK_RGB[0] = 1.0;
    if (2 > LINK_RGB_cap) { LINK_RGB = (void*)drygon_slot_grow((void*)LINK_RGB, &LINK_RGB_cap, 2, (int)sizeof(*LINK_RGB)); }
    LINK_RGB[1] = 0.45;
    if (3 > LINK_RGB_cap) { LINK_RGB = (void*)drygon_slot_grow((void*)LINK_RGB, &LINK_RGB_cap, 3, (int)sizeof(*LINK_RGB)); }
    LINK_RGB[2] = 0.15;
    LINK_RGB_n = 3;
    LINK_RADIUS = 0.015;
    JOINT_RGB_k[0] = "pivot";
    JOINT_RGB_v[0] = drygon_ilrepr(((int[]){0.10, 0.85, 1.00}), 3);
    JOINT_RGB_kk[0] = 0;
    JOINT_RGB_k[1] = "hinge";
    JOINT_RGB_v[1] = drygon_ilrepr(((int[]){1.00, 0.15, 0.85}), 3);
    JOINT_RGB_kk[1] = 0;
    JOINT_RGB_k[2] = "ball";
    JOINT_RGB_v[2] = drygon_ilrepr(((int[]){0.20, 1.00, 0.30}), 3);
    JOINT_RGB_kk[2] = 0;
    JOINT_RGB_n = 3;
    if (1 > SOCKET_RGB_cap) { SOCKET_RGB = (void*)drygon_slot_grow((void*)SOCKET_RGB, &SOCKET_RGB_cap, 1, (int)sizeof(*SOCKET_RGB)); }
    SOCKET_RGB[0] = 1.00;
    if (2 > SOCKET_RGB_cap) { SOCKET_RGB = (void*)drygon_slot_grow((void*)SOCKET_RGB, &SOCKET_RGB_cap, 2, (int)sizeof(*SOCKET_RGB)); }
    SOCKET_RGB[1] = 0.78;
    if (3 > SOCKET_RGB_cap) { SOCKET_RGB = (void*)drygon_slot_grow((void*)SOCKET_RGB, &SOCKET_RGB_cap, 3, (int)sizeof(*SOCKET_RGB)); }
    SOCKET_RGB[2] = 0.10;
    SOCKET_RGB_n = 3;
    JOINT_AXIS_RATIO = 1.5;
    JOINT_MIN_RADIUS = 0.006;
    if (drygon_streq(__name__, "__main__")) {
        sys_exit(main(sys_argv));
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
