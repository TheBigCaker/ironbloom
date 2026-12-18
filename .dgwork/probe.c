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

int drygon_rlK[DRYGON_SLOT_CAP]; int drygon_rlL[DRYGON_SLOT_CAP]; int drygon_rlO[DRYGON_SLOT_CAP]; int drygon_rlX[DRYGON_SLOT_CAP]; int drygon_rlXn;

char* drygon_rlD_k[DRYGON_SLOT_CAP]; int drygon_rlD_v[DRYGON_SLOT_CAP]; double drygon_rlD_d[DRYGON_SLOT_CAP]; char* drygon_rlD_s[DRYGON_SLOT_CAP]; int drygon_rlDn[DRYGON_SLOT_CAP]; int drygon_rlDo[DRYGON_SLOT_CAP]; int drygon_rlDc;

char* drygon_rls[DRYGON_SLOT_CAP]; int drygon_rls_n;

char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

char* CLOUD;
int bones;
int hw_pts;
int hw_owner;
int hw_part;
int joints;
int _nearest_c;
int i;
int p;
int o;
int gap;
int c;
int pid;
int lst;
int _;
int k;
int cov;
int best;
int l1;
int v1;
int l2;
int v2;
int l3;
int x;
int bid;
int q;

int iterable_n;
int* iterable;

double _nearest_d;
double d;
double n;
double nn;
double along;
double ln;

