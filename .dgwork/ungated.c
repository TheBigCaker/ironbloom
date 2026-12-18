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

char* tag;
char* cloud;
int bones;
int hw;
int owner;
int p;
int o;
int ta;
int tb;
int reach;
int i;
int a;
char* child;
char* parent;
int x;
int y;

int iterable_n;
int* iterable;

double cell;

int PAIRS_buf[DRYGON_SLOT_CAP]; static int * PAIRS = PAIRS_buf;
static int PAIRS_cap = DRYGON_SLOT_CAP;
int PAIRS_n;
char* PAIRS_lx[DRYGON_SLOT_CAP];
int PAIRS_k0[DRYGON_SLOT_CAP];
int PAIRS_k1[DRYGON_SLOT_CAP];
char* PAIRS_s0[DRYGON_SLOT_CAP];
char* PAIRS_s1[DRYGON_SLOT_CAP];
int k_dl_buf[DRYGON_SLOT_CAP]; static int * k_dl = k_dl_buf;
static int k_dl_cap = DRYGON_SLOT_CAP;
int k_dl_n;
int found_buf[DRYGON_SLOT_CAP]; static int * found = found_buf;
static int found_cap = DRYGON_SLOT_CAP;
int found_n;
int found_k0[DRYGON_SLOT_CAP];
int found_k1[DRYGON_SLOT_CAP];
char* found_s0[DRYGON_SLOT_CAP];
char* found_s1[DRYGON_SLOT_CAP];
int kids_buf[DRYGON_SLOT_CAP]; static int * kids = kids_buf;
static int kids_cap = DRYGON_SLOT_CAP;
int kids_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int joined_buf[DRYGON_SLOT_CAP]; static int * joined = joined_buf;
static int joined_cap = DRYGON_SLOT_CAP;
int joined_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _ex0_buf[DRYGON_SLOT_CAP]; static int * _ex0 = _ex0_buf;
static int _ex0_cap = DRYGON_SLOT_CAP;
int _ex0_n;

