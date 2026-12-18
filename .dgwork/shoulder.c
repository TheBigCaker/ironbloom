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

int f;
int meta;
int _ex0;
char* m;
int v;
int o;

int iterable_n;
int* iterable;

char* _dycp0_buf[DRYGON_SLOT_CAP]; static char* * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
char* _dycp1_buf[DRYGON_SLOT_CAP]; static char* * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int others_buf[DRYGON_SLOT_CAP]; static int * others = others_buf;
static int others_cap = DRYGON_SLOT_CAP;
int others_n;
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

int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* par_k[DRYGON_SLOT_CAP];
int par_v[DRYGON_SLOT_CAP];
int par_n;
int par_kk[DRYGON_SLOT_CAP];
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


int _dylit0[1];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {others = others_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Where does the frame put the shoulder? Look at the arm bones, the joints\nthat touch them, and the torso's own shape. No new rule, just the facts.";
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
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
        f = dg_open("/tmp/up/ib/frame.json", "r");
{
        meta = json.load(f);
    }
    dg_fdclose(f);
    _ex0 = meta.keys();
        int _pra1 = sorted(_ex0);
if (!pyx_pendq()) printf("sidecar keys: %d\n", _pra1);
    {
        char* _dyst2 = drygon_substr(meta.get("members", ((int[]){0})), 0, 3);
        char* m;
        int _dyi2 = 0;
        while (_dyst2[_dyi2] != 0) {
            m = drygon_substr(_dyst2, _dyi2, _dyi2 + 1);
            printf("  member: %s\n", drygon_substr(json.dumps(m), 0, 300));
            _dyi2 = _dyi2 + 1;
        }
    }
    printf("\n");
    printf("=== upper arm bones (group 'upper') ===\n");
    {
        int b;
        int _dyi3 = 0;
        while (_dyi3 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi3];
            if ((drygon_dgeta_is(b_k, b_v, b_n, "group") != "upper")) {
                continue;
            }
            par = drygon_dget_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "parent"));
                                    _dycp0_n = 0;
            {
                int v;
                int _dyi4 = 0;
                while (_dyi4 < 0) {
                    v = drygon_dgeta_is(b_k, b_v, b_n, "head")[_dyi4];
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                    _dycp0_n = (_dycp0_n + 1);
                    _dyi4 = _dyi4 + 1;
                }
            }
                        _dycp1_n = 0;
            {
                int v;
                int _dyi5 = 0;
                while (_dyi5 < 0) {
                    v = drygon_dgeta_is(b_k, b_v, b_n, "tail")[_dyi5];
                    _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                    _dycp1_n = (_dycp1_n + 1);
                    _dyi5 = _dyi5 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("bone %d  len %.3f  thick %.4f  head %s  tail %s", 640, drygon_dgeta_is(b_k, b_v, b_n, "id"), drygon_dgeta_is(b_k, b_v, b_n, "length"), drygon_dgeta_is(b_k, b_v, b_n, "thickness"), (long)drygon_slrepr(_dycp0, _dycp0_n), (long)drygon_slrepr(_dycp1, _dycp1_n), 0));
            printf("%s\n", drygon_pfmt("     parent %s (group %s)  link %s  attach %s", 0, drygon_dgeta_is(b_k, b_v, b_n, "parent"), (((par_n != 0)) ? (drygon_dgeta_is(par_k, par_v, par_n, "group")) : (NULL)), drygon_dgeta_is(b_k, b_v, b_n, "link"), drygon_dgeta_is(b_k, b_v, b_n, "attach"), 0, 0));
            {
                int j;
                int _dyi6 = 0;
                while (_dyi6 < 0) {
                    j = drygon_dgeta_is(res_k, res_v, res_n, "joints")[_dyi6];
                    if (0) {
                                                others_n = 0;
                        {
                            int o;
                            int _dyi7 = 0;
                            while (_dyi7 < 0) {
                                o = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi7];
                                if ((o != drygon_dgeta_is(b_k, b_v, b_n, "id"))) {
                                    others[(others_n) < 0 ? others_n + (others_n) : (others_n)] = ((int[]){o, ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, o)))["group"]});
                                    others_n = (others_n + 1);
                                }
                                _dyi7 = _dyi7 + 1;
                            }
                        }
                                                                        _dycp2_n = 0;
                        {
                            int v;
                            int _dyi8 = 0;
                            while (_dyi8 < 0) {
                                v = drygon_dgeta_is(j_k, j_v, j_n, "at")[_dyi8];
                                _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                                _dycp2_n = (_dycp2_n + 1);
                                _dyi8 = _dyi8 + 1;
                            }
                        }
                                                _dycp3_n = 0;
                        {
                            int o;
                            int _dyi9 = 0;
                            while (_dyi9 < others_n) {
                                o = others[_dyi9];
                                _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_pfmt("%d(%s)", 0, o, 0, 0, 0, 0, 0);
                                _dycp3_n = (_dycp3_n + 1);
                                _dyi9 = _dyi9 + 1;
                            }
                        }
                        printf("%s\n", drygon_pfmt("     joint %s at %s  bones %s", 40, drygon_dget_is(j_k, j_v, j_n, "kind"), (long)drygon_slrepr(_dycp2, _dycp2_n), (long)(drygon_join(" ", _dycp3, _dycp3_n)), 0, 0, 0));
                    }
                    _dyi6 = _dyi6 + 1;
                }
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    printf("\n");
    printf("=== torso bones ===\n");
    {
        int b;
        int _dyi10 = 0;
        while (_dyi10 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi10];
            if ((drygon_dgeta_is(b_k, b_v, b_n, "group") == "torso")) {
                                                _dycp4_n = 0;
                {
                    int v;
                    int _dyi11 = 0;
                    while (_dyi11 < 0) {
                        v = drygon_dgeta_is(b_k, b_v, b_n, "mid")[_dyi11];
                        _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = drygon_pfmt("%.3f", 0, v, 0, 0, 0, 0, 0);
                        _dycp4_n = (_dycp4_n + 1);
                        _dyi11 = _dyi11 + 1;
                    }
                }
                printf("%s\n", drygon_pfmt("bone %d  len %.3f  thick %.4f  mid %s", 128, drygon_dgeta_is(b_k, b_v, b_n, "id"), drygon_dgeta_is(b_k, b_v, b_n, "length"), drygon_dgeta_is(b_k, b_v, b_n, "thickness"), (long)drygon_slrepr(_dycp4, _dycp4_n), 0, 0));
            }
            _dyi10 = _dyi10 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