double _nearest_best_buf[DRYGON_SLOT_CAP]; static double * _nearest_best = _nearest_best_buf;
static int _nearest_best_cap = DRYGON_SLOT_CAP;
int _nearest_best_n;
void* rows_buf[DRYGON_SLOT_CAP]; static void* * rows = rows_buf;
static int rows_cap = DRYGON_SLOT_CAP;
int rows_n;
int owners_buf[DRYGON_SLOT_CAP]; static int * owners = owners_buf;
static int owners_cap = DRYGON_SLOT_CAP;
int owners_n;
int cols_buf[DRYGON_SLOT_CAP]; static int * cols = cols_buf;
static int cols_cap = DRYGON_SLOT_CAP;
int cols_n;
char* cols_lx[DRYGON_SLOT_CAP];
int cols_k0[DRYGON_SLOT_CAP];
int cols_k1[DRYGON_SLOT_CAP];
char* cols_s0[DRYGON_SLOT_CAP];
char* cols_s1[DRYGON_SLOT_CAP];
int c2_buf[DRYGON_SLOT_CAP]; static int * c2 = c2_buf;
static int c2_cap = DRYGON_SLOT_CAP;
int c2_n;
double start_buf[DRYGON_SLOT_CAP]; static double * start = start_buf;
static int start_cap = DRYGON_SLOT_CAP;
int start_n;
int disc_buf[DRYGON_SLOT_CAP]; static int * disc = disc_buf;
static int disc_cap = DRYGON_SLOT_CAP;
int disc_n;
int bare_buf[DRYGON_SLOT_CAP]; static int * bare = bare_buf;
static int bare_cap = DRYGON_SLOT_CAP;
int bare_n;
int tg_buf[DRYGON_SLOT_CAP]; static int * tg = tg_buf;
static int tg_cap = DRYGON_SLOT_CAP;
int tg_n;
char* _dycp0_buf[DRYGON_SLOT_CAP]; static char* * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int pts_buf[DRYGON_SLOT_CAP]; static int * pts = pts_buf;
static int pts_cap = DRYGON_SLOT_CAP;
int pts_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
double m_buf[DRYGON_SLOT_CAP]; static double * m = m_buf;
static int m_cap = DRYGON_SLOT_CAP;
int m_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int d3_buf[DRYGON_SLOT_CAP]; static int * d3 = d3_buf;
static int d3_cap = DRYGON_SLOT_CAP;
int d3_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
double _dycp4_buf[DRYGON_SLOT_CAP]; static double * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
char* _dycp5_buf[DRYGON_SLOT_CAP]; static char* * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
char* _dycp6_buf[DRYGON_SLOT_CAP]; static char* * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
char* _dycp7_buf[DRYGON_SLOT_CAP]; static char* * _dycp7 = _dycp7_buf;
static int _dycp7_cap = DRYGON_SLOT_CAP;
int _dycp7_n;
int _dycp8_buf[DRYGON_SLOT_CAP]; static int * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
int cols_th0_buf[DRYGON_SLOT_CAP]; static int * cols_th0 = cols_th0_buf;
static int cols_th0_cap = DRYGON_SLOT_CAP;
int cols_th0_n;
int cols_th1_buf[DRYGON_SLOT_CAP]; static int * cols_th1 = cols_th1_buf;
static int cols_th1_cap = DRYGON_SLOT_CAP;
int cols_th1_n;
int cols_th2_buf[DRYGON_SLOT_CAP]; static int * cols_th2 = cols_th2_buf;
static int cols_th2_cap = DRYGON_SLOT_CAP;
int cols_th2_n;
int _dysq1_buf[DRYGON_SLOT_CAP]; static int * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
char* _dysq1_lx[DRYGON_SLOT_CAP];
int _dysq1_k0[DRYGON_SLOT_CAP];
int _dysq1_k1[DRYGON_SLOT_CAP];
char* _dysq1_s0[DRYGON_SLOT_CAP];
char* _dysq1_s1[DRYGON_SLOT_CAP];
int _dysq2_buf[DRYGON_SLOT_CAP]; static int * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
char* _dysq2_lx[DRYGON_SLOT_CAP];
int _dysq2_k0[DRYGON_SLOT_CAP];
int _dysq2_k1[DRYGON_SLOT_CAP];
char* _dysq2_s0[DRYGON_SLOT_CAP];
char* _dysq2_s1[DRYGON_SLOT_CAP];
int _dysq3_buf[DRYGON_SLOT_CAP]; static int * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;
char* _dysq3_lx[DRYGON_SLOT_CAP];
int _dysq3_k0[DRYGON_SLOT_CAP];
int _dysq3_k1[DRYGON_SLOT_CAP];
char* _dysq3_s0[DRYGON_SLOT_CAP];
char* _dysq3_s1[DRYGON_SLOT_CAP];
int sizes_buf[DRYGON_SLOT_CAP]; static int * sizes = sizes_buf;
static int sizes_cap = DRYGON_SLOT_CAP;
int sizes_n;
int _dysq4_buf[DRYGON_SLOT_CAP]; static int * _dysq4 = _dysq4_buf;
static int _dysq4_cap = DRYGON_SLOT_CAP;
int _dysq4_n;

int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
int groups_k[DRYGON_SLOT_CAP];
int groups_v[DRYGON_SLOT_CAP];
int groups_n;
int groups_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* j_k[DRYGON_SLOT_CAP];
int j_v[DRYGON_SLOT_CAP];
int j_n;
int j_kk[DRYGON_SLOT_CAP];
char* r_k[DRYGON_SLOT_CAP];
int r_v[DRYGON_SLOT_CAP];
int r_n;
int r_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
char* _dycp0_k[DRYGON_SLOT_CAP];
char* _dycp0_v[DRYGON_SLOT_CAP];
int _dycp0_n;
int _dycp0_kk[DRYGON_SLOT_CAP];
int m_k[DRYGON_SLOT_CAP];
double m_v[DRYGON_SLOT_CAP];
int m_n;
int m_kk[DRYGON_SLOT_CAP];
int start_k[DRYGON_SLOT_CAP];
double start_v[DRYGON_SLOT_CAP];
int start_n;
int start_kk[DRYGON_SLOT_CAP];
int disc_k[DRYGON_SLOT_CAP];
double disc_v[DRYGON_SLOT_CAP];
int disc_n;
int disc_kk[DRYGON_SLOT_CAP];
int _dycp4_k[DRYGON_SLOT_CAP];
double _dycp4_v[DRYGON_SLOT_CAP];
int _dycp4_n;
int _dycp4_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
double _dylit1[2];

