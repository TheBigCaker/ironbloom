/* drygemm primitives â€” already in drygon monolith, no external include */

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

int F;
int I;
int U;
int L;
int D;
char* REPO;
char* DEFAULT_LIB;
char* raw;
int n;
int xyz;
int rgb;
int _load_rad;
char* side;
int ids;
int _keep_bones_v;
int k;
int ox;
int orr;
int orad;
int j;
int _keep_bones_i;
char* bg;
int x0;
int y0;
int x1;
int y1;
int _content_box_y;
int row;
int x;
int o;
int cw;
int ch;
int out;
int _crop_y;
int src;
char* rows;
int _write_png_y;
char* png;
int binpath;
int wh;
int _main_v;
int w;
int h;
int taps;
int repeats;
int bones_only;
int iw;
int ih;
int lib_path;
int do_crop;
int margin;
char* a;
int _main_i;
int _main_rad;
int stem;
int cp;
int ct;
int fov;
int dropped;
int lib;
int fn;
int cf;
int cr;
int crad;
int cpp;
int ctt;
int out_buf;
int st;
int ms;
int _;
int rc;
int ow;
int oh;
int obuf;

int iterable_n;
int* iterable;

double energy;
double absorb;
double rscale;

int best_buf[DRYGON_SLOT_CAP]; static int * best = best_buf;
static int best_cap = DRYGON_SLOT_CAP;
int best_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int box_buf[DRYGON_SLOT_CAP]; static int * box = box_buf;
static int box_cap = DRYGON_SLOT_CAP;
int box_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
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
int _dycp3_k[DRYGON_SLOT_CAP];
double _dycp3_v[DRYGON_SLOT_CAP];
int _dycp3_n;
int _dycp3_kk[DRYGON_SLOT_CAP];


