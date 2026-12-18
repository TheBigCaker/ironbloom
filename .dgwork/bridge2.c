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

int Counter(void) { return 0; }
char* raw;
int n;
double* flat;
int i;
double* ids;
int bones;
int contacts;
int _seg_dist_k;
int c;
int l2;
int _seg_dist_t;
int p;
int _;
int r2;
int cx;
int cy;
int cz;
int _hw_near_i;
int _hw_near_j;
int _hw_near_k;
int q;
int o;
int ends;
int x;
int y;
int _depth_dd;
int g;
int own;
int k;
int a;
int dd;
int t;
int root;
int pg;
char* e;
int bid;
int pool;
char* kind;
int jl;

int iterable_n;
int* iterable;

double CELL;
double maxcm;
double nearcm;

int owner_buf[DRYGON_SLOT_CAP]; static int * owner = owner_buf;
static int owner_cap = DRYGON_SLOT_CAP;
int owner_n;
int k_dl_buf[DRYGON_SLOT_CAP]; static int * k_dl = k_dl_buf;
static int k_dl_cap = DRYGON_SLOT_CAP;
int k_dl_n;
int contact_pairs_buf[DRYGON_SLOT_CAP]; static int * contact_pairs = contact_pairs_buf;
static int contact_pairs_cap = DRYGON_SLOT_CAP;
int contact_pairs_n;
int seen_buf[DRYGON_SLOT_CAP]; static int * seen = seen_buf;
static int seen_cap = DRYGON_SLOT_CAP;
int seen_n;
int key_buf[DRYGON_SLOT_CAP]; static int * key = key_buf;
static int key_cap = DRYGON_SLOT_CAP;
int key_n;
int anchor_buf[DRYGON_SLOT_CAP]; static int * anchor = anchor_buf;
static int anchor_cap = DRYGON_SLOT_CAP;
int anchor_n;
int pts_buf[DRYGON_SLOT_CAP]; static int * pts = pts_buf;
static int pts_cap = DRYGON_SLOT_CAP;
int pts_n;
int hw_buf[DRYGON_SLOT_CAP]; static int * hw = hw_buf;
static int hw_cap = DRYGON_SLOT_CAP;
int hw_n;
int ab_buf[DRYGON_SLOT_CAP]; static int * ab = ab_buf;
static int ab_cap = DRYGON_SLOT_CAP;
int ab_n;
int ap_buf[DRYGON_SLOT_CAP]; static int * ap = ap_buf;
static int ap_cap = DRYGON_SLOT_CAP;
int ap_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
double m_buf[DRYGON_SLOT_CAP]; static double * m = m_buf;
static int m_cap = DRYGON_SLOT_CAP;
int m_n;
int mem_buf[DRYGON_SLOT_CAP]; static int * mem = mem_buf;
static int mem_cap = DRYGON_SLOT_CAP;
int mem_n;
double _dycp5_buf[DRYGON_SLOT_CAP]; static double * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
int same_buf[DRYGON_SLOT_CAP]; static int * same = same_buf;
static int same_cap = DRYGON_SLOT_CAP;
int same_n;
int plinked_buf[DRYGON_SLOT_CAP]; static int * plinked = plinked_buf;
static int plinked_cap = DRYGON_SLOT_CAP;
int plinked_n;
int slinked_buf[DRYGON_SLOT_CAP]; static int * slinked = slinked_buf;
static int slinked_cap = DRYGON_SLOT_CAP;
int slinked_n;
double _dycp6_buf[DRYGON_SLOT_CAP]; static double * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
int _dycp8_buf[DRYGON_SLOT_CAP]; static int * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
int _dycp9_buf[DRYGON_SLOT_CAP]; static int * _dycp9 = _dycp9_buf;
static int _dycp9_cap = DRYGON_SLOT_CAP;
int _dycp9_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _ex0_buf[DRYGON_SLOT_CAP]; static int * _ex0 = _ex0_buf;
static int _ex0_cap = DRYGON_SLOT_CAP;
int _ex0_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
int _ex1_buf[DRYGON_SLOT_CAP]; static int * _ex1 = _ex1_buf;
static int _ex1_cap = DRYGON_SLOT_CAP;
int _ex1_n;

