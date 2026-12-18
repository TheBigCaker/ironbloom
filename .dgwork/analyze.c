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

int bones;
int joints;
int _dist_k;
int _seg_dist_k;
int _seg_dist_c;
int L2;
int ids;
char* i;
int k;
int s;
int u;
int v;
int c;
char* x;
int n_contact;
char* end;
int p;
int dd;
int c2;
char* comp;

int iterable_n;
int* iterable;

double t;
double tol;

int seen_buf[DRYGON_SLOT_CAP]; static int * seen = seen_buf;
static int seen_cap = DRYGON_SLOT_CAP;
int seen_n;
int out_buf[DRYGON_SLOT_CAP]; static int * out = out_buf;
static int out_cap = DRYGON_SLOT_CAP;
int out_n;
char* st_buf[DRYGON_SLOT_CAP]; static char* * st = st_buf;
static int st_cap = DRYGON_SLOT_CAP;
int st_n;
int _comps_c_buf[DRYGON_SLOT_CAP]; static int * _comps_c = _comps_c_buf;
static int _comps_c_cap = DRYGON_SLOT_CAP;
int _comps_c_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int ab_buf[DRYGON_SLOT_CAP]; static int * ab = ab_buf;
static int ab_cap = DRYGON_SLOT_CAP;
int ab_n;
int ap_buf[DRYGON_SLOT_CAP]; static int * ap = ap_buf;
static int ap_cap = DRYGON_SLOT_CAP;
int ap_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int q_buf[DRYGON_SLOT_CAP]; static int * q = q_buf;
static int q_cap = DRYGON_SLOT_CAP;
int q_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp5_buf[DRYGON_SLOT_CAP]; static int * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
int _dycp8_buf[DRYGON_SLOT_CAP]; static int * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _dysq0_buf[DRYGON_SLOT_CAP]; static char* * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
int _dysq1_buf[DRYGON_SLOT_CAP]; static int * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
int _dysq2_buf[DRYGON_SLOT_CAP]; static int * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
char* _ex0_buf[DRYGON_SLOT_CAP]; static char* * _ex0 = _ex0_buf;
static int _ex0_cap = DRYGON_SLOT_CAP;
int _ex0_n;
int _dysq3_buf[DRYGON_SLOT_CAP]; static int * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;
char* _dysq4_buf[DRYGON_SLOT_CAP]; static char* * _dysq4 = _dysq4_buf;
static int _dysq4_cap = DRYGON_SLOT_CAP;
int _dysq4_n;

char* byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
char* adj_k[DRYGON_SLOT_CAP];
int adj_v[DRYGON_SLOT_CAP];
int adj_n;
int adj_kk[DRYGON_SLOT_CAP];
int _dycp4_k[DRYGON_SLOT_CAP];
int _dycp4_v[DRYGON_SLOT_CAP];
int _dycp4_n;
int _dycp4_kk[DRYGON_SLOT_CAP];
char* shaft_k[DRYGON_SLOT_CAP];
int shaft_v[DRYGON_SLOT_CAP];
int shaft_n;
int shaft_kk[DRYGON_SLOT_CAP];
char* both_k[DRYGON_SLOT_CAP];
int both_v[DRYGON_SLOT_CAP];
int both_n;
int both_kk[DRYGON_SLOT_CAP];
int _dycp6_k[DRYGON_SLOT_CAP];
int _dycp6_v[DRYGON_SLOT_CAP];
int _dycp6_n;
int _dycp6_kk[DRYGON_SLOT_CAP];
char* _dycp7_k[DRYGON_SLOT_CAP];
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
char* j_k[DRYGON_SLOT_CAP];
int j_v[DRYGON_SLOT_CAP];
int j_n;
int j_kk[DRYGON_SLOT_CAP];
char* o_k[DRYGON_SLOT_CAP];
int o_v[DRYGON_SLOT_CAP];
int o_n;
int o_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int q_k[DRYGON_SLOT_CAP];
double q_v[DRYGON_SLOT_CAP];
int q_n;
int q_kk[DRYGON_SLOT_CAP];


