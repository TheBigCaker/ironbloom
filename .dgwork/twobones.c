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
int l2;
int both;
int p;
int bid;
int h;
char* k;
int v;
char* e;
char* f;
int k2;

int iterable_n;
int* iterable;

double t;
double near;
double g;

int ab_buf[DRYGON_SLOT_CAP]; static int * ab = ab_buf;
static int ab_cap = DRYGON_SLOT_CAP;
int ab_n;
int ap_buf[DRYGON_SLOT_CAP]; static int * ap = ap_buf;
static int ap_cap = DRYGON_SLOT_CAP;
int ap_n;
double q_buf[DRYGON_SLOT_CAP]; static double * q = q_buf;
static int q_cap = DRYGON_SLOT_CAP;
int q_n;
int gaps_buf[DRYGON_SLOT_CAP]; static int * gaps = gaps_buf;
static int gaps_cap = DRYGON_SLOT_CAP;
int gaps_n;
int pts_buf[DRYGON_SLOT_CAP]; static int * pts = pts_buf;
static int pts_cap = DRYGON_SLOT_CAP;
int pts_n;
int hw_buf[DRYGON_SLOT_CAP]; static int * hw = hw_buf;
static int hw_cap = DRYGON_SLOT_CAP;
int hw_n;
int segs_buf[DRYGON_SLOT_CAP]; static int * segs = segs_buf;
static int segs_cap = DRYGON_SLOT_CAP;
int segs_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
double _dycp3_buf[DRYGON_SLOT_CAP]; static double * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _dgitems0_buf[DRYGON_SLOT_CAP]; static int * _dgitems0 = _dgitems0_buf;
static int _dgitems0_cap = DRYGON_SLOT_CAP;
int _dgitems0_n;
char* _dgitems0_lx[DRYGON_SLOT_CAP];
int _dgitems0_k0[DRYGON_SLOT_CAP];
int _dgitems0_k1[DRYGON_SLOT_CAP];
char* _dgitems0_s0[DRYGON_SLOT_CAP];
char* _dgitems0_s1[DRYGON_SLOT_CAP];
int ds_buf[DRYGON_SLOT_CAP]; static int * ds = ds_buf;
static int ds_cap = DRYGON_SLOT_CAP;
int ds_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
char* _dysq0_lx[DRYGON_SLOT_CAP];
int _dysq0_k0[DRYGON_SLOT_CAP];
int _dysq0_k1[DRYGON_SLOT_CAP];
char* _dysq0_s0[DRYGON_SLOT_CAP];
char* _dysq0_s1[DRYGON_SLOT_CAP];
int _dysq1_buf[DRYGON_SLOT_CAP]; static int * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;

int byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
char* d_k[DRYGON_SLOT_CAP];
int d_v[DRYGON_SLOT_CAP];
int d_n;
int d_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* pairs_k[DRYGON_SLOT_CAP];
int pairs_v[DRYGON_SLOT_CAP];
int pairs_n;
int pairs_kk[DRYGON_SLOT_CAP];
char* shares_k[DRYGON_SLOT_CAP];
int shares_v[DRYGON_SLOT_CAP];
int shares_n;
int shares_kk[DRYGON_SLOT_CAP];
char* by_k[DRYGON_SLOT_CAP];
int by_v[DRYGON_SLOT_CAP];
int by_n;
int by_kk[DRYGON_SLOT_CAP];
char* cc_k[DRYGON_SLOT_CAP];
int cc_v[DRYGON_SLOT_CAP];
int cc_n;
int cc_kk[DRYGON_SLOT_CAP];
char* bx_k[DRYGON_SLOT_CAP];
int bx_v[DRYGON_SLOT_CAP];
int bx_n;
int bx_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _dycp2_k[DRYGON_SLOT_CAP];
double _dycp2_v[DRYGON_SLOT_CAP];
int _dycp2_n;
int _dycp2_kk[DRYGON_SLOT_CAP];
int _dycp3_k[DRYGON_SLOT_CAP];
double _dycp3_v[DRYGON_SLOT_CAP];
int _dycp3_n;
int _dycp3_kk[DRYGON_SLOT_CAP];


