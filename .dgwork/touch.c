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

int n;
int pts;
int ids;
int i;
int k;
int bid;
int mine;
char* ax;
int p;
int lo;
int hi;
int q;
int oid;

int iterable_n;
int* iterable;

double d;
double v;

double best_buf[DRYGON_SLOT_CAP]; static double * best = best_buf;
static int best_cap = DRYGON_SLOT_CAP;
int best_n;
int torso_buf[DRYGON_SLOT_CAP]; static int * torso = torso_buf;
static int torso_cap = DRYGON_SLOT_CAP;
int torso_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int cross_buf[DRYGON_SLOT_CAP]; static int * cross = cross_buf;
static int cross_cap = DRYGON_SLOT_CAP;
int cross_n;
char* _dycp3_buf[DRYGON_SLOT_CAP]; static char* * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
int _dycp5_buf[DRYGON_SLOT_CAP]; static int * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
char* _dycp6_buf[DRYGON_SLOT_CAP]; static char* * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
char* _dycp7_buf[DRYGON_SLOT_CAP]; static char* * _dycp7 = _dycp7_buf;
static int _dycp7_cap = DRYGON_SLOT_CAP;
int _dycp7_n;
double _dycp8_buf[DRYGON_SLOT_CAP]; static double * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
char* _dycp9_buf[DRYGON_SLOT_CAP]; static char* * _dycp9 = _dycp9_buf;
static int _dycp9_cap = DRYGON_SLOT_CAP;
int _dycp9_n;
char* _dycp10_buf[DRYGON_SLOT_CAP]; static char* * _dycp10 = _dycp10_buf;
static int _dycp10_cap = DRYGON_SLOT_CAP;
int _dycp10_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

int bags_k[DRYGON_SLOT_CAP];
int bags_v[DRYGON_SLOT_CAP];
int bags_n;
int bags_kk[DRYGON_SLOT_CAP];
int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
int _dycp2_k[DRYGON_SLOT_CAP];
int _dycp2_v[DRYGON_SLOT_CAP];
int _dycp2_n;
int _dycp2_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* o_k[DRYGON_SLOT_CAP];
int o_v[DRYGON_SLOT_CAP];
int o_n;
int o_kk[DRYGON_SLOT_CAP];
char* tb_k[DRYGON_SLOT_CAP];
int tb_v[DRYGON_SLOT_CAP];
int tb_n;
int tb_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _dycp3_k[DRYGON_SLOT_CAP];
double _dycp3_v[DRYGON_SLOT_CAP];
int _dycp3_n;
int _dycp3_kk[DRYGON_SLOT_CAP];
int _dycp6_k[DRYGON_SLOT_CAP];
double _dycp6_v[DRYGON_SLOT_CAP];
int _dycp6_n;
int _dycp6_kk[DRYGON_SLOT_CAP];
int _dycp7_k[DRYGON_SLOT_CAP];
double _dycp7_v[DRYGON_SLOT_CAP];
int _dycp7_n;
int _dycp7_kk[DRYGON_SLOT_CAP];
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


int _dylit0[1];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {best = best_buf; }
    {torso = torso_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {cross = cross_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {_dycp6 = _dycp6_buf; }
    {_dycp7 = _dycp7_buf; }
    {_dycp8 = _dycp8_buf; }
    {_dycp9 = _dycp9_buf; }
    {_dycp10 = _dycp10_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Where does an upper arm's mesh actually touch the torso's mesh?\n\nNo rule is applied here. For each upper arm, every one of its own mesh points is\nmeasured against every torso-group mesh point, and the closest pair is reported\nwith the two points and the bones that own them.\n";
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    long long* _tup1 = (long long*)(bb.read_cloud("/tmp/up/ib/frame.bin"));
    n = _tup1[0];
    pts = _tup1[1];
    ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n);
        bags_n = 0;
    for (i = (0 - 1); ((i + 1) < n); i = i) {
        i = i + 1;
        if ((ids[i] > 0)) {
            ((void)0);
        }
    }
    res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, 0);
            byid_n = 0;
    {
        int b;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi1];
                        byid_n = drygon_dset_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi1 = _dyi1 + 1;
        }
    }
        torso_n = 0;
    {
        int b;
        int _dyi2 = 0;
        while (_dyi2 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi2];
            if ((drygon_dgeta_is(b_k, b_v, b_n, "group") == "torso")) {
                torso[(torso_n) < 0 ? torso_n + (torso_n) : (torso_n)] = b;
                torso_n = (torso_n + 1);
            }
            _dyi2 = _dyi2 + 1;
        }
    }
                _dycp2_n = 0;
    {
        int k;
        int _dyi3 = 0;
        while (_dyi3 < 0) {
                        _dycp2_n = drygon_dset_ii(_dycp2_k, _dycp2_v, _dycp2_n, k, _dycp0_n);
            _dyi3 = _dyi3 + 1;
        }
    }
    printf("bones by link: %s\n", drygon_drepr_ii(_dycp2_k, _dycp2_v, _dycp2_n));
        cross_n = 0;
    {
        int b;
        int _dyi4 = 0;
        while (_dyi4 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi4];
            if ((((drygon_dgeta_is(b_k, b_v, b_n, "link") == "group")) ? ((((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "parent"))))["group"] != drygon_dgeta_is(b_k, b_v, b_n, "group"))) : ((drygon_dgeta_is(b_k, b_v, b_n, "link") == "group")))) {
                cross[(cross_n) < 0 ? cross_n + (cross_n) : (cross_n)] = b;
                cross_n = (cross_n + 1);
            }
            _dyi4 = _dyi4 + 1;
        }
    }
        int _pra1 = cross_n;
