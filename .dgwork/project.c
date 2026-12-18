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

int W;
int H;
int pos;
int tgt;
int fov;
int i;
int _px_i;
int y;
int p;
char* g;

int iterable_n;
int* iterable;

double z;
double x;
double v;
double n;
double t;
double asp;

double up_buf[DRYGON_SLOT_CAP]; static double * up = up_buf;
static int up_cap = DRYGON_SLOT_CAP;
int up_n;
double r_buf[DRYGON_SLOT_CAP]; static double * r = r_buf;
static int r_cap = DRYGON_SLOT_CAP;
int r_n;
double u_buf[DRYGON_SLOT_CAP]; static double * u = u_buf;
static int u_cap = DRYGON_SLOT_CAP;
int u_n;
double f_buf[DRYGON_SLOT_CAP]; static double * f = f_buf;
static int f_cap = DRYGON_SLOT_CAP;
int f_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int d_buf[DRYGON_SLOT_CAP]; static int * d = d_buf;
static int d_cap = DRYGON_SLOT_CAP;
int d_n;
double _dycp2_buf[DRYGON_SLOT_CAP]; static double * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
double _dycp3_buf[DRYGON_SLOT_CAP]; static double * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
int xs_buf[DRYGON_SLOT_CAP]; static int * xs = xs_buf;
static int xs_cap = DRYGON_SLOT_CAP;
int xs_n;
int _dycp5_buf[DRYGON_SLOT_CAP]; static int * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
int _dycp6_buf[DRYGON_SLOT_CAP]; static int * _dycp6 = _dycp6_buf;
static int _dycp6_cap = DRYGON_SLOT_CAP;
int _dycp6_n;
int _dycp7_buf[DRYGON_SLOT_CAP]; static int * _dycp7 = _dycp7_buf;
static int _dycp7_cap = DRYGON_SLOT_CAP;
int _dycp7_n;
int _dycp8_buf[DRYGON_SLOT_CAP]; static int * _dycp8 = _dycp8_buf;
static int _dycp8_cap = DRYGON_SLOT_CAP;
int _dycp8_n;
int _dycp9_buf[DRYGON_SLOT_CAP]; static int * _dycp9 = _dycp9_buf;
static int _dycp9_cap = DRYGON_SLOT_CAP;
int _dycp9_n;
int _dycp10_buf[DRYGON_SLOT_CAP]; static int * _dycp10 = _dycp10_buf;
static int _dycp10_cap = DRYGON_SLOT_CAP;
int _dycp10_n;
int js_buf[DRYGON_SLOT_CAP]; static int * js = js_buf;
static int js_cap = DRYGON_SLOT_CAP;
int js_n;
int _dycp11_buf[DRYGON_SLOT_CAP]; static int * _dycp11 = _dycp11_buf;
static int _dycp11_cap = DRYGON_SLOT_CAP;
int _dycp11_n;
int b_buf[DRYGON_SLOT_CAP]; static int * b = b_buf;
static int b_cap = DRYGON_SLOT_CAP;
int b_n;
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
char* meta_k[DRYGON_SLOT_CAP];
int meta_v[DRYGON_SLOT_CAP];
int meta_n;
int meta_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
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
int _dycp0_k[DRYGON_SLOT_CAP];
double _dycp0_v[DRYGON_SLOT_CAP];
int _dycp0_n;
int _dycp0_kk[DRYGON_SLOT_CAP];
int f_k[DRYGON_SLOT_CAP];
double f_v[DRYGON_SLOT_CAP];
int f_n;
int f_kk[DRYGON_SLOT_CAP];
int _dycp1_k[DRYGON_SLOT_CAP];
double _dycp1_v[DRYGON_SLOT_CAP];
int _dycp1_n;
int _dycp1_kk[DRYGON_SLOT_CAP];
int r_k[DRYGON_SLOT_CAP];
double r_v[DRYGON_SLOT_CAP];
int r_n;
int r_kk[DRYGON_SLOT_CAP];
int _dycp2_k[DRYGON_SLOT_CAP];
double _dycp2_v[DRYGON_SLOT_CAP];
int _dycp2_n;
int _dycp2_kk[DRYGON_SLOT_CAP];
int _dycp3_k[DRYGON_SLOT_CAP];
double _dycp3_v[DRYGON_SLOT_CAP];
int _dycp3_n;
int _dycp3_kk[DRYGON_SLOT_CAP];
int _dycp4_k[DRYGON_SLOT_CAP];
double _dycp4_v[DRYGON_SLOT_CAP];
int _dycp4_n;
int _dycp4_kk[DRYGON_SLOT_CAP];
int xs_k[DRYGON_SLOT_CAP];
double xs_v[DRYGON_SLOT_CAP];
int xs_n;
int xs_kk[DRYGON_SLOT_CAP];