int* nearest(char** j_k, int* j_v, int j_n, double owners) {
    _nearest_c = drygon_dgeta_is(j_k, j_v, j_n, "at");
    if (1 > _nearest_best_cap) { _nearest_best = (void*)drygon_slot_grow((void*)_nearest_best, &_nearest_best_cap, 1, (int)sizeof(*_nearest_best)); }
    _nearest_best[0] = 1e9;
    if (2 > _nearest_best_cap) { _nearest_best = (void*)drygon_slot_grow((void*)_nearest_best, &_nearest_best_cap, 2, (int)sizeof(*_nearest_best)); }
    _nearest_best[1] = (NULL) + 0.0;
    if (3 > _nearest_best_cap) { _nearest_best = (void*)drygon_slot_grow((void*)_nearest_best, &_nearest_best_cap, 3, (int)sizeof(*_nearest_best)); }
    _nearest_best[2] = (NULL) + 0.0;
    _nearest_best_n = 3;
    {
        int p;
        int i;
        int _dyi1 = 0;
        while (_dyi1 < hw_pts_n) {
            i = _dyi1;
            p = hw_pts[_dyi1];
            if ((((owners != 0)) ? ((!drygon_inlist_i(owners, owners_n, hw_owner[i]))) : ((owners != 0)))) {
                continue;
            }
            _nearest_d = drygon_m_sqrt(((drygon_pow((p[0] - _nearest_c[0]), 2) + drygon_pow((p[1] - _nearest_c[1]), 2)) + drygon_pow((p[2] - _nearest_c[2]), 2)));
            if ((_nearest_d < _nearest_best[drygon_lidx(0, _nearest_best_n)])) {
                if (1 > _nearest_best_cap) { _nearest_best = (void*)drygon_slot_grow((void*)_nearest_best, &_nearest_best_cap, 1, (int)sizeof(*_nearest_best)); }
                _nearest_best[0] = _nearest_d;
                if (2 > _nearest_best_cap) { _nearest_best = (void*)drygon_slot_grow((void*)_nearest_best, &_nearest_best_cap, 2, (int)sizeof(*_nearest_best)); }
                _nearest_best[1] = (hw_owner[i]) + 0.0;
                if (3 > _nearest_best_cap) { _nearest_best = (void*)drygon_slot_grow((void*)_nearest_best, &_nearest_best_cap, 3, (int)sizeof(*_nearest_best)); }
                _nearest_best[2] = (((hw_part) ? (hw_part[i]) : (NULL))) + 0.0;
                _nearest_best_n = 3;
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    drygon_rl_n = _nearest_best_n;
    int _drlc = 0;
    while (_drlc < _nearest_best_n) { drygon_rl[_drlc] = _nearest_best[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_nearest_best = _nearest_best_buf; }
    {rows = rows_buf; }
    {owners = owners_buf; }
    {cols = cols_buf; }
    {c2 = c2_buf; }
    {start = start_buf; }
    {disc = disc_buf; }
    {bare = bare_buf; }
    {tg = tg_buf; }
    {_dycp0 = _dycp0_buf; }
    {pts = pts_buf; }
    {_dycp1 = _dycp1_buf; }
    {m = m_buf; }
    {_dycp2 = _dycp2_buf; }
    {d3 = d3_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {_dycp6 = _dycp6_buf; }
    {_dycp7 = _dycp7_buf; }
    {_dycp8 = _dycp8_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Measure why joints come out bare, and where the shape numbers fall.";
    /* import */
    /* import */
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLOUD = "/tmp/up/ib/frame.bin";
    res = bb.build(CLOUD, 2.0, 5.0, 2.0, 0.0, 0.5, 0);
    bones = drygon_dgeta_is(res_k, res_v, res_n, "members");
            byid_n = 0;
    {
        int b;
        int _dyi2 = 0;
        while (_dyi2 < bones_n) {
            b = bones[_dyi2];
                        byid_n = drygon_dset_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi2 = _dyi2 + 1;
        }
    }
        int _sw1 = drygon_dgeta_is(res_k, res_v, res_n, "_hw_pts");
    int _sw2 = drygon_dgeta_is(res_k, res_v, res_n, "_hw_owner");
    int _sw3 = drygon_dgeta_is(res_k, res_v, res_n, "_hw_part");
hw_pts = _sw1;
    hw_owner = _sw2;
    hw_part = _sw3;
    joints = drygon_dgeta_is(res_k, res_v, res_n, "joints");
        int _pra1 = drygon_bytes_len(joints);
if (!pyx_pendq()) printf("joints %d\n", _pra1);
        bare_n = 0;
    {
        int j;
        int _dyi3 = 0;
        while (_dyi3 < joints_n) {
            j = joints[_dyi3];
            if ((drygon_dgeta_is(j_k, j_v, j_n, "type") == "bare")) {
                bare[(bare_n) < 0 ? bare_n + (bare_n) : (bare_n)] = j;
                bare_n = (bare_n + 1);
            }
            _dyi3 = _dyi3 + 1;
        }
    }
        int _pra1 = bare_n;
if (!pyx_pendq()) printf("bare %d\n", _pra1);
    printf("
bare joints: nearest owned part point, and its owner\n");
    _dysq0_n = drygon_lslice_i(_dysq0, bare, bare_n, 0, 2147483647);
    _dysq0_n = drygon_sort_i(_dysq0, _dysq0_n);
    {
        int j;
        int _dyi4 = 0;
        while (_dyi4 < _dysq0_n) {
            j = _dysq0[_dyi4];
            int* _tup4 = nearest(j_k, j_v, j_n, set(drygon_dgeta_is(j_k, j_v, j_n, "bones")));
            d = _tup4[0];
            o = _tup4[1];
            p = _tup4[2];
                        tg_n = 0;
            {
                int b;
                int _dyi5 = 0;
                while (_dyi5 < 0) {
                    b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi5];
                    tg[(tg_n) < 0 ? tg_n + (tg_n) : (tg_n)] = ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, b)))["thickness"];
                    tg_n = (tg_n + 1);
                    _dyi5 = _dyi5 + 1;
                }
            }
            gap = drygon_dget_is(j_k, j_v, j_n, "gap");
                                    _dycp0_n = 0;
            {
                int b;
                int _dyi6 = 0;
                while (_dyi6 < 0) {
                    b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi6];
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_drepr_is(b_k, b_v, b_n);
                    _dycp0_n = (_dycp0_n + 1);
                    _dyi6 = _dyi6 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("  %-6s bones %-14s gap %-6s thick %.3f/%.3f  near owned %.3f (bone %s part %s)  near any %.3f", 40, drygon_dget_is(j_k, j_v, j_n, "kind"), (long)(drygon_join(" ", _dycp0, _dycp0_n)), (long)((((gap != 0)) ? (drygon_pfmt("%.3f", 0, gap, 0, 0, 0, 0, 0)) : ("-"))), tg[drygon_lidx(0, tg_n)], tg[drygon_lidx(1, tg_n)], d));
            _dyi4 = _dyi4 + 1;
        }
    }
        rows_n = 0;
    {
        int j;
        int _dyi7 = 0;
        while (_dyi7 < joints_n) {
            j = joints[_dyi7];
            c = drygon_dgeta_is(j_k, j_v, j_n, "at");
            owners[0] = set(drygon_dgeta_is(j_k, j_v, j_n, "bones"));
                        groups_n = 0;
            {
                int p;
                int i;
                int _dyi8 = 0;
                while (_dyi8 < hw_pts_n) {
                    i = _dyi8;
                    p = hw_pts[_dyi8];
                    if ((!drygon_inlist_i(owners, owners_n, hw_owner[i]))) {
                        continue;
                    }
                    d = drygon_m_sqrt(((drygon_pow((p[0] - c[0]), 2) + drygon_pow((p[1] - c[1]), 2)) + drygon_pow((p[2] - c[2]), 2)));
                    if ((d > 0.03)) {
                        continue;
                    }
                    _dylit1[0] = p;
                    _dylit1[1] = d;
                    ((void)0);
                    _dyi8 = _dyi8 + 1;
                }
            }
            {
                int pid;
                int lst;
                                int _dyi9 = 0;
                while (_dyi9 < groups_n) {
                    pid = groups_k[_dyi9];
                    lst = groups_v[_dyi9];
                    if ((drygon_bytes_len(lst) < 4)) {
                        continue;
                    }
                                        pts_n = 0;
                    {
                        char* p;
                        char* _;
                                                int _dyi10 = 0;
                        while (_dyi10 < lst_n) {
                            TUPLE = lst[_dyi10];
                            pts[(pts_n) < 0 ? pts_n + (pts_n) : (pts_n)] = p;
                            pts_n = (pts_n + 1);
                            _dyi10 = _dyi10 + 1;
                        }
                    }
                    n = (double)(pts_n);
                                        m_n = 0;
                    for (k = 0; (k < 3); k += 1) {
                                                _dycp1_n = 0;
                        {
                            int p;
                            int _dyi11 = 0;
                            while (_dyi11 < pts_n) {
                                p = pts[_dyi11];
                                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = p[k];
                                _dycp1_n = (_dycp1_n + 1);
                                _dyi11 = _dyi11 + 1;
                            }
                        }
                        m[(m_n) < 0 ? m_n + (m_n) : (m_n)] = drygon_pdiv((double)(drygon_sum_int(_dycp1, _dycp1_n)), (double)(n));
                        m_n = (m_n + 1);
                    }
                    cov = bb._cov(pts, m);
                                        cols[0] = 0;
                    cols_lx[0] = "(, , )";
                    cols_k0[0] = cov[0];
                    cols_k1[0] = cov[1];
                    cols[1] = 0;
                    cols_lx[1] = "(, , )";
                    cols_k0[1] = cov[1];
                    cols_k1[1] = cov[3];
                    cols[2] = 0;
                    cols_lx[2] = "(, , )";
                    cols_k0[2] = cov[2];
                    cols_k1[2] = cov[4];
                    cols_th0_n = 3;
                    cols_th0[0] = cov[0];
                    cols_th0[1] = cov[1];
                    cols_th0[2] = cov[2];
                    cols[0] = (int)cols_th0;
                    cols_th1_n = 3;
                    cols_th1[0] = cov[1];
                    cols_th1[1] = cov[3];
                    cols_th1[2] = cov[4];
                    cols[1] = (int)cols_th1;
                    cols_th2_n = 3;
                    cols_th2[0] = cov[2];
                    cols_th2[1] = cov[4];
                    cols_th2[2] = cov[5];
                    cols[2] = (int)cols_th2;
                    cols_n = 3;
                    best = ((range(3) > key) ? range(3) : key);
                    long long* _tup5 = (long long*)(bb._top(cov, cols[(best) < 0 ? cols_n + (best) : (best)]));
                    l1 = _tup5[0];
                    v1 = _tup5[1];
                    if (1 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 1, (int)sizeof(*c2)); }
                    c2[0] = (cov[0] - ((l1 * v1[0]) * v1[0]));
                    if (2 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 2, (int)sizeof(*c2)); }
                    c2[1] = (cov[1] - ((l1 * v1[0]) * v1[1]));
                    if (3 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 3, (int)sizeof(*c2)); }
                    c2[2] = (cov[2] - ((l1 * v1[0]) * v1[2]));
                    if (4 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 4, (int)sizeof(*c2)); }
                    c2[3] = (cov[3] - ((l1 * v1[1]) * v1[1]));
                    if (5 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 5, (int)sizeof(*c2)); }
                    c2[4] = (cov[4] - ((l1 * v1[1]) * v1[2]));
                    if (6 > c2_cap) { c2 = (void*)drygon_slot_grow((void*)c2, &c2_cap, 6, (int)sizeof(*c2)); }
                    c2[5] = (cov[5] - ((l1 * v1[2]) * v1[2]));
                    c2_n = 6;
                    if (1 > start_cap) { start = (void*)drygon_slot_grow((void*)start, &start_cap, 1, (int)sizeof(*start)); }
                    start[0] = 0.0;
                    if (2 > start_cap) { start = (void*)drygon_slot_grow((void*)start, &start_cap, 2, (int)sizeof(*start)); }
                    start[1] = 0.0;
                    if (3 > start_cap) { start = (void*)drygon_slot_grow((void*)start, &start_cap, 3, (int)sizeof(*start)); }
                    start[2] = 0.0;
                    start_n = 3;
                    k = ((range(3) < key) ? range(3) : key);
                    start[(k) < 0 ? start_n + (k) : (k)] = 1.0;
                    long long* _tup6 = (long long*)(bb._top(c2, start));
                    l2 = _tup6[0];
                    v2 = _tup6[1];
                    l3 = ((0.0 > ((((cov[0] + cov[3]) + cov[5]) - l1) - l2)) ? 0.0 : ((((cov[0] + cov[3]) + cov[5]) - l1) - l2));
                    if (1 > disc_cap) { disc = (void*)drygon_slot_grow((void*)disc, &disc_cap, 1, (int)sizeof(*disc)); }
                    disc[0] = ((v1[1] * v2[2]) - (v1[2] * v2[1]));
                    if (2 > disc_cap) { disc = (void*)drygon_slot_grow((void*)disc, &disc_cap, 2, (int)sizeof(*disc)); }
                    disc[1] = ((v1[2] * v2[0]) - (v1[0] * v2[2]));
                    if (3 > disc_cap) { disc = (void*)drygon_slot_grow((void*)disc, &disc_cap, 3, (int)sizeof(*disc)); }
                    disc[2] = ((v1[0] * v2[1]) - (v1[1] * v2[0]));
                    disc_n = 3;
                                                            _dycp2_n = 0;
                    {
                        int x;
                        int _dyi12 = 0;
                        while (_dyi12 < disc_n) {
                            x = disc[_dyi12];
                            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (x * x);
                            _dycp2_n = (_dycp2_n + 1);
                            _dyi12 = _dyi12 + 1;
                        }
                    }
                    nn = ((drygon_m_sqrt(drygon_sum_int(_dycp2, _dycp2_n))) ? ((double)(drygon_m_sqrt(drygon_sum_int(_dycp2, _dycp2_n)))) : ((double)(1.0)));
                                        disc_n = 0;
                    {
                        int x;
                        int _dyi13 = 0;
                        while (_dyi13 < disc_n) {
                            x = disc[_dyi13];
                            disc[(disc_n) < 0 ? disc_n + (disc_n) : (disc_n)] = drygon_pdiv((double)(x), (double)(nn));
                            disc_n = (disc_n + 1);
                            _dyi13 = _dyi13 + 1;
                        }
                    }
                    along = 0.0;
                    {
                        int bid;
                        int _dyi14 = 0;
                        while (_dyi14 < owners_n) {
                            bid = owners[_dyi14];
                            b = drygon_dgeta_si(byid_k, byid_v, byid_n, bid);
                                                        d3_n = 0;
                            for (q = 0; (q < 3); q += 1) {
                                d3[(d3_n) < 0 ? d3_n + (d3_n) : (d3_n)] = (((char*)(drygon_dgeta_is(b_k, b_v, b_n, "tail")))[q] - ((char*)(drygon_dgeta_is(b_k, b_v, b_n, "head")))[q]);
                                d3_n = (d3_n + 1);
                            }
                                                                                    _dycp3_n = 0;
                            {
                                int x;
                                int _dyi15 = 0;
                                while (_dyi15 < d3_n) {
                                    x = d3[_dyi15];
                                    _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = (x * x);
                                    _dycp3_n = (_dycp3_n + 1);
                                    _dyi15 = _dyi15 + 1;
                                }
                            }
                            ln = ((drygon_m_sqrt(drygon_sum_int(_dycp3, _dycp3_n))) ? ((double)(drygon_m_sqrt(drygon_sum_int(_dycp3, _dycp3_n)))) : ((double)(1.0)));
                                                                                    _dycp4_n = 0;
                            for (q = 0; (q < 3); q += 1) {
                                _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = ((disc[(q) < 0 ? disc_n + (q) : (q)] * d3[(q) < 0 ? d3_n + (q) : (q)])) + 0.0;
                                _dycp4_n = (_dycp4_n + 1);
                            }
                            along = ((along > ((drygon_pdiv((double)(drygon_sum_dbl(_dycp4, _dycp4_n)), (double)(ln))) < 0.0 ? 0.0 - (drygon_pdiv((double)(drygon_sum_dbl(_dycp4, _dycp4_n)), (double)(ln))) : (drygon_pdiv((double)(drygon_sum_dbl(_dycp4, _dycp4_n)), (double)(ln))))) ? along : ((drygon_pdiv((double)(drygon_sum_dbl(_dycp4, _dycp4_n)), (double)(ln))) < 0.0 ? 0.0 - (drygon_pdiv((double)(drygon_sum_dbl(_dycp4, _dycp4_n)), (double)(ln))) : (drygon_pdiv((double)(drygon_sum_dbl(_dycp4, _dycp4_n)), (double)(ln)))));
                            _dyi14 = _dyi14 + 1;
                        }
                    }
                    if (rows_n >= rows_cap) { rows = (void*)drygon_slot_grow((void*)rows, &rows_cap, rows_n + 1, (int)sizeof(*rows)); }
                    rows[rows_n] = drygon_dd_make(9);
                    drygon_dd_setk((char*)rows[rows_n], 0, "joint");
                    drygon_dd_setv((char*)rows[rows_n], 0, itoa10((long)(j)));
                    drygon_dd_setk((char*)rows[rows_n], 1, "pid");
                    drygon_dd_setv((char*)rows[rows_n], 1, itoa10((long)(pid)));
                    drygon_dd_setk((char*)rows[rows_n], 2, "n");
                    drygon_dd_setv((char*)rows[rows_n], 2, itoa10((long)(pts_n)));
                    drygon_dd_setk((char*)rows[rows_n], 3, "r2");
                    drygon_dd_setv((char*)rows[rows_n], 3, itoa10((long)((((l1 > 0)) ? (drygon_pdiv((double)(l2), (double)(l1))) : (0)))));
                    drygon_dd_setk((char*)rows[rows_n], 4, "r3");
                    drygon_dd_setv((char*)rows[rows_n], 4, itoa10((long)((((l1 > 0)) ? (drygon_pdiv((double)(l3), (double)(l1))) : (0)))));
                    drygon_dd_setk((char*)rows[rows_n], 5, "ax");
                    drygon_dd_setv((char*)rows[rows_n], 5, itoa10((long)(v1)));
                    drygon_dd_setk((char*)rows[rows_n], 6, "disc_ax");
                    drygon_dd_setv((char*)rows[rows_n], 6, itoa10((long)(disc)));
                    drygon_dd_setk((char*)rows[rows_n], 7, "along");
                    drygon_dd_setv((char*)rows[rows_n], 7, ftoa(drygon_dbits(along)));
                    drygon_dd_setk((char*)rows[rows_n], 8, "spread");
                    drygon_dd_setv((char*)rows[rows_n], 8, ftoa(drygon_dbits(drygon_m_sqrt(drygon_pdiv((double)(((l1 + l2) + l3)), (double)(3.0))))));
                    rows_n = rows_n + 1;
                    _dyi9 = _dyi9 + 1;
                }
            }
            _dyi7 = _dyi7 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("\nparts found in joints: %d (points>=4)", 0, rows_n, 0, 0, 0, 0, 0));
            _dycp5_n = 0;
    {
        int r;
        int _dyi16 = 0;
        while (_dyi16 < _dysq1_n) {
            r = _dysq1[_dyi16];
            _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = drygon_pfmt("%.2f", 0, drygon_dgeta_is(r_k, r_v, r_n, "r2"), 0, 0, 0, 0, 0);
            _dycp5_n = (_dycp5_n + 1);
            _dyi16 = _dyi16 + 1;
        }
    }
        char* _pra1 = drygon_join(" ", _dycp5, _dycp5_n);
