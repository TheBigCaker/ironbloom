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

char* drygon_rls[DRYGON_SLOT_CAP]; int drygon_rls_n;

char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int Counter(void) { return 0; }
int ap;
int args;
int path;
int stem;
int side_path;
int meta_path;
int p;
char* raw;
int n;
int side;
int declared;
int b;
int k;
int v;
int g;

int iterable_n;
int* iterable;

int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int empty_buf[DRYGON_SLOT_CAP]; static int * empty = empty_buf;
static int empty_cap = DRYGON_SLOT_CAP;
int empty_n;
int extra_buf[DRYGON_SLOT_CAP]; static int * extra = extra_buf;
static int extra_cap = DRYGON_SLOT_CAP;
int extra_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int mismatch_buf[DRYGON_SLOT_CAP]; static int * mismatch = mismatch_buf;
static int mismatch_cap = DRYGON_SLOT_CAP;
int mismatch_n;
int _dycp2_buf[DRYGON_SLOT_CAP]; static int * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* _ex0_buf[DRYGON_SLOT_CAP]; static char* * _ex0 = _ex0_buf;
static int _ex0_cap = DRYGON_SLOT_CAP;
int _ex0_n;
int present_buf[DRYGON_SLOT_CAP]; static int * present = present_buf;
static int present_cap = DRYGON_SLOT_CAP;
int present_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
int _ex1_buf[DRYGON_SLOT_CAP]; static int * _ex1 = _ex1_buf;
static int _ex1_cap = DRYGON_SLOT_CAP;
int _ex1_n;
int ms_buf[DRYGON_SLOT_CAP]; static int * ms = ms_buf;
static int ms_cap = DRYGON_SLOT_CAP;
int ms_n;

char* by_parent_k[DRYGON_SLOT_CAP];
int by_parent_v[DRYGON_SLOT_CAP];
int by_parent_n;
int by_parent_kk[DRYGON_SLOT_CAP];
char* per_k[DRYGON_SLOT_CAP];
int per_v[DRYGON_SLOT_CAP];
int per_n;
int per_kk[DRYGON_SLOT_CAP];
char* meta_k[DRYGON_SLOT_CAP];
int meta_v[DRYGON_SLOT_CAP];
int meta_n;
int meta_kk[DRYGON_SLOT_CAP];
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

static int* by_parent_row[DRYGON_SLOT_CAP]; static int by_parent_len[DRYGON_SLOT_CAP]; static int by_parent_cap[DRYGON_SLOT_CAP];
static int by_parent_find(char* key) { int i = 0; while (i < by_parent_n) { if (drygon_strord(by_parent_k[i], key) == 0) return i; i = i + 1; } return -1; }
static void by_parent_push(char* key, int val) { int i = by_parent_find(key); if (i < 0) { i = by_parent_n; by_parent_k[i] = key; by_parent_v[i] = 0; by_parent_row[i] = 0; by_parent_len[i] = 0; by_parent_cap[i] = 0; by_parent_n = by_parent_n + 1; } if (by_parent_len[i] >= by_parent_cap[i]) { int nc = by_parent_cap[i] ? by_parent_cap[i] * 2 : 8; int* np = (int*)malloc(nc * sizeof(int)); int j = 0; while (j < by_parent_len[i]) { np[j] = by_parent_row[i][j]; j = j + 1; } by_parent_row[i] = np; by_parent_cap[i] = nc; } by_parent_row[i][by_parent_len[i]] = val; by_parent_len[i] = by_parent_len[i] + 1; }
static int by_parent_lenof(char* key) { int i = by_parent_find(key); return i < 0 ? 0 : by_parent_len[i]; }
static int* by_parent_rowof(char* key) { int i = by_parent_find(key); return i < 0 ? 0 : by_parent_row[i]; }

int _dylit0[1];