int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
int grid_k[DRYGON_SLOT_CAP];
int grid_v[DRYGON_SLOT_CAP];
int grid_n;
int grid_kk[DRYGON_SLOT_CAP];
char* GROUPS_k[DRYGON_SLOT_CAP];
char* GROUPS_v[DRYGON_SLOT_CAP];
int GROUPS_n;
int GROUPS_kk[DRYGON_SLOT_CAP];
int pairs_k[DRYGON_SLOT_CAP];
int pairs_v[DRYGON_SLOT_CAP];
int pairs_n;
int pairs_kk[DRYGON_SLOT_CAP];
int jlink_k[DRYGON_SLOT_CAP];
int jlink_v[DRYGON_SLOT_CAP];
int jlink_n;
int jlink_kk[DRYGON_SLOT_CAP];
int parent_k[DRYGON_SLOT_CAP];
int parent_v[DRYGON_SLOT_CAP];
int parent_n;
int parent_kk[DRYGON_SLOT_CAP];
int how_k[DRYGON_SLOT_CAP];
char* how_v[DRYGON_SLOT_CAP];
int how_n;
int how_kk[DRYGON_SLOT_CAP];
int _dycp7_k[DRYGON_SLOT_CAP];
int _dycp7_v[DRYGON_SLOT_CAP];
int _dycp7_n;
int _dycp7_kk[DRYGON_SLOT_CAP];
char* d_k[DRYGON_SLOT_CAP];
int d_v[DRYGON_SLOT_CAP];
int d_n;
int d_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* best_k[DRYGON_SLOT_CAP];
int best_v[DRYGON_SLOT_CAP];
int best_n;
int best_kk[DRYGON_SLOT_CAP];
char* j_k[DRYGON_SLOT_CAP];
int j_v[DRYGON_SLOT_CAP];
int j_n;
int j_kk[DRYGON_SLOT_CAP];
char* cc_k[DRYGON_SLOT_CAP];
int cc_v[DRYGON_SLOT_CAP];
int cc_n;
int cc_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int m_k[DRYGON_SLOT_CAP];
double m_v[DRYGON_SLOT_CAP];
int m_n;
int m_kk[DRYGON_SLOT_CAP];
int _dycp5_k[DRYGON_SLOT_CAP];
double _dycp5_v[DRYGON_SLOT_CAP];
int _dycp5_n;
int _dycp5_kk[DRYGON_SLOT_CAP];
int _dycp6_k[DRYGON_SLOT_CAP];
double _dycp6_v[DRYGON_SLOT_CAP];
int _dycp6_n;
int _dycp6_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[2];
int _dylit2[3];
int _dylit3[1];
int _dylit4[2];

double seg_dist(double p, double a, char** b_k, int* b_v, int b_n) {
        ab_n = 0;
    for (_seg_dist_k = 0; (_seg_dist_k < 3); _seg_dist_k += 1) {
        ab[(ab_n) < 0 ? ab_n + (ab_n) : (ab_n)] = (drygon_dgeta_is(b_k, b_v, b_n, _seg_dist_k) - a[_seg_dist_k]);
        ab_n = (ab_n + 1);
    }
        ap_n = 0;
    for (_seg_dist_k = 0; (_seg_dist_k < 3); _seg_dist_k += 1) {
        ap[(ap_n) < 0 ? ap_n + (ap_n) : (ap_n)] = (p[_seg_dist_k] - a[_seg_dist_k]);
        ap_n = (ap_n + 1);
    }
            _dycp0_n = 0;
    {
        int c;
        int _dyi1 = 0;
        while (_dyi1 < ab_n) {
            c = ab[_dyi1];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (c * c);
            _dycp0_n = (_dycp0_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    l2 = drygon_sum_int(_dycp0, _dycp0_n);
    if ((l2 <= 1e-18)) {
        return drygon_m_dist(p, a, 0);
    }
            _dycp1_n = 0;
    for (_seg_dist_k = 0; (_seg_dist_k < 3); _seg_dist_k += 1) {
        _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (ab[(_seg_dist_k) < 0 ? ab_n + (_seg_dist_k) : (_seg_dist_k)] * ap[(_seg_dist_k) < 0 ? ap_n + (_seg_dist_k) : (_seg_dist_k)]);
        _dycp1_n = (_dycp1_n + 1);
    }
    _seg_dist_t = ((0.0 > ((1.0 < drygon_pdiv((double)(drygon_sum_int(_dycp1, _dycp1_n)), (double)(l2))) ? 1.0 : drygon_pdiv((double)(drygon_sum_int(_dycp1, _dycp1_n)), (double)(l2)))) ? 0.0 : ((1.0 < drygon_pdiv((double)(drygon_sum_int(_dycp1, _dycp1_n)), (double)(l2))) ? 1.0 : drygon_pdiv((double)(drygon_sum_int(_dycp1, _dycp1_n)), (double)(l2))));
            _dycp2_n = 0;
    for (_seg_dist_k = 0; (_seg_dist_k < 3); _seg_dist_k += 1) {
        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (a[_seg_dist_k] + (ab[(_seg_dist_k) < 0 ? ab_n + (_seg_dist_k) : (_seg_dist_k)] * _seg_dist_t));
        _dycp2_n = (_dycp2_n + 1);
    }
    return drygon_m_dist(p, _dycp2, 0);
}
int hw_near(double* p, int p_n, int r, int owners) {
    r2 = (r * r);
        int _sw1 = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(0, p_n)]), (double)(CELL)));
    int _sw2 = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(1, p_n)]), (double)(CELL)));
    int _sw3 = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(2, p_n)]), (double)(CELL)));
