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

int hw;
int owner;
int part;
int i;
int k;
int _diag_p;
int v;
int s;
int o;
int multi;
int pid;
int t;
int n;
int d;

int iterable_n;
int* iterable;

int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int lo_buf[DRYGON_SLOT_CAP]; static int * lo = lo_buf;
static int lo_cap = DRYGON_SLOT_CAP;
int lo_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int hi_buf[DRYGON_SLOT_CAP]; static int * hi = hi_buf;
static int hi_cap = DRYGON_SLOT_CAP;
int hi_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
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
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _ex0_buf[DRYGON_SLOT_CAP]; static int * _ex0 = _ex0_buf;
static int _ex0_cap = DRYGON_SLOT_CAP;
int _ex0_n;
int sizes_buf[DRYGON_SLOT_CAP]; static int * sizes = sizes_buf;
static int sizes_cap = DRYGON_SLOT_CAP;
int sizes_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
char* _dysq1_buf[DRYGON_SLOT_CAP]; static char* * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
char* _dysq2_buf[DRYGON_SLOT_CAP]; static char* * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;

char* seen_k[DRYGON_SLOT_CAP];
int seen_v[DRYGON_SLOT_CAP];
int seen_n;
int seen_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* j_k[DRYGON_SLOT_CAP];
int j_v[DRYGON_SLOT_CAP];
int j_n;
int j_kk[DRYGON_SLOT_CAP];
char* p_k[DRYGON_SLOT_CAP];
int p_v[DRYGON_SLOT_CAP];
int p_n;
int p_kk[DRYGON_SLOT_CAP];
char* jt_k[DRYGON_SLOT_CAP];
int jt_v[DRYGON_SLOT_CAP];
int jt_n;
int jt_kk[DRYGON_SLOT_CAP];
char* pts_k[DRYGON_SLOT_CAP];
int pts_v[DRYGON_SLOT_CAP];
int pts_n;
int pts_kk[DRYGON_SLOT_CAP];
char* own_k[DRYGON_SLOT_CAP];
int own_v[DRYGON_SLOT_CAP];
int own_n;
int own_kk[DRYGON_SLOT_CAP];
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