int* load(int path) {
    raw = drygon_fread(path);
    n = drygon_struct_unpack("<i", drygon_substr(raw, 0, 4))[0];
    if (!((drygon_bytes_len(raw) == (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)))) { py_raise_str("AssertionError", drygon_ilrepr(((char*[]){drygon_bytes_len(raw), (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)}), 2)); }
    xyz = darr_new0("f");
    ;
    xyz.frombytes(drygon_substr(raw, 4, (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)));
    rgb = darr_new0("f");
    ;
    rgb.frombytes(drygon_substr(raw, (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0), (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)));
    _load_rad = darr_new0("f");
    ;
    _load_rad.frombytes(drygon_substr(raw, (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0), (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)));
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = n;
    drygon_rl[1] = xyz;
    drygon_rl[2] = rgb;
    drygon_rl[3] = _load_rad;
    return drygon_rl;
}
int load_bone_ids(char* path) {
    side = ((drygon_endswith(path, ".bin")) ? (str_concat(drygon_substr(path, 0, (- 4)), ".bone.bin")) : (str_concat(path, ".bone.bin")));
    ids = darr_new0("i");
    ids.frombytes(drygon_fread(side));
    return ids;
}
int load_bone_ids__0(int path) {
    side = ((path.endswith(".bin")) ? (str_concat(drygon_substr(path, 0, (- 4)), ".bone.bin")) : (str_concat(path, ".bone.bin")));
    ids = darr_new0("i");
    ids.frombytes(drygon_fread(side));
    return ids;
}
int* keep_bones(int n, char* xyz, char* rgb, int rad, int ids) {
    "Rebuild the cloud with only the points a bone member emitted (id > 0).";
    if (!((dmv_len(ids) == n))) { py_raise_str("AssertionError", drygon_ilrepr(((int[]){dmv_len(ids), n}), 2)); }
            _dycp0_n = 0;
    {
        int _keep_bones_v;
        int _dyi1 = 0;
        while (_dyi1 < ids_n) {
            _keep_bones_v = ids[_dyi1];
            if ((_keep_bones_v > 0)) {
                _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = 1;
                _dycp0_n = (_dycp0_n + 1);
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    k = drygon_sum_int(_dycp0, _dycp0_n);
    ox = darr_new_d("f", bytes(((long long)(k) * (long long)(12))), 1);
    orr = darr_new_d("f", bytes(((long long)(k) * (long long)(12))), 1);
    orad = darr_new_d("f", bytes(((long long)(k) * (long long)(4))), 1);
    j = 0;
    for (_keep_bones_i = (0 - 1); ((_keep_bones_i + 1) < n); _keep_bones_i = _keep_bones_i) {
        _keep_bones_i = _keep_bones_i + 1;
        if ((dmv_geti(ids, _keep_bones_i) <= 0)) {
            continue;
        }
                dmv_seti(ox, ((long long)(3) * (long long)(j)), dmv_slice(xyz, ((long long)(3) * (long long)(_keep_bones_i)), (((long long)(3) * (long long)(_keep_bones_i)) + 3)));
                dmv_seti(orr, ((long long)(3) * (long long)(j)), dmv_slice(rgb, ((long long)(3) * (long long)(_keep_bones_i)), (((long long)(3) * (long long)(_keep_bones_i)) + 3)));
                dmv_seti(orad, j, rad[_keep_bones_i]);
        j += 1;
    }
    drygon_rl_n = 5;
    drygon_rlXn = 0;
    drygon_rl[0] = k;
    drygon_rl[1] = ox;
    drygon_rl[2] = orr;
    drygon_rl[3] = orad;
    drygon_rl[4] = (n - k);
    return drygon_rl;
}
int keep_bones__0(int n, int xyz, int rgb, int rad, int ids) {
    "Rebuild the cloud with only the points a bone member emitted (id > 0).";
    if (!((dmv_len(ids) == n))) { py_raise_str("AssertionError", drygon_ilrepr(((int[]){dmv_len(ids), n}), 2)); }
            _dycp0_n = 0;
    {
        int _keep_bones_v;
        int _dyi2 = 0;
        while (_dyi2 < ids_n) {
            _keep_bones_v = ids[_dyi2];
            if ((_keep_bones_v > 0)) {
                _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = 1;
                _dycp0_n = (_dycp0_n + 1);
            }
            _dyi2 = _dyi2 + 1;
        }
    }
    k = drygon_sum_int(_dycp0, _dycp0_n);
    ox = darr_new_d("f", bytes(((long long)(k) * (long long)(12))), 1);
    orr = darr_new_d("f", bytes(((long long)(k) * (long long)(12))), 1);
    orad = darr_new_d("f", bytes(((long long)(k) * (long long)(4))), 1);
    j = 0;
    for (_keep_bones_i = (0 - 1); ((_keep_bones_i + 1) < n); _keep_bones_i = _keep_bones_i) {
        _keep_bones_i = _keep_bones_i + 1;
        if ((dmv_geti(ids, _keep_bones_i) <= 0)) {
            continue;
        }
                dmv_seti(ox, ((long long)(3) * (long long)(j)), dmv_slice(xyz, ((long long)(3) * (long long)(_keep_bones_i)), (((long long)(3) * (long long)(_keep_bones_i)) + 3)));
                dmv_seti(orr, ((long long)(3) * (long long)(j)), dmv_slice(rgb, ((long long)(3) * (long long)(_keep_bones_i)), (((long long)(3) * (long long)(_keep_bones_i)) + 3)));
                dmv_seti(orad, j, rad[_keep_bones_i]);
        j += 1;
    }
    drygon_rl_n = 5;
    drygon_rlXn = 0;
    drygon_rl[0] = k;
    drygon_rl[1] = ox;
    drygon_rl[2] = orr;
    drygon_rl[3] = orad;
    drygon_rl[4] = (n - k);
    return drygon_rl;
}
int* content_box(int w, int h, char* buf, int thresh) {
    "Every pixel more than `thresh`/765 off the background colour at 0,0.";
    bg = drygon_substr(buf, 0, 3);
        int _sw1 = w;
    int _sw2 = h;
    int _sw3 = (- 1);
    int _sw4 = (- 1);
x0 = _sw1;
    y0 = _sw2;
    x1 = _sw3;
    y1 = _sw4;
    for (_content_box_y = (0 - 1); ((_content_box_y + 1) < h); _content_box_y = _content_box_y) {
        _content_box_y = _content_box_y + 1;
        row = ((long long)((_content_box_y * w)) * (long long)(3));
        for (x = (0 - 1); ((x + 1) < w); x = x) {
            x = x + 1;
            o = (row + ((long long)(x) * (long long)(3)));
            if ((((drygon_abs((((char*)(buf))[o] - ((char*)(bg))[0])) + drygon_abs((((char*)(buf))[(o + 1)] - ((char*)(bg))[1]))) + drygon_abs((((char*)(buf))[(o + 2)] - ((char*)(bg))[2]))) > thresh)) {
                if ((x < x0)) {
                    x0 = x;
                }
                if ((x > x1)) {
                    x1 = x;
                }
                if ((_content_box_y < y0)) {
                    y0 = _content_box_y;
                }
                if ((_content_box_y > y1)) {
                    y1 = _content_box_y;
                }
            }
        }
    }
    if ((x1 < 0)) {
        drygon_rl_n = 4;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = 0;
        drygon_rl[2] = (w - 1);
        drygon_rl[3] = (h - 1);
        return drygon_rl;
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = x0;
    drygon_rl[1] = y0;
    drygon_rl[2] = x1;
    drygon_rl[3] = y1;
    return drygon_rl;
}
int content_box__0(int w, int h, int buf, int thresh) {
    "Every pixel more than `thresh`/765 off the background colour at 0,0.";
    bg = drygon_substr(buf, 0, 3);
        int _sw5 = w;
    int _sw6 = h;
    int _sw7 = (- 1);
    int _sw8 = (- 1);
x0 = _sw5;
    y0 = _sw6;
    x1 = _sw7;
    y1 = _sw8;
    for (_content_box_y = (0 - 1); ((_content_box_y + 1) < h); _content_box_y = _content_box_y) {
        _content_box_y = _content_box_y + 1;
        row = ((long long)((_content_box_y * w)) * (long long)(3));
        for (x = (0 - 1); ((x + 1) < w); x = x) {
            x = x + 1;
            o = (row + ((long long)(x) * (long long)(3)));
            if ((((drygon_abs((buf[o] - ((char*)(bg))[0])) + drygon_abs((buf[(o + 1)] - ((char*)(bg))[1]))) + drygon_abs((buf[(o + 2)] - ((char*)(bg))[2]))) > thresh)) {
                if ((x < x0)) {
                    x0 = x;
                }
                if ((x > x1)) {
                    x1 = x;
                }
                if ((_content_box_y < y0)) {
                    y0 = _content_box_y;
                }
                if ((_content_box_y > y1)) {
                    y1 = _content_box_y;
                }
            }
        }
    }
    if ((x1 < 0)) {
        drygon_rl_n = 4;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = 0;
        drygon_rl[2] = (w - 1);
        drygon_rl[3] = (h - 1);
        return drygon_rl;
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = x0;
    drygon_rl[1] = y0;
    drygon_rl[2] = x1;
    drygon_rl[3] = y1;
    return drygon_rl;
}
int* crop(int w, int h, char* buf, int x0, int y0, int x1, int y1) {
        int _sw9 = ((x1 - x0) + 1);
    int _sw10 = ((y1 - y0) + 1);
cw = _sw9;
    ch = _sw10;
    out = dba_newn(((long long)((cw * ch)) * (long long)(3)));
    for (_crop_y = (0 - 1); ((_crop_y + 1) < ch); _crop_y = _crop_y) {
        _crop_y = _crop_y + 1;
        src = ((long long)((((y0 + _crop_y) * w) + x0)) * (long long)(3));
                dmv_seti(out, ((long long)((_crop_y * cw)) * (long long)(3)), drygon_substr(buf, src, (src + ((long long)(cw) * (long long)(3)))));
    }
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = cw;
    drygon_rl[1] = ch;
    drygon_rl[2] = out;
    return drygon_rl;
}
int crop__0(int w, int h, int buf, int x0, int y0, int x1, int y1) {
        int _sw11 = ((x1 - x0) + 1);
    int _sw12 = ((y1 - y0) + 1);
cw = _sw11;
    ch = _sw12;
    out = dba_newn(((long long)((cw * ch)) * (long long)(3)));
    for (_crop_y = (0 - 1); ((_crop_y + 1) < ch); _crop_y = _crop_y) {
        _crop_y = _crop_y + 1;
        src = ((long long)((((y0 + _crop_y) * w) + x0)) * (long long)(3));
                dmv_seti(out, ((long long)((_crop_y * cw)) * (long long)(3)), drygon_substr(buf, src, (src + ((long long)(cw) * (long long)(3)))));
    }
    drygon_rl_n = 3;
    drygon_rlXn = 0;
    drygon_rl[0] = cw;
    drygon_rl[1] = ch;
    drygon_rl[2] = out;
    return drygon_rl;
}
void write_png(int path, int w, int h, char* rgb) {
    rows = dba_newn(0);
    for (_write_png_y = (0 - 1); ((_write_png_y + 1) < h); _write_png_y = _write_png_y) {
        _write_png_y = _write_png_y + 1;
        rows.append(0);
        rows += dmv_slice(rgb, ((long long)((_write_png_y * w)) * (long long)(3)), ((long long)(((_write_png_y + 1) * w)) * (long long)(3)));
    }
    drygon_rl_n = drygon_rl_n;
    png = "‰PNG\r\n\n";
    png = str_concat(png, chunk__1("IHDR", drygon_struct_pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)));
    png = str_concat(png, chunk__1("IDAT", zlib.compress(bytes(rows), 6)));
    png = str_concat(png, chunk__3("IEND", ""));
    drygon_fwrite_mode(path, "wb", png);
}
void write_png__0(int path, int w, int h, int rgb) {
    rows = dba_newn(0);
    for (_write_png_y = (0 - 1); ((_write_png_y + 1) < h); _write_png_y = _write_png_y) {
        _write_png_y = _write_png_y + 1;
        rows.append(0);
        rows += dmv_slice(rgb, ((long long)((_write_png_y * w)) * (long long)(3)), ((long long)(((_write_png_y + 1) * w)) * (long long)(3)));
    }
    drygon_rl_n = drygon_rl_n;
    png = "‰PNG\r\n\n";
    png = str_concat(png, chunk__1("IHDR", drygon_struct_pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)));
    png = str_concat(png, chunk__1("IDAT", zlib.compress(bytes(rows), 6)));
    png = str_concat(png, chunk__3("IEND", ""));
    drygon_fwrite_mode(path, "wb", png);
}
double main(void) {
    if ((sys_argv_n < 4)) {
        sys_exit(drygon_strip(__doc__));
    }
        int _sw13 = sys_argv[1];
    int _sw14 = sys_argv[2];
    int _sw15 = sys_argv[3];
binpath = _sw13;
    out = _sw14;
    wh = _sw15;
            _dycp1_n = 0;
    {
        char* _dysl3[64];
        int _dysn3 = drygon_split(_dysl3, wh, "x", 64);
        char* _main_v;
        int _dyi3 = 0;
        while (_dyi3 < _dysn3) {
            _main_v = _dysl3[_dyi3];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_int_ck(_main_v);
            _dycp1_n = (_dycp1_n + 1);
            _dyi3 = _dyi3 + 1;
        }
    }
    w = _dycp1[0];
    h = _dycp1[1];
        int _sw16 = 10;
    double _sw17 = 0.8;
    double _sw18 = (- 1.0);
    int _sw19 = 3;
    int _sw20 = 0;
    double _sw21 = 1.0;
taps = _sw16;
    energy = _sw17;
    absorb = _sw18;
    repeats = _sw19;
    bones_only = _sw20;
    rscale = _sw21;
        int _sw22 = NULL;
    int _sw23 = NULL;
    int _sw24 = DEFAULT_LIB;
iw = _sw22;
    ih = _sw23;
    lib_path = _sw24;
        do_crop = 0;
    margin = 24;
    box[0] = NULL;
    a = drygon_substr(sys_argv, 4, 2147483647);
    _main_i = 0;
    while ((_main_i < drygon_bytes_len(a))) {
        if (drygon_chreq(((char*)(a))[_main_i], "--taps")) {
            taps = ((char*)(a))[(_main_i + 1)];
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--energy")) {
            energy = (double)(((char*)(a))[(_main_i + 1)]);
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--absorb")) {
            absorb = (double)(((char*)(a))[(_main_i + 1)]);
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--radius")) {
            rscale = (double)(((char*)(a))[(_main_i + 1)]);
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--repeats")) {
            repeats = ((char*)(a))[(_main_i + 1)];
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--internal")) {
                                    _dycp2_n = 0;
            {
                char* _dysl4[64];
                int _dysn4 = drygon_split(_dysl4, ((char*)(a))[(_main_i + 1)], "x", 64);
                char* _main_v;
                int _dyi4 = 0;
                while (_dyi4 < _dysn4) {
                    _main_v = _dysl4[_dyi4];
                    _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_int_ck(_main_v);
                    _dycp2_n = (_dycp2_n + 1);
                    _dyi4 = _dyi4 + 1;
                }
            }
            iw = _dycp2[0];
            ih = _dycp2[1];
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--bone-only")) {
            bones_only = 1;
        }
        ;
        _main_i += 1;
        if (drygon_chreq(((char*)(a))[_main_i], "--crop")) {
            do_crop = 1;
        }
        ;
        _main_i += 1;
        if (drygon_chreq(((char*)(a))[_main_i], "--crop-margin")) {
            margin = ((char*)(a))[(_main_i + 1)];
        }
        ;
        _main_i += 2;
        if (drygon_chreq(((char*)(a))[_main_i], "--crop-box")) {
                        box_n = 0;
            {
                char* _dysl5[64];
                int _dysn5 = drygon_split(_dysl5, ((char*)(a))[(_main_i + 1)].replace("..", ","), ",", 64);
                char* _main_v;
                int _dyi5 = 0;
                while (_dyi5 < _dysn5) {
                    _main_v = _dysl5[_dyi5];
                    box[(box_n) < 0 ? box_n + (box_n) : (box_n)] = drygon_int_ck(_main_v);
                    box_n = (box_n + 1);
                    _dyi5 = _dyi5 + 1;
                }
            }
            _main_i += 2;
        }
        else {
            if (drygon_chreq(((char*)(a))[_main_i], "--lib")) {
                lib_path = ((char*)(a))[(_main_i + 1)];
            }
        }
        ;
        _main_i += 2;
        else;
        ;
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat("bad arg ", drygon_substr((char*)(a), ((_main_i) < 0 ? drygon_slen(a) + (_main_i) : (_main_i)), ((_main_i) < 0 ? drygon_slen(a) + (_main_i) : (_main_i)) + 1)));
        py_raise_str("SystemExit", str_concat("bad arg ", drygon_substr((char*)(a), ((_main_i) < 0 ? drygon_slen(a) + (_main_i) : (_main_i)), ((_main_i) < 0 ? drygon_slen(a) + (_main_i) : (_main_i)) + 1)));
    }
    if ((iw == 0)) {
                int _sw25 = w;
        int _sw26 = h;
iw = _sw25;
        ih = _sw26;
    }
    if ((!drygon_fs_exists(lib_path))) {
        sys_exit(drygon_pfmt("render_frame: no %s â€” run `make -f src/native/Makefile` or pass --lib", 0, lib_path, 0, 0, 0, 0, 0));
    }
    int* _tup27 = load(binpath);
    n = _tup27[0];
    xyz = _tup27[1];
    rgb = _tup27[2];
    _main_rad = _tup27[3];
    stem = ((binpath.endswith(".bin")) ? (drygon_substr(binpath, 0, (- 4))) : (binpath));
    meta = json.load(dg_open(str_concat(stem, ".json"), "r"));
        int _sw28 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_pos");
    int _sw29 = drygon_dgeta_is(meta_k, meta_v, meta_n, "cam_target");
    int _sw30 = drygon_dgeta_is(meta_k, meta_v, meta_n, "fov_deg");
cp = _sw28;
    ct = _sw29;
    fov = _sw30;
    dropped = 0;
    if (bones_only) {
        int* _tup31 = keep_bones__0(n, xyz, rgb, _main_rad, load_bone_ids__0(binpath));
        n = _tup31[0];
        xyz = _tup31[1];
        rgb = _tup31[2];
        _main_rad = _tup31[3];
        dropped = _tup31[4];
    }
    lib = ctypes.CDLL(lib_path);
    fn = lib.hnswge_wash_points_cam;
    fn.restype = I;
    fn.argtypes = ((int[]){ctypes.POINTER(F), ctypes.POINTER(F), ctypes.POINTER(F), I, ctypes.POINTER(F), ctypes.POINTER(F), F, I, F, F, I, I, I, I, ctypes.POINTER(U), ctypes.POINTER(L), ctypes.POINTER(D)});
    if ((rscale != 1.0)) {
                        _dycp3_n = 0;
        {
            int _main_v;
            int _dyi6 = 0;
            while (_dyi6 < _main_rad_n) {
                _main_v = _main_rad[_dyi6];
                _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = drygon_strrep(_main_v, rscale);
                _dycp3_n = (_dycp3_n + 1);
                _dyi6 = _dyi6 + 1;
            }
        }
        _main_rad = darr_new_d("f", _dycp3, 0);
    }
    cf = (F * dmv_len(xyz))();
    cr = (F * dmv_len(rgb))();
    crad = (F * dmv_len(_main_rad))();
    cpp = ((long long)(F) * (long long)(3))();
    ctt = ((long long)(F) * (long long)(3))();
    out_buf = (U * ((long long)((w * h)) * (long long)(3)))();
    st = ((long long)(L) * (long long)(6))();
    ms = ((long long)(D) * (long long)(2))();
    best[0] = NULL;
    for (_ = (0 - 1); ((_ + 1) < repeats); _ = _) {
        _ = _ + 1;
        rc = fn(cf, cr, crad, n, cpp, ctt, fov, taps, energy, absorb, iw, ih, w, h, out_buf, st, ms);
        if (!((rc == 0))) { py_raise_str("AssertionError", itoa10(rc)); }
        if ((((best == 0)) ? ((best == 0)) : ((ms[0] < best[drygon_lidx(0, best_n)])))) {
            if (1 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 1, (int)sizeof(*best)); }
            best[0] = ms[0];
            if (2 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 2, (int)sizeof(*best)); }
            best[1] = ms[1];
            if (3 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 3, (int)sizeof(*best)); }
            best[2] = st[2];
            if (4 > best_cap) { best = (void*)drygon_slot_grow((void*)best, &best_cap, 4, (int)sizeof(*best)); }
            best[3] = st[3];
            best_n = 4;
        }
    }
        int _sw32 = w;
    int _sw33 = h;
    int _sw34 = bytes(out_buf);
