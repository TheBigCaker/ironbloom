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

char* cloud;
int n;
int pts;
int ids;
int f;
int side;
int i;
int bid;
int g;
int mine;
int o;
int p;
int q;
int d;
int v;

int iterable_n;
int* iterable;

int ups_buf[DRYGON_SLOT_CAP]; static int * ups = ups_buf;
static int ups_cap = DRYGON_SLOT_CAP;
int ups_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
int row_buf[DRYGON_SLOT_CAP]; static int * row = row_buf;
static int row_cap = DRYGON_SLOT_CAP;
int row_n;
int _dysq1_buf[DRYGON_SLOT_CAP]; static int * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
int _dysq2_buf[DRYGON_SLOT_CAP]; static int * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;

int grp_k[DRYGON_SLOT_CAP];
int grp_v[DRYGON_SLOT_CAP];
int grp_n;
int grp_kk[DRYGON_SLOT_CAP];
int bags_k[DRYGON_SLOT_CAP];
int bags_v[DRYGON_SLOT_CAP];
int bags_n;
int bags_kk[DRYGON_SLOT_CAP];
int best_k[DRYGON_SLOT_CAP];
int best_v[DRYGON_SLOT_CAP];
int best_n;
int best_kk[DRYGON_SLOT_CAP];
char* m_k[DRYGON_SLOT_CAP];
int m_v[DRYGON_SLOT_CAP];
int m_n;
int m_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[1];
int _dylit2[1];
int _dylit3[1];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {ups = ups_buf; }
    {_dycp0 = _dycp0_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "For each upper arm, the closest mesh point of every other group, on both\nframes. If the arm's sleeve touches the body anywhere, this names the group.";
    /* import */
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    _dysq0_n = drygon_lslice_i(_dysq0, ups, ups_n, 0, 2147483647);
    _dysq0_n = drygon_sort_i(_dysq0, _dysq0_n);
    row_n = drygon_lslice_i(row, _dycp0, _dycp0_n, 0, 2147483647);
    row_n = drygon_sort_i(row, row_n);
    _dysq1_n = drygon_lslice_i(_dysq1, row, row_n, 0, 4);
    {
        char* _dyl1[2];
        _dyl1[0] = "/tmp/up/ib/frame.bin";
        _dyl1[1] = "/tmp/up/ib/both.side1.bin";
        char* cloud;
        int _dyi1 = 0;
        while (_dyi1 < 2) {
            cloud = _dyl1[_dyi1];
            long long* _tup1 = (long long*)(bb.read_cloud(cloud));
            n = _tup1[0];
            pts = _tup1[1];
            ids = bb.read_bone_ids(str_concat(drygon_substr(cloud, 0, (- 4)), ".bone.bin"), n);
                        f = dg_open(str_concat(drygon_substr(cloud, 0, (- 4)), ".json"), "r");
{
                side = json.load(f);
            }
            dg_fdclose(f);
                                    grp_n = 0;
            {
                int m;
                int _dyi2 = 0;
                while (_dyi2 < 0) {
                                        grp_n = drygon_dset_ii(grp_k, grp_v, grp_n, drygon_dgeta_is(m_k, m_v, m_n, "bone"), drygon_dget_is(m_k, m_v, m_n, "parent"));
                    _dyi2 = _dyi2 + 1;
                }
            }
                        bags_n = 0;
            for (i = (0 - 1); ((i + 1) < n); i = i) {
                i = i + 1;
                if ((ids[i] > 0)) {
                    ((void)0);
                }
            }
                        ups_n = 0;
            {
                int bid;
                int g;
                                int _dyi3 = 0;
                while (_dyi3 < grp_n) {
                    bid = grp_k[_dyi3];
                    g = grp_v[_dyi3];
                    if ((g == "upper")) {
                        ups[(ups_n) < 0 ? ups_n + (ups_n) : (ups_n)] = bid;
                        ups_n = (ups_n + 1);
                    }
                    _dyi3 = _dyi3 + 1;
                }
            }
            printf("\n");
            printf("%s\n", drygon_pfmt("%s  upper arms %s", 10, (long)(drygon_split_at(cloud, "/", (- 1))), (long)drygon_ilrepr(ups, ups_n), 0, 0, 0, 0));
            {
                int bid;
                int _dyi4 = 0;
                while (_dyi4 < _dysq0_n) {
                    bid = _dysq0[_dyi4];
                    mine = (drygon_dhas_i(bags_k, bags_n, bid) ? drygon_dget_ii(bags_k, bags_v, bags_n, bid) : ((int[]){0}));
                    if ((!mine)) {
                        continue;
                    }
                                        best_n = 0;
                    {
                        int o;
                        int g;
                                                int _dyi5 = 0;
                        while (_dyi5 < grp_n) {
                            o = grp_k[_dyi5];
                            g = grp_v[_dyi5];
                            if ((((((o == bid)) ? ((o == bid)) : ((g == 0)))) ? ((((o == bid)) ? ((o == bid)) : ((g == 0)))) : (((g == "upper") || (g == "fore") || (g == "hand"))))) {
                                continue;
                            }
                            {
                                int p;
                                int _dyi6 = 0;
                                while (_dyi6 < mine_n) {
                                    p = mine[_dyi6];
                                    {
                                        int q;
                                        int _dyi7 = 0;
                                        while (_dyi7 < 0) {
                                            d = ((drygon_pow((p[0] - q[0]), 2) + drygon_pow((p[1] - q[1]), 2)) + drygon_pow((p[2] - q[2]), 2));
                                            if ((((!drygon_dhas_i(best_k, best_n, g))) ? ((!drygon_dhas_i(best_k, best_n, g))) : ((d < drygon_dgeta_ii(best_k, best_v, best_n, g)[0])))) {
                                                best_n = drygon_dset_ii(best_k, best_v, best_n, g, ((int[]){d, o, p, q}));
                                            }
                                            _dyi7 = _dyi7 + 1;
                                        }
                                    }
                                    _dyi6 = _dyi6 + 1;
                                }
                            }
                            _dyi5 = _dyi5 + 1;
                        }
                    }
                    _dysq2_n = drygon_lslice_i(_dysq2, _dycp0, _dycp0_n, 0, 2147483647);
                    _dysq2_n = drygon_sort_i(_dysq2, _dysq2_n);
                                                            _dycp0_n = 0;
                    {
                        int g;
                        int v;
                                                int _dyi8 = 0;
                        while (_dyi8 < best_n) {
                            g = best_k[_dyi8];
                            v = best_v[_dyi8];
                            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = ((int[]){drygon_m_sqrt(v[0]), g, v[1]});
                            _dycp0_n = (_dycp0_n + 1);
                            _dyi8 = _dyi8 + 1;
                        }
                    }
                                        printf("%s\n", drygon_pfmt("  bone %d: closest to each other group", 0, bid, 0, 0, 0, 0, 0));
                    {
                        int char* d;
                        char* g;
                        char* o;
                                                int _dyi9 = 0;
                        while (_dyi9 < _dysq1_n) {
                            TUPLE = _dysq1[_dyi9];
                            printf("%s\n", drygon_pfmt("     %-6s %.4f  (bone %d)", 0, g, d, o, 0, 0, 0));
                            _dyi9 = _dyi9 + 1;
                        }
                    }
                    _dyi4 = _dyi4 + 1;
                }
            }
            _dyi1 = _dyi1 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