double seg_dist(double p, double a, char** b_k, int* b_v, int b_n) {
    if (1 > ab_cap) { ab = (void*)drygon_slot_grow((void*)ab, &ab_cap, 1, (int)sizeof(*ab)); }
    ab[0] = (drygon_dgeta_is(b_k, b_v, b_n, 0) - a[0]);
    if (2 > ab_cap) { ab = (void*)drygon_slot_grow((void*)ab, &ab_cap, 2, (int)sizeof(*ab)); }
    ab[1] = (drygon_dgeta_is(b_k, b_v, b_n, 1) - a[1]);
    if (3 > ab_cap) { ab = (void*)drygon_slot_grow((void*)ab, &ab_cap, 3, (int)sizeof(*ab)); }
    ab[2] = (drygon_dgeta_is(b_k, b_v, b_n, 2) - a[2]);
    ab_n = 3;
    if (1 > ap_cap) { ap = (void*)drygon_slot_grow((void*)ap, &ap_cap, 1, (int)sizeof(*ap)); }
    ap[0] = (p[0] - a[0]);
    if (2 > ap_cap) { ap = (void*)drygon_slot_grow((void*)ap, &ap_cap, 2, (int)sizeof(*ap)); }
    ap[1] = (p[1] - a[1]);
    if (3 > ap_cap) { ap = (void*)drygon_slot_grow((void*)ap, &ap_cap, 3, (int)sizeof(*ap)); }
    ap[2] = (p[2] - a[2]);
    ap_n = 3;
    l2 = (((ab[drygon_lidx(0, ab_n)] * ab[drygon_lidx(0, ab_n)]) + (ab[drygon_lidx(1, ab_n)] * ab[drygon_lidx(1, ab_n)])) + (ab[drygon_lidx(2, ab_n)] * ab[drygon_lidx(2, ab_n)]));
    if ((l2 <= 1e-18)) {
        return drygon_m_dist(p, a, 0);
    }
    t = drygon_pdiv((double)((((ab[drygon_lidx(0, ab_n)] * ap[drygon_lidx(0, ap_n)]) + (ab[drygon_lidx(1, ab_n)] * ap[drygon_lidx(1, ap_n)])) + (ab[drygon_lidx(2, ab_n)] * ap[drygon_lidx(2, ap_n)]))), (double)(l2));
    t = (((t < 0.0)) ? (0.0) : ((((t > 1.0)) ? (1.0) : (t))));
    if (1 > q_cap) { q = (void*)drygon_slot_grow((void*)q, &q_cap, 1, (int)sizeof(*q)); }
    q[0] = (a[0] + (ab[drygon_lidx(0, ab_n)] * t));
    if (2 > q_cap) { q = (void*)drygon_slot_grow((void*)q, &q_cap, 2, (int)sizeof(*q)); }
    q[1] = (a[1] + (ab[drygon_lidx(1, ab_n)] * t));
    if (3 > q_cap) { q = (void*)drygon_slot_grow((void*)q, &q_cap, 3, (int)sizeof(*q)); }
    q[2] = (a[2] + (ab[drygon_lidx(2, ab_n)] * t));
    q_n = 3;
    return drygon_m_dist(p, q, 0);
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {ab = ab_buf; }
    {ap = ap_buf; }
    {q = q_buf; }
    {gaps = gaps_buf; }
    {pts = pts_buf; }
    {hw = hw_buf; }
    {segs = segs_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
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
        int _dyi1 = 0;
        while (_dyi1 < bones_n) {
            b = bones[_dyi1];
                        byid_n = drygon_dset_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi1 = _dyi1 + 1;
        }
    }
        segs_n = 0;
    {
        int b;
        int _dyi2 = 0;
        while (_dyi2 < bones_n) {
            b = bones[_dyi2];
            segs[(segs_n) < 0 ? segs_n + (segs_n) : (segs_n)] = ((int[]){drygon_dgeta_is(b_k, b_v, b_n, "id"), drygon_dgeta_is(b_k, b_v, b_n, "head"), drygon_dgeta_is(b_k, b_v, b_n, "tail")});
            segs_n = (segs_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
        { int _iti; _dgitems0_n = shares_n; if (_dgitems0_n > 512) _dgitems0_n = 512;
    for (_iti = 0; _iti < _dgitems0_n; _iti++) { _dgitems0[_iti] = 0; _dgitems0_lx[_iti] = dg_pair_lx(shares_k[_iti], 1, itoa10(shares_v[_iti]), 0); _dgitems0_s0[_iti] = shares_k[_iti]; _dgitems0_k1[_iti] = shares_v[_iti]; }
    }
    ds_n = drygon_lslice_i(ds, _dycp0, _dycp0_n, 0, 2147483647);
    ds_n = drygon_sort_i(ds, ds_n);
    _dysq0_n = _dgitems0_n;
    int _ti = 0; while (_ti < _dysq0_n) { _dysq0[_ti] = _ti; _dysq0_lx[_ti] = _dgitems0_lx[_ti]; _dysq0_k0[_ti] = _dgitems0_k0[_ti]; _dysq0_k1[_ti] = _dgitems0_k1[_ti]; _dysq0_s0[_ti] = _dgitems0_s0[_ti]; _dysq0_s1[_ti] = _dgitems0_s1[_ti]; _ti = _ti + 1; }
    int _ti = 1;
    while (_ti < _dysq0_n) {
        char* _tk = _dysq0_s0[_ti];
        char* _tl = _dysq0_lx[_ti];
        int _tc0 = _dysq0_k0[_ti];
        int _tc1 = _dysq0_k1[_ti];
        char* _tc3 = _dysq0_s1[_ti];
        int _tj = _ti - 1;
        while (_tj >= 0 && drygon_strcmp2(_dysq0_s0[_tj], _tk) > 0) {
            _dysq0_s0[_tj + 1] = _dysq0_s0[_tj];
            _dysq0_lx[_tj + 1] = _dysq0_lx[_tj];
            _dysq0_k0[_tj + 1] = _dysq0_k0[_tj];
            _dysq0_k1[_tj + 1] = _dysq0_k1[_tj];
            _dysq0_s1[_tj + 1] = _dysq0_s1[_tj];
        _tj = _tj - 1; }
        _dysq0_s0[_tj + 1] = _tk;
        _dysq0_lx[_tj + 1] = _tl;
        _dysq0_k0[_tj + 1] = _tc0;
        _dysq0_k1[_tj + 1] = _tc1;
        _dysq0_s1[_tj + 1] = _tc3;
    _ti = _ti + 1;
    }
    drygon_rls_n = _dysq0_n;
    if (drygon_rls_n > DRYGON_SLOT_CAP) drygon_rls_n = DRYGON_SLOT_CAP;
    { int _srj = 0; while (_srj < drygon_rls_n) { drygon_rls[_srj] = _dysq0_lx[_srj]; _srj++; } }
    {
        double _dyl3[2];
        _dyl3[0] = 0.02;
        _dyl3[1] = 0.03;
        double near;
        int _dyi3 = 0;
        while (_dyi3 < 2) {
            near = _dyl3[_dyi3];
                        pairs_n = 0;
            both = 0;
            {
                int p;
                int _dyi4 = 0;
                while (_dyi4 < hw_n) {
                    p = hw[_dyi4];
                    _dysq1_n = drygon_lslice_i(_dysq1, _dycp0, _dycp0_n, 0, 2147483647);
                    _dysq1_n = drygon_sort_i(_dysq1, _dysq1_n);
                                                            _dycp0_n = 0;
                    {
                        char* bid;
                        char* h;
                        char* t;
                                                int _dyi5 = 0;
                        while (_dyi5 < segs_n) {
                            TUPLE = segs[_dyi5];
                            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = ((int[]){seg_dist(p, h, (char**)0, (int**)0, 0), bid});
                            _dycp0_n = (_dycp0_n + 1);
                            _dyi5 = _dyi5 + 1;
                        }
                    }
                                        if ((ds[drygon_lidx(1, ds_n)][0] <= near)) {
                        pairs_n = drygon_dset_is(pairs_k, pairs_v, pairs_n, itoa10((long)((((ds[drygon_lidx(0, ds_n)][1] < ds[drygon_lidx(1, ds_n)][1]) ? ds[drygon_lidx(0, ds_n)][1] : ds[drygon_lidx(1, ds_n)][1]) * 1000003 + ((ds[drygon_lidx(0, ds_n)][1] > ds[drygon_lidx(1, ds_n)][1]) ? ds[drygon_lidx(0, ds_n)][1] : ds[drygon_lidx(1, ds_n)][1])))), drygon_dget_is(pairs_k, pairs_v, pairs_n, itoa10((long)((((ds[drygon_lidx(0, ds_n)][1] < ds[drygon_lidx(1, ds_n)][1]) ? ds[drygon_lidx(0, ds_n)][1] : ds[drygon_lidx(1, ds_n)][1]) * 1000003 + ((ds[drygon_lidx(0, ds_n)][1] > ds[drygon_lidx(1, ds_n)][1]) ? ds[drygon_lidx(0, ds_n)][1] : ds[drygon_lidx(1, ds_n)][1])))), 0) + 1);
                        both += 1;
                    }
                    _dyi4 = _dyi4 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("near %.2f: hardware within it of two bones: %d  pairs: %d", 1, drygon_dbits(near), both, pairs_n, 0, 0, 0));
                        shares_n = 0;
            {
                char* k;
                int v;
                                int _dyi6 = 0;
                while (_dyi6 < pairs_n) {
                    k = pairs_k[_dyi6];
                    v = pairs_v[_dyi6];
                    shares_n = drygon_dset_is(shares_k, shares_v, shares_n, (((v < 5)) ? (v) : (5)), drygon_dget_is(shares_k, shares_v, shares_n, (((v < 5)) ? (v) : (5)), 0) + 1);
                    _dyi6 = _dyi6 + 1;
                }
            }
                        int _pra1 = dict(_dysq0);
if (!pyx_pendq()) printf("  parts per pair: %d\n", _pra1);
                        gaps_n = 0;
            {
                int ;
                int _dyi7 = 0;
                while (_dyi7 < x_n) {
                     = x[_dyi7];
                    ;
                    _dyi7 = _dyi7 + 1;
                }
            }
            ;
            y;
            ;
            in;
            pairs;
            ;
            ;
                        char* _sw1 = drygon_dgeta_si(byid_k, byid_v, byid_n, x);
            char* _sw2 = drygon_dgeta_si(byid_k, byid_v, byid_n, y);
bx = _sw1;
            by = _sw2;
                                    _dycp1_n = 0;
            {
                char* _dyl8[1];
                _dyl8[0] = "head";
                char* e;
                int _dyi8 = 0;
                while (_dyi8 < 1) {
                    e = _dyl8[_dyi8];
                    _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = ((0) ? (drygon_m_dist(drygon_dgeta_is(bx_k, bx_v, bx_n, e), by, 2)) : (0));
                    _dycp1_n = (_dycp1_n + 1);
                    _dyi8 = _dyi8 + 1;
                }
            }
            g = ((((long long)(drygon_lmin_int(_dycp1, _dycp1_n)) * (long long)(0)) < 0) ? ((long long)(drygon_lmin_int(_dycp1, _dycp1_n)) * (long long)(0)) : 0);
                                    _dycp2_n = 0;
            {
                char* _dyl9[1];
                _dyl9[0] = "head";
                char* e;
                int _dyi9 = 0;
                while (_dyi9 < 1) {
                    e = _dyl9[_dyi9];
                    _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = ((0) ? (seg_dist(drygon_dgeta_is(bx_k, bx_v, bx_n, e), drygon_dgeta_is(by_k, by_v, by_n, "head"), (char**)0, (int**)0, 0)) : (1e9));
                    _dycp2_n = (_dycp2_n + 1);
                    _dyi9 = _dyi9 + 1;
                }
            }
            g = drygon_lmin_int(_dycp2, _dycp2_n);
                                    _dycp3_n = 0;
            {
                char* _dyl10[2];
                _dyl10[0] = "head";
                _dyl10[1] = "tail";
                char* e;
                int _dyi10 = 0;
                while (_dyi10 < 2) {
                    e = _dyl10[_dyi10];
                    if (1) {
                        {
                            char* _dyl11[2];
                            _dyl11[0] = "head";
                            _dyl11[1] = "tail";
                            char* f;
                            int _dyi11 = 0;
                            while (_dyi11 < 2) {
                                f = _dyl11[_dyi11];
                                                                _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_m_dist(drygon_dgeta_is(bx_k, bx_v, bx_n, e), drygon_dgeta_is(by_k, by_v, by_n, f), 2);
                                _dycp3_n = (_dycp3_n + 1);
                                _dyi11 = _dyi11 + 1;
                            }
                        }
                    }
                    _dyi10 = _dyi10 + 1;
                }
            }
            g = drygon_lmin_dbl(_dycp3, _dycp3_n);
            if (gaps_n >= gaps_cap) { gaps = (void*)drygon_slot_grow((void*)gaps, &gaps_cap, gaps_n + 1, (int)sizeof(*gaps)); }
            gaps[gaps_n] = g;
            gaps_n = gaps_n + 1;
            _dyi3 = _dyi3 + 1;
        }
    }
    drygon_lsort_int(gaps, gaps_n);
    k2 = gaps_n;
    printf("%s\n", drygon_pfmt("  gap p10 %.3f p50 %.3f p90 %.3f max %.3f", 0, gaps[drygon_lidx(drygon_floordiv(k2, 10), gaps_n)], gaps[drygon_lidx(drygon_floordiv(k2, 2), gaps_n)], gaps[drygon_lidx(drygon_floordiv(((long long)(k2) * (long long)(9)), 10), gaps_n)], gaps[gaps_n + (- 1)], 0, 0));
            _dycp4_n = 0;
    {
        int i;
        int _dyi12 = 0;
        while (_dyi12 < in_n) {
            i = drygon_dhas_s(pairs_k, pairs_n, ((int[]){x, y}))[_dyi12];
            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = ((int[]){((((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] < ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"]) ? ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] : ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"]), ((((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] > ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"]) ? ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, x)))["group"] : ((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, y)))["group"])});
            _dycp4_n = (_dycp4_n + 1);
            _dyi12 = _dyi12 + 1;
        }
    }
        cc_n = drygon_cnt_init_str(cc_k, cc_v, _dycp4);
        int _pra1 = cc.most_common(6);
if (!pyx_pendq()) printf("  top group pairs: %d\n", _pra1);
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