if (!pyx_pendq()) printf("  l2/l1  (flat test):  %s\n", _pra1);
            _dycp6_n = 0;
    {
        int r;
        int _dyi17 = 0;
        while (_dyi17 < _dysq2_n) {
            r = _dysq2[_dyi17];
            _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = drygon_pfmt("%.2f", 0, drygon_dgeta_is(r_k, r_v, r_n, "r3"), 0, 0, 0, 0, 0);
            _dycp6_n = (_dycp6_n + 1);
            _dyi17 = _dyi17 + 1;
        }
    }
        char* _pra1 = drygon_join(" ", _dycp6, _dycp6_n);
if (!pyx_pendq()) printf("  l3/l1  (thin test):  %s\n", _pra1);
            _dycp7_n = 0;
    {
        int r;
        int _dyi18 = 0;
        while (_dyi18 < _dysq3_n) {
            r = _dysq3[_dyi18];
            _dycp7[(_dycp7_n) < 0 ? _dycp7_n + (_dycp7_n) : (_dycp7_n)] = drygon_pfmt("%.2f", 0, drygon_dgeta_is(r_k, r_v, r_n, "along"), 0, 0, 0, 0, 0);
            _dycp7_n = (_dycp7_n + 1);
            _dyi18 = _dyi18 + 1;
        }
    }
        char* _pra1 = drygon_join(" ", _dycp7, _dycp7_n);