int dist(int p, int* q, int q_n) {
            _dycp0_n = 0;
    for (_dist_k = 0; (_dist_k < 3); _dist_k += 1) {
        _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_pow((p[_dist_k] - q[(_dist_k) < 0 ? q_n + (_dist_k) : (_dist_k)]), 2);
        _dycp0_n = (_dycp0_n + 1);
    }
    return drygon_m_sqrt(drygon_sum_int(_dycp0, _dycp0_n));
}
double dist__0(int p, int q) {
            _dycp0_n = 0;
    for (_dist_k = 0; (_dist_k < 3); _dist_k += 1) {
        _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_pow((p[_dist_k] - q[(_dist_k) < 0 ? q_n + (_dist_k) : (_dist_k)]), 2);
        _dycp0_n = (_dycp0_n + 1);
    }
    return drygon_m_sqrt(drygon_sum_int(_dycp0, _dycp0_n));
}
int* seg_dist(double p, double a, char** b_k, int* b_v, int b_n) {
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
            _dycp1_n = 0;
    {
        int _seg_dist_c;
        int _dyi1 = 0;
        while (_dyi1 < ab_n) {
            _seg_dist_c = ab[_dyi1];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (_seg_dist_c * _seg_dist_c);
            _dycp1_n = (_dycp1_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    L2 = drygon_sum_int(_dycp1, _dycp1_n);
    if ((L2 <= 1e-18)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = dist__0(p, a);
        drygon_rl[1] = 0.0;
        return drygon_rl;
    }
            _dycp2_n = 0;
    for (_seg_dist_k = 0; (_seg_dist_k < 3); _seg_dist_k += 1) {
        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (ab[(_seg_dist_k) < 0 ? ab_n + (_seg_dist_k) : (_seg_dist_k)] * ap[(_seg_dist_k) < 0 ? ap_n + (_seg_dist_k) : (_seg_dist_k)]);
        _dycp2_n = (_dycp2_n + 1);
    }
    t = drygon_pdiv((double)(drygon_sum_int(_dycp2, _dycp2_n)), (double)(L2));
    t = ((0.0 > ((1.0 < t) ? 1.0 : t)) ? 0.0 : ((1.0 < t) ? 1.0 : t));
        q_n = 0;
    for (_seg_dist_k = 0; (_seg_dist_k < 3); _seg_dist_k += 1) {
        q[(q_n) < 0 ? q_n + (q_n) : (q_n)] = (a[_seg_dist_k] + (ab[(_seg_dist_k) < 0 ? ab_n + (_seg_dist_k) : (_seg_dist_k)] * t));
        q_n = (q_n + 1);
    }
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = dist(p, q, q_n);
    drygon_rl[1] = t;
    return drygon_rl;
}
int comps(char** adj_k, int* adj_v, int adj_n) {
        seen_n = 0;
    ;
        out_n = 0;
            adj_n = 0;
    {
        int b;
        int _dyi2 = 0;
        while (_dyi2 < bones_n) {
            b = bones[_dyi2];
                        adj_n = drygon_dset_is(adj_k, adj_v, adj_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), ((int[]){0}));
            _dyi2 = _dyi2 + 1;
        }
    }
    int _dsk = 0; while (_dsk < adj_n) { _dysq0[_dsk] = adj_k[_dsk]; _dsk = _dsk + 1; }
    _dysq0_n = adj_n;
    int _dysq0_i = 1; while (_dysq0_i < _dysq0_n) {
        char* _dskey = _dysq0[_dysq0_i];
        int _dsj = _dysq0_i - 1;
        while (_dsj >= 0 && (drygon_strcmp2(_dysq0[_dsj], _dskey) > 0)) { _dysq0[_dsj + 1] = _dysq0[_dsj]; _dsj = _dsj - 1; }
        _dysq0[_dsj + 1] = _dskey;
        _dysq0_i = _dysq0_i + 1;
    }
    _dysq0_n = adj_n;
    _dysq1_n = drygon_lslice_i(_dysq1, _comps_c, _comps_c_n, 0, 2147483647);
    _dysq1_n = drygon_sort_i(_dysq1, _dysq1_n);
    {
        char* s;
        int _dyi3 = 0;
        while (_dyi3 < _dysq0_n) {
            s = _dysq0[_dyi3];
            if (drygon_inlist(seen, seen_n, s)) {
                continue;
            }
            if (1 > st_cap) { st = (void*)drygon_slot_grow((void*)st, &st_cap, 1, (int)sizeof(*st)); }
            st[0] = s;
            st_n = 1;
            ;
            if (drygon_lindex_int(seen, seen_n, s) < 0) { seen[seen_n] = s; seen_n = seen_n + 1; };
            ;
                        _comps_c_n = 0;
            while ((st_n != 0)) {
                u = st[--st_n];
                ;
                if (_comps_c_n >= _comps_c_cap) { _comps_c = (void*)drygon_slot_grow((void*)_comps_c, &_comps_c_cap, _comps_c_n + 1, (int)sizeof(*_comps_c)); }
                _comps_c[_comps_c_n] = u;
                _comps_c_n = _comps_c_n + 1;
                {
                    int v;
                    int _dyi4 = 0;
                    while (_dyi4 < 0) {
                        v = drygon_dgeta_is(adj_k, adj_v, adj_n, u)[_dyi4];
                        if ((!drygon_inlist_i(seen, seen_n, v))) {
                            if (drygon_lindex_int(seen, seen_n, v) < 0) { seen[seen_n] = v; seen_n = seen_n + 1; };
                            ;
                            if (st_n >= st_cap) { st = (void*)drygon_slot_grow((void*)st, &st_cap, st_n + 1, (int)sizeof(*st)); }
                            st[st_n] = itoa10(v);
                            st_n = st_n + 1;
                        }
                        _dyi4 = _dyi4 + 1;
                    }
                }
            }
            if (out_n >= out_cap) { out = (void*)drygon_slot_grow((void*)out, &out_cap, out_n + 1, (int)sizeof(*out)); }
            out[out_n] = _dysq1;
            out_n = out_n + 1;
            _dyi3 = _dyi3 + 1;
        }
    }
    return sorted(out);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {seen = seen_buf; }
    {out = out_buf; }
    {st = st_buf; }
    {_comps_c = _comps_c_buf; }
    {_dycp0 = _dycp0_buf; }
    {ab = ab_buf; }
    {ap = ap_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {q = q_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp5 = _dycp5_buf; }
    {_dycp8 = _dycp8_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    {_dysq1 = _dysq1_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    d = json.load(dg_open("/tmp/up/ib/frame.bones.json", "r"));
    bones = drygon_dgeta_is(d_k, d_v, d_n, "members");
    joints = drygon_dgeta_is(d_k, d_v, d_n, "joints");
            byid_n = 0;
    {
        int b;
        int _dyi5 = 0;
        while (_dyi5 < bones_n) {
            b = bones[_dyi5];
                        byid_n = drygon_dset_ss(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi5 = _dyi5 + 1;
        }
    }
            adj_n = 0;
    {
        int b;
        int _dyi6 = 0;
        while (_dyi6 < bones_n) {
            b = bones[_dyi6];
                        adj_n = drygon_dset_is(adj_k, adj_v, adj_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), ((int[]){0}));
            _dyi6 = _dyi6 + 1;
        }
    }
    {
        int j;
        int _dyi7 = 0;
        while (_dyi7 < joints_n) {
            j = joints[_dyi7];
            ids = drygon_dgeta_is(j_k, j_v, j_n, "bones");
            {
                int i;
                int _dyi8 = 0;
                while (_dyi8 < ids_n) {
                    i = ids[_dyi8];
                    {
                        int k;
                        int _dyi9 = 0;
                        while (_dyi9 < ids_n) {
                            k = ids[_dyi9];
                            if ((i != k)) {
                                drygon_dgeta_is(adj_k, adj_v, adj_n, i).add(k);
                            }
                            _dyi9 = _dyi9 + 1;
                        }
                    }
                    _dyi8 = _dyi8 + 1;
                }
            }
            _dyi7 = _dyi7 + 1;
        }
    }
    c = comps(adj_k, adj_v, adj_n);
            _dycp3_n = 0;
    {
        char* _dyst10 = drygon_substr(c, 0, 10);
        char* x;
        int _dyi10 = 0;
        while (_dyst10[_dyi10] != 0) {
            x = drygon_substr(_dyst10, _dyi10, _dyi10 + 1);
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_bytes_len(x);
            _dycp3_n = (_dycp3_n + 1);
            _dyi10 = _dyi10 + 1;
        }
    }
        int _pra1 = drygon_bytes_len(c);
    char* _pra3 = drygon_ilrepr(_dycp3, _dycp3_n);
if (!pyx_pendq()) printf("joint-graph components: %d sizes %s\n", _pra1, _pra3);
            _dycp4_n = 0;
    {
        int i;
        int _dyi11 = 0;
        while (_dyi11 < 0) {
            i = c[0][_dyi11];
                        _dycp4_n = drygon_dset_ii(_dycp4_k, _dycp4_v, _dycp4_n, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"], 1);
            _dyi11 = _dyi11 + 1;
        }
    }
    int _dsk = 0; while (_dsk < _dycp4_n) { _dysq2[_dsk] = _dycp4_k[_dsk]; _dsk = _dsk + 1; }
    _dysq2_n = _dycp4_n;
    int _dysq2_i = 1; while (_dysq2_i < _dysq2_n) {
        int _dskey = _dysq2[_dysq2_i];
        int _dsj = _dysq2_i - 1;
        while (_dsj >= 0 && (_dysq2[_dsj] > _dskey)) { _dysq2[_dsj + 1] = _dysq2[_dsj]; _dsj = _dsj - 1; }
        _dysq2[_dsj + 1] = _dskey;
        _dysq2_i = _dysq2_i + 1;
    }
    _dysq2_n = _dycp4_n;
                _dycp4_n = 0;
    {
        int i;
        int _dyi12 = 0;
        while (_dyi12 < 0) {
            i = c[0][_dyi12];
                        _dycp4_n = drygon_dset_ii(_dycp4_k, _dycp4_v, _dycp4_n, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"], 1);
            _dyi12 = _dyi12 + 1;
        }
    }
        char* _pra1 = drygon_ilrepr(_dysq2, _dysq2_n);
if (!pyx_pendq()) printf("largest component groups: %s\n", _pra1);
    tol = 0.02;
            shaft_n = 0;
    {
        int b;
        int _dyi13 = 0;
        while (_dyi13 < bones_n) {
            b = bones[_dyi13];
                        shaft_n = drygon_dset_is(shaft_k, shaft_v, shaft_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), ((int[]){0}));
            _dyi13 = _dyi13 + 1;
        }
    }
    n_contact = 0;
    {
        int b;
        int _dyi14 = 0;
        while (_dyi14 < bones_n) {
            b = bones[_dyi14];
            {
                char* _dyl15[2];
                _dyl15[0] = "head";
                _dyl15[1] = "tail";
                char* end;
                int _dyi15 = 0;
                while (_dyi15 < 2) {
                    end = _dyl15[_dyi15];
                    p = drygon_dgeta_is(b_k, b_v, b_n, end);
                    {
                        int o;
                        int _dyi16 = 0;
                        while (_dyi16 < bones_n) {
                            o = bones[_dyi16];
                            if ((drygon_dgeta_is(o_k, o_v, o_n, "id") == drygon_dgeta_is(b_k, b_v, b_n, "id"))) {
                                continue;
                            }
                            int* _tup1 = seg_dist(p, drygon_dgeta_is(o_k, o_v, o_n, "head"), (char**)0, (int**)0, 0);
                            dd = _tup1[0];
                            t = _tup1[1];
                            if ((dd <= tol)) {
                                drygon_dgeta_is(shaft_k, shaft_v, shaft_n, drygon_dgeta_is(b_k, b_v, b_n, "id")).add(drygon_dgeta_is(o_k, o_v, o_n, "id"));
                                drygon_dgeta_is(shaft_k, shaft_v, shaft_n, drygon_dgeta_is(o_k, o_v, o_n, "id")).add(drygon_dgeta_is(b_k, b_v, b_n, "id"));
                                n_contact += 1;
                            }
                            _dyi16 = _dyi16 + 1;
                        }
                    }
                    _dyi15 = _dyi15 + 1;
                }
            }
            _dyi14 = _dyi14 + 1;
        }
    }
    printf("shaft contacts: %d\n", n_contact);
        { int _dqi; for (_dqi = 0; _dqi < adj_n && _dqi < 512; _dqi++) _ex0[_dqi] = adj_k[_dqi]; _ex0_n = adj_n; }
            both_n = 0;
    {
        char* i;
        int _dyi17 = 0;
        while (_dyi17 < _ex0_n) {
            i = _ex0[_dyi17];
                        both_n = drygon_dset_is(both_k, both_v, both_n, i, (drygon_dgeta_is(adj_k, adj_v, adj_n, i) | drygon_dgeta_is(shaft_k, shaft_v, shaft_n, i)));
            _dyi17 = _dyi17 + 1;
        }
    }
    c2 = comps(both_k, both_v, both_n);
            _dycp5_n = 0;
    {
        char* _dyst18 = drygon_substr(c2, 0, 10);
        char* x;
        int _dyi18 = 0;
        while (_dyst18[_dyi18] != 0) {
            x = drygon_substr(_dyst18, _dyi18, _dyi18 + 1);
            _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = drygon_bytes_len(x);
            _dycp5_n = (_dycp5_n + 1);
            _dyi18 = _dyi18 + 1;
        }
    }
        int _pra1 = drygon_bytes_len(c2);
    char* _pra3 = drygon_ilrepr(_dycp5, _dycp5_n);
if (!pyx_pendq()) printf("joint+shaft components: %d sizes %s\n", _pra1, _pra3);
            _dycp6_n = 0;
    {
        int i;
        int _dyi19 = 0;
        while (_dyi19 < 0) {
            i = c2[0][_dyi19];
                        _dycp6_n = drygon_dset_ii(_dycp6_k, _dycp6_v, _dycp6_n, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"], 1);
            _dyi19 = _dyi19 + 1;
        }
    }
    int _dsk = 0; while (_dsk < _dycp6_n) { _dysq3[_dsk] = _dycp6_k[_dsk]; _dsk = _dsk + 1; }
    _dysq3_n = _dycp6_n;
    int _dysq3_i = 1; while (_dysq3_i < _dysq3_n) {
        int _dskey = _dysq3[_dysq3_i];
        int _dsj = _dysq3_i - 1;
        while (_dsj >= 0 && (_dysq3[_dsj] > _dskey)) { _dysq3[_dsj + 1] = _dysq3[_dsj]; _dsj = _dsj - 1; }
        _dysq3[_dsj + 1] = _dskey;
        _dysq3_i = _dysq3_i + 1;
    }
    _dysq3_n = _dycp6_n;
                _dycp6_n = 0;
    {
        int i;
        int _dyi20 = 0;
        while (_dyi20 < 0) {
            i = c2[0][_dyi20];
                        _dycp6_n = drygon_dset_ii(_dycp6_k, _dycp6_v, _dycp6_n, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"], 1);
            _dyi20 = _dyi20 + 1;
        }
    }
        char* _pra1 = drygon_ilrepr(_dysq3, _dysq3_n);
if (!pyx_pendq()) printf("largest groups: %s\n", _pra1);
            _dycp7_n = 0;
    {
        int i;
        int _dyi21 = 0;
        while (_dyi21 < comp_n) {
            i = comp[_dyi21];
                        _dycp7_n = drygon_dset_is(_dycp7_k, _dycp7_v, _dycp7_n, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"], 1);
            _dyi21 = _dyi21 + 1;
        }
    }
    int _dsk = 0; while (_dsk < _dycp7_n) { _dysq4[_dsk] = _dycp7_k[_dsk]; _dsk = _dsk + 1; }
    _dysq4_n = _dycp7_n;
    int _dysq4_i = 1; while (_dysq4_i < _dysq4_n) {
        char* _dskey = _dysq4[_dysq4_i];
        int _dsj = _dysq4_i - 1;
        while (_dsj >= 0 && (drygon_strcmp2(_dysq4[_dsj], _dskey) > 0)) { _dysq4[_dsj + 1] = _dysq4[_dsj]; _dsj = _dsj - 1; }
        _dysq4[_dsj + 1] = _dskey;
        _dysq4_i = _dysq4_i + 1;
    }
    _dysq4_n = _dycp7_n;
    {
        char* _dyst22 = drygon_substr(c2, 0, 6);
        char* comp;
        int _dyi22 = 0;
        while (_dyst22[_dyi22] != 0) {
            comp = drygon_substr(_dyst22, _dyi22, _dyi22 + 1);
                                                _dycp7_n = 0;
            {
                char* i;
                int _dyi23 = 0;
                while (comp[_dyi23] != 0) {
                    i = drygon_substr(comp, _dyi23, _dyi23 + 1);
                                        _dycp7_n = drygon_dset_is(_dycp7_k, _dycp7_v, _dycp7_n, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"], 1);
                    _dyi23 = _dyi23 + 1;
                }
            }
                        int _pra1 = drygon_bytes_len(comp);
            char* _pra2 = drygon_slrepr(_dysq4, _dysq4_n);
if (!pyx_pendq()) printf("  comp %d %s\n", _pra1, _pra2);
            _dyi22 = _dyi22 + 1;
        }
    }
    {
        char* _dyst24 = drygon_substr(c2, 1, 2147483647);
        char* comp;
        int _dyi24 = 0;
        while (_dyst24[_dyi24] != 0) {
            comp = drygon_substr(_dyst24, _dyi24, _dyi24 + 1);
                                    _dycp8_n = 0;
            {
                char* _dyst25 = drygon_substr(comp, 0, 8);
                char* i;
                int _dyi25 = 0;
                while (_dyst25[_dyi25] != 0) {
                    i = drygon_substr(_dyst25, _dyi25, _dyi25 + 1);
                    _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = ((char*[]){i, ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, i)))["group"]});
                    _dycp8_n = (_dycp8_n + 1);
                    _dyi25 = _dyi25 + 1;
                }
            }
                        int _pra1 = drygon_bytes_len(comp);
            char* _pra2 = drygon_ilrepr(_dycp8, _dycp8_n);
if (!pyx_pendq()) printf("  loose %d %s\n", _pra1, _pra2);
            _dyi24 = _dyi24 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
