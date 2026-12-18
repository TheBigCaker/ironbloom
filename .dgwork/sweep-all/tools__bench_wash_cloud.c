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
static char** drygon_slines_[1024];
static int drygon_nlines_ = 0;
char** drygon_splitlines(char* s) {
int start = 0; int i = 0;
drygon_nlines_ = 0;
while (1) {
char c = s[i];
if (c == 10 || c == 13 || c == 0) {
if (i > start) { if (drygon_nlines_ < 1024) { drygon_slines_[drygon_nlines_] = drygon_substr(s, start, i); drygon_nlines_ = drygon_nlines_ + 1; } }
if (c == 13 && s[i + 1] == 10) i = i + 1;
start = i + 1;
if (c == 0) break;
}
i = i + 1;
}
return drygon_slines_;
}
char** drygon_splitlines_k(char* s) {
int start = 0; int i = 0;
drygon_nlines_ = 0;
while (1) {
char c = s[i];
if (c == 10 || c == 13 || c == 0) {
int e = i;
if (c != 0) { e = i + 1; if (c == 13 && s[i + 1] == 10) e = i + 2; }
if (e > start) { if (drygon_nlines_ < 1024) { drygon_slines_[drygon_nlines_] = drygon_substr(s, start, e); drygon_nlines_ = drygon_nlines_ + 1; } }
if (c == 0) break;
i = e;
start = e;
}
else { i = i + 1; }
}
return drygon_slines_;
}
static double _dunpack_res[16];
static char* _dunpack_str[16];
double* drygon_struct_unpack(char* fmt, char* data) {
int is_be; int fi; int off = 0; int vi = 0;
if ((!data) || (!fmt)) return _dunpack_res;
is_be = (fmt[0] == '>' || fmt[0] == '!');
fi = (fmt[0] == '<' || fmt[0] == '>' || fmt[0] == '!' || fmt[0] == '=') ? 1 : 0;
while (fmt[fi] && vi < 16) {
char c = fmt[fi];
if (c == 'b' || c == 'B') { unsigned char v = (unsigned char)data[off]; off += 1; _dunpack_res[vi] = (c == 'b') ? (double)(signed char)v : (double)v; vi += 1; }
else if (c == 'h' || c == 'H') { unsigned short v; if (is_be) { v = (unsigned short)(((unsigned char)data[off] << 8) | (unsigned char)data[off + 1]); } else { v = (unsigned short)(((unsigned char)data[off + 1] << 8) | (unsigned char)data[off]); } off += 2; _dunpack_res[vi] = (c == 'h') ? (double)(short)v : (double)v; vi += 1; }
else if (c == 'i' || c == 'I' || c == 'l' || c == 'L') { unsigned int v = 0; int b; if (is_be) { b = 0; while (b < 4) { v = (v << 8) | (unsigned int)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 3; while (b >= 0) { v = (v << 8) | (unsigned int)(unsigned char)data[off + b]; b -= 1; } off += 4; } _dunpack_res[vi] = (double)(int)v; vi += 1; }
else if (c == 'q' || c == 'Q') { long long v = 0; int b; if (is_be) { b = 0; while (b < 8) { v = (v << 8) | (long long)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 0; while (b < 8) { v = v | ((long long)(unsigned char)data[off] << (b * 8)); off += 1; b += 1; } } _dunpack_res[vi] = (double)v; vi += 1; }
else if (c == 'f') { union { unsigned int u; float f; } fcv; unsigned int fb = 0; int b; if (is_be) { b = 0; while (b < 4) { fb = (fb << 8) | (unsigned int)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 3; while (b >= 0) { fb = (fb << 8) | (unsigned int)(unsigned char)data[off + b]; b -= 1; } off += 4; } fcv.u = fb; _dunpack_res[vi] = (double)fcv.f; vi += 1; }
else if (c == 'd') { if (is_be) { unsigned long long db = 0; int b = 0; double dv; while (b < 8) { db = (db << 8) | (unsigned long long)(unsigned char)data[off]; off += 1; b += 1; } dv = *(double*)&db; _dunpack_res[vi] = dv; vi += 1; } else { _dunpack_res[vi] = *(double*)(data + off); off += 8; vi += 1; } }
else if (c >= '0' && c <= '9') { int cnt = c - '0'; char* s; int k = 0; while (fmt[fi + 1] >= '0' && fmt[fi + 1] <= '9') { cnt = cnt * 10 + (fmt[fi + 1] - '0'); fi += 1; } if (fmt[fi + 1] == 's') { s = drygon_alloc(cnt + 1); while (k < cnt) { s[k] = data[off]; off += 1; k += 1; } s[cnt] = 0; _dunpack_str[0] = s; fi += 1; return (double*)_dunpack_str; } }
fi += 1;
}
return _dunpack_res;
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

char* LIB;
int F;
int I;
int U;
int L;
int D;
char* raw;
int n;
int xyz;
int rgb;
int rad;
int _parse_v;
int w;
int h;
int ap;
int args;
int span;
int lib;
int cam_fn;
int cf;
int cr;
int crad;
int cp;
int ct;
int r;
int p;
int ow;
int oh;
char* label;
int out;
int st;
int ms;
int walls;
int renders;
int recons;
int rc;
int _;

int iterable_n;
int* iterable;

double fov;
double _main_v;
double t;

double cam_pos_buf[DRYGON_SLOT_CAP]; static double * cam_pos = cam_pos_buf;
static int cam_pos_cap = DRYGON_SLOT_CAP;
int cam_pos_n;
double cam_target_buf[DRYGON_SLOT_CAP]; static double * cam_target = cam_target_buf;
static int cam_target_cap = DRYGON_SLOT_CAP;
int cam_target_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int cases_buf[DRYGON_SLOT_CAP]; static int * cases = cases_buf;
static int cases_cap = DRYGON_SLOT_CAP;
int cases_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
double _dycp2_buf[DRYGON_SLOT_CAP]; static double * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
double _dycp3_buf[DRYGON_SLOT_CAP]; static double * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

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
int _dycp2_k[DRYGON_SLOT_CAP];
double _dycp2_v[DRYGON_SLOT_CAP];
int _dycp2_n;
int _dycp2_kk[DRYGON_SLOT_CAP];
int _dycp3_k[DRYGON_SLOT_CAP];
double _dycp3_v[DRYGON_SLOT_CAP];
int _dycp3_n;
int _dycp3_kk[DRYGON_SLOT_CAP];


int* load_cloud(int path) {
    raw = drygon_fread(path);
    n = drygon_struct_unpack("<i", drygon_substr(raw, 0, 4))[0];
    xyz = darr_new0("f");
    ;
    xyz.frombytes(drygon_substr(raw, 4, (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)));
    rgb = darr_new0("f");
    ;
    rgb.frombytes(drygon_substr(raw, (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0), (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)));
    rad = darr_new0("f");
    ;
    rad.frombytes(drygon_substr(raw, (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0), (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)));
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = n;
    drygon_rl[1] = xyz;
    drygon_rl[2] = rgb;
    drygon_rl[3] = rad;
    return drygon_rl;
}
int* parse(char* res) {
            _dycp0_n = 0;
    {
        char* _dysl1[64];
        int _dysn1 = drygon_split(_dysl1, drygon_lower(res), "x", 64);
        char* _parse_v;
        int _dyi1 = 0;
        while (_dyi1 < _dysn1) {
            _parse_v = _dysl1[_dyi1];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_int_ck(_parse_v);
            _dycp0_n = (_dycp0_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    w = _dycp0[0];
    h = _dycp0[1];
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = w;
    drygon_rl[1] = h;
    return drygon_rl;
}
int parse__0(int res) {
            _dycp0_n = 0;
    {
        char* _dysl2[64];
        int _dysn2 = drygon_split(_dysl2, res.lower(), "x", 64);
        char* _parse_v;
        int _dyi2 = 0;
        while (_dyi2 < _dysn2) {
            _parse_v = _dysl2[_dyi2];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_int_ck(_parse_v);
            _dycp0_n = (_dycp0_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    w = _dycp0[0];
    h = _dycp0[1];
    drygon_rl_n = 2;
    drygon_rlXn = 0;
    drygon_rl[0] = w;
    drygon_rl[1] = h;
    return drygon_rl;
}
double main(void) {
    ap = argparse.ArgumentParser();
    ap.add_argument("cloud");
    ap.add_argument("meta");
    ap.add_argument("--res");
    ap.add_argument("--pair");
    ap.add_argument("--taps");
    ap.add_argument("--energy");
    ap.add_argument("--absorb");
    ap.add_argument("--repeat");
    ap.add_argument("--lib");
    args = ap.parse_args();
    int* _tup1 = load_cloud(args.cloud);
    n = _tup1[0];
    xyz = _tup1[1];
    rgb = _tup1[2];
    rad = _tup1[3];
    if (args.meta) {
        meta = json.load(dg_open(args.meta, "r"));
        cam_pos[0] = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_pos");
        cam_target[0] = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_target");
        fov = drygon_dgeta_is(meta_k, meta_v, meta_n, "fov_deg");
    }
    else {
        span = (max(dmv_slice(xyz, 1, 2147483647)) - min(dmv_slice(xyz, 1, 2147483647)));
        fov = 36.0;
        if (1 > cam_pos_cap) { cam_pos = (void*)drygon_slot_grow((void*)cam_pos, &cam_pos_cap, 1, (int)sizeof(*cam_pos)); }
        cam_pos[0] = (1.6 * span);
        if (2 > cam_pos_cap) { cam_pos = (void*)drygon_slot_grow((void*)cam_pos, &cam_pos_cap, 2, (int)sizeof(*cam_pos)); }
        cam_pos[1] = drygon_pdiv((double)((max(dmv_slice(xyz, 1, 2147483647)) + min(dmv_slice(xyz, 1, 2147483647)))), (double)(2));
        if (3 > cam_pos_cap) { cam_pos = (void*)drygon_slot_grow((void*)cam_pos, &cam_pos_cap, 3, (int)sizeof(*cam_pos)); }
        cam_pos[2] = 0.0;
        cam_pos_n = 3;
        if (1 > cam_target_cap) { cam_target = (void*)drygon_slot_grow((void*)cam_target, &cam_target_cap, 1, (int)sizeof(*cam_target)); }
        cam_target[0] = 0.0;
        if (2 > cam_target_cap) { cam_target = (void*)drygon_slot_grow((void*)cam_target, &cam_target_cap, 2, (int)sizeof(*cam_target)); }
        cam_target[1] = cam_pos[drygon_lidx(1, cam_pos_n)];
        if (3 > cam_target_cap) { cam_target = (void*)drygon_slot_grow((void*)cam_target, &cam_target_cap, 3, (int)sizeof(*cam_target)); }
        cam_target[2] = 0.0;
        cam_target_n = 3;
    }
    lib = ctypes.CDLL(args.lib);
    cam_fn = lib.hnswge_wash_points_cam;
    cam_fn.restype = I;
    cam_fn.argtypes = ((int[]){ctypes.POINTER(F), ctypes.POINTER(F), ctypes.POINTER(F), I, ctypes.POINTER(F), ctypes.POINTER(F), F, I, F, F, I, I, I, I, ctypes.POINTER(U), ctypes.POINTER(L), ctypes.POINTER(D)});
    cf = (F * dmv_len(xyz))();
    cr = (F * dmv_len(rgb))();
    crad = (F * dmv_len(rad))();
    cp = ((long long)(F) * (long long)(3))();
    ct = ((long long)(F) * (long long)(3))();
        cases_n = 0;
    {
        int r;
        int _dyi3 = 0;
        while (_dyi3 < res_n) {
            r = args.res[_dyi3];
            if (r) {
                cases[(cases_n) < 0 ? cases_n + (cases_n) : (cases_n)] = ((int[]){r, r});
                cases_n = (cases_n + 1);
            }
            _dyi3 = _dyi3 + 1;
        }
    }
            _dycp1_n = 0;
    {
        int p;
        int _dyi4 = 0;
        while (_dyi4 < pair_n) {
            p = args.pair[_dyi4];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = p;
            _dycp1_n = (_dycp1_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
    { int _xk2 = 0; while (_xk2 < _dycp1_n) { if (cases_n >= cases_cap) { cases = (void*)drygon_slot_grow((void*)cases, &cases_cap, cases_n + 1, (int)sizeof(*cases)); }
    cases[cases_n] = _dycp1[_xk2]; cases_n = cases_n + 1; _xk2 = _xk2 + 1; } }
    ;
    printf("%s\n", drygon_pfmt("lib: %s", 0, args.lib, 0, 0, 0, 0, 0));
            _dycp2_n = 0;
    {
        double _main_v;
        int _dyi5 = 0;
        while (_dyi5 < cam_pos_n) {
            _main_v = cam_pos[_dyi5];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_round(_main_v, 3);
            _dycp2_n = (_dycp2_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
        _dycp3_n = 0;
    {
        double _main_v;
        int _dyi6 = 0;
        while (_dyi6 < cam_target_n) {
            _main_v = cam_target[_dyi6];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_round(_main_v, 3);
            _dycp3_n = (_dycp3_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("cloud: %d points, fov %.0f, taps %d, energy %.2f, absorb %s, camera %s -> %s", 2564, n, drygon_dbits(fov), args.taps, args.energy, (long)((((args.absorb < 0)) ? ("scene") : (drygon_pfmt("%.2f", 0, args.absorb, 0, 0, 0, 0, 0)))), (long)drygon_ilrepr(_dycp2, _dycp2_n)));
    printf("%s\n", drygon_pfmt("%-22s %10s %10s %10s %8s %10s %10s", 2730, (long)("wash -> output"), (long)("render ms"), (long)("recon ms"), (long)("wall ms"), (long)("fps"), (long)("splats")));
    {
        int ;
        int _dyi7 = 0;
        while (_dyi7 < cases_n) {
             = cases[_dyi7];
            int* _tup3 = parse__0(case[0]);
            w = _tup3[0];
            h = _tup3[1];
            int* _tup4 = parse__0(case[1]);
            ow = _tup4[0];
            oh = _tup4[1];
            label = drygon_pfmt("%s -> %s", 0, case[0], case[1], 0, 0, 0, 0);
            out = (U * ((long long)((ow * oh)) * (long long)(3)))();
            st = ((long long)(L) * (long long)(6))();
            ms = ((long long)(D) * (long long)(2))();
                        walls = ((int[]){0});
            renders = ((int[]){0});
            recons = ((int[]){0});
            rc = 0;
            for (_ = (0 - 1); ((_ + 1) < args.repeat); _ = _) {
                _ = _ + 1;
                t = drygon_time_mono();
                rc = cam_fn(cf, cr, crad, n, cp, ct, fov, args.taps, args.energy, args.absorb, w, h, ow, oh, out, st, ms);
                walls.append(((drygon_time_mono() - t) * 1000.0));
                renders.append(ms[0]);
                recons.append(ms[1]);
            }
            if ((rc != 0)) {
                printf("%s\n", drygon_pfmt("%-22s  rc=%d", 2, (long)(label), rc, 0, 0, 0, 0));
                continue;
            }
            printf("%s\n", drygon_pfmt("%-22s %10.1f %10.1f %10.1f %8.2f %10d %10d", 258, (long)(label), min(renders), min(recons), min(walls), drygon_dbits(drygon_pdiv((double)(1000.0), (double)(min(walls)))), st[2]));
            _dyi7 = _dyi7 + 1;
        }
    }
    return 0;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {cam_pos = cam_pos_buf; }
    {cam_target = cam_target_buf; }
    {_dycp0 = _dycp0_buf; }
    {cases = cases_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Time the point-cloud wash through the native bridge.\n\nThe cloud file is what Ironbloom's dump-cloud tool writes:\n\n    int32 n, float32 xyz[n*3], float32 rgb[n*3], float32 radius[n]\n\nand the camera comes from the JSON sidecar (cam_pos, cam_target, fov_deg).\n\nThe entry point is hnswge_wash_points_cam: it washes a cloud with its own\ncamera, per-point radius, fov and wash knobs (taps per point, per-point energy,\nabsorption), at in_w x in_h, then reconstructs to out_w x out_h. When the two\nresolutions differ the wash is evaluated at the field's bandwidth and resampled\nonce, which is what makes a 4K output cost 1080p of fill. `out_ms` from the\nengine splits render from reconstruct.\n\n    python3 tools/bench_wash_cloud.py /tmp/ib-cloud.bin /tmp/ib-cloud.json \\\n        --res 1920x1080 3840x2160 --scaled 1920x1080 960x540\n";
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    LIB = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_parent(__file__), ".."), "src"), "native"), "build"), "libhnswge_wave.so");
    F = ctypes.c_float;
    I = ctypes.c_int;
    U = ctypes.c_ubyte;
    L = ctypes.c_long;
    D = ctypes.c_double;
    if (drygon_streq(__name__, "__main__")) {
        sys_exit(main());
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