int* px(double p) {
        d_n = 0;
    for (_px_i = 0; (_px_i < 3); _px_i += 1) {
        d[(d_n) < 0 ? d_n + (d_n) : (d_n)] = (p[_px_i] - pos[_px_i]);
        d_n = (d_n + 1);
    }
            _dycp2_n = 0;
    for (_px_i = 0; (_px_i < 3); _px_i += 1) {
        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = (d[(_px_i) < 0 ? d_n + (_px_i) : (_px_i)] * f[(_px_i) < 0 ? f_n + (_px_i) : (_px_i)]);
        _dycp2_n = (_dycp2_n + 1);
    }
    z = drygon_sum_dbl(_dycp2, _dycp2_n);
            _dycp3_n = 0;
    for (_px_i = 0; (_px_i < 3); _px_i += 1) {
        _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = (d[(_px_i) < 0 ? d_n + (_px_i) : (_px_i)] * r[(_px_i) < 0 ? r_n + (_px_i) : (_px_i)]);
        _dycp3_n = (_dycp3_n + 1);
    }
    x = drygon_sum_dbl(_dycp3, _dycp3_n);
            _dycp4_n = 0;
    for (_px_i = 0; (_px_i < 3); _px_i += 1) {
        _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = (d[(_px_i) < 0 ? d_n + (_px_i) : (_px_i)] * u[(_px_i) < 0 ? u_n + (_px_i) : (_px_i)]);
        _dycp4_n = (_dycp4_n + 1);
    }
    y = drygon_sum_int(_dycp4, _dycp4_n);
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = ((0.5 + drygon_pdiv((double)((0.5 * x)), (double)(((z * t) * asp)))) * W);
    drygon_rl[1] = ((0.5 - drygon_pdiv((double)((0.5 * y)), (double)((z * t)))) * H);
    return drygon_rl;
}
int* box(int* pts, int pts_n) {
        xs_n = 0;
    {
        int p;
        int _dyi1 = 0;
        while (_dyi1 < pts_n) {
            p = pts[_dyi1];
            xs[(xs_n) < 0 ? xs_n + (xs_n) : (xs_n)] = px(p);
            xs_n = (xs_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
            _dycp5_n = 0;
    {
        int p;
        int _dyi2 = 0;
        while (_dyi2 < xs_n) {
            p = xs[_dyi2];
            _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = p[0];
            _dycp5_n = (_dycp5_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
        _dycp6_n = 0;
    {
        int p;
        int _dyi3 = 0;
        while (_dyi3 < xs_n) {
            p = xs[_dyi3];
            _dycp6[(_dycp6_n) < 0 ? _dycp6_n + (_dycp6_n) : (_dycp6_n)] = p[1];
            _dycp6_n = (_dycp6_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
        _dycp7_n = 0;
    {
        int p;
        int _dyi4 = 0;
        while (_dyi4 < xs_n) {
            p = xs[_dyi4];
            _dycp7[(_dycp7_n) < 0 ? _dycp7_n + (_dycp7_n) : (_dycp7_n)] = p[0];
            _dycp7_n = (_dycp7_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
        _dycp8_n = 0;
    {
        int p;
        int _dyi5 = 0;
        while (_dyi5 < xs_n) {
            p = xs[_dyi5];
            _dycp8[(_dycp8_n) < 0 ? _dycp8_n + (_dycp8_n) : (_dycp8_n)] = p[1];
            _dycp8_n = (_dycp8_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = drygon_lmin_int(_dycp5, _dycp5_n);
    drygon_rl[1] = drygon_lmin_int(_dycp6, _dycp6_n);
    drygon_rl[2] = drygon_lmax_int(_dycp7, _dycp7_n);
    drygon_rl[3] = drygon_lmax_int(_dycp8, _dycp8_n);
    return drygon_rl;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {up = up_buf; }
    {r = r_buf; }
    {u = u_buf; }
    {f = f_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {d = d_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {xs = xs_buf; }
    {_dycp5 = _dycp5_buf; }
    {_dycp6 = _dycp6_buf; }
    {_dycp7 = _dycp7_buf; }
    {_dycp8 = _dycp8_buf; }
    {_dycp9 = _dycp9_buf; }
    {_dycp10 = _dycp10_buf; }
    {js = js_buf; }
    {_dycp11 = _dycp11_buf; }
    {b = b_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Project joint centres to pixels with the dump's camera, so a close-up can be\ncropped to the hand or the foot. Also prints the box of every joint, which must\nsit inside the picture's content box if the projection is right.";
    /* import */
    /* import */
    /* import */
        int _sw1 = sys_argv[1];
    int _sw2 = (((sys_argv_n > 2)) ? (sys_argv[2]) : (2160));
W = _sw1;
    H = _sw2;
    res = json.load(dg_open("/tmp/up/ib/frame.bones.json", "r"));
    meta = json.load(dg_open("/tmp/up/ib/frame.json", "r"));
        int _sw3 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_pos");
    int _sw4 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_target");
    int _sw5 = drygon_dgeta_is(meta_k, meta_v, meta_n, "fov_deg");
pos = _sw3;
    tgt = _sw4;
    fov = _sw5;
            byid_n = 0;
    {
        int b;
        int _dyi6 = 0;
        while (_dyi6 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi6];
                        byid_n = drygon_dset_si(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), drygon_ilrepr(b, b_n));
            _dyi6 = _dyi6 + 1;
        }
    }
        f_n = 0;
    for (i = 0; (i < 3); i += 1) {
        f[(f_n) < 0 ? f_n + (f_n) : (f_n)] = ((tgt[i] - pos[i])) + 0.0;
        f_n = (f_n + 1);
    }
            _dycp0_n = 0;
    {
        double v;
        int _dyi7 = 0;
        while (_dyi7 < f_n) {
            v = f[_dyi7];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (v * v);
            _dycp0_n = (_dycp0_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    n = drygon_m_sqrt(drygon_sum_int(_dycp0, _dycp0_n));
        f_n = 0;
    {
        double v;
        int _dyi8 = 0;
        while (_dyi8 < f_n) {
            v = f[_dyi8];
            f[(f_n) < 0 ? f_n + (f_n) : (f_n)] = drygon_pdiv((double)(v), (double)(n));
            f_n = (f_n + 1);
            _dyi8 = _dyi8 + 1;
        }
    }
    if (1 > up_cap) { up = (void*)drygon_slot_grow((void*)up, &up_cap, 1, (int)sizeof(*up)); }
    up[0] = 0.0;
    if (2 > up_cap) { up = (void*)drygon_slot_grow((void*)up, &up_cap, 2, (int)sizeof(*up)); }
    up[1] = 1.0;
    if (3 > up_cap) { up = (void*)drygon_slot_grow((void*)up, &up_cap, 3, (int)sizeof(*up)); }
    up[2] = 0.0;
    up_n = 3;
    if (1 > r_cap) { r = (void*)drygon_slot_grow((void*)r, &r_cap, 1, (int)sizeof(*r)); }
    r[0] = ((f[drygon_lidx(1, f_n)] * up[drygon_lidx(2, up_n)]) - (f[drygon_lidx(2, f_n)] * up[drygon_lidx(1, up_n)]));
    if (2 > r_cap) { r = (void*)drygon_slot_grow((void*)r, &r_cap, 2, (int)sizeof(*r)); }
    r[1] = ((f[drygon_lidx(2, f_n)] * up[drygon_lidx(0, up_n)]) - (f[drygon_lidx(0, f_n)] * up[drygon_lidx(2, up_n)]));
    if (3 > r_cap) { r = (void*)drygon_slot_grow((void*)r, &r_cap, 3, (int)sizeof(*r)); }
    r[2] = ((f[drygon_lidx(0, f_n)] * up[drygon_lidx(1, up_n)]) - (f[drygon_lidx(1, f_n)] * up[drygon_lidx(0, up_n)]));
    r_n = 3;
            _dycp1_n = 0;
    {
        double v;
        int _dyi9 = 0;
        while (_dyi9 < r_n) {
            v = r[_dyi9];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = (v * v);
            _dycp1_n = (_dycp1_n + 1);
            _dyi9 = _dyi9 + 1;
        }
    }
    n = drygon_m_sqrt(drygon_sum_int(_dycp1, _dycp1_n));
        r_n = 0;
    {
        double v;
        int _dyi10 = 0;
        while (_dyi10 < r_n) {
            v = r[_dyi10];
            r[(r_n) < 0 ? r_n + (r_n) : (r_n)] = drygon_pdiv((double)(v), (double)(n));
            r_n = (r_n + 1);
            _dyi10 = _dyi10 + 1;
        }
    }
    if (1 > u_cap) { u = (void*)drygon_slot_grow((void*)u, &u_cap, 1, (int)sizeof(*u)); }
    u[0] = ((r[drygon_lidx(1, r_n)] * f[drygon_lidx(2, f_n)]) - (r[drygon_lidx(2, r_n)] * f[drygon_lidx(1, f_n)]));
    if (2 > u_cap) { u = (void*)drygon_slot_grow((void*)u, &u_cap, 2, (int)sizeof(*u)); }
    u[1] = ((r[drygon_lidx(2, r_n)] * f[drygon_lidx(0, f_n)]) - (r[drygon_lidx(0, r_n)] * f[drygon_lidx(2, f_n)]));
    if (3 > u_cap) { u = (void*)drygon_slot_grow((void*)u, &u_cap, 3, (int)sizeof(*u)); }
    u[2] = ((r[drygon_lidx(0, r_n)] * f[drygon_lidx(1, f_n)]) - (r[drygon_lidx(1, r_n)] * f[drygon_lidx(0, f_n)]));
    u_n = 3;
    t = drygon_m_tan(drygon_pdiv((double)(drygon_m_radians(fov)), (double)(2.0)));
    asp = drygon_pdiv((double)(W), (double)((double)(H)));
            _dycp9_n = 0;
    {
        int j;
        int _dyi11 = 0;
        while (_dyi11 < 0) {
            j = drygon_dgeta_is(res_k, res_v, res_n, "joints")[_dyi11];
            _dycp9[(_dycp9_n) < 0 ? _dycp9_n + (_dycp9_n) : (_dycp9_n)] = drygon_dgeta_is(j_k, j_v, j_n, "at");
            _dycp9_n = (_dycp9_n + 1);
            _dyi11 = _dyi11 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("all joints box: %.0f,%.0f..%.0f,%.0f", 1, drygon_dbits(box(_dycp9, _dycp9_n)), 0, 0, 0, 0, 0));
    {
        char* _dyl12[4];
        _dyl12[0] = "hand";
        _dyl12[1] = "foot";
        _dyl12[2] = "head";
        _dyl12[3] = "torso";
        char* g;
        int _dyi12 = 0;
        while (_dyi12 < 4) {
            g = _dyl12[_dyi12];
                        js_n = 0;
            {
                int j;
                int _dyi13 = 0;
                while (_dyi13 < 0) {
                    j = drygon_dgeta_is(res_k, res_v, res_n, "joints")[_dyi13];
                    if (drygon_any_int(_dycp10, _dycp10_n)) {
                                                _dycp10_n = 0;
                        {
                            int b;
                            int _dyi14 = 0;
                            while (_dyi14 < 0) {
                                b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi14];
                                _dycp10[(_dycp10_n) < 0 ? _dycp10_n + (_dycp10_n) : (_dycp10_n)] = drygon_chreq(((char*)(drygon_dgeta_si(byid_k, byid_v, byid_n, b)))["group"], g);
                                _dycp10_n = (_dycp10_n + 1);
                                _dyi14 = _dyi14 + 1;
                            }
                        }
                        js[(js_n) < 0 ? js_n + (js_n) : (js_n)] = j;
                        js_n = (js_n + 1);
                    }
                    _dyi13 = _dyi13 + 1;
                }
            }
            if ((js_n != 0)) {
                                                _dycp11_n = 0;
                {
                    int j;
                    int _dyi15 = 0;
                    while (_dyi15 < js_n) {
                        j = js[_dyi15];
                        _dycp11[(_dycp11_n) < 0 ? _dycp11_n + (_dycp11_n) : (_dycp11_n)] = drygon_dgeta_is(j_k, j_v, j_n, "at");
                        _dycp11_n = (_dycp11_n + 1);
                        _dyi15 = _dyi15 + 1;
                    }
                }
                                { int* _lcp = box(_dycp11, _dycp11_n); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) b[_lci] = _lcp[_lci]; b_n = drygon_rl_n; }
                printf("%s\n", drygon_pfmt("%-6s %2d joints box: %.0f,%.0f..%.0f,%.0f", 2, (long)(g), js_n, (* b), 0, 0, 0));
            }
            _dyi12 = _dyi12 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