ow = _sw32;
    oh = _sw33;
    obuf = _sw34;
    if ((box_n != 0)) {
        x0 = box[0];
        y0 = box[1];
        x1 = box[2];
        y1 = box[3];
                int _sw35 = ((0 > x0) ? 0 : x0);
        int _sw36 = ((0 > y0) ? 0 : y0);
x0 = _sw35;
        y0 = _sw36;
                int _sw37 = (((w - 1) < x1) ? (w - 1) : x1);
        int _sw38 = (((h - 1) < y1) ? (h - 1) : y1);
x1 = _sw37;
        y1 = _sw38;
        int* _tup39 = crop__0(w, h, out_buf, x0, y0, x1, y1);
        ow = _tup39[0];
        oh = _tup39[1];
        obuf = _tup39[2];
        printf("%s\n", drygon_pfmt("crop box %d,%d..%d,%d -> %dx%d", 0, x0, y0, x1, y1, ow, oh));
    }
    else {
        if (do_crop) {
            int* _tup40 = content_box__0(w, h, out_buf, 6);
            x0 = _tup40[0];
            y0 = _tup40[1];
            x1 = _tup40[2];
            y1 = _tup40[3];
                        int _sw41 = ((0 > (x0 - margin)) ? 0 : (x0 - margin));
            int _sw42 = ((0 > (y0 - margin)) ? 0 : (y0 - margin));
x0 = _sw41;
            y0 = _sw42;
                        int _sw43 = (((w - 1) < (x1 + margin)) ? (w - 1) : (x1 + margin));
            int _sw44 = (((h - 1) < (y1 + margin)) ? (h - 1) : (y1 + margin));
x1 = _sw43;
            y1 = _sw44;
            int* _tup45 = crop__0(w, h, out_buf, x0, y0, x1, y1);
            ow = _tup45[0];
            oh = _tup45[1];
            obuf = _tup45[2];
            printf("%s\n", drygon_pfmt("crop %d,%d..%d,%d -> %dx%d", 0, x0, y0, x1, y1, ow, oh));
        }
    }
    write_png__0(out, ow, oh, bytes(obuf));
    printf("%s\n", drygon_pfmt("%s  %dx%d from %dx%d  points %d%s  taps %d  splats %d  lit px %d  render %.1f ms  recon %.1f ms  total %.1f ms", 0, out, ow, oh, iw, ih, n));
    printf("%s\n", drygon_pfmt("lib %s  camera %s -> %s fov %s", 0, lib_path, cp, ct, fov, 0, 0));
    return 0;
}
int chunk(int tag, int data) {
    return (((drygon_struct_pack(">I", drygon_bytes_len(data)) + tag) + data) + drygon_struct_pack(">I", (zlib.crc32((tag + data)) & 0xFFFFFFFF)));
}
char* chunk__1(char* tag, int data) {
    return str_concat(str_concat(str_concat(drygon_struct_pack(">I", drygon_bytes_len(data)), tag), data), drygon_struct_pack(">I", (zlib.crc32(str_concat(tag, data)) & 0xFFFFFFFF)));
}
char* chunk__3(char* tag, char* data) {
    return str_concat(str_concat(str_concat(drygon_struct_pack(">I", drygon_bytes_len(data)), tag), data), drygon_struct_pack(">I", (zlib.crc32(str_concat(tag, data)) & 0xFFFFFFFF)));
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {best = best_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {box = box_buf; }
    {_dycp3 = _dycp3_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Render a dumped point frame through hnswge_wash_points_cam.\n\n    python3 render_frame.py FRAME.bin OUT.png WxH [--internal WxH] [--taps N]\n                            [--energy E] [--absorb A] [--radius K]\n                            [--repeats K] [--bone-only] [--crop [--crop-margin N]]\n                            [--crop-box X0,Y0,X1,Y1] [--lib PATH]\n\nPrints splats (what the bridge kept), lit pixels, render ms and reconstruct ms,\neach taken as the minimum-of-repeats pass (this machine swings, so keep the\nrepeats interleaved with whatever it is compared against). The camera and fov\ncome from the .json sidecar written by dump_endoframe.mjs.\n\n--internal renders the field at that size and reconstructs to WxH, which is the\nbridge's existing fb_resolve_scaled path (in_w/in_h != out_w/out_h): a 4K output\nthat costs 1080p of fill.\n\n--bone-only drops every point whose .bone.bin sidecar id is 0 â€” the frame\nhardware that is not one of the 206 bone members. That hardware is 50,004 of the\nframe's 61,332 triangles (81.5%), so this draws the 206 bones, not the whole\nendoframe. It reports what it filtered.\n\n--crop-box cuts the output to that pixel box of the rendered image, for a\nclose-up of one part of the frame; --crop instead cuts to the content box.\n\n--radius K multiplies every splat's radius before the bridge sees it (default\n1.0, the radii the dump wrote). One splat sized by its triangle's *area* cannot\ncover a long thin triangle, so a surface drawn that way reads as a bead chain;\nK > 1 closes those gaps at the cost of spilling past the silhouette. Measured\nvalues are in README.md under \"How solid the bones read\".\n\nThe library is src/native/build/libhnswge_wave.so under this repo; override with\n--lib or build it with `make -f src/native/Makefile`.\n";
    /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'zlib'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    F = ctypes.c_float;
    I = ctypes.c_int;
    U = ctypes.c_ubyte;
    L = ctypes.c_long;
    D = ctypes.c_double;
    REPO = drygon_path_parent(drygon_path_parent(drygon_path_parent(drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), __file__)))));
    DEFAULT_LIB = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(REPO, "src"), "native"), "build"), "libhnswge_wave.so");
    if (drygon_streq(__name__, "__main__")) {
        sys_exit(main());
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
