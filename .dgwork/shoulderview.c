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

char* CLOUD;
char* BIN;
int W;
int H;
int n;
int pts;
int ids;
int i;
int h;
int t;
int k;
int j;
int bid;
int h2;
int t2;
int k2;
int at;
int c;
int cp;
int ct;
int fov;

int iterable_n;
int* iterable;

double u;
double ang;
double v;
double l;
double focal;
double z;
double sx;
double sy;

int LEFT_buf[DRYGON_SLOT_CAP]; static int * LEFT = LEFT_buf;
static int LEFT_cap = DRYGON_SLOT_CAP;
int LEFT_n;
int RIGHT_buf[DRYGON_SLOT_CAP]; static int * RIGHT = RIGHT_buf;
static int RIGHT_cap = DRYGON_SLOT_CAP;
int RIGHT_n;
int draw_buf[DRYGON_SLOT_CAP]; static int * draw = draw_buf;
static int draw_cap = DRYGON_SLOT_CAP;
int draw_n;
int draw_k0[DRYGON_SLOT_CAP];
int draw_k1[DRYGON_SLOT_CAP];
char* draw_s0[DRYGON_SLOT_CAP];
char* draw_s1[DRYGON_SLOT_CAP];
double col_buf[DRYGON_SLOT_CAP]; static double * col = col_buf;
static int col_cap = DRYGON_SLOT_CAP;
int col_n;
int buf_buf[DRYGON_SLOT_CAP]; static int * buf = buf_buf;
static int buf_cap = DRYGON_SLOT_CAP;
int buf_n;
double up_buf[DRYGON_SLOT_CAP]; static double * up = up_buf;
static int up_cap = DRYGON_SLOT_CAP;
int up_n;
double r_buf[DRYGON_SLOT_CAP]; static double * r = r_buf;
static int r_cap = DRYGON_SLOT_CAP;
int r_n;
double u_dl_buf[DRYGON_SLOT_CAP]; static double * u_dl = u_dl_buf;
static int u_dl_cap = DRYGON_SLOT_CAP;
int u_dl_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
double p_buf[DRYGON_SLOT_CAP]; static double * p = p_buf;
static int p_cap = DRYGON_SLOT_CAP;
int p_n;
double _dycp2_buf[DRYGON_SLOT_CAP]; static double * _dycp2 = _dycp2_buf;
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
double f_buf[DRYGON_SLOT_CAP]; static double * f = f_buf;
static int f_cap = DRYGON_SLOT_CAP;
int f_n;
int _dycp6_buf[DRYGON_SLOT_CAP]; static int * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
int _dycp7_buf[DRYGON_SLOT_CAP]; static int * _dycp7 = _dycp7_buf;
static int _dycp7_cap = DRYGON_SLOT_CAP;
int _dycp7_n;
double d_buf[DRYGON_SLOT_CAP]; static double * d = d_buf;
static int d_cap = DRYGON_SLOT_CAP;
int d_n;
double _dycp8_buf[DRYGON_SLOT_CAP]; static double * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
double _dycp9_buf[DRYGON_SLOT_CAP]; static double * _dycp9 = _dycp9_buf;
static int _dycp9_cap = DRYGON_SLOT_CAP;
int _dycp9_n;
double _dycp10_buf[DRYGON_SLOT_CAP]; static double * _dycp10 = _dycp10_buf;
static int _dycp10_cap = DRYGON_SLOT_CAP;
int _dycp10_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