cx = _sw1;
    cy = _sw2;
    cz = _sw3;
    for (_hw_near_i = ((cx - 1) - 1); ((_hw_near_i + 1) < (cx + 2)); _hw_near_i = _hw_near_i) {
        _hw_near_i = _hw_near_i + 1;
        for (_hw_near_j = ((cy - 1) - 1); ((_hw_near_j + 1) < (cy + 2)); _hw_near_j = _hw_near_j) {
            _hw_near_j = _hw_near_j + 1;
            for (_hw_near_k = ((cz - 1) - 1); ((_hw_near_k + 1) < (cz + 2)); _hw_near_k = _hw_near_k) {
                _hw_near_k = _hw_near_k + 1;
                {
                    char* q;
                    char* o;
                                        int _dyi2 = 0;
                    while (_dyi2 < 0) {
                        if ((((owners != 0)) ? ((!0)) : ((owners != 0)))) {
                            continue;
                        }
                        if ((((drygon_powf((p[drygon_lidx(0, p_n)] - q[0]), 2) + drygon_powf((p[drygon_lidx(1, p_n)] - q[1]), 2)) + drygon_powf((p[drygon_lidx(2, p_n)] - q[2]), 2)) <= r2)) {
                            return 1;
                        }
                        _dyi2 = _dyi2 + 1;
                    }
                }
            }
        }
    }
    return 0;
}
int depth(int g) {
    _depth_dd = 0;
        seen_n = 0;
    while (((((drygon_dhas_s(GROUPS_k, GROUPS_n, g)) ? (drygon_dgeta_ss(GROUPS_k, GROUPS_v, GROUPS_n, g)) : (drygon_dhas_s(GROUPS_k, GROUPS_n, g)))) ? ((!drygon_inlist_i(seen, seen_n, g))) : (((drygon_dhas_s(GROUPS_k, GROUPS_n, g)) ? (drygon_dgeta_ss(GROUPS_k, GROUPS_v, GROUPS_n, g)) : (drygon_dhas_s(GROUPS_k, GROUPS_n, g)))))) {
        if (drygon_lindex_int(seen, seen_n, g) < 0) { seen[seen_n] = g; seen_n = seen_n + 1; };
        ;
        g = drygon_dgeta_ss(GROUPS_k, GROUPS_v, GROUPS_n, g);
        ;
        _depth_dd += 1;
    }
    return _depth_dd;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {owner = owner_buf; }
    {k_dl = k_dl_buf; }
    {contact_pairs = contact_pairs_buf; }
    {seen = seen_buf; }
    {key = key_buf; }
    {anchor = anchor_buf; }
    {pts = pts_buf; }
    {hw = hw_buf; }
    {ab = ab_buf; }
    {ap = ap_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {m = m_buf; }
    {mem = mem_buf; }
    {_dycp5 = _dycp5_buf; }
    {same = same_buf; }
    {plinked = plinked_buf; }
    {slinked = slinked_buf; }
    {_dycp6 = _dycp6_buf; }
    {_dycp8 = _dycp8_buf; }
    {_dycp9 = _dycp9_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    raw = drygon_fread("/tmp/up/ib/frame.bin");
    n = drygon_struct_unpack("<i", drygon_substr(raw, 0, 4))[0];
    flat = drygon_struct_unpack(drygon_pfmt("<%df", 2, (long)(drygon_strrep(n, 7)), 0, 0, 0, 0, 0), drygon_substr(raw, 4, 2147483647));
        pts_n = 0;
    for (i = 0; (i < n); i += 1) {
        pts[(pts_n) < 0 ? pts_n + (pts_n) : (pts_n)] = ((int[]){flat[((long long)(3) * (long long)(i))], flat[(((long long)(3) * (long long)(i)) + 1)], flat[(((long long)(3) * (long long)(i)) + 2)]});
        pts_n = (pts_n + 1);
    }
    ids = drygon_struct_unpack(drygon_pfmt("<%di", 2, (long)(n), 0, 0, 0, 0, 0), drygon_fread("/tmp/up/ib/frame.bone.bin"));
        hw_n = 0;
    for (i = 0; (i < n); i += 1) {
        if ((ids[i] == 0)) {
            hw[(hw_n) < 0 ? hw_n + (hw_n) : (hw_n)] = ((int[]){pts[(i) < 0 ? pts_n + (i) : (i)], ids[i]});
            hw_n = (hw_n + 1);
        }
    }
    d = json.load(dg_open("/tmp/up/ib/frame.bones.json", "r"));
    bones = drygon_dgeta_is(d_k, d_v, d_n, "members");
            byid_n = 0;
    {
        int b;
        int _dyi3 = 0;
        while (_dyi3 < bones_n) {
            b = bones[_dyi3];
                        byid_n = drygon_dset_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi3 = _dyi3 + 1;
        }
    }
    contacts = drygon_dgeta_is(d_k, d_v, d_n, "joints");
        owner_n = 0;
    {
        char* p;
        char* _;
                int _dyi4 = 0;
        while (_dyi4 < hw_n) {
            TUPLE = hw[_dyi4];
            best = ((bones < key) ? bones : key);
            if (owner_n >= owner_cap) { owner = (void*)drygon_slot_grow((void*)owner, &owner_cap, owner_n + 1, (int)sizeof(*owner)); }
            owner[owner_n] = drygon_dgeta_is(best_k, best_v, best_n, "id");
            owner_n = owner_n + 1;
            _dyi4 = _dyi4 + 1;
        }
    }
    CELL = 0.03;
        grid_n = 0;
    {
        int ;
        int _dyi5 = 0;
        while (_dyi5 < p_n) {
             = p[_dyi5];
            ;
            _dyi5 = _dyi5 + 1;
        }
    }
    ;
    _;
    ;
    ;
    0;
    ;
    if (1 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 1, (int)sizeof(*k_dl)); }
    k_dl[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[0]), (double)(CELL)));
    if (2 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 2, (int)sizeof(*k_dl)); }
    k_dl[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[1]), (double)(CELL)));
    if (3 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 3, (int)sizeof(*k_dl)); }
    k_dl[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[2]), (double)(CELL)));
    k_dl_n = 3;
    _dylit1[0] = p;
    _dylit1[1] = o;
    ((void)0);
            _dycp3_n = 0;
    {
        int b;
        int _dyi6 = 0;
        while (_dyi6 < bones_n) {
            b = bones[_dyi6];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = ((int[]){drygon_dgeta_is(b_k, b_v, b_n, "head"), drygon_dgeta_is(b_k, b_v, b_n, "id")});
            _dycp3_n = (_dycp3_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
        _dycp4_n = 0;
    {
        int b;
        int _dyi7 = 0;
        while (_dyi7 < bones_n) {
            b = bones[_dyi7];
            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = ((int[]){drygon_dgeta_is(b_k, b_v, b_n, "tail"), drygon_dgeta_is(b_k, b_v, b_n, "id")});
            _dycp4_n = (_dycp4_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    ends = (_dycp3 + _dycp4);
        contact_pairs_n = 0;
    {
        int j;
        int _dyi8 = 0;
        while (_dyi8 < contacts_n) {
            j = contacts[_dyi8];
            {
                int x;
                int _dyi9 = 0;
                while (_dyi9 < 0) {
                    x = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi9];
                    {
                        int y;
                        int _dyi10 = 0;
                        while (_dyi10 < 0) {
                            y = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi10];
                            if ((x != y)) {
                                _dylit4[0] = ((x < y) ? x : y);
                                _dylit4[1] = ((x > y) ? x : y);
                                if (drygon_lindex_int(contact_pairs, contact_pairs_n, ((int[]){((x < y) ? x : y), ((x > y) ? x : y)})) < 0) { contact_pairs[contact_pairs_n] = ((int[]){((x < y) ? x : y), ((x > y) ? x : y)}); contact_pairs_n = contact_pairs_n + 1; };
                            }
                            _dyi10 = _dyi10 + 1;
                        }
                    }
                    _dyi9 = _dyi9 + 1;
                }
            }
            _dyi8 = _dyi8 + 1;
        }
    }
    GROUPS_k[0] = "torso";
    GROUPS_v[0] = itoa10(NULL);
    GROUPS_kk[0] = 0;
    GROUPS_k[1] = "pelvis";
    GROUPS_v[1] = "torso";
    GROUPS_kk[1] = 2;
    GROUPS_k[2] = "neck";
    GROUPS_v[2] = "torso";
    GROUPS_kk[2] = 2;
    GROUPS_k[3] = "head";
    GROUPS_v[3] = "neck";
    GROUPS_kk[3] = 2;
    GROUPS_k[4] = "upper";
    GROUPS_v[4] = "torso";
    GROUPS_kk[4] = 2;
    GROUPS_k[5] = "fore";
    GROUPS_v[5] = "upper";
    GROUPS_kk[5] = 2;
    GROUPS_k[6] = "hand";
    GROUPS_v[6] = "fore";
    GROUPS_kk[6] = 2;
    GROUPS_k[7] = "thigh";
    GROUPS_v[7] = "pelvis";
    GROUPS_kk[7] = 2;
    GROUPS_k[8] = "knee";
    GROUPS_v[8] = "thigh";
    GROUPS_kk[8] = 2;
    GROUPS_k[9] = "shin";
    GROUPS_v[9] = "knee";
    GROUPS_kk[9] = 2;
    GROUPS_k[10] = "foot";
    GROUPS_v[10] = "shin";
    GROUPS_kk[10] = 2;
    GROUPS_n = 11;
    {
        double _dyt11_0[6];
        double _dyt11_1[6];
        int _dyt11_2[6];
        _dyt11_0[0] = 0.05;
        _dyt11_1[0] = 0.02;
        _dyt11_2[0] = 0;
        _dyt11_0[1] = 0.06;
        _dyt11_1[1] = 0.03;
        _dyt11_2[1] = 0;
        _dyt11_0[2] = 0.08;
        _dyt11_1[2] = 0.03;
        _dyt11_2[2] = 0;
        _dyt11_0[3] = 0.05;
        _dyt11_1[3] = 0.02;
        _dyt11_2[3] = 1;
        _dyt11_0[4] = 0.06;
        _dyt11_1[4] = 0.03;
        _dyt11_2[4] = 1;
        _dyt11_0[5] = 0.08;
        _dyt11_1[5] = 0.03;
        _dyt11_2[5] = 1;
        double maxcm = 0;
        double nearcm = 0;
        int own = 0;
        int maxcm;
        int nearcm;
        int own;
                int _dyi11 = 0;
        while (_dyi11 < 6) {
            TUPLE = _dyt11_0[_dyi11];
            maxcm = _dyt11_0[_dyi11];
            nearcm = _dyt11_1[_dyi11];
            own = _dyt11_2[_dyi11];
                        pairs_n = 0;
            for (i = (0 - 1); ((i + 1) < drygon_bytes_len(ends)); i = i) {
                i = i + 1;
                for (k = ((i + 1) - 1); ((k + 1) < drygon_bytes_len(ends)); k = k) {
                    k = k + 1;
                    if ((ends[i][1] == ends[k][1])) {
                        continue;
                    }
                                        int _sw4 = ends[i][0];
                    int _sw5 = ends[k][0];
a = _sw4;
                    b = _sw5;
                    dd = ((drygon_pow((a[0] - drygon_dgeta_is(b_k, b_v, b_n, 0)), 2) + drygon_pow((a[1] - drygon_dgeta_is(b_k, b_v, b_n, 1)), 2)) + drygon_pow((a[2] - drygon_dgeta_is(b_k, b_v, b_n, 2)), 2));
                    if ((dd > (maxcm * maxcm))) {
                        continue;
                    }
                    if (1 > key_cap) { key = (void*)drygon_slot_grow((void*)key, &key_cap, 1, (int)sizeof(*key)); }
                    key[0] = ((ends[i][1] < ends[k][1]) ? ends[i][1] : ends[k][1]);
                    if (2 > key_cap) { key = (void*)drygon_slot_grow((void*)key, &key_cap, 2, (int)sizeof(*key)); }
                    key[1] = ((ends[i][1] > ends[k][1]) ? ends[i][1] : ends[k][1]);
                    key_n = 2;
                    if (drygon_inlist_i(contact_pairs, contact_pairs_n, key)) {
                        continue;
                    }
                                        m_n = 0;
                    for (t = 0; (t < 3); t += 1) {
                        m[(m_n) < 0 ? m_n + (m_n) : (m_n)] = drygon_pdiv((double)((a[t] + drygon_dgeta_is(b_k, b_v, b_n, t))), (double)(2));
                        m_n = (m_n + 1);
                    }
                    if ((!hw_near(m, m_n, nearcm, ((own) ? (((int[]){key[drygon_lidx(0, key_n)], key[drygon_lidx(1, key_n)]})) : (NULL))))) {
                        continue;
                    }
                    if ((((!drygon_dhas_i(pairs_k, pairs_n, key))) ? ((!drygon_dhas_i(pairs_k, pairs_n, key))) : ((dd < drygon_dgeta_ii(pairs_k, pairs_v, pairs_n, key))))) {
                        pairs_n = drygon_dset_ii(pairs_k, pairs_v, pairs_n, key, dd);
                    }
                }
            }
                                    jlink_n = 0;
            {
                int b;
                int _dyi12 = 0;
                while (_dyi12 < bones_n) {
                    b = bones[_dyi12];
                                        jlink_n = drygon_dset_ii(jlink_k, jlink_v, jlink_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), ((int[]){0}));
                    _dyi12 = _dyi12 + 1;
                }
            }
            {
                int j;
                int _dyi13 = 0;
                while (_dyi13 < contacts_n) {
                    j = contacts[_dyi13];
                    {
                        int x;
                        int _dyi14 = 0;
                        while (_dyi14 < 0) {
                            x = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi14];
                            {
                                int y;
                                int _dyi15 = 0;
                                while (_dyi15 < 0) {
                                    y = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi15];
                                    if ((x != y)) {
                                        drygon_dgeta_ii(jlink_k, jlink_v, jlink_n, x).add(y);
                                    }
                                    _dyi15 = _dyi15 + 1;
                                }
                            }
                            _dyi14 = _dyi14 + 1;
                        }
                    }
                    _dyi13 = _dyi13 + 1;
                }
            }
            {
                int ;
                int _dyi16 = 0;
                while (_dyi16 < x_n) {
                     = x[_dyi16];
                    ;
                    _dyi16 = _dyi16 + 1;
                }
            }
            ;
            y;
            ;
            in;
            pairs;
            ;
            ;
            drygon_dgeta_ii(jlink_k, jlink_v, jlink_n, x).add(y);
            ;
            drygon_dgeta_ii(jlink_k, jlink_v, jlink_n, y).add(x);
            _dyi11 = _dyi11 + 1;
        }
    }
    root = 24;
    parent_k[0] = root;
    parent_v[0] = NULL;
    parent_kk[0] = 0;
    parent_n = 1;
    how_k[0] = root;
    how_v[0] = "root";
    how_kk[0] = 2;
    how_n = 1;
    mem_n = drygon_lslice_i(mem, mem, mem_n, 0, 2147483647);
    mem_n = drygon_sort_i(mem, mem_n);
                _dycp7_n = 0;
    {
        int b;
        int _dyi17 = 0;
        while (_dyi17 < bones_n) {
            b = bones[_dyi17];
                        _dycp7_n = drygon_dset_ii(_dycp7_k, _dycp7_v, _dycp7_n, drygon_dgeta_is(b_k, b_v, b_n, "group"), 1);
            _dyi17 = _dyi17 + 1;
        }
    }
    {
        int g;
        int _dyi18 = 0;
        while (_dyi18 < 0) {
                        mem_n = 0;
            {
                int b;
                int _dyi19 = 0;
                while (_dyi19 < bones_n) {
                    b = bones[_dyi19];
                    if ((drygon_dgeta_is(b_k, b_v, b_n, "group") == g)) {
                        mem[(mem_n) < 0 ? mem_n + (mem_n) : (mem_n)] = drygon_dgeta_is(b_k, b_v, b_n, "id");
                        mem_n = (mem_n + 1);
                    }
                    _dyi19 = _dyi19 + 1;
                }
            }
            if ((g == ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, root)))["group"])) {
                if (1 > anchor_cap) { anchor = (void*)drygon_slot_grow((void*)anchor, &anchor_cap, 1, (int)sizeof(*anchor)); }
                anchor[0] = root;
                anchor_n = 1;
            }
            else {
                pg = ((drygon_dget_ss(GROUPS_k, GROUPS_v, GROUPS_n, g)) ? (drygon_dget_ss(GROUPS_k, GROUPS_v, GROUPS_n, g)) : ("torso"));
                                anchor_n = 0;
                {
                    int b;
                    int _dyi20 = 0;
                    while (_dyi20 < bones_n) {
                        b = bones[_dyi20];
                        if ((((drygon_dgeta_is(b_k, b_v, b_n, "group") == pg)) ? (drygon_dhas_i(parent_k, parent_n, drygon_dgeta_is(b_k, b_v, b_n, "id"))) : ((drygon_dgeta_is(b_k, b_v, b_n, "group") == pg)))) {
                            anchor[(anchor_n) < 0 ? anchor_n + (anchor_n) : (anchor_n)] = drygon_dgeta_is(b_k, b_v, b_n, "id");
                            anchor_n = (anchor_n + 1);
                        }
                        _dyi20 = _dyi20 + 1;
                    }
                }
                if ((!(anchor_n != 0))) {
                                        { int _dqi; for (_dqi = 0; _dqi < parent_n && _dqi < 512; _dqi++) _ex0[_dqi] = parent_k[_dqi]; _ex0_n = parent_n; }
                                        anchor_n = 0;
                    {
                        int b;
                        int _dyi21 = 0;
                        while (_dyi21 < _ex0_n) {
                            b = _ex0[_dyi21];
                            anchor[(anchor_n) < 0 ? anchor_n + (anchor_n) : (anchor_n)] = drygon_dgeta_is(b_k, b_v, b_n, "id");
                            anchor_n = (anchor_n + 1);
                            _dyi21 = _dyi21 + 1;
                        }
                    }
                }
            }
                        int ad(int bid) {
                b = drygon_dgeta_si(byid_k, byid_v, byid_n, bid);
                                                _dycp5_n = 0;
                {
                    char* _dyl22[2];
                    _dyl22[0] = "head";
                    _dyl22[1] = "tail";
                    char* e;
                    int _dyi22 = 0;
                    while (_dyi22 < 2) {
                        e = _dyl22[_dyi22];
                        if (1) {
                            {
                                int a;
                                int _dyi23 = 0;
                                while (_dyi23 < anchor_n) {
                                    a = anchor[_dyi23];
                                                                        _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = drygon_m_dist(drygon_dgeta_is(b_k, b_v, b_n, e), ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, a)))["centroid"], 2);
                                    _dycp5_n = (_dycp5_n + 1);
                                    _dyi23 = _dyi23 + 1;
                                }
                            }
                        }
                        _dyi22 = _dyi22 + 1;
                    }
                }
                return drygon_lmin_dbl(_dycp5, _dycp5_n);
            }
            mem_n = drygon_lslice_i(mem, mem, mem_n, 0, 2147483647);
            mem_n = drygon_sort_i(mem, mem_n);
            _dysq0_n = drygon_lslice_i(_dysq0, mem, mem_n, 0, 2147483647);
            _dysq0_n = drygon_sort_i(_dysq0, _dysq0_n);
                        {
                int bid;
                int _dyi24 = 0;
                while (_dyi24 < mem_n) {
                    bid = mem[_dyi24];
                    if (drygon_dhas_i(parent_k, parent_n, bid)) {
                        continue;
                    }
                                        same_n = 0;
                    {
                        int x;
                        int _dyi25 = 0;
                        while (_dyi25 < mem_n) {
                            x = mem[_dyi25];
                            if (((drygon_dhas_i(parent_k, parent_n, x)) ? ((x != bid)) : (drygon_dhas_i(parent_k, parent_n, x)))) {
                                same[(same_n) < 0 ? same_n + (same_n) : (same_n)] = x;
                                same_n = (same_n + 1);
                            }
                            _dyi25 = _dyi25 + 1;
                        }
                    }
                                        plinked_n = 0;
                    {
                        int x;
                        int _dyi26 = 0;
                        while (_dyi26 < anchor_n) {
                            x = anchor[_dyi26];
                            if (0) {
                                plinked[(plinked_n) < 0 ? plinked_n + (plinked_n) : (plinked_n)] = x;
                                plinked_n = (plinked_n + 1);
                            }
                            _dyi26 = _dyi26 + 1;
                        }
                    }
                                        slinked_n = 0;
                    {
                        int x;
                        int _dyi27 = 0;
                        while (_dyi27 < same_n) {
                            x = same[_dyi27];
                            if (0) {
                                slinked[(slinked_n) < 0 ? slinked_n + (slinked_n) : (slinked_n)] = x;
                                slinked_n = (slinked_n + 1);
                            }
                            _dyi27 = _dyi27 + 1;
                        }
                    }
                    if ((plinked_n != 0)) {
                                                int _sw6 = plinked[0];
                        char* _sw7 = "joint";
pool = _sw6;
                        kind = _sw7;
                    }
                    else {
                        if ((slinked_n != 0)) {
                                                        int _sw8 = slinked[0];
                            char* _sw9 = "joint";
pool = _sw8;
                            kind = _sw9;
                        }
                        else {
                                                        int _sw10 = anchor[0];
                            char* _sw11 = "group";
pool = _sw10;
                            kind = _sw11;
                        }
                    }
                    b = drygon_dgeta_si(byid_k, byid_v, byid_n, bid);
                                                            _dycp6_n = 0;
                    {
                        char* _dyl28[2];
                        _dyl28[0] = "head";
                        _dyl28[1] = "tail";
                        char* e;
                        int _dyi28 = 0;
                        while (_dyi28 < 2) {
                            e = _dyl28[_dyi28];
                            _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = drygon_m_dist(drygon_dgeta_is(b_k, b_v, b_n, e), ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, o)))["centroid"], 2);
                            _dycp6_n = (_dycp6_n + 1);
                            _dyi28 = _dyi28 + 1;
                        }
                    }
                    parent_n = drygon_dset_ii(parent_k, parent_v, parent_n, bid, ((pool < key) ? pool : key));
                    how_n = drygon_dset_si(how_k, how_v, how_n, bid, kind);
                    _dyi24 = _dyi24 + 1;
                }
            }
            _dyi18 = _dyi18 + 1;
        }
    }
            _dycp8_n = 0;
    {
        int i;
        int _dyi29 = 0;
        while (_dyi29 < in_n) {
            i = drygon_dhas_i(pairs_k, pairs_n, ((int[]){x, y}))[_dyi29];
            _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = ((int[]){((((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] < ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"]) ? ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] : ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"]), ((((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] > ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"]) ? ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] : ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"])});
            _dycp8_n = (_dycp8_n + 1);
            _dyi29 = _dyi29 + 1;
        }
    }
        cc_n = drygon_cnt_init_str(cc_k, cc_v, _dycp8);
        { int _dqi; for (_dqi = 0; _dqi < how_n && _dqi < 512; _dqi++) _ex1[_dqi] = how_k[_dqi]; _ex1_n = how_n; }
            _dycp9_n = 0;
    {
        int b;
        int _dyi30 = 0;
        while (_dyi30 < _ex1_n) {
            b = _ex1[_dyi30];
            if (drygon_streq(drygon_dgeta_si(how_k, how_v, how_n, b), "joint")) {
                _dycp9[(_dycp9_n) < 0 ? _dycp9_n + (_dycp9_n) : (_dycp9_n)] = 1;
                _dycp9_n = (_dycp9_n + 1);
            }
            _dyi30 = _dyi30 + 1;
        }
    }
    jl = drygon_sum_int(_dycp9, _dycp9_n);
    printf("%s\n", drygon_pfmt("max %.2f near %.2f owner=%s: bridges %4d  joints %4d  joint links %3d of 205  top pairs %s", 5, drygon_dbits(maxcm), drygon_dbits(nearcm), own, pairs_n, (drygon_bytes_len(contacts) + pairs_n), jl));
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