int diag(int ps) {
        lo_n = 0;
    for (k = 0; (k < 3); k += 1) {
                _dycp0_n = 0;
        {
            int _diag_p;
            int _dyi1 = 0;
            while (_dyi1 < ps_n) {
                _diag_p = ps[_dyi1];
                _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = _diag_p[k];
                _dycp0_n = (_dycp0_n + 1);
                _dyi1 = _dyi1 + 1;
            }
        }
        lo[(lo_n) < 0 ? lo_n + (lo_n) : (lo_n)] = drygon_lmin_int(_dycp0, _dycp0_n);
        lo_n = (lo_n + 1);
    }
        hi_n = 0;
    for (k = 0; (k < 3); k += 1) {
                _dycp1_n = 0;
        {
            int _diag_p;
            int _dyi2 = 0;
            while (_dyi2 < ps_n) {
                _diag_p = ps[_dyi2];
                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = _diag_p[k];
                _dycp1_n = (_dycp1_n + 1);
                _dyi2 = _dyi2 + 1;
            }
        }
        hi[(hi_n) < 0 ? hi_n + (hi_n) : (hi_n)] = drygon_lmax_int(_dycp1, _dycp1_n);
        hi_n = (hi_n + 1);
    }
            _dycp2_n = 0;
    for (k = 0; (k < 3); k += 1) {
        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_pow((hi[(k) < 0 ? hi_n + (k) : (k)] - lo[(k) < 0 ? lo_n + (k) : (k)]), 2);
        _dycp2_n = (_dycp2_n + 1);
    }
    return drygon_m_sqrt(drygon_sum_int(_dycp2, _dycp2_n));
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dycp0 = _dycp0_buf; }
    {lo = lo_buf; }
    {_dycp1 = _dycp1_buf; }
    {hi = hi_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Are the parts single pieces? Extent, owners, and which parts the types read.";
    /* import */
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    res = bb.build("/tmp/up/ib/frame.bin", 2.0, 5.0, 2.0, 0.0, 0.5, 0);
        int _sw1 = drygon_dgeta_is(res_k, res_v, res_n, "_hw_pts");
    int _sw2 = drygon_dgeta_is(res_k, res_v, res_n, "_hw_owner");
    int _sw3 = drygon_dgeta_is(res_k, res_v, res_n, "_hw_part");
hw = _sw1;
    owner = _sw2;
    part = _sw3;
        int _sw4 = 0;
    int _sw5 = 0;
pts = _sw4;
    own = _sw5;
    {
        int p;
        int i;
        int _dyi3 = 0;
        while (_dyi3 < hw_n) {
            i = _dyi3;
            p = hw[_dyi3];
            ((void)0);
            drygon_dsd_is(own_k, own_v, &own_n, part[i], ((int[]){0})).add(owner[i]);
            _dyi3 = _dyi3 + 1;
        }
    }
        { int _dqi; for (_dqi = 0; _dqi < pts_n && _dqi < 512; _dqi++) _ex0[_dqi] = pts_v[_dqi]; _ex0_n = pts_n; }
    sizes_n = drygon_lslice_i(sizes, _dycp3, _dycp3_n, 0, 2147483647);
    sizes_n = drygon_sort_i(sizes, sizes_n);
    _dysq0_n = drygon_lslice_i(_dysq0, _dycp3, _dycp3_n, 0, 2147483647);
    _dysq0_n = drygon_sort_i(_dysq0, _dysq0_n);
            _dycp3_n = 0;
    {
        int v;
        int _dyi4 = 0;
        while (_dyi4 < _ex0_n) {
            v = _ex0[_dyi4];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_bytes_len(v);
            _dycp3_n = (_dycp3_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
                _dycp4_n = 0;
    {
        int s;
        int _dyi5 = 0;
        while (_dyi5 < sizes_n) {
            s = sizes[_dyi5];
            if ((s == sizes[sizes_n + (- 1)])) {
                _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = s;
                _dycp4_n = (_dycp4_n + 1);
            }
            _dyi5 = _dyi5 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("parts %d, points per part: min %d p50 %d max %d;  at the 252 cap: %d", 0, pts_n, sizes[drygon_lidx(0, sizes_n)], sizes[drygon_lidx(drygon_floordiv(sizes_n, 2), sizes_n)], sizes[sizes_n + (- 1)], _dycp4_n, 0));
            _dycp5_n = 0;
    {
        char* p;
        int o;
                int _dyi6 = 0;
        while (_dyi6 < own_n) {
            p = own_k[_dyi6];
            o = own_v[_dyi6];
            if ((drygon_bytes_len(o) > 1)) {
                _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = p;
                _dycp5_n = (_dycp5_n + 1);
            }
            _dyi6 = _dyi6 + 1;
        }
    }
    multi = _dycp5_n;
    printf("%s\n", drygon_pfmt("parts whose points are owned by more than one bone: %d", 0, multi, 0, 0, 0, 0, 0));
    j = json.load(dg_open("/tmp/up/ib/frame.bones.json", "r"));
        seen_n = 0;
    {
        int jt;
        int _dyi7 = 0;
        while (_dyi7 < 0) {
            jt = drygon_dgeta_is(j_k, j_v, j_n, "joints")[_dyi7];
            p = ((drygon_dget_is(jt_k, jt_v, jt_n, "part")) ? (drygon_dget_is(jt_k, jt_v, jt_n, "part")) : (0));
            if ((drygon_dget_is(p_k, p_v, p_n, "from") != "hardware")) {
                continue;
            }
            pid = drygon_dgeta_is(p_k, p_v, p_n, "id");
            seen_n = drygon_dset_is(seen_k, seen_v, seen_n, pid, ((int[]){drygon_dgeta_is(jt_k, jt_v, jt_n, "type"), drygon_dget_is(jt_k, jt_v, jt_n, "part_shape"), drygon_bytes_len(drygon_dgeta_is(pts_k, pts_v, pts_n, pid)), diag(drygon_dgeta_is(pts_k, pts_v, pts_n, pid)), drygon_bytes_len(drygon_dgeta_is(own_k, own_v, own_n, pid))}));
            _dyi7 = _dyi7 + 1;
        }
    }
    printf("
reading part: type shape points extent owners joints\n");
    int _dsk = 0; while (_dsk < seen_n) { _dysq1[_dsk] = seen_k[_dsk]; _dsk = _dsk + 1; }
    _dysq1_n = seen_n;
    int _dysq1_i = 1; while (_dysq1_i < _dysq1_n) {
        char* _dskey = _dysq1[_dysq1_i];
        int _dsj = _dysq1_i - 1;
        while (_dsj >= 0 && (drygon_strcmp2(_dysq1[_dsj], _dskey) < 0)) { _dysq1[_dsj + 1] = _dysq1[_dsj]; _dsj = _dsj - 1; }
        _dysq1[_dsj + 1] = _dskey;
        _dysq1_i = _dysq1_i + 1;
    }
    _dysq1_n = seen_n;
    _dysq2_n = drygon_lslice_s(_dysq2, _dysq1, _dysq1_n, 0, 24);
    {
        char* pid;
        int _dyi8 = 0;
        while (_dyi8 < _dysq2_n) {
            pid = _dysq2[_dyi8];
            long long* _tup6 = (long long*)(drygon_dgeta_is(seen_k, seen_v, seen_n, pid));
            t = _tup6[0];
            s = _tup6[1];
            n = _tup6[2];
            d = _tup6[3];
            o = _tup6[4];
            printf("%s\n", drygon_pfmt("  p%-4d %-5s %-5s n=%-4d extent %.3f  owners %d", 2, (long)(pid), t, s, n, d, o));
            _dyi8 = _dyi8 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