int by_k[DRYGON_SLOT_CAP];
char* by_v[DRYGON_SLOT_CAP];
int by_n;
int by_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* b2_k[DRYGON_SLOT_CAP];
int b2_v[DRYGON_SLOT_CAP];
int b2_n;
int b2_kk[DRYGON_SLOT_CAP];
char* meta_k[DRYGON_SLOT_CAP];
int meta_v[DRYGON_SLOT_CAP];
int meta_n;
int meta_kk[DRYGON_SLOT_CAP];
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
int _dycp1_k[DRYGON_SLOT_CAP];
double _dycp1_v[DRYGON_SLOT_CAP];
int _dycp1_n;
int _dycp1_kk[DRYGON_SLOT_CAP];
int p_k[DRYGON_SLOT_CAP];
double p_v[DRYGON_SLOT_CAP];
int p_n;
int p_kk[DRYGON_SLOT_CAP];
int _dycp2_k[DRYGON_SLOT_CAP];
double _dycp2_v[DRYGON_SLOT_CAP];
int _dycp2_n;
int _dycp2_kk[DRYGON_SLOT_CAP];
int _dycp6_k[DRYGON_SLOT_CAP];
double _dycp6_v[DRYGON_SLOT_CAP];
int _dycp6_n;
int _dycp6_kk[DRYGON_SLOT_CAP];
int f_k[DRYGON_SLOT_CAP];
double f_v[DRYGON_SLOT_CAP];
int f_n;
int f_kk[DRYGON_SLOT_CAP];
int _dycp7_k[DRYGON_SLOT_CAP];
double _dycp7_v[DRYGON_SLOT_CAP];
int _dycp7_n;
int _dycp7_kk[DRYGON_SLOT_CAP];
int r_k[DRYGON_SLOT_CAP];
double r_v[DRYGON_SLOT_CAP];
int r_n;
int r_kk[DRYGON_SLOT_CAP];
int d_k[DRYGON_SLOT_CAP];
double d_v[DRYGON_SLOT_CAP];
int d_n;
int d_kk[DRYGON_SLOT_CAP];
int _dycp8_k[DRYGON_SLOT_CAP];
double _dycp8_v[DRYGON_SLOT_CAP];
int _dycp8_n;
int _dycp8_kk[DRYGON_SLOT_CAP];
int _dycp9_k[DRYGON_SLOT_CAP];
double _dycp9_v[DRYGON_SLOT_CAP];
int _dycp9_n;
int _dycp9_kk[DRYGON_SLOT_CAP];
int _dycp10_k[DRYGON_SLOT_CAP];
double _dycp10_v[DRYGON_SLOT_CAP];
int _dycp10_n;
int _dycp10_kk[DRYGON_SLOT_CAP];


