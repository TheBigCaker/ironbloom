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

int n;
int pts;
int ids;
int i;
int meta;
int f;
int side;
int bid;
int g;
int p;
int _raw_ends_d;
int q;
int ax;
int hi;
int lo;
int o;
int r;
int _near_torso_d;
int a;
int b;
int ln;
int v;
char* name;
int d;
int other;
int at;

int iterable_n;
int* iterable;

double k;
double tmin;
double tmax;
double t;

int torso_pts_buf[DRYGON_SLOT_CAP]; static int * torso_pts = torso_pts_buf;
static int torso_pts_cap = DRYGON_SLOT_CAP;
int torso_pts_n;
int best_buf[DRYGON_SLOT_CAP]; static int * best = best_buf;
static int best_cap = DRYGON_SLOT_CAP;
int best_n;
int torso_ids_buf[DRYGON_SLOT_CAP]; static int * torso_ids = torso_ids_buf;
static int torso_ids_cap = DRYGON_SLOT_CAP;
int torso_ids_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int c_buf[DRYGON_SLOT_CAP]; static int * c = c_buf;
static int c_cap = DRYGON_SLOT_CAP;
int c_n;
double _dycp1_buf[DRYGON_SLOT_CAP]; static double * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
char* _dycp2_buf[DRYGON_SLOT_CAP]; static char* * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
char* _dycp3_buf[DRYGON_SLOT_CAP]; static char* * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
char* _dycp4_buf[DRYGON_SLOT_CAP]; static char* * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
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
int groups_k[DRYGON_SLOT_CAP];
int groups_v[DRYGON_SLOT_CAP];
int groups_n;
int groups_kk[DRYGON_SLOT_CAP];
int joints_k[DRYGON_SLOT_CAP];
int joints_v[DRYGON_SLOT_CAP];
int joints_n;
int joints_kk[DRYGON_SLOT_CAP];
char* m_k[DRYGON_SLOT_CAP];
int m_v[DRYGON_SLOT_CAP];
int m_n;
int m_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* j_k[DRYGON_SLOT_CAP];
int j_v[DRYGON_SLOT_CAP];
int j_n;
int j_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int c_k[DRYGON_SLOT_CAP];
double c_v[DRYGON_SLOT_CAP];
int c_n;
int c_kk[DRYGON_SLOT_CAP];
int _dycp1_k[DRYGON_SLOT_CAP];
double _dycp1_v[DRYGON_SLOT_CAP];
int _dycp1_n;
int _dycp1_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[1];
int _dylit2[1];
int _dylit3[2];

