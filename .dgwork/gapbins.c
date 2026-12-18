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
int p;
int r2;
int _has_i;
int j;
int _has_k;
int q;
int ends;
int k;
int a;
int key;
int t;

int iterable_n;
int* iterable;

double CELL;
double gap;

int k_dl_buf[DRYGON_SLOT_CAP]; static int * k_dl = k_dl_buf;
static int k_dl_cap = DRYGON_SLOT_CAP;
int k_dl_n;
int c_buf[DRYGON_SLOT_CAP]; static int * c = c_buf;
static int c_cap = DRYGON_SLOT_CAP;
int c_n;
int pts_buf[DRYGON_SLOT_CAP]; static int * pts = pts_buf;
static int pts_cap = DRYGON_SLOT_CAP;
int pts_n;
int hw_buf[DRYGON_SLOT_CAP]; static int * hw = hw_buf;
static int hw_cap = DRYGON_SLOT_CAP;
int hw_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
double m_buf[DRYGON_SLOT_CAP]; static double * m = m_buf;
static int m_cap = DRYGON_SLOT_CAP;
int m_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _dysq0_buf[DRYGON_SLOT_CAP]; static char* * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
int grid_k[DRYGON_SLOT_CAP];
int grid_v[DRYGON_SLOT_CAP];
int grid_n;
int grid_kk[DRYGON_SLOT_CAP];
char* d_k[DRYGON_SLOT_CAP];
int d_v[DRYGON_SLOT_CAP];
int d_n;
int d_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* bins_k[DRYGON_SLOT_CAP];
int bins_v[DRYGON_SLOT_CAP];
int bins_n;
int bins_kk[DRYGON_SLOT_CAP];
char* hits_k[DRYGON_SLOT_CAP];
int hits_v[DRYGON_SLOT_CAP];
int hits_n;
int hits_kk[DRYGON_SLOT_CAP];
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


int _dylit0[1];
int _dylit1[3];
int _dylit2[1];