if (!pyx_pendq()) printf("  along (pivot test):  %s\n", _pra1);
    sizes_n = drygon_lslice_i(sizes, _dycp8, _dycp8_n, 0, 2147483647);
    sizes_n = drygon_sort_i(sizes, sizes_n);
    _dysq4_n = drygon_lslice_i(_dysq4, _dycp8, _dycp8_n, 0, 2147483647);
    _dysq4_n = drygon_sort_i(_dysq4, _dysq4_n);
            _dycp8_n = 0;
    {
        int r;
        int _dyi19 = 0;
        while (_dyi19 < rows_n) {
            r = rows[_dyi19];
            _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = drygon_dgeta_is(r_k, r_v, r_n, "n");
            _dycp8_n = (_dycp8_n + 1);
            _dyi19 = _dyi19 + 1;
        }
    }
        printf("%s\n", drygon_pfmt("  part points: min %d p10 %d p50 %d p90 %d max %d", 0, sizes[drygon_lidx(0, sizes_n)], sizes[drygon_lidx(drygon_floordiv(sizes_n, 10), sizes_n)], sizes[drygon_lidx(drygon_floordiv(sizes_n, 2), sizes_n)], sizes[drygon_lidx((int)((sizes_n * 0.9)), sizes_n)], sizes[sizes_n + (- 1)], 0));
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