int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
int touch_k[DRYGON_SLOT_CAP];
int touch_v[DRYGON_SLOT_CAP];
int touch_n;
int touch_kk[DRYGON_SLOT_CAP];
int grid_k[DRYGON_SLOT_CAP];
int grid_v[DRYGON_SLOT_CAP];
int grid_n;
int grid_kk[DRYGON_SLOT_CAP];
int segs_k[DRYGON_SLOT_CAP];
int segs_v[DRYGON_SLOT_CAP];
int segs_n;
int segs_kk[DRYGON_SLOT_CAP];
int pars_k[DRYGON_SLOT_CAP];
int pars_v[DRYGON_SLOT_CAP];
int pars_n;
int pars_kk[DRYGON_SLOT_CAP];
int _dycp0_k[DRYGON_SLOT_CAP];
int _dycp0_v[DRYGON_SLOT_CAP];
int _dycp0_n;
int _dycp0_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* k_k[DRYGON_SLOT_CAP];
int k_v[DRYGON_SLOT_CAP];
int k_n;
int k_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[2];
int _dylit2[2];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {PAIRS = PAIRS_buf; }
    {k_dl = k_dl_buf; }
    {found = found_buf; }
    {kids = kids_buf; }
    {_dycp1 = _dycp1_buf; }
    {joined = joined_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "The part test with no distance gate: how many pairs does it join, and does it\njoin the limb boundaries?";
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
        PAIRS[0] = 0;
    PAIRS_lx[0] = "('upper', 'torso')";
    PAIRS_s0[0] = "upper";
    PAIRS_s1[0] = "torso";
    PAIRS[1] = 0;
    PAIRS_lx[1] = "('fore', 'upper')";
    PAIRS_s0[1] = "fore";
    PAIRS_s1[1] = "upper";
    PAIRS[2] = 0;
    PAIRS_lx[2] = "('hand', 'fore')";
    PAIRS_s0[2] = "hand";
    PAIRS_s1[2] = "fore";
    PAIRS[3] = 0;
    PAIRS_lx[3] = "('thigh', 'pelvis')";
    PAIRS_s0[3] = "thigh";
    PAIRS_s1[3] = "pelvis";
    PAIRS[4] = 0;
    PAIRS_lx[4] = "('shin', 'thigh')";
    PAIRS_s0[4] = "shin";
    PAIRS_s1[4] = "thigh";
    PAIRS[5] = 0;
    PAIRS_lx[5] = "('foot', 'shin')";
    PAIRS_s0[5] = "foot";
    PAIRS_s1[5] = "shin";
    PAIRS[6] = 0;
    PAIRS_lx[6] = "('neck', 'torso')";
    PAIRS_s0[6] = "neck";
    PAIRS_s1[6] = "torso";
    PAIRS[7] = 0;
    PAIRS_lx[7] = "('head', 'neck')";
    PAIRS_s0[7] = "head";
    PAIRS_s1[7] = "neck";
    PAIRS[8] = 0;
    PAIRS_lx[8] = "('pelvis', 'torso')";
    PAIRS_s0[8] = "pelvis";
    PAIRS_s1[8] = "torso";
    PAIRS_n = 9;
    {
        char* _dyt1_0[2];
        char* _dyt1_1[2];
        _dyt1_0[0] = "jupiter";
        _dyt1_1[0] = "/tmp/up/ib/frame.bin";
        _dyt1_0[1] = "susanoo";
        _dyt1_1[1] = "/tmp/up/ib/both.side1.bin";
        char* tag = 0;
        char* cloud = 0;
        char* tag;
        char* cloud;
                int _dyi1 = 0;
        while (_dyi1 < 2) {
            TUPLE = _dyt1_0[_dyi1];
            tag = _dyt1_0[_dyi1];
            cloud = _dyt1_1[_dyi1];
            res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, 0);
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
hw = _sw1;
            owner = _sw2;
                                    touch_n = 0;
            {
                int b;
                int _dyi3 = 0;
                while (_dyi3 < bones_n) {
                    b = bones[_dyi3];
                                        touch_n = drygon_dset_ii(touch_k, touch_v, touch_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), ((drygon_dgeta_is(b_k, b_v, b_n, "thickness") > 0.005) ? drygon_dgeta_is(b_k, b_v, b_n, "thickness") : 0.005));
                    _dyi3 = _dyi3 + 1;
                }
            }
            cell = 0.05;
                        grid_n = 0;
            {
                char* p;
                char* o;
                                int _dyi4 = 0;
                while (_dyi4 < 0) {
                    if (1 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 1, (int)sizeof(*k_dl)); }
                    k_dl[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[0]), (double)(cell)));
                    if (2 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 2, (int)sizeof(*k_dl)); }
                    k_dl[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[1]), (double)(cell)));
                    if (3 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 3, (int)sizeof(*k_dl)); }
                    k_dl[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[2]), (double)(cell)));
                    k_dl_n = 3;
                    _dylit1[0] = p;
                    _dylit1[1] = o;
                    ((void)0);
                    _dyi4 = _dyi4 + 1;
                }
            }
                                    segs_n = 0;
            {
                int b;
                int _dyi5 = 0;
                while (_dyi5 < bones_n) {
                    b = bones[_dyi5];
                                        segs_n = drygon_dset_ii(segs_k, segs_v, segs_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), ((int[]){drygon_dgeta_is(b_k, b_v, b_n, "head"), drygon_dgeta_is(b_k, b_v, b_n, "tail")}));
                    _dyi5 = _dyi5 + 1;
                }
            }
                        int part_touches(int a, char** b_k, int* b_v, int b_n) {
                "A hardware point owned by a or b that is on both bones.";
                                int _sw3 = drygon_dgeta_ii(touch_k, touch_v, touch_n, a);
                int _sw4 = drygon_dgeta_ii(touch_k, touch_v, touch_n, b);
ta = _sw3;
                tb = _sw4;
                reach = ((ta > tb) ? ta : tb);
                {
                    char* p;
                    char* o;
                                        int _dyi6 = 0;
                    while (_dyi6 < 0) {
                        if ((!((o == a) || (o == b)))) {
                            continue;
                        }
                        if ((((bb.point_seg(p, ) <= ta)) ? ((bb.point_seg(p, ) <= tb)) : ((bb.point_seg(p, ) <= ta)))) {
                            return 1;
                        }
                        _dyi6 = _dyi6 + 1;
                    }
                }
                return 0;
            }
                        found_n = 0;
            for (i = (0 - 1); ((i + 1) < drygon_bytes_len(bones)); i = i) {
                i = i + 1;
                for (k = ((i + 1) - 1); ((k + 1) < drygon_bytes_len(bones)); k = k) {
                    k = k + 1;
                                        int _sw5 = bones[i]["id"];
                    int _sw6 = bones[k]["id"];
a = _sw5;
                    b = _sw6;
                    if (part_touches(a, b_k, b_v, b_n)) {
                        _dylit2[0] = a;
                        _dylit2[1] = b;
                        found_k0[found_n] = a;
                        found_k1[found_n] = b;
                        found[found_n] = 0;
                        found_n = found_n + 1;
                    }
                }
            }
            printf("%s\n", drygon_pfmt("== %s: %d pairs joined by a part, no distance gate", 2, (long)(tag), found_n, 0, 0, 0, 0));
            {
                char* child = 0;
                char* parent = 0;
                char* child;
                char* parent;
                                int _dyi7 = 0;
                while (_dyi7 < PAIRS_n) {
                    child = PAIRS_s0[_dyi7];
                    parent = PAIRS_s1[_dyi7];
                                        kids_n = 0;
                    {
                        int b;
                        int _dyi8 = 0;
                        while (_dyi8 < bones_n) {
                            b = bones[_dyi8];
                            if ((drygon_dgeta_is(b_k, b_v, b_n, "group") == child)) {
                                kids[(kids_n) < 0 ? kids_n + (kids_n) : (kids_n)] = b;
                                kids_n = (kids_n + 1);
                            }
                            _dyi8 = _dyi8 + 1;
                        }
                    }
                                                            pars_n = 0;
                    {
                        int b;
                        int _dyi9 = 0;
                        while (_dyi9 < bones_n) {
                            b = bones[_dyi9];
                            if ((drygon_dgeta_is(b_k, b_v, b_n, "group") == parent)) {
                                                                pars_n = drygon_dset_ii(pars_k, pars_v, pars_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), 1);
                            }
                            _dyi9 = _dyi9 + 1;
                        }
                    }
                    if ((((!(kids_n != 0))) ? ((!(kids_n != 0))) : ((!(pars_n != 0))))) {
                        continue;
                    }
                                        joined_n = 0;
                    {
                        int k;
                        int _dyi10 = 0;
                        while (_dyi10 < kids_n) {
                            k = kids[_dyi10];
                            if (drygon_any_int(_dycp1, _dycp1_n)) {
                                                                { int _dqi; for (_dqi = 0; _dqi < pars_n && _dqi < 512; _dqi++) _ex0[_dqi] = pars_k[_dqi]; _ex0_n = pars_n; }
                                                                _dycp1_n = 0;
                                {
                                    int p;
                                    int _dyi11 = 0;
                                    while (_dyi11 < _ex0_n) {
                                        p = _ex0[_dyi11];
                                                                                                                        _dycp0_n = 0;
                                        {
                                            int x = 0;
                                            int y = 0;
                                            char* x;
                                            char* y;
                                                                                        int _dyi12 = 0;
                                            while (_dyi12 < found_n) {
                                                x = found_k0[_dyi12];
                                                y = found_k1[_dyi12];
                                                                                                _dycp0_n = drygon_dset_ii(_dycp0_k, _dycp0_v, _dycp0_n, itoa10((long)((((x < y) ? x : y) * 1000003 + ((x > y) ? x : y)))), 1);
                                                _dyi12 = _dyi12 + 1;
                                            }
                                        }
                                        _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_dhas_i(_dycp0_k, _dycp0_n, ((int[]){((drygon_dgeta_is(k_k, k_v, k_n, "id") < p) ? drygon_dgeta_is(k_k, k_v, k_n, "id") : p), ((drygon_dgeta_is(k_k, k_v, k_n, "id") > p) ? drygon_dgeta_is(k_k, k_v, k_n, "id") : p)}));
                                        _dycp1_n = (_dycp1_n + 1);
                                        _dyi11 = _dyi11 + 1;
                                    }
                                }
                                joined[(joined_n) < 0 ? joined_n + (joined_n) : (joined_n)] = drygon_dgeta_is(k_k, k_v, k_n, "id");
                                joined_n = (joined_n + 1);
                            }
                            _dyi10 = _dyi10 + 1;
                        }
                    }
                    printf("%s\n", drygon_pfmt("  %-6s -> %-6s  %d of %d bones joined", 10, (long)(child), (long)(parent), joined_n, kids_n, 0, 0));
                    _dyi7 = _dyi7 + 1;
                }
            }
            _dyi1 = _dyi1 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