int has(double* p, int p_n, int r) {
    r2 = (r * r);
    if (1 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 1, (int)sizeof(*c)); }
    c[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(0, p_n)]), (double)(CELL)));
    if (2 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 2, (int)sizeof(*c)); }
    c[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(1, p_n)]), (double)(CELL)));
    if (3 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 3, (int)sizeof(*c)); }
    c[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(2, p_n)]), (double)(CELL)));
    c_n = 3;
    for (_has_i = ((c[drygon_lidx(0, c_n)] - 1) - 1); ((_has_i + 1) < (c[drygon_lidx(0, c_n)] + 2)); _has_i = _has_i) {
        _has_i = _has_i + 1;
        for (j = ((c[drygon_lidx(1, c_n)] - 1) - 1); ((j + 1) < (c[drygon_lidx(1, c_n)] + 2)); j = j) {
            j = j + 1;
            for (_has_k = ((c[drygon_lidx(2, c_n)] - 1) - 1); ((_has_k + 1) < (c[drygon_lidx(2, c_n)] + 2)); _has_k = _has_k) {
                _has_k = _has_k + 1;
                {
                    int q;
                    int _dyi1 = 0;
                    while (_dyi1 < 0) {
                        if ((((drygon_powf((p[drygon_lidx(0, p_n)] - q[0]), 2) + drygon_powf((p[drygon_lidx(1, p_n)] - q[1]), 2)) + drygon_powf((p[drygon_lidx(2, p_n)] - q[2]), 2)) <= r2)) {
                            return 1;
                        }
                        _dyi1 = _dyi1 + 1;
                    }
                }
            }
        }
    }
    return 0;
}
int has__65792_2(double* p, int p_n, double r) {
    r2 = (r * r);
    if (1 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 1, (int)sizeof(*c)); }
    c[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(0, p_n)]), (double)(CELL)));
    if (2 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 2, (int)sizeof(*c)); }
    c[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(1, p_n)]), (double)(CELL)));
    if (3 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 3, (int)sizeof(*c)); }
    c[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[drygon_lidx(2, p_n)]), (double)(CELL)));
    c_n = 3;
    for (_has_i = ((c[drygon_lidx(0, c_n)] - 1) - 1); ((_has_i + 1) < (c[drygon_lidx(0, c_n)] + 2)); _has_i = _has_i) {
        _has_i = _has_i + 1;
        for (j = ((c[drygon_lidx(1, c_n)] - 1) - 1); ((j + 1) < (c[drygon_lidx(1, c_n)] + 2)); j = j) {
            j = j + 1;
            for (_has_k = ((c[drygon_lidx(2, c_n)] - 1) - 1); ((_has_k + 1) < (c[drygon_lidx(2, c_n)] + 2)); _has_k = _has_k) {
                _has_k = _has_k + 1;
                {
                    int q;
                    int _dyi2 = 0;
                    while (_dyi2 < 0) {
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

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {k_dl = k_dl_buf; }
    {c = c_buf; }
    {pts = pts_buf; }
    {hw = hw_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {m = m_buf; }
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
            hw[(hw_n) < 0 ? hw_n + (hw_n) : (hw_n)] = pts[(i) < 0 ? pts_n + (i) : (i)];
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
    CELL = 0.02;
        grid_n = 0;
    {
        int p;
        int _dyi4 = 0;
        while (_dyi4 < hw_n) {
            p = hw[_dyi4];
            if (1 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 1, (int)sizeof(*k_dl)); }
            k_dl[0] = (int)drygon_m_floor(drygon_pdiv((double)(p[0]), (double)(CELL)));
            if (2 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 2, (int)sizeof(*k_dl)); }
            k_dl[1] = (int)drygon_m_floor(drygon_pdiv((double)(p[1]), (double)(CELL)));
            if (3 > k_dl_cap) { k_dl = (void*)drygon_slot_grow((void*)k_dl, &k_dl_cap, 3, (int)sizeof(*k_dl)); }
            k_dl[2] = (int)drygon_m_floor(drygon_pdiv((double)(p[2]), (double)(CELL)));
            k_dl_n = 3;
            ((void)0);
            _dyi4 = _dyi4 + 1;
        }
    }
            _dycp0_n = 0;
    {
        int b;
        int _dyi5 = 0;
        while (_dyi5 < bones_n) {
            b = bones[_dyi5];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = ((int[]){drygon_dgeta_is(b_k, b_v, b_n, "head"), drygon_dgeta_is(b_k, b_v, b_n, "id")});
            _dycp0_n = (_dycp0_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
        _dycp1_n = 0;
    {
        int b;
        int _dyi6 = 0;
        while (_dyi6 < bones_n) {
            b = bones[_dyi6];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = ((int[]){drygon_dgeta_is(b_k, b_v, b_n, "tail"), drygon_dgeta_is(b_k, b_v, b_n, "id")});
            _dycp1_n = (_dycp1_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
    ends = (_dycp0 + _dycp1);
        bins_n = 0;
        hits_n = 0;
    for (i = (0 - 1); ((i + 1) < drygon_bytes_len(ends)); i = i) {
        i = i + 1;
        for (k = ((i + 1) - 1); ((k + 1) < drygon_bytes_len(ends)); k = k) {
            k = k + 1;
            if ((ends[i][1] == ends[k][1])) {
                continue;
            }
                        int _sw1 = ends[i][0];
            int _sw2 = ends[k][0];
a = _sw1;
            b = _sw2;
            gap = drygon_m_dist(a, b, 0);
            if ((gap > 0.12)) {
                continue;
            }
            key = (int)((gap * 100));
            bins_n = drygon_dset_is(bins_k, bins_v, bins_n, key, drygon_dget_is(bins_k, bins_v, bins_n, key, 0) + 1);
                        m_n = 0;
            for (t = 0; (t < 3); t += 1) {
                m[(m_n) < 0 ? m_n + (m_n) : (m_n)] = drygon_pdiv((double)((a[t] + drygon_dgeta_is(b_k, b_v, b_n, t))), (double)(2));
                m_n = (m_n + 1);
            }
            if (has__65792_2(m, m_n, 0.02)) {
                hits_n = drygon_dset_is(hits_k, hits_v, hits_n, key, drygon_dget_is(hits_k, hits_v, hits_n, key, 0) + 1);
            }
        }
    }
    printf("gap cm  pairs  with a part within 2 cm of the middle  share\n");
    int _dsk = 0; while (_dsk < bins_n) { _dysq0[_dsk] = bins_k[_dsk]; _dsk = _dsk + 1; }
    _dysq0_n = bins_n;
    int _dysq0_i = 1; while (_dysq0_i < _dysq0_n) {
        char* _dskey = _dysq0[_dysq0_i];
        int _dsj = _dysq0_i - 1;
        while (_dsj >= 0 && (drygon_strcmp2(_dysq0[_dsj], _dskey) > 0)) { _dysq0[_dsj + 1] = _dysq0[_dsj]; _dsj = _dsj - 1; }
        _dysq0[_dsj + 1] = _dskey;
        _dysq0_i = _dysq0_i + 1;
    }
    _dysq0_n = bins_n;
    {
        char* key;
        int _dyi7 = 0;
        while (_dyi7 < _dysq0_n) {
            key = _dysq0[_dyi7];
            printf("%s\n", drygon_pfmt("%4.0f-%3.0f  %5d  %5d  %5.1f%%", 266, (long)(key), (long)((py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)), (drygon_dhas_s(bins_k, bins_n, key) ? drygon_dget_is(bins_k, bins_v, bins_n, key) : 0), (drygon_dhas_s(hits_k, hits_n, key) ? drygon_dget_is(hits_k, hits_v, hits_n, key) : 0), drygon_dbits(drygon_pdiv((double)((100.0 * (drygon_dhas_s(hits_k, hits_n, key) ? drygon_dget_is(hits_k, hits_v, hits_n, key) : 0))), (double)((drygon_dhas_s(bins_k, bins_n, key) ? drygon_dget_is(bins_k, bins_v, bins_n, key) : 0)))), 0));
            _dyi7 = _dyi7 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