if (!pyx_pendq()) printf("group links that cross a group: %d\n", _pra1);
    {
        int b;
        int _dyi5 = 0;
        while (_dyi5 < cross_n) {
            b = cross[_dyi5];
            printf("%s\n", drygon_pfmt("   bone %d (%s) -> parent %d (%s)", 0, drygon_dgeta_is(b_k, b_v, b_n, "id"), drygon_dgeta_is(b_k, b_v, b_n, "group"), drygon_dgeta_is(b_k, b_v, b_n, "parent"), ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "parent"))))["group"], 0, 0));
            _dyi5 = _dyi5 + 1;
        }
    }
    {
        int _dyl6[2];
        _dyl6[0] = 87;
        _dyl6[1] = 117;
        int bid;
        int _dyi6 = 0;
        while (_dyi6 < 2) {
            bid = _dyl6[_dyi6];
            b = drygon_dgeta_si(byid_k, byid_v, byid_n, bid);
            mine = drygon_dgeta_ii(bags_k, bags_v, bags_n, bid);
            printf("\n");
            printf("%s\n", drygon_pfmt("=== upper arm %d (%s) ===", 0, bid, drygon_dgeta_is(b_k, b_v, b_n, "group"), 0, 0, 0, 0));
                                    _dycp3_n = 0;
            {
                int v;
                int _dyi7 = 0;
                while (_dyi7 < 0) {
                    v = drygon_dgeta_is(b_k, b_v, b_n, "centroid")[_dyi7];
                    _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                    _dycp3_n = (_dycp3_n + 1);
                    _dyi7 = _dyi7 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("  mesh points %d  centroid %s", 8, drygon_bytes_len(mine), (long)drygon_slrepr(_dycp3, _dycp3_n), 0, 0, 0, 0));
            {
                char* _dyst8 = "xyz";
                char* ax;
                int k;
                int _dyi8 = 0;
                while (_dyst8[_dyi8] != 0) {
                    k = _dyi8;
                    ax = drygon_substr(_dyst8, _dyi8, _dyi8 + 1);
                                                            _dycp4_n = 0;
                    {
                        int p;
                        int _dyi9 = 0;
                        while (_dyi9 < mine_n) {
                            p = mine[_dyi9];
                            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = p[k];
                            _dycp4_n = (_dycp4_n + 1);
                            _dyi9 = _dyi9 + 1;
                        }
                    }
                    lo = drygon_lmin_int(_dycp4, _dycp4_n);
                                                            _dycp5_n = 0;
                    {
                        int p;
                        int _dyi10 = 0;
                        while (_dyi10 < mine_n) {
                            p = mine[_dyi10];
                            _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = p[k];
                            _dycp5_n = (_dycp5_n + 1);
                            _dyi10 = _dyi10 + 1;
                        }
                    }
                    hi = drygon_lmax_int(_dycp5, _dycp5_n);
                    printf("%s\n", drygon_pfmt("  mesh %s %.3f .. %.3f", 2, (long)(ax), lo, hi, 0, 0, 0));
                    _dyi8 = _dyi8 + 1;
                }
            }
            if (1 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 1, (int)sizeof(*best)); }
            best[0] = 9.9;
            if (2 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 2, (int)sizeof(*best)); }
            best[1] = (NULL) + 0.0;
            if (3 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 3, (int)sizeof(*best)); }
            best[2] = (NULL) + 0.0;
            if (4 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 4, (int)sizeof(*best)); }
            best[3] = (NULL) + 0.0;
            best_n = 4;
            {
                int p;
                int _dyi11 = 0;
                while (_dyi11 < mine_n) {
                    p = mine[_dyi11];
                    {
                        int o;
                        int _dyi12 = 0;
                        while (_dyi12 < torso_n) {
                            o = torso[_dyi12];
                            {
                                int q;
                                int _dyi13 = 0;
                                while (_dyi13 < 0) {
                                    q = drygon_dgeta_ii(bags_k, bags_v, bags_n, drygon_dgeta_is(o_k, o_v, o_n, "id"))[_dyi13];
                                    d = drygon_m_sqrt(((drygon_pow((p[0] - q[0]), 2) + drygon_pow((p[1] - q[1]), 2)) + drygon_pow((p[2] - q[2]), 2)));
                                    if ((d < best[drygon_lidx(0, best_n)])) {
                                        if (1 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 1, (int)sizeof(*best)); }
                                        best[0] = d;
                                        if (2 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 2, (int)sizeof(*best)); }
                                        best[1] = (p) + 0.0;
                                        if (3 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 3, (int)sizeof(*best)); }
                                        best[2] = (q) + 0.0;
                                        if (4 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 4, (int)sizeof(*best)); }
                                        best[3] = (drygon_dgeta_is(o_k, o_v, o_n, "id")) + 0.0;
                                        best_n = 4;
                                    }
                                    _dyi13 = _dyi13 + 1;
                                }
                            }
                            _dyi12 = _dyi12 + 1;
                        }
                    }
                    _dyi11 = _dyi11 + 1;
                }
            }
            d = best[0];
            p = best[1];
            q = best[2];
            oid = best[3];
            printf("%s\n", drygon_pfmt("  closest gap to the torso mesh: %.4f", 1, drygon_dbits(d), 0, 0, 0, 0, 0));
                                    _dycp6_n = 0;
            {
                int v;
                int _dyi14 = 0;
                while (_dyi14 < p_n) {
                    v = p[_dyi14];
                    _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                    _dycp6_n = (_dycp6_n + 1);
                    _dyi14 = _dyi14 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("    arm point   %s", 2, (long)drygon_slrepr(_dycp6, _dycp6_n), 0, 0, 0, 0, 0));
                                    _dycp7_n = 0;
            {
                int v;
                int _dyi15 = 0;
                while (_dyi15 < q_n) {
                    v = q[_dyi15];
                    _dycp7[(_dycp7_n) < 0 ? _dycp7_n + (_dycp7_n) : (_dycp7_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                    _dycp7_n = (_dycp7_n + 1);
                    _dyi15 = _dyi15 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("    torso point %s  (torso bone %d)", 2, (long)drygon_slrepr(_dycp7, _dycp7_n), oid, 0, 0, 0, 0));
                                    _dycp9_n = 0;
            {
                double v;
                int _dyi16 = 0;
                while (_dyi16 < _dycp8_n) {
                    v = _dycp8[_dyi16];
                                        _dycp8_n = 0;
                    for (k = 0; (k < 3); k += 1) {
                        _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = ((p[k] + q[k]) * 0.5);
                        _dycp8_n = (_dycp8_n + 1);
                    }
                    _dycp9[(_dycp9_n) < 0 ? _dycp9_n + (_dycp9_n) : (_dycp9_n)] = drygon_pfmt("%.3f", 1, drygon_dbits(v), 0, 0, 0, 0, 0);
                    _dycp9_n = (_dycp9_n + 1);
                    _dyi16 = _dyi16 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("    middle      %s", 2, (long)drygon_slrepr(_dycp9, _dycp9_n), 0, 0, 0, 0, 0));
            printf("%s\n", drygon_pfmt("    that arm point is %.3f from head, %.3f from tail", 0, bb.dist3(p, drygon_dgeta_is(b_k, b_v, b_n, "head")), bb.dist3(p, drygon_dgeta_is(b_k, b_v, b_n, "tail")), 0, 0, 0, 0));
            tb = drygon_dgeta_si(byid_k, byid_v, byid_n, oid);
                                    _dycp10_n = 0;
            {
                int v;
                int _dyi17 = 0;
                while (_dyi17 < 0) {
                    v = drygon_dgeta_is(tb_k, tb_v, tb_n, "mid")[_dyi17];
                    _dycp10[(_dycp10_n) < 0 ? _dycp10_n + (_dycp10_n) : (_dycp10_n)] = drygon_pfmt("%.3f", 1, drygon_dbits(v), 0, 0, 0, 0, 0);
                    _dycp10_n = (_dycp10_n + 1);
                    _dyi17 = _dyi17 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("    parent bone %d: mid %s len %.3f", 8, oid, (long)drygon_slrepr(_dycp10, _dycp10_n), drygon_dgeta_is(tb_k, tb_v, tb_n, "length"), 0, 0, 0));
            _dyi6 = _dyi6 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
