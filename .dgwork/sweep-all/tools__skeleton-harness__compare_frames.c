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

char* raw;
int _read_png_i;
int w;
int h;
int ct;
int idat;
int ln;
int tag;
int data;
int bd;
int comp;
int filt;
int inter;
int bpp;
int buf;
int _read_png_stride;
int out;
int prev;
int pos;
int _read_png_y;
int f;
int line;
int x;
int a;
int _read_png_b;
int _read_png_c;
int pp;
int pa;
int pb;
int pc;
int pr;
char* png;
int _content_box_c;
int _content_box_v;
int _content_box_x0;
int _content_box_y0;
int _content_box_x1;
int _content_box_y1;
int _content_box_stride;
int _content_box_y;
char* _content_box_row;
int m;
int first;
int last;
int o;
char* _crop_row_row;
int k;
char* args;
int left;
int right;
int gap;
int thresh;
int _main_i;
int _main_v;
int p;
int _main_b;
int _main_x0;
int _main_y0;
int _main_x1;
int _main_y1;
int cw;
int ch;
int rows;
int _main_y;
int ow;

int iterable_n;
int* iterable;

int tables_buf[DRYGON_SLOT_CAP]; static int * tables = tables_buf;
static int tables_cap = DRYGON_SLOT_CAP;
int tables_n;
int imgs_buf[DRYGON_SLOT_CAP]; static int * imgs = imgs_buf;
static int imgs_cap = DRYGON_SLOT_CAP;
int imgs_n;
int imgs_k0[DRYGON_SLOT_CAP];
int imgs_k1[DRYGON_SLOT_CAP];
char* imgs_s0[DRYGON_SLOT_CAP];
char* imgs_s1[DRYGON_SLOT_CAP];
int boxes_buf[DRYGON_SLOT_CAP]; static int * boxes = boxes_buf;
static int boxes_cap = DRYGON_SLOT_CAP;
int boxes_n;
int boxes_k0[DRYGON_SLOT_CAP];
int boxes_k1[DRYGON_SLOT_CAP];
char* boxes_s0[DRYGON_SLOT_CAP];
char* boxes_s1[DRYGON_SLOT_CAP];
char* bg_buf[DRYGON_SLOT_CAP]; static char* * bg = bg_buf;
static int bg_cap = DRYGON_SLOT_CAP;
int bg_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
char* _dycp1_buf[DRYGON_SLOT_CAP]; static char* * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
int rect_buf[DRYGON_SLOT_CAP]; static int * rect = rect_buf;
static int rect_cap = DRYGON_SLOT_CAP;
int rect_n;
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
int box_buf[DRYGON_SLOT_CAP]; static int * box = box_buf;
static int box_cap = DRYGON_SLOT_CAP;
int box_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


int _dylit0[5];
int _dylit1[4];

int* read_png(char* path) {
    raw = drygon_fread(path);
    if ((!drygon_streq(drygon_substr(raw, 0, 8), "�PNG\r\n\n"))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(path, ": not a PNG"));
        py_raise_str("SystemExit", str_concat(path, ": not a PNG"));
    }
        int _sw1 = 8;
    int _sw2 = NULL;
    int _sw3 = NULL;
    int _sw4 = NULL;
    int _sw5 = dba_newn(0);
