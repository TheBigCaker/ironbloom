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

char* CLOUD;
char* BIN;
int n;
int pts;
int ids;
int i;
int bid;
int h;
int t;
int k;
int j;
int d;
int p;
char* c;
int r;
int cp;
int ct;
int fov;
char* name;
char* cam;

int iterable_n;
int* iterable;

double u;
double v;
double l;
double dist;

int draw_buf[DRYGON_SLOT_CAP]; static int * draw = draw_buf;
static int draw_cap = DRYGON_SLOT_CAP;
int draw_n;
int draw_k0[DRYGON_SLOT_CAP];
int draw_k1[DRYGON_SLOT_CAP];
char* draw_s0[DRYGON_SLOT_CAP];
char* draw_s1[DRYGON_SLOT_CAP];
int buf_buf[DRYGON_SLOT_CAP]; static int * buf = buf_buf;
static int buf_cap = DRYGON_SLOT_CAP;
int buf_n;
double tgt_buf[DRYGON_SLOT_CAP]; static double * tgt = tgt_buf;
static int tgt_cap = DRYGON_SLOT_CAP;
int tgt_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
double f_buf[DRYGON_SLOT_CAP]; static double * f = f_buf;
static int f_cap = DRYGON_SLOT_CAP;
int f_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
double _dycp5_buf[DRYGON_SLOT_CAP]; static double * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

int by_k[DRYGON_SLOT_CAP];
char* by_v[DRYGON_SLOT_CAP];
int by_n;
int by_kk[DRYGON_SLOT_CAP];
int COL_k[DRYGON_SLOT_CAP];
char* COL_v[DRYGON_SLOT_CAP];
int COL_n;
int COL_kk[DRYGON_SLOT_CAP];
char* views_k[DRYGON_SLOT_CAP];
char* views_v[DRYGON_SLOT_CAP];
int views_n;
int views_kk[DRYGON_SLOT_CAP];
char* out_k[DRYGON_SLOT_CAP];
char* out_v[DRYGON_SLOT_CAP];
int out_n;
int out_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* meta_k[DRYGON_SLOT_CAP];
int meta_v[DRYGON_SLOT_CAP];
int meta_n;
int meta_kk[DRYGON_SLOT_CAP];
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
int _dycp4_k[DRYGON_SLOT_CAP];
double _dycp4_v[DRYGON_SLOT_CAP];
int _dycp4_n;
int _dycp4_kk[DRYGON_SLOT_CAP];
int _dycp5_k[DRYGON_SLOT_CAP];
double _dycp5_v[DRYGON_SLOT_CAP];
int _dycp5_n;
int _dycp5_kk[DRYGON_SLOT_CAP];