int* raw_ends(double bid) {
    p = drygon_dgeta_ii(bags_k, bags_v, bags_n, bid);
    k = (double)(drygon_bytes_len(p));
        c_n = 0;
    for (_raw_ends_d = 0; (_raw_ends_d < 3); _raw_ends_d += 1) {
                _dycp0_n = 0;
        {
            int q;
            int _dyi1 = 0;
            while (_dyi1 < p_n) {
                q = p[_dyi1];
                _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = q[_raw_ends_d];
                _dycp0_n = (_dycp0_n + 1);
                _dyi1 = _dyi1 + 1;
            }
        }
        c[(c_n) < 0 ? c_n + (c_n) : (c_n)] = drygon_pdiv((double)(drygon_sum_int(_dycp0, _dycp0_n)), (double)(k));
        c_n = (c_n + 1);
    }
    ax = bb.principal_axis(p, c);
        double _sw1 = 1e9;
    double _sw2 = (- 1e9);
tmin = _sw1;
    tmax = _sw2;
        hi = NULL;
    lo = NULL;
    {
        int q;
        int _dyi2 = 0;
        while (_dyi2 < p_n) {
            q = p[_dyi2];
                                    _dycp1_n = 0;
            for (_raw_ends_d = 0; (_raw_ends_d < 3); _raw_ends_d += 1) {
                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (((q[_raw_ends_d] - c[(_raw_ends_d) < 0 ? c_n + (_raw_ends_d) : (_raw_ends_d)]) * ax[_raw_ends_d])) + 0.0;
                _dycp1_n = (_dycp1_n + 1);
            }
            t = drygon_sum_dbl(_dycp1, _dycp1_n);
            if ((t < tmin)) {
                                double _sw3 = t;
                int _sw4 = q;
tmin = _sw3;
                lo = _sw4;
            }
            if ((t > tmax)) {
                                double _sw5 = t;
                int _sw6 = q;
tmax = _sw5;
                hi = _sw6;
            }
            _dyi2 = _dyi2 + 1;
        }
    }
    drygon_rl_n = 5;
    drygon_rlXn = 0;
    drygon_rlK[0] = 2;
    drygon_rlL[0] = c_n;
    drygon_rlO[0] = drygon_rlXn;
    int _drlj0 = 0;
    while (_drlj0 < c_n) { drygon_rlX[drygon_rlXn + _drlj0] = c[_drlj0]; _drlj0 = _drlj0 + 1; }
    drygon_rlXn = drygon_rlXn + c_n;
    drygon_rl[0] = 0;
    drygon_rl[1] = ax;
    drygon_rl[2] = lo;
    drygon_rl[3] = hi;
    drygon_rl[4] = (tmax - tmin);
    return drygon_rl;
}
int* near_torso(double q, double bone_of) {
    if (1 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 1, (int)sizeof(*best)); }
    best[0] = 9.9;
    if (2 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 2, (int)sizeof(*best)); }
    best[1] = (NULL) + 0.0;
    best_n = 2;
    {
        int o;
        int _dyi3 = 0;
        while (_dyi3 < torso_ids_n) {
            o = torso_ids[_dyi3];
            {
                int r;
                int _dyi4 = 0;
                while (_dyi4 < 0) {
                    r = drygon_dgeta_ii(bags_k, bags_v, bags_n, o)[_dyi4];
                    _near_torso_d = bb.dist3(q, r);
                    if ((_near_torso_d < best[drygon_lidx(0, best_n)])) {
                        if (1 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 1, (int)sizeof(*best)); }
                        best[0] = _near_torso_d;
                        if (2 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 2, (int)sizeof(*best)); }
                        best[1] = o;
                        best_n = 2;
                    }
                    _dyi4 = _dyi4 + 1;
                }
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    drygon_rl_n = best_n;
    int _drlc = 0;
    while (_drlc < best_n) { drygon_rl[_drlc] = best[_drlc]; _drlc = _drlc + 1; }
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {torso_pts = torso_pts_buf; }
    {best = best_buf; }
    {torso_ids = torso_ids_buf; }
    {_dycp0 = _dycp0_buf; }
    {c = c_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "The raw mesh ends of each arm bone: before any socket rule runs.\n\nFor every bone, the principal axis of its own points and the two extreme points\nalong it. Then, for each raw end, the distance to the torso mesh, so the read of\n\"which end sits at the shoulder\" is not made by the socket rule that is being\nchecked.\n";
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    long long* _tup7 = (long long*)(bb.read_cloud("/tmp/up/ib/frame.bin"));
    n = _tup7[0];
    pts = _tup7[1];
    ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n);
        bags_n = 0;
    for (i = (0 - 1); ((i + 1) < n); i = i) {
        i = i + 1;
        if ((ids[i] > 0)) {
            ((void)0);
        }
    }
    meta = bb.read_cloud_full("/tmp/up/ib/frame.bin");
        groups_n = 0;
    /* import */
        f = dg_open("/tmp/up/ib/frame.json", "r");
{
        side = json.load(f);
    }
    dg_fdclose(f);
    {
        int m;
        int _dyi5 = 0;
        while (_dyi5 < 0) {
            groups_n = drygon_dset_ii(groups_k, groups_v, groups_n, drygon_dgeta_is(m_k, m_v, m_n, "bone"), drygon_dget_is(m_k, m_v, m_n, "parent"));
            _dyi5 = _dyi5 + 1;
        }
    }
        torso_ids_n = 0;
    {
        int bid;
        int g;
                int _dyi6 = 0;
        while (_dyi6 < groups_n) {
            bid = groups_k[_dyi6];
            g = groups_v[_dyi6];
            if ((g == "torso")) {
                torso_ids[(torso_ids_n) < 0 ? torso_ids_n + (torso_ids_n) : (torso_ids_n)] = bid;
                torso_ids_n = (torso_ids_n + 1);
            }
            _dyi6 = _dyi6 + 1;
        }
    }
        torso_pts_n = 0;
    {
        int bid;
        int _dyi7 = 0;
        while (_dyi7 < torso_ids_n) {
            bid = torso_ids[_dyi7];
            torso_pts.extend((drygon_dhas_i(bags_k, bags_n, bid) ? drygon_dget_ii(bags_k, bags_v, bags_n, bid) : ((int[]){0})));
            _dyi7 = _dyi7 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("torso bones %d, torso points %d", 0, torso_ids_n, torso_pts_n, 0, 0, 0, 0));
        joints_n = 0;
    res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, 0);
    {
        int j;
        int _dyi8 = 0;
        while (_dyi8 < 0) {
            j = drygon_dgeta_is(res_k, res_v, res_n, "joints")[_dyi8];
            {
                int a;
                int _dyi9 = 0;
                while (_dyi9 < 0) {
                    a = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi9];
                    {
                        int b;
                        int _dyi10 = 0;
                        while (_dyi10 < 0) {
                            b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi10];
                            if ((a != b)) {
                                _dylit3[0] = a;
                                _dylit3[1] = b;
                                drygon_dsd_ii(joints_k, joints_v, &joints_n, itoa10((long)((a * 1000003 + b))), drygon_dgeta_is(j_k, j_v, j_n, "at"));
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
    {
        int _dyl11[6];
        _dyl11[0] = 87;
        _dyl11[1] = 117;
        _dyl11[2] = 88;
        _dyl11[3] = 89;
        _dyl11[4] = 118;
        _dyl11[5] = 119;
        int bid;
        int _dyi11 = 0;
        while (_dyi11 < 6) {
            bid = _dyl11[_dyi11];
            if ((!drygon_dhas_i(bags_k, bags_n, bid))) {
                continue;
            }
            int* _tup8 = raw_ends(bid);
            { int _drd = 0; while (_drd < drygon_rlL[0]) { c[_drd] = drygon_rlX[drygon_rlO[0] + _drd]; _drd = _drd + 1; } }
            c_n = drygon_rlL[0];
            ax = _tup8[1];
            lo = _tup8[2];
            hi = _tup8[3];
            ln = _tup8[4];
            printf("\n");
                                    _dycp2_n = 0;
            {
                int v;
                int _dyi12 = 0;
                while (_dyi12 < c_n) {
                    v = c[_dyi12];
                    _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                    _dycp2_n = (_dycp2_n + 1);
                    _dyi12 = _dyi12 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("bone %3d %-5s raw length %.3f  centroid %s", 128, bid, drygon_dget_ii(groups_k, groups_v, groups_n, bid), ln, (long)drygon_slrepr(_dycp2, _dycp2_n), 0, 0));
            {
                char* _dyt13_0[2];
                int _dyt13_1[2];
                _dyt13_0[0] = "end A";
                _dyt13_1[0] = lo;
                _dyt13_0[1] = "end B";
                _dyt13_1[1] = hi;
                char* name = 0;
                int q = 0;
                char* name;
                int q;
                                int _dyi13 = 0;
                while (_dyi13 < 2) {
                    TUPLE = _dyt13_0[_dyi13];
                    name = _dyt13_0[_dyi13];
                    q = _dyt13_1[_dyi13];
                    int* _tup9 = near_torso(q, NULL);
                    d = _tup9[0];
                    o = _tup9[1];
                                                            _dycp3_n = 0;
                    {
                        int v;
                        int _dyi14 = 0;
                        while (_dyi14 < q_n) {
                            v = q[_dyi14];
                            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                            _dycp3_n = (_dycp3_n + 1);
                            _dyi14 = _dyi14 + 1;
                        }
                    }
                    printf("%s\n", drygon_pfmt("   %s %s  nearest torso %.3f (bone %d)", 10, (long)(name), (long)drygon_slrepr(_dycp3, _dycp3_n), d, o, 0, 0));
                    _dyi13 = _dyi13 + 1;
                }
            }
            {
                int _dyl15[6];
                _dyl15[0] = 88;
                _dyl15[1] = 89;
                _dyl15[2] = 87;
                _dyl15[3] = 118;
                _dyl15[4] = 119;
                _dyl15[5] = 117;
                int other;
                int _dyi15 = 0;
                while (_dyi15 < 6) {
                    other = _dyl15[_dyi15];
                    if ((((other == bid)) ? ((other == bid)) : ((!drygon_dhas_i(joints_k, joints_n, ((int[]){bid, other})))))) {
                        continue;
                    }
                    at = drygon_dgeta_ii(joints_k, joints_v, joints_n, itoa10((long)((bid * 1000003 + other))));
                                                            _dycp4_n = 0;
                    {
                        int v;
                        int _dyi16 = 0;
                        while (_dyi16 < at_n) {
                            v = at[_dyi16];
                            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                            _dycp4_n = (_dycp4_n + 1);
                            _dyi16 = _dyi16 + 1;
                        }
                    }
                    printf("%s\n", drygon_pfmt("   joint with %3d at %s  dist to end A %.3f  end B %.3f", 8, other, (long)drygon_slrepr(_dycp4, _dycp4_n), bb.dist3(at, lo), bb.dist3(at, hi), 0, 0));
                    _dyi15 = _dyi15 + 1;
                }
            }
            _dyi11 = _dyi11 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