double _dylit0[3];
double _dylit1[3];
int _dylit2[3];
int _dylit3[3];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {LEFT = LEFT_buf; }
    {RIGHT = RIGHT_buf; }
    {draw = draw_buf; }
    {col = col_buf; }
    {buf = buf_buf; }
    {up = up_buf; }
    {r = r_buf; }
    {u_dl = u_dl_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {p = p_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {f = f_buf; }
    {_dycp6 = _dycp6_buf; }
    {_dycp7 = _dycp7_buf; }
    {d = d_buf; }
    {_dycp8 = _dycp8_buf; }
    {_dycp9 = _dycp9_buf; }
    {_dycp10 = _dycp10_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Torso meshes in grey, the arm bones in colour, and an amber dot at the socket.\nAlso prints where the socket lands in pixels so a crop can be aimed at it.";
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLOUD = "/tmp/up/ib/both.side0.bin";
    BIN = "/tmp/up/ib/shoulderview.bin";
        W = 7680;
    H = 4320;
    res = bb.build(CLOUD, 2.0, 5.0, 2.0, 0.0, 0.5, 0);
    meta = json.load(dg_open(str_concat(drygon_substr(CLOUD, 0, (- 4)), ".json"), "r"));
    long long* _tup1 = (long long*)(bb.read_cloud(CLOUD));
    n = _tup1[0];
    pts = _tup1[1];
    ids = bb.read_bone_ids(str_concat(drygon_substr(CLOUD, 0, (- 4)), ".bone.bin"), n);
            by_n = 0;
    {
        int b;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi1];
                        by_n = drygon_dset_si(by_k, by_v, by_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi1 = _dyi1 + 1;
        }
    }
    if (1 > LEFT_cap) { LEFT = (void*)drygon_slot_grow((void*)LEFT, &LEFT_cap, 1, (int)sizeof(*LEFT)); }
    LEFT[0] = 87;
    if (2 > LEFT_cap) { LEFT = (void*)drygon_slot_grow((void*)LEFT, &LEFT_cap, 2, (int)sizeof(*LEFT)); }
    LEFT[1] = 88;
    if (3 > LEFT_cap) { LEFT = (void*)drygon_slot_grow((void*)LEFT, &LEFT_cap, 3, (int)sizeof(*LEFT)); }
    LEFT[2] = 89;
    LEFT_n = 3;
    if (1 > RIGHT_cap) { RIGHT = (void*)drygon_slot_grow((void*)RIGHT, &RIGHT_cap, 1, (int)sizeof(*RIGHT)); }
    RIGHT[0] = 117;
    if (2 > RIGHT_cap) { RIGHT = (void*)drygon_slot_grow((void*)RIGHT, &RIGHT_cap, 2, (int)sizeof(*RIGHT)); }
    RIGHT[1] = 118;
    if (3 > RIGHT_cap) { RIGHT = (void*)drygon_slot_grow((void*)RIGHT, &RIGHT_cap, 3, (int)sizeof(*RIGHT)); }
    RIGHT[2] = 119;
    RIGHT_n = 3;
        draw_n = 0;
    for (i = (0 - 1); ((i + 1) < n); i = i) {
        i = i + 1;
        b = ids[i];
        if ((b <= 0)) {
            continue;
        }
        if (((((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "torso") || (((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "pelvis") || (((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "neck"))) {
            if (1 > col_cap) { col = (void*)drygon_slot_grow((void*)col, &col_cap, 1, (int)sizeof(*col)); }
            col[0] = 0.62;
            if (2 > col_cap) { col = (void*)drygon_slot_grow((void*)col, &col_cap, 2, (int)sizeof(*col)); }
            col[1] = 0.65;
            if (3 > col_cap) { col = (void*)drygon_slot_grow((void*)col, &col_cap, 3, (int)sizeof(*col)); }
            col[2] = 0.70;
            col_n = 3;
        }
        else {
            if (1 > col_cap) { col = (void*)drygon_slot_grow((void*)col, &col_cap, 1, (int)sizeof(*col)); }
            col[0] = 0.224;
            if (2 > col_cap) { col = (void*)drygon_slot_grow((void*)col, &col_cap, 2, (int)sizeof(*col)); }
            col[1] = 0.259;
            if (3 > col_cap) { col = (void*)drygon_slot_grow((void*)col, &col_cap, 3, (int)sizeof(*col)); }
            col[2] = 0.302;
            col_n = 3;
        }
        _dylit0[0] = pts[i];
        _dylit0[1] = col;
        _dylit0[2] = 0.006;
        draw_k0[draw_n] = pts[i];
        draw_k1[draw_n] = col;
        draw[draw_n] = 0;
        draw_n = draw_n + 1;
    }
    {
        int b;
        int _dyi2 = 0;
        while (_dyi2 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi2];
            if ((!((drygon_dgeta_is(b_k, b_v, b_n, "group") == "torso") || (drygon_dgeta_is(b_k, b_v, b_n, "group") == "pelvis") || (drygon_dgeta_is(b_k, b_v, b_n, "group") == "neck")))) {
                continue;
            }
                        int _sw2 = drygon_dgeta_is(b_k, b_v, b_n, "head");
            int _sw3 = drygon_dgeta_is(b_k, b_v, b_n, "tail");
h = _sw2;
            t = _sw3;
            k = bb.seg_count(b, 2, 0.75);
            for (j = (0 - 1); ((j + 1) < k); j = j) {
                j = j + 1;
                u = drygon_pdiv((double)(j), (double)((double)((k - 1))));
                _dylit1[0] = _dycp0;
                _dylit1[1] = ((int[]){0.224, 0.259, 0.302});
                _dylit1[2] = 0.004;
                                                _dycp0_n = 0;
                for (d = 0; (d[0] < 3); d += 1) {
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (h[d] + ((t[d] - h[d]) * u));
                    _dycp0_n = (_dycp0_n + 1);
                }
                draw_k0[draw_n] = _dycp0;
                draw_k1[draw_n] = ((int[]){0.224, 0.259, 0.302});
                draw[draw_n] = 0;
                draw_n = draw_n + 1;
            }
            {
                int _dyt3_0[2];
                int _dyt3_1[2];
                _dyt3_0[0] = 87;
                _dyt3_1[0] = ((int[]){1.0, 0.45, 0.10});
                _dyt3_0[1] = 117;
                _dyt3_1[1] = ((int[]){0.15, 0.85, 1.0});
                int bid = 0;
                int col = 0;
                int bid;
                int col;
                                int _dyi3 = 0;
                while (_dyi3 < 2) {
                    TUPLE = _dyt3_0[_dyi3];
                    bid = _dyt3_0[_dyi3];
                    col = _dyt3_1[_dyi3];
                    b2 = drygon_dgeta_si(by_k, by_v, by_n, bid);
                                        int _sw4 = drygon_dgeta_is(b2_k, b2_v, b2_n, "head");
                    int _sw5 = drygon_dgeta_is(b2_k, b2_v, b2_n, "tail");
h2 = _sw4;
                    t2 = _sw5;
                    k2 = bb.seg_count(b2, 2, 0.75);
                    for (j = (0 - 1); ((j + 1) < k2); j = j) {
                        j = j + 1;
                        u = drygon_pdiv((double)(j), (double)((double)((k2 - 1))));
                        _dylit2[0] = _dycp1;
                        _dylit2[1] = col;
                        _dylit2[2] = ((drygon_dgeta_is(b2_k, b2_v, b2_n, "thickness") > 0.004) ? drygon_dgeta_is(b2_k, b2_v, b2_n, "thickness") : 0.004);
                                                                        _dycp1_n = 0;
                        for (d = 0; (d[0] < 3); d += 1) {
                            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (h2[d] + ((t2[d] - h2[d]) * u));
                            _dycp1_n = (_dycp1_n + 1);
                        }
                        draw_k0[draw_n] = _dycp1;
                        draw_k1[draw_n] = col;
                        draw[draw_n] = 0;
                        draw_n = draw_n + 1;
                    }
                    _dyi3 = _dyi3 + 1;
                }
            }
            break;
            _dyi2 = _dyi2 + 1;
        }
    }
    {
        int _dyl4[2];
        _dyl4[0] = 87;
        _dyl4[1] = 117;
        int bid;
        int _dyi4 = 0;
        while (_dyi4 < 2) {
            bid = _dyl4[_dyi4];
            b = drygon_dgeta_si(by_k, by_v, by_n, bid);
            at = ((drygon_dgeta_is(b_k, b_v, b_n, "attach")) ? (drygon_dgeta_is(b_k, b_v, b_n, "attach")) : ("head"));
            _dylit3[0] = drygon_dgeta_is(b_k, b_v, b_n, at);
            _dylit3[1] = ((int[]){1.0, 0.85, 0.10});
            _dylit3[2] = (((drygon_dgeta_is(b_k, b_v, b_n, "thickness") * 1.6) > 0.02) ? (drygon_dgeta_is(b_k, b_v, b_n, "thickness") * 1.6) : 0.02);
            draw_k0[draw_n] = drygon_dgeta_is(b_k, b_v, b_n, at);
            draw_k1[draw_n] = ((int[]){1.0, 0.85, 0.10});
            draw[draw_n] = 0;
            draw_n = draw_n + 1;
            for (k = (1 - 1); ((k + 1) < 9); k = k) {
                k = k + 1;
                ang = (k * 0.7853981634);
                                p_n = 0;
                for (d = 0; (d[0] < 3); d += 1) {
                    p[(p_n) < 0 ? p_n + (p_n) : (p_n)] = (((char*)(drygon_dgeta_is(b_k, b_v, b_n, at)))[d] + ((((d[0] == 1)) ? (0.045) : (0.0)) * (((d[0] == 1)) ? (1) : (0))));
                    p_n = (p_n + 1);
                }
            }
                                    _dycp2_n = 0;
            {
                int v;
                int _dyi5 = 0;
                while (_dyi5 < 0) {
                    v = drygon_dgeta_is(b_k, b_v, b_n, at)[_dyi5];
                    _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_round(v, 3);
                    _dycp2_n = (_dycp2_n + 1);
                    _dyi5 = _dyi5 + 1;
                }
            }
            {
                char* _rpf1 = drygon_flbegin();
                int _rpn1 = 0;
                while (_rpn1 < _dycp2_n) {
                    _rpf1 = drygon_fladd(_rpf1, _dycp2[_rpn1]);
                    _rpn1 = _rpn1 + 1;
                }
                _rpf1 = drygon_flend(_rpf1);
printf("%s %s\n", drygon_pfmt("socket bone %d at", 0, bid, 0, 0, 0, 0, 0), _rpf1);
            }
            _dyi4 = _dyi4 + 1;
        }
    }
    if (1 > buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, 1, (int)sizeof(*buf)); }
    buf[0] = drygon_struct_pack("<i", draw_n);
    buf_n = 1;
            _dycp3_n = 0;
    {
        int p = 0;
        int c = 0;
        char* p;
        char* c;
        char* r;
                int _dyi6 = 0;
        while (_dyi6 < draw_n) {
            p = draw_k0[_dyi6];
            c = draw_k1[_dyi6];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_struct_pack("<3f", p[0]);
            _dycp3_n = (_dycp3_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
            _dycp4_n = 0;
    {
        int p = 0;
        int c = 0;
        char* p;
        char* c;
        char* r;
                int _dyi7 = 0;
        while (_dyi7 < draw_n) {
            p = draw_k0[_dyi7];
            c = draw_k1[_dyi7];
            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = drygon_struct_pack("<3f", c[0]);
            _dycp4_n = (_dycp4_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
            _dycp5_n = 0;
    {
        int p = 0;
        int c = 0;
        char* p;
        char* c;
        char* r;
                int _dyi8 = 0;
        while (_dyi8 < draw_n) {
            p = draw_k0[_dyi8];
            c = draw_k1[_dyi8];
            _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = drygon_struct_pack("<f", r);
            _dycp5_n = (_dycp5_n + 1);
            _dyi8 = _dyi8 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
    drygon_fwrite_mode(BIN, "wb", drygon_join("", (char**)0, 0));
    json.dump(0, dg_open(str_concat(drygon_substr(BIN, 0, (- 4)), ".json"), "w"));
        char* _pra1 = BIN;
    int _pra2 = draw_n;
if (!pyx_pendq()) printf("wrote %s %d points\n", _pra1, _pra2);
        int _sw6 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_pos");
    int _sw7 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_target");
    int _sw8 = drygon_dgeta_is(meta_k, meta_v, meta_n, "fov_deg");
cp = _sw6;
    ct = _sw7;
    fov = _sw8;
        f_n = 0;
    for (k = 0; (k < 3); k += 1) {
        f[(f_n) < 0 ? f_n + (f_n) : (f_n)] = ((ct[k] - cp[k])) + 0.0;
        f_n = (f_n + 1);
    }
            _dycp6_n = 0;
    {
        double v;
        int _dyi9 = 0;
        while (_dyi9 < f_n) {
            v = f[_dyi9];
            _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = (v * v);
            _dycp6_n = (_dycp6_n + 1);
            _dyi9 = _dyi9 + 1;
        }
    }
    l = drygon_m_sqrt(drygon_sum_int(_dycp6, _dycp6_n));
    ;
        f_n = 0;
    {
        double v;
        int _dyi10 = 0;
        while (_dyi10 < f_n) {
            v = f[_dyi10];
            f[(f_n) < 0 ? f_n + (f_n) : (f_n)] = drygon_pdiv((double)(v), (double)(l));
            f_n = (f_n + 1);
            _dyi10 = _dyi10 + 1;
        }
    }
    if (1 > up_cap) { up = (void*)drygon_slot_grow((void*)up, &up_cap, 1, (int)sizeof(*up)); }
    up[0] = 0.0;
    if (2 > up_cap) { up = (void*)drygon_slot_grow((void*)up, &up_cap, 2, (int)sizeof(*up)); }
    up[1] = 1.0;
    if (3 > up_cap) { up = (void*)drygon_slot_grow((void*)up, &up_cap, 3, (int)sizeof(*up)); }
    up[2] = 0.0;
    up_n = 3;
    if (1 > r_cap) { r = (void*)drygon_slot_grow((void*)r, &r_cap, 1, (int)sizeof(*r)); }
    r[0] = ((f[drygon_lidx(1, f_n)] * up[drygon_lidx(2, up_n)]) - (f[drygon_lidx(2, f_n)] * up[drygon_lidx(1, up_n)]));
    if (2 > r_cap) { r = (void*)drygon_slot_grow((void*)r, &r_cap, 2, (int)sizeof(*r)); }
    r[1] = ((f[drygon_lidx(2, f_n)] * up[drygon_lidx(0, up_n)]) - (f[drygon_lidx(0, f_n)] * up[drygon_lidx(2, up_n)]));
    if (3 > r_cap) { r = (void*)drygon_slot_grow((void*)r, &r_cap, 3, (int)sizeof(*r)); }
    r[2] = ((f[drygon_lidx(0, f_n)] * up[drygon_lidx(1, up_n)]) - (f[drygon_lidx(1, f_n)] * up[drygon_lidx(0, up_n)]));
    r_n = 3;
            _dycp7_n = 0;
    {
        double v;
        int _dyi11 = 0;
        while (_dyi11 < r_n) {
            v = r[_dyi11];
            _dycp7[(_dycp7_n) < 0 ? _dycp7_n + (_dycp7_n) : (_dycp7_n)] = (v * v);
            _dycp7_n = (_dycp7_n + 1);
            _dyi11 = _dyi11 + 1;
        }
    }
    l = drygon_m_sqrt(drygon_sum_int(_dycp7, _dycp7_n));
    ;
        r_n = 0;
    {
        double v;
        int _dyi12 = 0;
        while (_dyi12 < r_n) {
            v = r[_dyi12];
            r[(r_n) < 0 ? r_n + (r_n) : (r_n)] = drygon_pdiv((double)(v), (double)(l));
            r_n = (r_n + 1);
            _dyi12 = _dyi12 + 1;
        }
    }
    if (1 > u_dl_cap) { u_dl = (void*)drygon_slot_grow((void*)u_dl, &u_dl_cap, 1, (int)sizeof(*u_dl)); }
    u_dl[0] = ((r[drygon_lidx(1, r_n)] * f[drygon_lidx(2, f_n)]) - (r[drygon_lidx(2, r_n)] * f[drygon_lidx(1, f_n)]));
    if (2 > u_dl_cap) { u_dl = (void*)drygon_slot_grow((void*)u_dl, &u_dl_cap, 2, (int)sizeof(*u_dl)); }
    u_dl[1] = ((r[drygon_lidx(2, r_n)] * f[drygon_lidx(0, f_n)]) - (r[drygon_lidx(0, r_n)] * f[drygon_lidx(2, f_n)]));
    if (3 > u_dl_cap) { u_dl = (void*)drygon_slot_grow((void*)u_dl, &u_dl_cap, 3, (int)sizeof(*u_dl)); }
    u_dl[2] = ((r[drygon_lidx(0, r_n)] * f[drygon_lidx(1, f_n)]) - (r[drygon_lidx(1, r_n)] * f[drygon_lidx(0, f_n)]));
    u_dl_n = 3;
    focal = drygon_pdiv((double)(drygon_pdiv((double)(H), (double)(2.0))), (double)(drygon_m_tan(drygon_pdiv((double)(drygon_m_radians(fov)), (double)(2.0)))));
    {
        int _dyl13[2];
        _dyl13[0] = 87;
        _dyl13[1] = 117;
        int bid;
        int _dyi13 = 0;
        while (_dyi13 < 2) {
            bid = _dyl13[_dyi13];
            p[0] = ((char*)(drygon_dgeta_si(by_k, by_v, by_n, bid)))[((((char*)(drygon_dgeta_si(by_k, by_v, by_n, bid)))["attach"]) ? (((char*)(drygon_dgeta_si(by_k, by_v, by_n, bid)))["attach"]) : ("head"))];
                        d_n = 0;
            for (k = 0; (k < 3); k += 1) {
                d[(d_n) < 0 ? d_n + (d_n) : (d_n)] = (p[(k) < 0 ? p_n + (k) : (k)] - cp[k]);
                d_n = (d_n + 1);
            }
                                    _dycp8_n = 0;
            for (k = 0; (k < 3); k += 1) {
                _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = (d[(k) < 0 ? d_n + (k) : (k)] * f[(k) < 0 ? f_n + (k) : (k)]);
                _dycp8_n = (_dycp8_n + 1);
            }
            z = drygon_sum_dbl(_dycp8, _dycp8_n);
                                    _dycp9_n = 0;
            for (k = 0; (k < 3); k += 1) {
                _dycp9[(_dycp9_n) < 0 ? _dycp9_n + (_dycp9_n) : (_dycp9_n)] = (d[(k) < 0 ? d_n + (k) : (k)] * r[(k) < 0 ? r_n + (k) : (k)]);
                _dycp9_n = (_dycp9_n + 1);
            }
            sx = (drygon_pdiv((double)(W), (double)(2.0)) + (drygon_pdiv((double)(drygon_sum_dbl(_dycp9, _dycp9_n)), (double)(z)) * focal));
                                    _dycp10_n = 0;
            for (k = 0; (k < 3); k += 1) {
                _dycp10[(_dycp10_n) < 0 ? _dycp10_n + (_dycp10_n) : (_dycp10_n)] = (d[(k) < 0 ? d_n + (k) : (k)] * u_dl[(k) < 0 ? u_dl_n + (k) : (k)]);
                _dycp10_n = (_dycp10_n + 1);
            }
            sy = (drygon_pdiv((double)(H), (double)(2.0)) - (drygon_pdiv((double)(drygon_sum_dbl(_dycp10, _dycp10_n)), (double)(z)) * focal));
            printf("%s\n", drygon_pfmt("socket bone %d at %.0f,%.0f", 20, bid, drygon_dbits(sx), drygon_dbits(sy), 0, 0, 0));
            _dyi13 = _dyi13 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
