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
char* out;
int n;
int pts;
int ids;
int torso;
int i;
int k;
int p;
int f;

int iterable_n;
int* iterable;

int draw_buf[DRYGON_SLOT_CAP]; static int * draw = draw_buf;
static int draw_cap = DRYGON_SLOT_CAP;
int draw_n;
int draw_k0[DRYGON_SLOT_CAP];
int draw_k1[DRYGON_SLOT_CAP];
char* draw_s0[DRYGON_SLOT_CAP];
char* draw_s1[DRYGON_SLOT_CAP];
double c_buf[DRYGON_SLOT_CAP]; static double * c = c_buf;
static int c_cap = DRYGON_SLOT_CAP;
int c_n;
int buf_buf[DRYGON_SLOT_CAP]; static int * buf = buf_buf;
static int buf_cap = DRYGON_SLOT_CAP;
int buf_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* grp_k[DRYGON_SLOT_CAP];
int grp_v[DRYGON_SLOT_CAP];
int grp_n;
int grp_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
double _dylit1[3];


int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {draw = draw_buf; }
    {c = c_buf; }
    {buf = buf_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Draw the meshes themselves: the torso group grey, one upper arm blue, the\nother red. The segments are left out, so the picture shows the frame's own gap.";
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    cloud = "/tmp/up/ib/frame.bin";
    out = "/tmp/up/ib/armcloud.bin";
    long long* _tup1 = (long long*)(bb.read_cloud(cloud));
    n = _tup1[0];
    pts = _tup1[1];
    ids = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n);
    res = bb.build(cloud, 2.0, 5.0, 2.0, 0.0, 0.5, 0);
        grp_n = 0;
    {
        int b;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            b = drygon_dgeta_is(res_k, res_v, res_n, "members")[_dyi1];
            drygon_dsd_is(grp_k, grp_v, &grp_n, drygon_dgeta_is(b_k, b_v, b_n, "group"), ((int[]){0})).add(drygon_dgeta_is(b_k, b_v, b_n, "id"));
            _dyi1 = _dyi1 + 1;
        }
    }
    torso = drygon_dgeta_is(grp_k, grp_v, grp_n, "torso");
        draw_n = 0;
    for (i = (0 - 1); ((i + 1) < n); i = i) {
        i = i + 1;
        k = ids[i];
        if ((k == 0)) {
            continue;
        }
        if (0) {
            if (1 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 1, (int)sizeof(*c)); }
            c[0] = 0.55;
            if (2 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 2, (int)sizeof(*c)); }
            c[1] = 0.55;
            if (3 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 3, (int)sizeof(*c)); }
            c[2] = 0.58;
            c_n = 3;
        }
        else {
            if ((k == 87)) {
                if (1 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 1, (int)sizeof(*c)); }
                c[0] = 0.15;
                if (2 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 2, (int)sizeof(*c)); }
                c[1] = 0.45;
                if (3 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 3, (int)sizeof(*c)); }
                c[2] = 1.0;
                c_n = 3;
            }
            else {
                if ((k == 117)) {
                    if (1 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 1, (int)sizeof(*c)); }
                    c[0] = 1.0;
                    if (2 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 2, (int)sizeof(*c)); }
                    c[1] = 0.15;
                    if (3 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 3, (int)sizeof(*c)); }
                    c[2] = 0.15;
                    c_n = 3;
                }
                else {
                    if (1 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 1, (int)sizeof(*c)); }
                    c[0] = 0.16;
                    if (2 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 2, (int)sizeof(*c)); }
                    c[1] = 0.18;
                    if (3 > c_cap) { c = (void*)drygon_slot_grow((void*)c, &c_cap, 3, (int)sizeof(*c)); }
                    c[2] = 0.20;
                    c_n = 3;
                }
            }
        }
        _dylit1[0] = pts[i];
        _dylit1[1] = c;
        _dylit1[2] = 0.006;
        draw_k0[draw_n] = pts[i];
        draw_k1[draw_n] = c;
        draw[draw_n] = 0;
        draw_n = draw_n + 1;
    }
    printf("%s\n", drygon_pfmt("drawing %d points", 0, draw_n, 0, 0, 0, 0, 0));
    if (1 > buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, 1, (int)sizeof(*buf)); }
    buf[0] = drygon_struct_pack("<i", draw_n);
    buf_n = 1;
            _dycp0_n = 0;
    {
        int p;
        int _dyi2 = 0;
        while (_dyi2 < draw_n) {
            p = draw[_dyi2];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_struct_pack("<3f", p[0][0]);
            _dycp0_n = (_dycp0_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
            _dycp1_n = 0;
    {
        int p;
        int _dyi3 = 0;
        while (_dyi3 < draw_n) {
            p = draw[_dyi3];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_struct_pack("<3f", p[1][0]);
            _dycp1_n = (_dycp1_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
            _dycp2_n = 0;
    {
        int p;
        int _dyi4 = 0;
        while (_dyi4 < draw_n) {
            p = draw[_dyi4];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_struct_pack("<f", p[2]);
            _dycp2_n = (_dycp2_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
    if (buf_n >= buf_cap) { buf = (void*)drygon_slot_grow((void*)buf, &buf_cap, buf_n + 1, (int)sizeof(*buf)); }
    buf[buf_n] = drygon_join("", (char**)0, 0);
    buf_n = buf_n + 1;
        f = dg_open(out, "wb");
{
        dg_fdwrite(f, drygon_join("", (char**)0, 0));
    }
    dg_fdclose(f);
    printf("%s\n", drygon_pfmt("wrote %s", 2, (long)(out), 0, 0, 0, 0, 0));
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