double _dylit0[3];
double _dylit1[3];
double _dylit2[3];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {draw = draw_buf; }
    {buf = buf_buf; }
    {tgt = tgt_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {f = f_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Each arm bag in its own colour, the built segment as a thick line.";
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLOUD = "/tmp/up/ib/both.side0.bin";
    BIN = "/tmp/up/ib/armview.bin";
    meta = json.load(dg_open(str_concat(drygon_substr(CLOUD, 0, (- 4)), ".json"), "r"));
    res = bb.build(CLOUD, 2.0);
    long long* _tup1 = (long long*)(bb.read_cloud(CLOUD));
    n = _tup1[0];
    pts = _tup1[1];
    ids = bb.read_bone_ids(str_concat(drygon_substr(CLOUD, 0, (- 4)), ".bone.bin"), n);
            by_n = 0;
    {
        int b;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi1];
                        by_n = drygon_dset_si(by_k, by_v, by_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi1 = _dyi1 + 1;
        }
    }
    COL_k[0] = 87;
    COL_v[0] = drygon_ilrepr(((int[]){0.95, 0.25, 0.20}), 3);
    COL_kk[0] = 0;
    COL_k[1] = 88;
    COL_v[1] = drygon_ilrepr(((int[]){0.95, 0.55, 0.10}), 3);
    COL_kk[1] = 0;
    COL_k[2] = 89;
    COL_v[2] = drygon_ilrepr(((int[]){0.95, 0.85, 0.15}), 3);
    COL_kk[2] = 0;
    COL_k[3] = 117;
    COL_v[3] = drygon_ilrepr(((int[]){0.30, 0.45, 0.95}), 3);
    COL_kk[3] = 0;
    COL_k[4] = 118;
    COL_v[4] = drygon_ilrepr(((int[]){0.25, 0.75, 0.95}), 3);
    COL_kk[4] = 0;
    COL_k[5] = 119;
    COL_v[5] = drygon_ilrepr(((int[]){0.55, 0.95, 0.95}), 3);
    COL_kk[5] = 0;
    COL_n = 6;
        draw_n = 0;
    for (i = (0 - 1); ((i + 1) < n); i = i) {
        i = i + 1;
        b = ids[i];
        if ((b <= 0)) {
            continue;
        }
        if (((((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "torso") || (((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "pelvis") || (((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "neck") || (((char*)(drygon_dgeta_si(by_k, by_v, by_n, b)))["group"] == "head"))) {
            _dylit0[0] = pts[i];
            _dylit0[1] = ((int[]){0.55, 0.57, 0.60});
            _dylit0[2] = 0.004;
            draw_k0[draw_n] = pts[i];
            draw_k1[draw_n] = ((int[]){0.55, 0.57, 0.60});
            draw[draw_n] = 0;
            draw_n = draw_n + 1;
        }
        else {
            if (drygon_dhas_i(COL_k, COL_n, b)) {
                _dylit1[0] = pts[i];
                _dylit1[1] = drygon_dgeta_si(COL_k, COL_v, COL_n, b);
                _dylit1[2] = 0.008;
                draw_k0[draw_n] = pts[i];
                draw_s1[draw_n] = drygon_dgeta_si(COL_k, COL_v, COL_n, b);
                draw[draw_n] = 0;
                draw_n = draw_n + 1;
            }
        }
    }
    {
        int _dyl2[2];
        _dyl2[0] = 87;
        _dyl2[1] = 117;
        int bid;
        int _dyi2 = 0;
        while (_dyi2 < 2) {
            bid = _dyl2[_dyi2];
            b = drygon_dgeta_si(by_k, by_v, by_n, bid);
                        int _sw2 = drygon_dgeta_is(b_k, b_v, b_n, "head");
            int _sw3 = drygon_dgeta_is(b_k, b_v, b_n, "tail");
h = _sw2;
            t = _sw3;
            k = 24;
            for (j = (0 - 1); ((j + 1) < k); j = j) {
                j = j + 1;
                u = drygon_pdiv((double)(j), (double)((double)((k - 1))));
                _dylit2[0] = _dycp0;
                _dylit2[1] = (((bid == 87)) ? (((int[]){1.0, 0.85, 0.10})) : (((int[]){0.2, 1.0, 1.0})));
                _dylit2[2] = 0.02;
                                                _dycp0_n = 0;
                for (d = 0; (d < 3); d += 1) {
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (h[d] + ((t[d] - h[d]) * u));
                    _dycp0_n = (_dycp0_n + 1);
                }
                draw_k0[draw_n] = _dycp0;
                draw_k1[draw_n] = (((bid == 87)) ? (((int[]){1.0, 0.85, 0.10})) : (((int[]){0.2, 1.0, 1.0})));
                draw[draw_n] = 0;
                draw_n = draw_n + 1;
            }
            _dyi2 = _dyi2 + 1;
        }
    }
    if (1 > buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, 1, (int)sizeof(*buf)); }
    buf[0] = drygon_struct_pack("<i", draw_n);
    buf_n = 1;
            _dycp1_n = 0;
    {
        int p = 0;
        char* c = 0;
        char* p;
        char* c;
        char* r;
                int _dyi3 = 0;
        while (_dyi3 < draw_n) {
            p = draw_k0[_dyi3];
            c = draw_s1[_dyi3];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_struct_pack("<3f", p[0]);
            _dycp1_n = (_dycp1_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
            _dycp2_n = 0;
    {
        int p = 0;
        char* c = 0;
        char* p;
        char* c;
        char* r;
                int _dyi4 = 0;
        while (_dyi4 < draw_n) {
            p = draw_k0[_dyi4];
            c = draw_s1[_dyi4];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_struct_pack("<3f", c[0]);
            _dycp2_n = (_dycp2_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
            _dycp3_n = 0;
    {
        int p = 0;
        char* c = 0;
        char* p;
        char* c;
        char* r;
                int _dyi5 = 0;
        while (_dyi5 < draw_n) {
            p = draw_k0[_dyi5];
            c = draw_s1[_dyi5];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_struct_pack("<f", r);
            _dycp3_n = (_dycp3_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
    drygon_fwrite_mode(BIN, "wb", drygon_join("", (char**)0, 0));
        int _sw4 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_pos");
    int _sw5 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_target");
    int _sw6 = drygon_dgeta_is(meta_k, meta_v, meta_n, "fov_deg");
cp = _sw4;
    ct = _sw5;
    fov = _sw6;
        f_n = 0;
    for (k = 0; (k < 3); k += 1) {
        f[(f_n) < 0 ? f_n + (f_n) : (f_n)] = ((cp[k] - ct[k])) + 0.0;
        f_n = (f_n + 1);
    }
    f[drygon_lidx(1, f_n)] = 0.0;
            _dycp4_n = 0;
    {
        double v;
        int _dyi6 = 0;
        while (_dyi6 < f_n) {
            v = f[_dyi6];
            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = (v * v);
            _dycp4_n = (_dycp4_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
    l = drygon_m_sqrt(drygon_sum_int(_dycp4, _dycp4_n));
    ;
        f_n = 0;
    {
        double v;
        int _dyi7 = 0;
        while (_dyi7 < f_n) {
            v = f[_dyi7];
            f[(f_n) < 0 ? f_n + (f_n) : (f_n)] = drygon_pdiv((double)(v), (double)(l));
            f_n = (f_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    if (1 > tgt_cap) { tgt = (void*)drygon_slot_grow((void*)tgt, &tgt_cap, 1, (int)sizeof(*tgt)); }
    tgt[0] = ((((char*)(((char*)(drygon_dgeta_si(by_k, by_v, by_n, 87)))["centroid"]))[0] + ((char*)(((char*)(drygon_dgeta_si(by_k, by_v, by_n, 117)))["centroid"]))[0]) * 0.5);
    if (2 > tgt_cap) { tgt = (void*)drygon_slot_grow((void*)tgt, &tgt_cap, 2, (int)sizeof(*tgt)); }
    tgt[1] = 3.25;
    if (3 > tgt_cap) { tgt = (void*)drygon_slot_grow((void*)tgt, &tgt_cap, 3, (int)sizeof(*tgt)); }
    tgt[2] = (- 0.536);
    tgt_n = 3;
    dist = 1.9;
    views_k[0] = "front";
    views_v[0] = drygon_ilrepr(((int[]){(tgt[drygon_lidx(0, tgt_n)] + (f[drygon_lidx(0, f_n)] * dist)), (tgt[drygon_lidx(1, tgt_n)] + 0.15), (tgt[drygon_lidx(2, tgt_n)] + (f[drygon_lidx(2, f_n)] * dist))}), 3);
    views_kk[0] = 0;
    views_k[1] = "side";
    views_v[1] = drygon_ilrepr(((int[]){(tgt[drygon_lidx(0, tgt_n)] + (f[drygon_lidx(2, f_n)] * dist)), (tgt[drygon_lidx(1, tgt_n)] + 0.15), (tgt[drygon_lidx(2, tgt_n)] - (f[drygon_lidx(0, f_n)] * dist))}), 3);
    views_kk[1] = 0;
    views_n = 2;
    {
        char* name;
        char* cam;
                int _dyi8 = 0;
        while (_dyi8 < views_n) {
            name = views_k[_dyi8];
            cam = views_v[_dyi8];
            out_k[0] = "cam_pos";
            out_v[0] = cam;
            out_kk[0] = 2;
            out_k[1] = "cam_target";
            out_v[1] = drygon_ilrepr(tgt, tgt_n);
            out_kk[1] = 0;
            out_k[2] = "fov_deg";
            out_v[2] = ftoa(drygon_dbits(55.0));
            out_kk[2] = 1;
            out_n = 3;
            drygon_json_dump_keys(out_k, out_v, out_n, dg_open(str_concat(str_concat(str_concat(drygon_substr(BIN, 0, (- 4)), "."), name), ".json"), "w"));
                                    _dycp5_n = 0;
            {
                char* v;
                int _dyi9 = 0;
                while (cam[_dyi9] != 0) {
                    v = drygon_substr(cam, _dyi9, _dyi9 + 1);
                    _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = drygon_round(v, 3);
                    _dycp5_n = (_dycp5_n + 1);
                    _dyi9 = _dyi9 + 1;
                }
            }
            {
                char* _rpf1 = drygon_flbegin();
                int _rpn1 = 0;
                while (_rpn1 < _dycp5_n) {
                    _rpf1 = drygon_fladd(_rpf1, _dycp5[_rpn1]);
                    _rpn1 = _rpn1 + 1;
                }
                _rpf1 = drygon_flend(_rpf1);
printf("%s %s\n", name, _rpf1);
            }
            _dyi8 = _dyi8 + 1;
        }
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