_read_png_i = _sw1;
    w = _sw2;
    h = _sw3;
    ct = _sw4;
    idat = _sw5;
    while ((_read_png_i < drygon_bytes_len(raw))) {
        ln = drygon_struct_unpack(">I", drygon_substr(raw, _read_png_i, (_read_png_i + 4)))[0];
                char* _sw6 = drygon_substr(raw, (_read_png_i + 4), (_read_png_i + 8));
        char* _sw7 = drygon_substr(raw, (_read_png_i + 8), str_concat((_read_png_i + 8), ln));
tag = _sw6;
        data = _sw7;
        _read_png_i += (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0);
        if (drygon_streq(tag, "IHDR")) {
            long long* _tup8 = (long long*)(drygon_struct_unpack(">IIBBBBB", drygon_substr(data, 0, 13)));
            w = _tup8[0];
            h = _tup8[1];
            bd = _tup8[2];
            ct = _tup8[3];
            comp = _tup8[4];
            filt = _tup8[5];
            inter = _tup8[6];
            if ((((((bd != 8)) ? ((bd != 8)) : ((!((ct == 2) || (ct == 6)))))) ? ((((bd != 8)) ? ((bd != 8)) : ((!((ct == 2) || (ct == 6)))))) : ((inter != 0)))) {
                pyx_setargs(); pyx_setargsn();
                pyx_addarg(drygon_pfmt("%s: need 8-bit RGB or RGBA, non-interlaced (depth %d, colour type %d, interlace %d)", 2, (long)(path), bd, ct, inter, 0, 0));
                py_raise_str("SystemExit", drygon_pfmt("%s: need 8-bit RGB or RGBA, non-interlaced (depth %d, colour type %d, interlace %d)", 2, (long)(path), bd, ct, inter, 0, 0));
            }
        }
        else {
            if (drygon_streq(tag, "IDAT")) {
                idat += data;
            }
            else {
                if (drygon_streq(tag, "IEND")) {
                    break;
                }
            }
        }
    }
    bpp = (((ct == 2)) ? (3) : (4));
    buf = zlib.decompress(bytes(idat));
    _read_png_stride = (w * bpp);
    if ((drygon_bytes_len(buf) != (h * (_read_png_stride + 1)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("%s: %d bytes of image data, expected %d", 2, (long)(path), drygon_bytes_len(buf), (h * (_read_png_stride + 1)), 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("%s: %d bytes of image data, expected %d", 2, (long)(path), drygon_bytes_len(buf), (h * (_read_png_stride + 1)), 0, 0, 0));
    }
    out = dba_newn((h * _read_png_stride));
    prev = dba_newn(_read_png_stride);
    pos = 0;
    for (_read_png_y = (0 - 1); ((_read_png_y + 1) < h); _read_png_y = _read_png_y) {
        _read_png_y = _read_png_y + 1;
        f = buf[pos];
        line = dba_new(drygon_substr(buf, (pos + 1), ((pos + 1) + _read_png_stride)));
        pos += (_read_png_stride + 1);
        if ((f == 1)) {
            for (x = (bpp - 1); ((x + 1) < _read_png_stride); x = x) {
                x = x + 1;
                                dmv_seti(line, x, ((dmv_geti(line, x) + dmv_geti(line, (x - bpp))) & 255));
            }
        }
        else {
            if ((f == 2)) {
                for (x = (0 - 1); ((x + 1) < _read_png_stride); x = x) {
                    x = x + 1;
                                        dmv_seti(line, x, ((dmv_geti(line, x) + dmv_geti(prev, x)) & 255));
                }
            }
            else {
                if ((f == 3)) {
                    for (x = (0 - 1); ((x + 1) < _read_png_stride); x = x) {
                        x = x + 1;
                        a = (((x >= bpp)) ? (dmv_geti(line, (x - bpp))) : (0));
                                                dmv_seti(line, x, ((dmv_geti(line, x) + ((a + dmv_geti(prev, x)) >> 1)) & 255));
                    }
                }
                else {
                    if ((f == 4)) {
                        for (x = (0 - 1); ((x + 1) < _read_png_stride); x = x) {
                            x = x + 1;
                            a = (((x >= bpp)) ? (dmv_geti(line, (x - bpp))) : (0));
                            _read_png_b = dmv_geti(prev, x);
                            _read_png_c = (((x >= bpp)) ? (dmv_geti(prev, (x - bpp))) : (0));
                            pp = ((a + _read_png_b) - _read_png_c);
                                                        int _sw9 = drygon_abs((pp - a));
                            int _sw10 = drygon_abs((pp - _read_png_b));
                            int _sw11 = drygon_abs((pp - _read_png_c));
pa = _sw9;
                            pb = _sw10;
                            pc = _sw11;
                            pr = (((((pa <= pb)) ? ((pa <= pc)) : ((pa <= pb)))) ? (a) : ((((pb <= pc)) ? (_read_png_b) : (_read_png_c))));
                                                        dmv_seti(line, x, ((dmv_geti(line, x) + pr) & 255));
                        }
                    }
                    else {
                        if ((f != 0)) {
                            pyx_setargs(); pyx_setargsn();
                            pyx_addarg(drygon_pfmt("%s: bad row filter %d on row %d", 2, (long)(path), f, _read_png_y, 0, 0, 0));
                            py_raise_str("SystemExit", drygon_pfmt("%s: bad row filter %d on row %d", 2, (long)(path), f, _read_png_y, 0, 0, 0));
                        }
                    }
                }
            }
        }
                dmv_seti(out, (_read_png_y * _read_png_stride), line);
        prev = line;
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = w;
    drygon_rl[1] = h;
    drygon_rl[2] = bpp;
    drygon_rl[3] = out;
    return drygon_rl;
}
int read_png__0(int path) {
    raw = drygon_fread(path);
    if ((!drygon_streq(drygon_substr(raw, 0, 8), "�PNG\r\n\n"))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(str_concat(path, ": not a PNG"));
        py_raise_str("SystemExit", str_concat(path, ": not a PNG"));
    }
        int _sw12 = 8;
    int _sw13 = NULL;
    int _sw14 = NULL;
    int _sw15 = NULL;
    int _sw16 = dba_newn(0);
_read_png_i = _sw12;
    w = _sw13;
    h = _sw14;
    ct = _sw15;
    idat = _sw16;
    while ((_read_png_i < drygon_bytes_len(raw))) {
        ln = drygon_struct_unpack(">I", drygon_substr(raw, _read_png_i, (_read_png_i + 4)))[0];
                char* _sw17 = drygon_substr(raw, (_read_png_i + 4), (_read_png_i + 8));
        char* _sw18 = drygon_substr(raw, (_read_png_i + 8), str_concat((_read_png_i + 8), ln));
tag = _sw17;
        data = _sw18;
        _read_png_i += (py_raise_str("TypeError", "can only concatenate str (not \"int\") to str"), (char*)0);
        if (drygon_streq(tag, "IHDR")) {
            long long* _tup19 = (long long*)(drygon_struct_unpack(">IIBBBBB", drygon_substr(data, 0, 13)));
            w = _tup19[0];
            h = _tup19[1];
            bd = _tup19[2];
            ct = _tup19[3];
            comp = _tup19[4];
            filt = _tup19[5];
            inter = _tup19[6];
            if ((((((bd != 8)) ? ((bd != 8)) : ((!((ct == 2) || (ct == 6)))))) ? ((((bd != 8)) ? ((bd != 8)) : ((!((ct == 2) || (ct == 6)))))) : ((inter != 0)))) {
                pyx_setargs(); pyx_setargsn();
                pyx_addarg(drygon_pfmt("%s: need 8-bit RGB or RGBA, non-interlaced (depth %d, colour type %d, interlace %d)", 0, path, bd, ct, inter, 0, 0));
                py_raise_str("SystemExit", drygon_pfmt("%s: need 8-bit RGB or RGBA, non-interlaced (depth %d, colour type %d, interlace %d)", 0, path, bd, ct, inter, 0, 0));
            }
        }
        else {
            if (drygon_streq(tag, "IDAT")) {
                idat += data;
            }
            else {
                if (drygon_streq(tag, "IEND")) {
                    break;
                }
            }
        }
    }
    bpp = (((ct == 2)) ? (3) : (4));
    buf = zlib.decompress(bytes(idat));
    _read_png_stride = (w * bpp);
    if ((drygon_bytes_len(buf) != (h * (_read_png_stride + 1)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("%s: %d bytes of image data, expected %d", 0, path, drygon_bytes_len(buf), (h * (_read_png_stride + 1)), 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("%s: %d bytes of image data, expected %d", 0, path, drygon_bytes_len(buf), (h * (_read_png_stride + 1)), 0, 0, 0));
    }
    out = dba_newn((h * _read_png_stride));
    prev = dba_newn(_read_png_stride);
    pos = 0;
    for (_read_png_y = (0 - 1); ((_read_png_y + 1) < h); _read_png_y = _read_png_y) {
        _read_png_y = _read_png_y + 1;
        f = buf[pos];
        line = dba_new(drygon_substr(buf, (pos + 1), ((pos + 1) + _read_png_stride)));
        pos += (_read_png_stride + 1);
        if ((f == 1)) {
            for (x = (bpp - 1); ((x + 1) < _read_png_stride); x = x) {
                x = x + 1;
                                dmv_seti(line, x, ((dmv_geti(line, x) + dmv_geti(line, (x - bpp))) & 255));
            }
        }
        else {
            if ((f == 2)) {
                for (x = (0 - 1); ((x + 1) < _read_png_stride); x = x) {
                    x = x + 1;
                                        dmv_seti(line, x, ((dmv_geti(line, x) + dmv_geti(prev, x)) & 255));
                }
            }
            else {
                if ((f == 3)) {
                    for (x = (0 - 1); ((x + 1) < _read_png_stride); x = x) {
                        x = x + 1;
                        a = (((x >= bpp)) ? (dmv_geti(line, (x - bpp))) : (0));
                                                dmv_seti(line, x, ((dmv_geti(line, x) + ((a + dmv_geti(prev, x)) >> 1)) & 255));
                    }
                }
                else {
                    if ((f == 4)) {
                        for (x = (0 - 1); ((x + 1) < _read_png_stride); x = x) {
                            x = x + 1;
                            a = (((x >= bpp)) ? (dmv_geti(line, (x - bpp))) : (0));
                            _read_png_b = dmv_geti(prev, x);
                            _read_png_c = (((x >= bpp)) ? (dmv_geti(prev, (x - bpp))) : (0));
                            pp = ((a + _read_png_b) - _read_png_c);
                                                        int _sw20 = drygon_abs((pp - a));
                            int _sw21 = drygon_abs((pp - _read_png_b));
                            int _sw22 = drygon_abs((pp - _read_png_c));
pa = _sw20;
                            pb = _sw21;
                            pc = _sw22;
                            pr = (((((pa <= pb)) ? ((pa <= pc)) : ((pa <= pb)))) ? (a) : ((((pb <= pc)) ? (_read_png_b) : (_read_png_c))));
                                                        dmv_seti(line, x, ((dmv_geti(line, x) + pr) & 255));
                        }
                    }
                    else {
                        if ((f != 0)) {
                            pyx_setargs(); pyx_setargsn();
                            pyx_addarg(drygon_pfmt("%s: bad row filter %d on row %d", 0, path, f, _read_png_y, 0, 0, 0));
                            py_raise_str("SystemExit", drygon_pfmt("%s: bad row filter %d on row %d", 0, path, f, _read_png_y, 0, 0, 0));
                        }
                    }
                }
            }
        }
                dmv_seti(out, (_read_png_y * _read_png_stride), line);
        prev = line;
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = w;
    drygon_rl[1] = h;
    drygon_rl[2] = bpp;
    drygon_rl[3] = out;
    return drygon_rl;
}
void write_png(int path, int w, int h, int rows) {
    drygon_rl_n = drygon_rl_n;
    png = "�PNG\r\n\n";
    png = str_concat(png, chunk__1("IHDR", drygon_struct_pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)));
    png = str_concat(png, chunk__1("IDAT", zlib.compress(bytes(rows), 6)));
    png = str_concat(png, chunk__3("IEND", ""));
    drygon_fwrite_mode(path, "wb", png);
}
int* content_box(int w, int h, int bpp, char* buf, char** bg, int bg_n, int thresh) {
    "Inclusive bounds of the pixels more than `thresh` off `bg` on any channel.\n\n    Rows are screened without a per-pixel loop. A row is split into its three\n    channels by stride (`row[0::bpp]`, `row[1::bpp]`, `row[2::bpp]`), each channel\n    is translated through its own 256-entry table (1 where that byte is off the\n    background on that channel, 0 where it is not), and the three translated\n    channels are OR-ed as integers — one byte per pixel, bit 0 of a byte set when\n    that pixel differs. A row of pure background is then a zero integer, and the\n    lowest and highest set bit of a non-zero one give the first and last\n    differing pixel. Splitting the channels first is what keeps a green byte from\n    being judged against the red background.\n    ";
        tables_n = 0;
    for (_content_box_c = (0 - 1); ((_content_box_c + 1) < 3); _content_box_c = _content_box_c) {
        _content_box_c = _content_box_c + 1;
                        _dycp0_n = 0;
        for (_content_box_v = 0; (_content_box_v < 256); _content_box_v += 1) {
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (((drygon_abs((_content_box_v - bg[(_content_box_c) < 0 ? bg_n + (_content_box_c) : (_content_box_c)])) > thresh)) ? (1) : (0));
            _dycp0_n = (_dycp0_n + 1);
        }
        if (tables_n >= tables_cap) { tables = (void*)drygon_slot_grow((void*)tables, &tables_cap, tables_n + 1, (int)sizeof(*tables)); }
        tables[tables_n] = bytes(_dycp0);
        tables_n = tables_n + 1;
    }
        int _sw23 = w;
    int _sw24 = h;
    int _sw25 = (- 1);
    int _sw26 = (- 1);
_content_box_x0 = _sw23;
    _content_box_y0 = _sw24;
    _content_box_x1 = _sw25;
    _content_box_y1 = _sw26;
    _content_box_stride = (w * bpp);
    for (_content_box_y = (0 - 1); ((_content_box_y + 1) < h); _content_box_y = _content_box_y) {
        _content_box_y = _content_box_y + 1;
        _content_box_row = drygon_substr(buf, (_content_box_y * _content_box_stride), ((_content_box_y + 1) * _content_box_stride));
        m = 0;
        for (_content_box_c = (0 - 1); ((_content_box_c + 1) < 3); _content_box_c = _content_box_c) {
            _content_box_c = _content_box_c + 1;
            m |= int.from_bytes(drygon_translate(drygon_substr_step(_content_box_row, _content_box_c, 2147483647, bpp, 1, 0), tables[(_content_box_c) < 0 ? tables_n + (_content_box_c) : (_content_box_c)]), "little");
        }
        if ((!m)) {
            continue;
        }
        first = ((drygon_bit_length((long long)((m & (- m)))) - 1) >> 3);
        last = ((drygon_bit_length((long long)(m)) - 1) >> 3);
        if ((_content_box_y < _content_box_y0)) {
            _content_box_y0 = _content_box_y;
        }
        _content_box_y1 = _content_box_y;
        if ((first < _content_box_x0)) {
            _content_box_x0 = first;
        }
        if ((last > _content_box_x1)) {
            _content_box_x1 = last;
        }
    }
    if ((_content_box_x1 < 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("nothing off the background colour within %d/765 in the picture", 0, thresh, 0, 0, 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("nothing off the background colour within %d/765 in the picture", 0, thresh, 0, 0, 0, 0, 0));
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = _content_box_x0;
    drygon_rl[1] = _content_box_y0;
    drygon_rl[2] = _content_box_x1;
    drygon_rl[3] = _content_box_y1;
    return drygon_rl;
}
int content_box__268439552(int w, int h, int bpp, int buf, char** bg, int bg_n, int thresh) {
    "Inclusive bounds of the pixels more than `thresh` off `bg` on any channel.\n\n    Rows are screened without a per-pixel loop. A row is split into its three\n    channels by stride (`row[0::bpp]`, `row[1::bpp]`, `row[2::bpp]`), each channel\n    is translated through its own 256-entry table (1 where that byte is off the\n    background on that channel, 0 where it is not), and the three translated\n    channels are OR-ed as integers — one byte per pixel, bit 0 of a byte set when\n    that pixel differs. A row of pure background is then a zero integer, and the\n    lowest and highest set bit of a non-zero one give the first and last\n    differing pixel. Splitting the channels first is what keeps a green byte from\n    being judged against the red background.\n    ";
        tables_n = 0;
    for (_content_box_c = (0 - 1); ((_content_box_c + 1) < 3); _content_box_c = _content_box_c) {
        _content_box_c = _content_box_c + 1;
                        _dycp0_n = 0;
        for (_content_box_v = 0; (_content_box_v < 256); _content_box_v += 1) {
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = (((drygon_abs((_content_box_v - bg[(_content_box_c) < 0 ? bg_n + (_content_box_c) : (_content_box_c)])) > thresh)) ? (1) : (0));
            _dycp0_n = (_dycp0_n + 1);
        }
        if (tables_n >= tables_cap) { tables = (void*)drygon_slot_grow((void*)tables, &tables_cap, tables_n + 1, (int)sizeof(*tables)); }
        tables[tables_n] = bytes(_dycp0);
        tables_n = tables_n + 1;
    }
        int _sw27 = w;
    int _sw28 = h;
    int _sw29 = (- 1);
    int _sw30 = (- 1);
_content_box_x0 = _sw27;
    _content_box_y0 = _sw28;
    _content_box_x1 = _sw29;
    _content_box_y1 = _sw30;
    _content_box_stride = (w * bpp);
    for (_content_box_y = (0 - 1); ((_content_box_y + 1) < h); _content_box_y = _content_box_y) {
        _content_box_y = _content_box_y + 1;
        _content_box_row = drygon_substr(buf, (_content_box_y * _content_box_stride), ((_content_box_y + 1) * _content_box_stride));
        m = 0;
        for (_content_box_c = (0 - 1); ((_content_box_c + 1) < 3); _content_box_c = _content_box_c) {
            _content_box_c = _content_box_c + 1;
            m |= int.from_bytes(drygon_translate(drygon_substr_step(_content_box_row, _content_box_c, 2147483647, bpp, 1, 0), tables[(_content_box_c) < 0 ? tables_n + (_content_box_c) : (_content_box_c)]), "little");
        }
        if ((!m)) {
            continue;
        }
        first = ((drygon_bit_length((long long)((m & (- m)))) - 1) >> 3);
        last = ((drygon_bit_length((long long)(m)) - 1) >> 3);
        if ((_content_box_y < _content_box_y0)) {
            _content_box_y0 = _content_box_y;
        }
        _content_box_y1 = _content_box_y;
        if ((first < _content_box_x0)) {
            _content_box_x0 = first;
        }
        if ((last > _content_box_x1)) {
            _content_box_x1 = last;
        }
    }
    if ((_content_box_x1 < 0)) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("nothing off the background colour within %d/765 in the picture", 0, thresh, 0, 0, 0, 0, 0));
        py_raise_str("SystemExit", drygon_pfmt("nothing off the background colour within %d/765 in the picture", 0, thresh, 0, 0, 0, 0, 0));
    }
    drygon_rl_n = 4;
    drygon_rlXn = 0;
    drygon_rl[0] = _content_box_x0;
    drygon_rl[1] = _content_box_y0;
    drygon_rl[2] = _content_box_x1;
    drygon_rl[3] = _content_box_y1;
    return drygon_rl;
}
int crop_row(int w, int bpp, char* buf, int y, int x0, int x1) {
    o = (((y * w) + x0) * bpp);
    _crop_row_row = drygon_substr(buf, o, (o + ((x1 - x0) * bpp)));
    if ((bpp == 4)) {
                        _dycp1_n = 0;
        for (k = 0; (k < drygon_bytes_len(_crop_row_row)); k += 4) {
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_substr(_crop_row_row, k, (k + 3));
            _dycp1_n = (_dycp1_n + 1);
        }
        return bytes(_dycp1);
    }
    return bytes(_crop_row_row);
}
int crop_row__0(int w, int bpp, int buf, int y, int x0, int x1) {
    o = (((y * w) + x0) * bpp);
    _crop_row_row = drygon_substr(buf, o, (o + ((x1 - x0) * bpp)));
    if ((bpp == 4)) {
                        _dycp1_n = 0;
        for (k = 0; (k < drygon_bytes_len(_crop_row_row)); k += 4) {
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_substr(_crop_row_row, k, (k + 3));
            _dycp1_n = (_dycp1_n + 1);
        }
        return bytes(_dycp1);
    }
    return bytes(_crop_row_row);
}
int main(void) {
    args = drygon_substr(sys_argv, 1, 2147483647);
    if ((drygon_bytes_len(args) < 3)) {
        sys_exit(drygon_strip(__doc__));
    }
        int _sw31 = ((char*)(args))[0];
    int _sw32 = ((char*)(args))[1];
    int _sw33 = ((char*)(args))[2];
left = _sw31;
    right = _sw32;
    out = _sw33;
        rect[0] = NULL;
    gap = 8;
    thresh = 6;
    _main_i = 3;
    while ((_main_i < drygon_bytes_len(args))) {
        if (drygon_chreq(((char*)(args))[_main_i], "--rect")) {
                        rect_n = 0;
            {
                char* _dysl1[64];
                int _dysn1 = drygon_split(_dysl1, ((char*)(args))[(_main_i + 1)], ",", 64);
                char* _main_v;
                int _dyi1 = 0;
                while (_dyi1 < _dysn1) {
                    _main_v = _dysl1[_dyi1];
                    rect[(rect_n) < 0 ? rect_n + (rect_n) : (rect_n)] = drygon_int_ck(_main_v);
                    rect_n = (rect_n + 1);
                    _dyi1 = _dyi1 + 1;
                }
            }
            if ((rect_n != 4)) {
                pyx_setargs(); pyx_setargsn();
                pyx_addarg("--rect wants x0,y0,x1,y1");
                py_raise_str("SystemExit", "--rect wants x0,y0,x1,y1");
            }
            _main_i += 2;
        }
        else {
            if (drygon_chreq(((char*)(args))[_main_i], "--gap")) {
                gap = ((char*)(args))[(_main_i + 1)];
                ;
                _main_i += 2;
            }
            else {
                if (drygon_chreq(((char*)(args))[_main_i], "--threshold")) {
                    thresh = ((char*)(args))[(_main_i + 1)];
                    ;
                    _main_i += 2;
                }
                else {
                    pyx_setargs(); pyx_setargsn();
                    pyx_addarg(str_concat("bad arg ", drygon_substr((char*)(args), ((_main_i) < 0 ? drygon_slen(args) + (_main_i) : (_main_i)), ((_main_i) < 0 ? drygon_slen(args) + (_main_i) : (_main_i)) + 1)));
                    py_raise_str("SystemExit", str_concat("bad arg ", drygon_substr((char*)(args), ((_main_i) < 0 ? drygon_slen(args) + (_main_i) : (_main_i)), ((_main_i) < 0 ? drygon_slen(args) + (_main_i) : (_main_i)) + 1)));
                }
            }
        }
    }
        imgs_n = 0;
    {
        int _dyl2[2];
        _dyl2[0] = left;
        _dyl2[1] = right;
        int p;
        int _dyi2 = 0;
        while (_dyi2 < 2) {
            p = _dyl2[_dyi2];
            int* _tup34 = read_png__0(p);
            w = _tup34[0];
            h = _tup34[1];
            bpp = _tup34[2];
            buf = _tup34[3];
            _dylit0[0] = p;
            _dylit0[1] = w;
            _dylit0[2] = h;
            _dylit0[3] = bpp;
            _dylit0[4] = buf;
            imgs_k0[imgs_n] = p;
            imgs_k1[imgs_n] = w;
            imgs[imgs_n] = 0;
            imgs_n = imgs_n + 1;
            _dyi2 = _dyi2 + 1;
        }
    }
    if ((!drygon_streq(drygon_substr(imgs[drygon_lidx(0, imgs_n)], 1, 3), drygon_substr(imgs[drygon_lidx(1, imgs_n)], 1, 3)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("%s is %dx%d but %s is %dx%d: two frames of different sizes cannot share one crop", 0, imgs_k0[0], imgs_k1[0], imgs_k1[0], imgs_k0[1], imgs_k1[1], imgs_k1[1]));
        py_raise_str("SystemExit", drygon_pfmt("%s is %dx%d but %s is %dx%d: two frames of different sizes cannot share one crop", 0, imgs_k0[0], imgs_k1[0], imgs_k1[0], imgs_k0[1], imgs_k1[1], imgs_k1[1]));
    }
        boxes_n = 0;
    {
        int p = 0;
        int w = 0;
        char* p;
        char* w;
        char* h;
        char* bpp;
        char* buf;
                int _dyi3 = 0;
        while (_dyi3 < imgs_n) {
            p = imgs_k0[_dyi3];
            w = imgs_k1[_dyi3];
            if ((rect != 0)) {
                _dylit1[0] = rect[drygon_lidx(0, rect_n)];
                _dylit1[1] = rect[drygon_lidx(1, rect_n)];
                _dylit1[2] = rect[drygon_lidx(2, rect_n)];
                _dylit1[3] = rect[drygon_lidx(3, rect_n)];
                boxes_k0[boxes_n] = rect[drygon_lidx(0, rect_n)];
                boxes_k1[boxes_n] = rect[drygon_lidx(1, rect_n)];
                boxes[boxes_n] = 0;
                boxes_n = boxes_n + 1;
                continue;
            }
            bg[0] = drygon_substr(buf, 0, 3);
                        { int* _lcp = content_box__268439552(w, h, bpp, buf, bg, bg_n, thresh); int _lci; for (_lci = 0; _lci < drygon_rl_n; _lci++) box[_lci] = _lcp[_lci]; box_n = drygon_rl_n; }
            if (boxes_n >= boxes_cap) { boxes = (void*)drygon_slot_grow((void*)boxes, &boxes_cap, boxes_n + 1, (int)sizeof(*boxes)); }
            boxes[boxes_n] = box;
            boxes_n = boxes_n + 1;
            printf("%s\n", drygon_pfmt("%-40s content box %d..%d x %d..%d  (%dx%d px)", 0, p, box[drygon_lidx(0, box_n)], box[drygon_lidx(2, box_n)], box[drygon_lidx(1, box_n)], box[drygon_lidx(3, box_n)], ((box[drygon_lidx(2, box_n)] - box[drygon_lidx(0, box_n)]) + 1)));
            _dyi3 = _dyi3 + 1;
        }
    }
            _dycp2_n = 0;
    {
        int _main_b;
        int _dyi4 = 0;
        while (_dyi4 < boxes_n) {
            _main_b = boxes[_dyi4];
            _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = _main_b[0];
            _dycp2_n = (_dycp2_n + 1);
            _dyi4 = _dyi4 + 1;
        }
    }
    _main_x0 = drygon_lmin_int(_dycp2, _dycp2_n);
            _dycp3_n = 0;
    {
        int _main_b;
        int _dyi5 = 0;
        while (_dyi5 < boxes_n) {
            _main_b = boxes[_dyi5];
            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = _main_b[1];
            _dycp3_n = (_dycp3_n + 1);
            _dyi5 = _dyi5 + 1;
        }
    }
    _main_y0 = drygon_lmin_int(_dycp3, _dycp3_n);
            _dycp4_n = 0;
    {
        int _main_b;
        int _dyi6 = 0;
        while (_dyi6 < boxes_n) {
            _main_b = boxes[_dyi6];
            _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = _main_b[2];
            _dycp4_n = (_dycp4_n + 1);
            _dyi6 = _dyi6 + 1;
        }
    }
    _main_x1 = drygon_lmax_int(_dycp4, _dycp4_n);
            _dycp5_n = 0;
    {
        int _main_b;
        int _dyi7 = 0;
        while (_dyi7 < boxes_n) {
            _main_b = boxes[_dyi7];
            _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = _main_b[3];
            _dycp5_n = (_dycp5_n + 1);
            _dyi7 = _dyi7 + 1;
        }
    }
    _main_y1 = drygon_lmax_int(_dycp5, _dycp5_n);
        int _sw35 = imgs_k1[0];
    int _sw36 = imgs_k1[0];
w = _sw35;
    h = _sw36;
    if ((((((((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) ? ((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) : ((_main_y1 >= h)))) ? ((((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) ? ((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) : ((_main_y1 >= h)))) : ((_main_x0 > _main_x1)))) ? ((((((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) ? ((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) : ((_main_y1 >= h)))) ? ((((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) ? ((((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) ? ((((_main_x0 < 0)) ? ((_main_x0 < 0)) : ((_main_y0 < 0)))) : ((_main_x1 >= w)))) : ((_main_y1 >= h)))) : ((_main_x0 > _main_x1)))) : ((_main_y0 > _main_y1)))) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg(drygon_pfmt("rect %d,%d..%d,%d is outside the %dx%d frame", 0, _main_x0, _main_y0, _main_x1, _main_y1, w, h));
        py_raise_str("SystemExit", drygon_pfmt("rect %d,%d..%d,%d is outside the %dx%d frame", 0, _main_x0, _main_y0, _main_x1, _main_y1, w, h));
    }
        int _sw37 = ((_main_x1 - _main_x0) + 1);
    int _sw38 = ((_main_y1 - _main_y0) + 1);
cw = _sw37;
    ch = _sw38;
    printf("%s\n", drygon_pfmt("shared rect %d,%d..%d,%d  (%dx%d)  --rect %d,%d,%d,%d", 0, _main_x0, _main_y0, _main_x1, _main_y1, cw, ch));
    bg[0] = bytes(drygon_substr(imgs_k1[0], 0, 3));
    rows = dba_newn(0);
    for (_main_y = (_main_y0 - 1); ((_main_y + 1) < (_main_y1 + 1)); _main_y = _main_y) {
        _main_y = _main_y + 1;
        rows += "'";
        rows = str_concat(rows, itoa10(crop_row__0(imgs_k1[0], imgs_k1[0], imgs_k1[0], _main_y, _main_x0, (_main_x1 + 1))));
        rows = str_concat(rows, itoa10((bg * gap)));
        rows = str_concat(rows, itoa10(crop_row__0(imgs_k1[1], imgs_k1[1], imgs_k1[1], _main_y, _main_x0, (_main_x1 + 1))));
    }
    ow = (((long long)(2) * (long long)(cw)) + gap);
    write_png(out, ow, ch, rows);
    printf("%s\n", drygon_pfmt("%-40s %dx%d  (two %dx%d crops, %d px gap)", 0, out, ow, ch, cw, ch, gap));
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
    {tables = tables_buf; }
    {imgs = imgs_buf; }
    {boxes = boxes_buf; }
    {bg = bg_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {rect = rect_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {box = box_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Put two rendered frames side by side at one scale, cropped to what they draw.\n\n    python3 compare_frames.py LEFT.png RIGHT.png OUT.png\n                             [--rect x0,y0,x1,y1] [--gap 8] [--threshold N]\n\nTwo dumps that share a camera (dump_endoframe.mjs --both, or --cam) already draw\nat one distance and one pixel scale, but each pose covers a different part of\nthe frame: the wider stance reaches further left and lower than the narrower one.\nThis finds each image's content box — the pixels more than N/765 off the\nbackground colour, which is read from the pixel at 0,0 — takes the union of the\ntwo boxes, crops both to that one rectangle and writes them side by side with\n`--gap` background pixels between them.\n\nOne crop rectangle for both halves is the point: cropping each image to its own\nbox would put a wider pose and a narrower pose in the same sized picture, which\nis a rescale, and the comparison would silently be about nothing. Nothing here\nis resampled either — every pixel written is a pixel of one of the inputs at\n1:1. The rectangle is printed in `--rect` form, so a later run can pin it.\n\n`--rect x0,y0,x1,y1` skips the search and uses that rectangle, inclusive of x1\nand y1. `--threshold` is the per-channel byte difference that counts as content\n(default 6, the cut the README's coverage numbers use).\n\nNo image library is needed: the PNG reader handles all five row filters and the\nwriter emits filter 0. It reads 8-bit RGB and RGBA.\n";
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'zlib'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    if (drygon_streq(__name__, "__main__")) {
        sys_exit(main());
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