int main(void) {
    ap = argparse.ArgumentParser();
    ap.add_argument("frame");
    args = ap.parse_args();
    path = args.frame;
    stem = ((path.endswith(".bin")) ? (drygon_substr(path, 0, (- 4))) : (path));
        char* _sw1 = str_concat(stem, ".bone.bin");
    char* _sw2 = str_concat(stem, ".json");
side_path = _sw1;
    meta_path = _sw2;
    {
        char* _dyl1[3];
        _dyl1[0] = path;
        _dyl1[1] = side_path;
        _dyl1[2] = meta_path;
        char* p;
        int _dyi1 = 0;
        while (_dyi1 < 3) {
            p = _dyl1[_dyi1];
            if ((!drygon_fs_exists(p))) {
                sys_exit(drygon_pfmt("verify_bones: missing %s (run dump_endoframe.mjs first)", 2, (long)(p), 0, 0, 0, 0, 0));
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    raw = drygon_fread(path);
    n = drygon_struct_unpack("<i", drygon_substr(raw, 0, 4))[0];
    if (!((drygon_bytes_len(raw) == (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)))) { py_raise_str("AssertionError", drygon_ilrepr(((char*[]){drygon_bytes_len(raw), (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0)}), 2)); }
    side = darr_new0("i");
    side.frombytes(drygon_fread(side_path));
    if (!((dmv_len(side) == n))) { py_raise_str("AssertionError", drygon_ilrepr(((char*[]){dmv_len(side), n}), 2)); }
    meta = json.load(dg_open(meta_path, "r"));
        per_n = drygon_cnt_init_str(per_k, per_v, side);
    declared = drygon_dgeta_is(meta_k, meta_v, meta_n, "bones_declared");
        { int _dqi; for (_dqi = 0; _dqi < per_n && _dqi < 512; _dqi++) _ex0[_dqi] = per_k[_dqi]; _ex0_n = per_n; }
    present_n = drygon_lslice_i(present, _dycp0, _dycp0_n, 0, 2147483647);
    present_n = drygon_sort_i(present, present_n);
    _dysq0_n = drygon_lslice_i(_dysq0, _dycp0, _dycp0_n, 0, 2147483647);
    _dysq0_n = drygon_sort_i(_dysq0, _dysq0_n);
            _dycp0_n = 0;
    {
        char* b;
        int _dyi2 = 0;
        while (_dyi2 < _ex0_n) {
            b = _ex0[_dyi2];
            if ((b > 0)) {
                _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = b;
                _dycp0_n = (_dycp0_n + 1);
            }
            _dyi2 = _dyi2 + 1;
        }
    }
            empty_n = 0;
    for (b = 1; (b < (declared + 1)); b += 1) {
        if (((drygon_dhas_s(per_k, per_n, b) ? drygon_dget_is(per_k, per_v, per_n, b) : 0) == 0)) {
            empty[(empty_n) < 0 ? empty_n + (empty_n) : (empty_n)] = b;
            empty_n = (empty_n + 1);
        }
    }
        extra_n = 0;
    {
        int b;
        int _dyi3 = 0;
        while (_dyi3 < present_n) {
            b = present[_dyi3];
            if ((b > declared)) {
                extra[(extra_n) < 0 ? extra_n + (extra_n) : (extra_n)] = b;
                extra_n = (extra_n + 1);
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("points in .bin      %d", 2, (long)(n), 0, 0, 0, 0, 0));
    printf("%s\n", drygon_pfmt("sidecar length      %d", 0, dmv_len(side), 0, 0, 0, 0, 0));
    printf("%s\n", drygon_pfmt("declared members    %d", 0, declared, 0, 0, 0, 0, 0));
    printf("%s\n", drygon_pfmt("members in .bin     %d  (ids %d..%d)", 0, present_n, present[drygon_lidx(0, present_n)], present[present_n + (- 1)], 0, 0, 0));
    printf("%s\n", drygon_pfmt("members with 0 pts  %s", 0, ((empty) ? (empty) : ("none")), 0, 0, 0, 0, 0));
    printf("%s\n", drygon_pfmt("ids above declared  %s", 0, ((extra) ? (extra) : ("none")), 0, 0, 0, 0, 0));
            _dycp1_n = 0;
    {
        char* k;
        int v;
                int _dyi4 = 0;
        while (_dyi4 < per_n) {
            k = per_k[_dyi4];
            v = per_v[_dyi4];
            if ((k > 0)) {
                _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = v;
                _dycp1_n = (_dycp1_n + 1);
            }
            _dyi4 = _dyi4 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("bone points         %d", 0, drygon_sum_int(_dycp1, _dycp1_n), 0, 0, 0, 0, 0));
    printf("%s\n", drygon_pfmt("non-bone points     %d (frame hardware, id 0)", 0, (drygon_dhas_s(per_k, per_n, 0) ? drygon_dget_is(per_k, per_v, per_n, 0) : 0), 0, 0, 0, 0, 0));
        { int _dqi; for (_dqi = 0; _dqi < per_n && _dqi < 512; _dqi++) _ex1[_dqi] = per_v[_dqi]; _ex1_n = per_n; }
    printf("%s\n", drygon_pfmt("sum check           %d == %d", 8, drygon_sum_int(_ex1, _ex1_n), (long)(n), 0, 0, 0, 0));
        mismatch_n = 0;
    {
        int m;
        int _dyi5 = 0;
        while (_dyi5 < 0) {
            m = drygon_dgeta_is(meta_k, meta_v, meta_n, "members")[_dyi5];
            if ((drygon_dgeta_is(m_k, m_v, m_n, "points") != (drygon_dhas_s(per_k, per_n, drygon_dgeta_is(m_k, m_v, m_n, "bone")) ? drygon_dget_is(per_k, per_v, per_n, drygon_dgeta_is(m_k, m_v, m_n, "bone")) : 0))) {
                mismatch[(mismatch_n) < 0 ? mismatch_n + (mismatch_n) : (mismatch_n)] = drygon_dgeta_is(m_k, m_v, m_n, "bone");
                mismatch_n = (mismatch_n + 1);
            }
            _dyi5 = _dyi5 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("dump vs sidecar     %s", 2, (long)((((!(mismatch_n != 0))) ? (drygon_pfmt("agrees on all %d members", 0, declared, 0, 0, 0, 0, 0)) : (drygon_pfmt("MISMATCH on %s", 2, (long)drygon_ilrepr(mismatch, mismatch_n), 0, 0, 0, 0, 0)))), 0, 0, 0, 0, 0));
    printf("\n");
        by_parent_n = 0;
    {
        int m;
        int _dyi6 = 0;
        while (_dyi6 < 0) {
            m = drygon_dgeta_is(meta_k, meta_v, meta_n, "members")[_dyi6];
            by_parent_push(((drygon_dgeta_is(m_k, m_v, m_n, "parent")) ? (drygon_dgeta_is(m_k, m_v, m_n, "parent")) : ("(missing)")), m);
            _dyi6 = _dyi6 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("%-10s %5s  %s", 42, (long)("group"), (long)("bones"), (long)("points"), 0, 0, 0));
        {
        int _si[DRYGON_SLOT_CAP]; int _sn = by_parent_n; int _i = 0;
        while (_i < _sn) { _si[_i] = _i; _i = _i + 1; }
        _i = 1; while (_i < _sn) { int _v = _si[_i]; int _j = _i - 1; int _done = 0;
        while (_done == 0) { if (_j >= 0) { if (drygon_strord(by_parent_k[_si[_j]], by_parent_k[_v]) > 0) { _si[_j + 1] = _si[_j]; _j = _j - 1; } else { _done = 1; } } else { _done = 1; } }
        _si[_j + 1] = _v; _i = _i + 1; }
        char* g;
        int ms[DRYGON_SLOT_CAP]; int ms_n;
        _i = 0; while (_i < _sn) {
            g = by_parent_k[_si[_i]];
            ms_n = by_parent_len[_si[_i]]; { int _j = 0; while (_j < ms_n) { ms[_j] = by_parent_row[_si[_i]][_j]; _j = _j + 1; } }
{
                                                _dycp2_n = 0;
                {
                    int m;
                    int _dyi8 = 0;
                    while (_dyi8 < ms_n) {
                        m = ms[_dyi8];
                        _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_dgeta_is(m_k, m_v, m_n, "points");
                        _dycp2_n = (_dycp2_n + 1);
                        _dyi8 = _dyi8 + 1;
                    }
                }
                printf("%s\n", drygon_pfmt("%-10s %5d  %6d", 2, (long)(g), ms_n, drygon_sum_int(_dycp2, _dycp2_n), 0, 0, 0));
            }
            _i = _i + 1;
        }
    }
    printf("\n");
    {
        int m;
        int _dyi9 = 0;
        while (_dyi9 < 0) {
            m = drygon_dgeta_is(meta_k, meta_v, meta_n, "members")[_dyi9];
            printf("%s\n", drygon_pfmt("%3d  %-10s %-8s %5d pts%s", 512, drygon_dgeta_is(m_k, m_v, m_n, "bone"), ((drygon_dgeta_is(m_k, m_v, m_n, "parent")) ? (drygon_dgeta_is(m_k, m_v, m_n, "parent")) : ("-")), ((drygon_dgeta_is(m_k, m_v, m_n, "material")) ? (drygon_dgeta_is(m_k, m_v, m_n, "material")) : ("-")), drygon_dgeta_is(m_k, m_v, m_n, "points"), (long)((((drygon_dgeta_is(m_k, m_v, m_n, "points") == 0)) ? ("  <-- NO POINTS") : (""))), 0));
            _dyi9 = _dyi9 + 1;
        }
    }
    return ((((mismatch) ? (mismatch) : (extra))) ? (1) : (0));
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_dycp0 = _dycp0_buf; }
    {empty = empty_buf; }
    {extra = extra_buf; }
    {_dycp1 = _dycp1_buf; }
    {mismatch = mismatch_buf; }
    {_dycp2 = _dycp2_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_ex0 = _ex0_buf; }
    {present = present_buf; }
    {_dysq0 = _dysq0_buf; }
    {_ex1 = _ex1_buf; }
    {ms = ms_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Count the dumped frame's per-bone membership from the artifact itself.\n\n    python3 verify_bones.py FRAME.bin\n\nReads the .bin point cloud and its .bone.bin sidecar, recounts points per bone\nmember straight out of the sidecar — not from the dump's own JSON — and prints\nthe named groups, the members with no points, and any member of the declared\nframe that never appears. The .json sidecar (written next to the .bin by\ndump_endoframe.mjs) supplies the declared member count and the group names; the\nper-member point totals printed at the end are the ones the dump recorded, so a\nmismatch between the recount and the dump is visible rather than hidden.\n\n    python3 tools/skeleton-harness/verify_bones.py /tmp/ib-frame.bin\n";
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    if (drygon_streq(__name__, "__main__")) {
        sys_exit(main());
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
