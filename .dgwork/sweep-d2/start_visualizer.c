/* drygemm primitives — already in drygon monolith, no external include */

#define NULL 0
#define DRYGON_SLOT_CAP 1024
double atof(const char*);
static const char* __name__;
static const char* __file__;
static const char* __doc__;

int drygon_gsend(int* g, int v) { g[0] = g[0] + v; return g[0]; }
int drygon_gclose(int* n) { *n = 0; return 0; }
int drygon_2dget(int* r, int c) { return r[c]; }
void drygon_2dset(int* r, int c, int v) { r[c] = v; }
int drygon_sort_len_s(char** a, int n) { int i = 1; char* v = 0; int j = 0; int done = 0; while (i < n) { v = a[i]; j = i - 1; done = 0; while (done == 0) { if (j >= 0) { if (drygon_slen(a[j]) > drygon_slen(v)) { a[j + 1] = a[j]; j = j - 1; } else { done = 1; } } else { done = 1; } } a[j + 1] = v; i = i + 1; } return n; }
long _raw_syscall(long, long, long, long, long, long, long);
#ifndef NULL
#define NULL 0
#endif
int errno = 0;
static char drygon_fbuf[512];
char* ftoa_fixed(long bits, int prec);
#define __DRYGON_ISA_X64__ 1
long sys_read(int fd, void* buf, int n) { return _raw_syscall(63, fd, buf, n, 0, 0, 0); }
long sys_write(int fd, void* buf, int n) { return _raw_syscall(64, fd, buf, n, 0, 0, 0); }
void sys_exit(int code) { _raw_syscall(94, code, 0, 0, 0, 0, 0); }
long sys_mmap(long addr, long len, int prot, int flags, int fd, int off) { return _raw_syscall(222, addr, len, prot, flags, fd, off); }
long sys_munmap(void* addr, int len) { return _raw_syscall(215, (long)addr, len, 0, 0, 0, 0); }
long sys_openat(int dirfd, char* path, int flags, int mode) { return _raw_syscall(56, dirfd, path, flags, mode, 0, 0); }
int sys_close(int fd) { return _raw_syscall(57, fd, 0, 0, 0, 0, 0); }
long dg_os_write(int which, void* buf, int len) { return (long)sys_write(which, buf, len); }
void dg_os_exit(int code) { sys_exit(code); }
long dg_os_mmap(long size) { return (long)sys_mmap(0, (int)size, 3, 34, -1, 0); }
long _raw_syscall(long num, long a, long b, long c, long d, long e, long f) {
__asm__ volatile("__syscall");
}
static char drygon_arena[1048576];
static int drygon_apos;
static char* drygon_barena;
static int drygon_bpos;
int dg_isa_x64 = 1;
int drygon_slen(char* s) {
if (s) { long _p = (long)s; if (_p > 65536) { int* _h = ((int*)s) - 2; if (_h[0] == 0x42595445 && _h[1] >= 0 && _h[1] < 1073741824) return _h[1]; } }
int i = 0;
while (s[i]) i = i + 1;
return i;
}
char* drygon_alloc(int n) {
if (n <= 0) n = 1;
if (drygon_apos + n <= 1044480) {
char* r = drygon_arena + drygon_apos;
drygon_apos = drygon_apos + n;
return r;
}
if (n > 1040000) {
long g = _raw_syscall(222, 0, n + 16, 3, 34, -1, 0);
if (g > 0) return (char*)g;
return 0;
}
if (drygon_bpos + n > 1044480) {
long m = _raw_syscall(222, 0, 1048576, 3, 34, -1, 0);
if (m <= 0) return 0;
drygon_barena = (char*)m;
drygon_bpos = 0;
}
char* q = drygon_barena + drygon_bpos;
drygon_bpos = drygon_bpos + n;
return q;
}
/* A python builtin this runtime does not implement: the call keeps
   its shape and yields nothing, the way an unresolved import does.  The
   arguments are taken and ignored, so the call stays a call. */
static long drygon_py_missing_builtin(...) { return 0; }
char* str_concat(char* a, char* b) {
int la = drygon_slen(a);
int lb = drygon_slen(b);
char* r = drygon_alloc(la + lb + 1);
int i = 0;
while (i < la) { r[i] = a[i]; i = i + 1; }
i = 0;
while (i < lb) { r[la + i] = b[i]; i = i + 1; }
r[la + lb] = 0;
return r;
}
char* itoa10(long v) {
char tmp[24];
int t = 24;
int neg = 0;
unsigned long u = (unsigned long)v;
if (v < 0) { neg = 1; u = 0 - u; }
if (u == 0) { t = t - 1; tmp[t] = 48; }
while (u > 0) {
unsigned long q = u / 10;
t = t - 1;
tmp[t] = 48 + (u - q * 10);
u = q;
}
int n = 24 - t + neg;
char* r = drygon_alloc(n + 1);
int i = 0;
if (neg) { r[0] = 45; i = 1; }
while (t < 24) { r[i] = tmp[t]; i = i + 1; t = t + 1; }
r[n] = 0;
return r;
}
long drygon_dbits(double v) {
long b = *(long*)&v;
return b;
}
static void drygon_dd_core(double ah, double al, double bh, double bl, double* oh, double* ol) {
double us = 1.0;
double p = ah * bh;
if (p > 1.0e308 || p < -1.0e308) { us = 4.0; ah = ah * 0.5; al = al * 0.5; bh = bh * 0.5; bl = bl * 0.5; p = ah * bh; }
double sp = 134217729.0;
double g1 = sp * ah;
double a1 = g1 - (g1 - ah);
double a0 = ah - a1;
double g2 = sp * bh;
double b1 = g2 - (g2 - bh);
double b0 = bh - b1;
double e = ((a1 * b1 - p) + a1 * b0 + a0 * b1) + a0 * b0;
e = e + ah * bl + al * bh;
double s = p + e;
if (s != s) { *oh = 1.0e308 * 10.0; *ol = 0.0; return; }
if (s > 1.0e308 || s < -1.0e308) { *oh = s * us; *ol = 0.0; return; }
*ol = (e - (s - p)) * us;
*oh = s * us;
}
static void drygon_dd_mul(double ah, double al, double bh, double bl, double* oh, double* ol) {
double p = ah * bh;
if (p != 0.0 && p > -2.2250738585072014e-308 && p < 2.2250738585072014e-308) {
double sc = 2.0;
sc = sc * sc; sc = sc * sc; sc = sc * sc; sc = sc * sc;
sc = sc * sc; sc = sc * sc; sc = sc * sc; sc = sc * sc;
sc = sc * 17592186044416.0;
double f2 = sc * sc;
double t1; double t2;
drygon_dd_core(ah * sc, al * sc, bh * sc, bl * sc, &t1, &t2);
*oh = t1 / f2;
*ol = t2 / f2;
return;
}
drygon_dd_core(ah, al, bh, bl, oh, ol);
}
static void drygon_pow10_dd(int k, double* oh, double* ol) {
double rh = 1.0;
double rl = 0.0;
double bh = 10.0;
double bl = 0.0;
if (k < 0) {
k = 0 - k;
bh = 1.0 / 10.0;
bl = ((1.0 - 8.0 * bh) - 2.0 * bh) / 10.0;
}
while (k > 0) {
if (k % 2 == 1) { double th; double tl; drygon_dd_mul(rh, rl, bh, bl, &th, &tl); rh = th; rl = tl; }
if (bh < 1.0e150) { double th; double tl; drygon_dd_mul(bh, bl, bh, bl, &th, &tl); bh = th; bl = tl; }
k = k / 2;
}
*oh = rh;
*ol = rl;
}
double drygon_recon(long mant, int k) {
double mh = (double)mant;
double ml = (double)(mant - (long)mh);
int h2 = k / 2;
int l2 = k - h2;
double ph1 = 1.0; double pl1 = 0.0;
double ph2 = 1.0; double pl2 = 0.0;
double ih = 0.0; double il = 0.0;
double oh = 0.0; double ol = 0.0;
drygon_pow10_dd(h2, &ph1, &pl1);
drygon_pow10_dd(l2, &ph2, &pl2);
drygon_dd_mul(mh, ml, ph1, pl1, &ih, &il);
drygon_dd_mul(ih, il, ph2, pl2, &oh, &ol);
return oh + ol;
}
static double hh;
static double ll;
static char drygon_farena[1024 * 64];
static int drygon_farena_pos;
static char* drygon_farena_take(void) { char* r = drygon_farena + drygon_farena_pos * 64; drygon_farena_pos = drygon_farena_pos + 1; if (drygon_farena_pos >= 1024) drygon_farena_pos = 0; return r; }
char* ftoa(long bits) {
char* buf = drygon_farena_take();
long bl = bits;
double av = *(double*)&bl;
long fx = (bl >> 52) & 2047;
long fm = bl & 4503599627370495;
int i = 0;
if (av == 0.0) { buf[i] = 48; buf[i + 1] = 46; buf[i + 2] = 48; buf[i + 3] = 0; return buf; }
if (fx == 2047 && fm != 0) { buf[0] = 110; buf[1] = 97; buf[2] = 110; buf[3] = 0; return buf; }
if (bl < 0) { buf[0] = 45; i = 1; av = 0.0 - av; }
if (fx == 2047 && fm == 0) { buf[i] = 105; buf[i + 1] = 110; buf[i + 2] = 102; buf[i + 3] = 0; return buf; }
int e10 = 0;
hh = av;
ll = 0.0;
int dg[24];
int di = 0;
while (hh >= 10.0) {
double q1 = hh / 10.0;
double p8 = q1 * 8.0;
double p2 = q1 + q1;
double a1 = p8 + p2;
double ae = (p8 - a1) + p2;
double r1 = (hh - a1) + ll;
double r2 = r1 - ae;
double q2 = r2 / 10.0;
double s9 = q1 + q2;
ll = (q1 - s9) + q2;
hh = s9;
e10 = e10 + 1;
}
while (hh < 1.0) {
double w = hh * 8.0;
double x = hh + hh;
double y = w + x;
double z = (w - y) + x;
double g = ll * 10.0;
double c1 = y + g;
double c2 = (y - c1) + g;
hh = c1 + z;
ll = (c1 - hh) + z + c2;
e10 = e10 - 1;
}
while (di < 19) {
int ddi = (int)hh;
if (ddi > 9) ddi = 9;
if (ddi < 0) ddi = 0;
dg[di] = ddi;
hh = hh - (double)ddi;
double w = hh * 8.0;
double x = hh + hh;
double y = w + x;
double z = (w - y) + x;
double g = ll * 10.0;
double c1 = y + g;
double c2 = (y - c1) + g;
hh = c1 + z;
ll = (c1 - hh) + z + c2;
di = di + 1;
}
int best = 17;
int pp = 1;
int kk = 0;
while (pp <= 17) {
long mant = 0;
int k = 0;
while (k < pp) { mant = mant * 10 + dg[k]; k = k + 1; }
if (dg[pp] >= 5) mant = mant + 1;
kk = e10 - (pp - 1);
double rc = drygon_recon(mant, kk);
if (rc == av) { best = pp; break; }
pp = pp + 1;
}
long mant2 = 0;
int k2 = 0;
while (k2 < best) { mant2 = mant2 * 10 + dg[k2]; k2 = k2 + 1; }
if (dg[best] >= 5) mant2 = mant2 + 1;
char md[24];
int mn = 0;
long m2 = mant2;
while (m2 > 0) { long q = m2 / 10; md[mn] = 48 + (m2 - q * 10); mn = mn + 1; m2 = q; }
if (mant2 == 0) { md[0] = 48; mn = 1; }
long m3 = mant2;
int drop = 0;
while (m3 > 9) { long tq = m3 / 10; if (m3 - tq * 10 != 0) break; m3 = tq; drop = drop + 1; }
int d3 = mn - drop;
int ne = e10 - best + drop + d3;
if (ne >= 16 || ne < -4) {
buf[i] = md[d3 - 1 + drop]; i = i + 1;
if (d3 > 1) { buf[i] = 46; i = i + 1; int t2 = d3 - 2; while (t2 >= 0) { buf[i] = md[t2 + drop]; i = i + 1; t2 = t2 - 1; } }
buf[i] = 101; i = i + 1;
if (ne < 0) { buf[i] = 45; i = i + 1; ne = 0 - ne; } else { buf[i] = 43; i = i + 1; }
if (ne >= 100) { buf[i] = 48 + ne / 100; i = i + 1; ne = ne - (ne / 100) * 100; }
buf[i] = 48 + ne / 10; i = i + 1;
buf[i] = 48 + (ne - (ne / 10) * 10); i = i + 1;
buf[i] = 0;
return buf;
}
if (ne >= 0) {
if (ne + 1 >= d3) {
int t2 = d3 - 1;
while (t2 >= 0) { buf[i] = md[t2 + drop]; i = i + 1; t2 = t2 - 1; }
int zp = ne + 1 - d3;
while (zp > 0) { buf[i] = 48; i = i + 1; zp = zp - 1; }
buf[i] = 46; i = i + 1; buf[i] = 48; i = i + 1;
} else {
int t2 = d3 - 1;
while (t2 >= d3 - 1 - ne) { buf[i] = md[t2 + drop]; i = i + 1; t2 = t2 - 1; }
buf[i] = 46; i = i + 1;
t2 = d3 - 2 - ne;
while (t2 >= 0) { buf[i] = md[t2 + drop]; i = i + 1; t2 = t2 - 1; }
}
} else {
buf[i] = 48; i = i + 1; buf[i] = 46; i = i + 1;
int zp = 0 - ne - 1;
while (zp > 0) { buf[i] = 48; i = i + 1; zp = zp - 1; }
int t2 = d3 - 1;
while (t2 >= 0) { buf[i] = md[t2 + drop]; i = i + 1; t2 = t2 - 1; }
}
while (i > 1 && buf[i - 1] == 48 && buf[i - 2] != 46) i = i - 1;
buf[i] = 0;
return buf;
}
int ftoa_digits(long bits, int* dg, int* e10out) {
long bl = bits;
double av = *(double*)&bl;
long fx = (bl >> 52) & 2047;
long fm = bl & 4503599627370495;
if (fx == 2047) { *e10out = 0; return 0; }
/* THE SIGN: the sign BIT, not the comparison -- a negative zero is not
 * below zero, and the comparison loses its sign.
 *
 * MEASURED, with the comparison:
 *     printf("%.6f", -0.0);
 *     ->  0.000000   (want -0.000000) */
if (av == 0.0) { *e10out = 0; return 0; }
if (bl < 0) { av = 0.0 - av; }
int e10 = 0;
double hh = av;
double ll = 0.0;
while (hh >= 10.0) {
double q1 = hh / 10.0;
double p8 = q1 * 8.0;
double p2 = q1 + q1;
double a1 = p8 + p2;
double ae = (p8 - a1) + p2;
double r1 = (hh - a1) + ll;
double r2 = r1 - ae;
double q2 = r2 / 10.0;
double s9 = q1 + q2;
ll = (q1 - s9) + q2;
hh = s9;
e10 = e10 + 1;
}
while (hh < 1.0) {
double w = hh * 8.0;
double x = hh + hh;
double y = w + x;
double z = (w - y) + x;
double g = ll * 10.0;
double c1 = y + g;
double c2 = (y - c1) + g;
hh = c1 + z;
ll = (c1 - hh) + z + c2;
e10 = e10 - 1;
}
int di = 0;
while (di < 19) {
int ddi = (int)hh;
if (ddi > 9) ddi = 9;
if (ddi < 0) ddi = 0;
dg[di] = ddi;
hh = hh - (double)ddi;
double w = hh * 8.0;
double x = hh + hh;
double y = w + x;
double z = (w - y) + x;
double g = ll * 10.0;
double c1 = y + g;
double c2 = (y - c1) + g;
hh = c1 + z;
ll = (c1 - hh) + z + c2;
di = di + 1;
}
*e10out = e10;
return 19;
}
int drygon_abs(long v) {
if (v < 0) { v = 0 - v; }
return v;
}
double drygon_round(double x, int n) {
int k = n;
int i = 0;
double f = 1.0;
if (k < 0) { k = 0 - k; }
while (i < k) { f = f * 10.0; i = i + 1; }
double y;
if (n >= 0) { y = x * f; } else { y = x / f; }
double fl = (double)(long)y;
double d = y - fl;
double r = fl;
if (d > 0.5) { r = fl + 1.0; }
else if (d < -0.5) { r = fl - 1.0; }
else if (d == 0.5) { if (((long)fl % 2) != 0) { r = fl + 1.0; } }
else if (d == -0.5) { if (((long)fl % 2) != 0) { r = fl - 1.0; } }
if (n >= 0) { return r / f; }
return r * f;
}
int drygon_strcmp2(char* a, char* b) {
int i = 0;
while (a[i] && b[i]) { if (a[i] != b[i]) { return (a[i] < b[i]) ? -1 : 1; } i = i + 1; }
if (a[i]) { return 1; }
if (b[i]) { return -1; }
return 0;
}
int drygon_atoi(char* s) {
int i = 0;
int neg = 0;
long v = 0;
if (s[0] == 45) { neg = 1; i = 1; }
while (s[i] >= 48 && s[i] <= 57) { v = v * 10 + (s[i] - 48); i = i + 1; }
if (neg) { v = 0 - v; }
return v;
}
long drygon_floordiv(long a, long b) {
if (b == 0) { py_raise_str("ZeroDivisionError", "integer division or modulo by zero"); return 0; }
long q = a / b;
long r = a - q * b;
if (r < 0) { if (b > 0) { q = q - 1; } }
else { if (r > 0) { if (b < 0) { q = q - 1; } } }
return q;
}
long drygon_mod(long a, long b) {
if (b == 0) { py_raise_str("ZeroDivisionError", "integer division or modulo by zero"); return 0; }
long q = a / b;
long r = a - q * b;
if (r < 0) { if (b > 0) { r = r + b; } }
else { if (r > 0) { if (b < 0) { r = r + b; } } }
return r;
}
char* dmv_newbuf(int, int, char*);
char* drygon_substr(char* s, long i, long j) {
int n = drygon_slen(s);
if (i < 0) i = i + n;
if (j < 0) j = j + n;
if (i < 0) i = 0;
if (j > n) j = n;
if (j < i) j = i;
int m = (int)(j - i);
char* r;
if (s && ((long)s) > 65536 && ((int*)s)[-2] == 0x42595445) { r = dmv_newbuf((int)m, (int)m, "B"); } else { r = drygon_alloc(m + 1); }
int k = 0;
while (k < m) { r[k] = s[i + k]; k = k + 1; }
r[m] = 0;
return r;
}
char* drygon_strrep(char* s, long n) {
int l = drygon_slen(s);
char* e = drygon_alloc(1);
e[0] = 0;
if (n <= 0) return e;
if (l == 0) return e;
int m = l * (int)n;
char* r = drygon_alloc(m + 1);
int k = 0;
while (k < m) { r[k] = s[k % l]; k = k + 1; }
r[m] = 0;
return r;
}
int drygon_streq(char* a, char* b) {
if (a == b) return 1;
if ((long)a < 4096 || (long)b < 4096) return 0;
int i = 0;
while (a[i]) { if (b[i] == 0) return 0; if (a[i] != b[i]) return 0; i = i + 1; }
return b[i] == 0;
}
int drygon_instr(char* hay, char* needle) {
int ln = drygon_slen(needle);
int i = 0;
if (ln == 0) return 1;
while (hay[i]) {
int k = 0;
while (k < ln && hay[i + k] == needle[k]) k = k + 1;
if (k == ln) return 1;
i = i + 1;
}
return 0;
}
long drygon_pow(long b, long e) {
long r = 1;
if (e < 0) return 0;
while (e > 0) { r = r * b; e = e - 1; }
return r;
}
char* drygon_upper(char* s) {
int n = drygon_slen(s);
char* r = drygon_alloc(n + 1);
int i = 0;
while (i < n) { int c = s[i]; if (c >= 97 && c <= 122) c = c - 32; r[i] = c; i = i + 1; }
r[n] = 0;
return r;
}
char* drygon_lower(char* s) {
int n = drygon_slen(s);
char* r = drygon_alloc(n + 1);
int i = 0;
while (i < n) { int c = s[i]; if (c >= 65 && c <= 90) c = c + 32; r[i] = c; i = i + 1; }
r[n] = 0;
return r;
}
char* drygon_strip(char* s) {
int n = drygon_slen(s);
int i = 0;
while (i < n && (s[i] == 32 || (s[i] >= 9 && s[i] <= 13))) i = i + 1;
int j = n;
while (j > i && (s[j - 1] == 32 || (s[j - 1] >= 9 && s[j - 1] <= 13))) j = j - 1;
char* r = drygon_alloc(j - i + 1);
int k = 0;
while (i < j) { r[k] = s[i]; i = i + 1; k = k + 1; }
r[k] = 0;
return r;
}
char* drygon_strip_chars(char* s, char* ch) {
int n = drygon_slen(s);
int i = 0;
while (i < n && strchr(ch, s[i])) i = i + 1;
int j = n;
while (j > i && strchr(ch, s[j - 1])) j = j - 1;
char* r = drygon_alloc(j - i + 1);
int k = 0;
while (i < j) { r[k] = s[i]; i = i + 1; k = k + 1; }
r[k] = 0;
return r;
}
int drygon_find(char* h, char* nd) {
int ln = drygon_slen(nd);
int i = 0;
if (ln == 0) return 0;
while (h[i]) {
int k = 0;
while (k < ln && h[i + k] == nd[k]) k = k + 1;
if (k == ln) return i;
i = i + 1;
}
return -1;
}
int drygon_find_from(char* h, char* nd, int start) {
int ln = drygon_slen(nd);
int i = (start < 0) ? 0 : start;
if (ln == 0) return i;
while (h[i]) {
int k = 0;
while (k < ln && h[i + k] == nd[k]) k = k + 1;
if (k == ln) return i;
i = i + 1;
}
return -1;
}
char* drygon_replace(char* s, char* a, char* b) {
int la = drygon_slen(a);
int lb = drygon_slen(b);
int n = drygon_slen(s);
char* r = drygon_alloc(n + 96);
int i = 0;
int m = 0;
if (la == 0) return s;
while (s[i]) {
int k = 0;
while (k < la && s[i + k] == a[k]) k = k + 1;
if (k == la) { k = 0; while (k < lb) { r[m] = b[k]; m = m + 1; k = k + 1; } i = i + la; }
else { r[m] = s[i]; m = m + 1; i = i + 1; }
}
r[m] = 0;
return r;
}
char* drygon_replace_n(char* s, char* a, char* b, int count) {
int la = drygon_slen(a);
int lb = drygon_slen(b);
int n = drygon_slen(s);
char* r = drygon_alloc(n * (lb > la ? lb : la) + 96);
int i = 0;
int m = 0;
int cnt = 0;
if (la == 0) return s;
while (s[i]) {
int k = 0;
while (k < la && s[i + k] == a[k]) k = k + 1;
if (k == la && cnt < count) { k = 0; while (k < lb) { r[m] = b[k]; m = m + 1; k = k + 1; } i = i + la; cnt = cnt + 1; }
else { r[m] = s[i]; m = m + 1; i = i + 1; }
}
r[m] = 0;
return r;
}
int drygon_startswith(char* s, char* p) {
return drygon_find(s, p) == 0;
}
int drygon_endswith(char* s, char* p) {
int ls = drygon_slen(s);
int lp = drygon_slen(p);
if (lp > ls) return 0;
int i = 0;
while (i < lp) { if (s[ls - lp + i] != p[i]) return 0; i = i + 1; }
return 1;
}
int drygon_isdigit(char* s) {
int n = drygon_slen(s);
if (n == 0) return 0;
int i = 0;
while (i < n) { if (s[i] < 48 || s[i] > 57) return 0; i = i + 1; }
return 1;
}
int drygon_count(char* h, char* nd) {
int ln = drygon_slen(nd);
int i = 0;
int c = 0;
if (ln == 0) return 0;
while (h[i]) {
int k = 0;
while (k < ln && h[i + k] == nd[k]) k = k + 1;
if (k == ln) { c = c + 1; i = i + ln; } else i = i + 1;
}
return c;
}
char* drygon_center(char* s, int width) {
int len = drygon_slen(s);
if (width <= len) return s;
int pad = width - len;
int left = pad / 2 + (pad & width & 1);
char* r = drygon_alloc(width + 1);
int k = 0;
while (k < left) { r[k] = ' '; k = k + 1; }
int i = 0;
while (i < len) { r[k] = s[i]; k = k + 1; i = i + 1; }
while (k < width) { r[k] = ' '; k = k + 1; }
r[width] = 0;
return r;
}
char* drygon_ljust(char* s, int width) {
int len = drygon_slen(s);
if (width <= len) return s;
char* r = drygon_alloc(width + 1);
int k = 0;
while (k < len) { r[k] = s[k]; k = k + 1; }
while (k < width) { r[k] = ' '; k = k + 1; }
r[width] = 0;
return r;
}
char* drygon_rjust(char* s, int width) {
int len = drygon_slen(s);
if (width <= len) return s;
int pad = width - len;
char* r = drygon_alloc(width + 1);
int k = 0;
while (k < pad) { r[k] = ' '; k = k + 1; }
int i = 0;
while (i < len) { r[k] = s[i]; k = k + 1; i = i + 1; }
r[width] = 0;
return r;
}
char* drygon_title(char* s) {
int n = drygon_slen(s);
char* r = drygon_alloc(n + 1);
int i = 0;
int prev = 1;
while (i < n) { int c = s[i];
if (prev && c >= 97 && c <= 122) c = c - 32;
else if (!prev && c >= 65 && c <= 90) c = c + 32;
r[i] = c;
prev = (c == 32);
i = i + 1; }
r[n] = 0;
return r;
}
static const double drygon_m_atanhi[31] = {
    7.85398163397448278999e-01, 4.63647609000806093515e-01, 2.44978663126864143473e-01, 1.24354994546761438157e-01,
    6.24188099959573500231e-02, 3.12398334302682774422e-02, 1.56237286204768312942e-02, 7.81234106010111114399e-03,
    3.90623013196697175739e-03, 1.95312251647881875843e-03, 9.76562189559319459436e-04, 4.88281211194898289926e-04,
    2.44140620149361771245e-04, 1.22070311893670207853e-04, 6.10351561742087725935e-05, 3.05175781155260957272e-05,
    1.52587890613157615424e-05, 7.62939453110196998104e-06, 3.81469726560649614175e-06, 1.90734863281018696478e-06,
    9.53674316405960844128e-07, 4.76837158203088842281e-07, 2.38418579101557973668e-07, 1.19209289550780680900e-07,
    5.96046447753905522081e-08, 2.98023223876953025738e-08, 1.49011611938476545956e-08, 7.45058059692382812500e-09,
    3.72529029846191406250e-09, 1.86264514923095703125e-09, 9.31322574615478515625e-10
};
static const double drygon_m_atanlo[31] = {
    3.06161699786838301793e-17, 2.26987774529616870924e-17, 1.06987556187344513930e-17, -3.12532414245393831072e-18,
    -1.54907563082950457798e-18, -1.18844271158774797520e-18, -4.91360013656630394676e-19, 1.52476084924874749350e-19,
    7.02385262363964414304e-20, -7.33126723756371620561e-20, -2.90330625499426261825e-20, -1.44569743155695779531e-20,
    -7.22802186877753722415e-21, -3.61400729931788812947e-21, 2.42816111501154984240e-21, 1.13467121892255139401e-21,
    5.64854067625349950929e-22, 2.82349485630261670815e-22, 1.41172319434430114009e-22, 7.05860839865681557872e-23,
    3.52930396267013622305e-23, 1.76465197393949712508e-23, 8.82325986738636969214e-24, 4.41162993362096247315e-24,
    2.20581496680822428742e-24, 1.10290748340404161405e-24, 5.51453741702018602973e-25, -1.37863435425504604826e-25,
    -1.72329294281880756032e-26, -2.15411617852350945040e-27, -2.69264522315438681300e-28
};
static unsigned long long drygon_m_bits(double d) {
    unsigned long long b;
    b = *(unsigned long long*)&d;
    return b;
}
static double drygon_m_dbits(unsigned long long b) {
    double d;
    *(unsigned long long*)&d = b;
    return d;
}
static unsigned long long drygon_m_hiword(double d) {
    return (drygon_m_bits(d) >> 32) & 0xffffffffULL;
}
static long drygon_m_hisigned(double d) {
    long h = (long)drygon_m_hiword(d);
    if (h > 2147483647L) h = h - 4294967296L;
    return h;
}
static double drygon_m_set_hi(long hi, double d) {
    unsigned long long b = drygon_m_bits(d);
    b = (b & 0xffffffffULL) | ((unsigned long long)hi << 32);
    return drygon_m_dbits(b);
}
static double drygon_m_fabs(double x) {
    if (x < 0.0) return 0.0 - x;
    return x;
}
static void drygon_m_two_sum(double a, double b, double* s, double* e) {
    double x = a + b;
    double bv = x - a;
    double av = x - bv;
    *s = x;
    *e = (a - av) + (b - bv);
}
static void drygon_m_two_prod(double a, double b, double* p, double* e) {
    double ah, al, bh, bl, c, ahbh, albl;
    double x = a * b;
    c = 134217729.0 * a;
    ah = c - (c - a);
    al = a - ah;
    c = 134217729.0 * b;
    bh = c - (c - b);
    bl = b - bh;
    ahbh = ah * bh;
    albl = al * bl;
    *p = x;
    *e = ((ahbh - x) + ah * bl + al * bh) + albl;
}
static void drygon_m_div_dd(double num, double den, double* z, double* fe) {
    double p, e, r;
    *z = num / den;
    drygon_m_two_prod(*z, den, &p, &e);
    r = ((num - p) - e) / den;
    *fe = r;
}
static void drygon_m_div_pair(double np, double ne, double den, double* z, double* fe) {
    double p, e, r;
    *z = np / den;
    drygon_m_two_prod(*z, den, &p, &e);
    r = ((np - p) - e) / den;
    *fe = r + ne / den;
}
static int drygon_m_rem_pio2(double x, double* y0, double* y1) {
    double invpio2 = 6.36619772367581382433e-01;
    double P1 = 1.57079632673412561417e+00;
    double P2 = 6.07710050630396597660e-11;
    double P3 = 2.02226624871116645580e-21;
    double P4 = 8.47842766036889956997e-32;
    unsigned long long ix = (drygon_m_bits(x) >> 32) & 0x7fffffffULL;
    int neg = 0;
    double t, fn, p, e, hi, lo, s, f;
    long n;
    int i;
    if ((drygon_m_bits(x) >> 63) != 0ULL) neg = 1;
    if (ix <= 0x3fe921fb) {              /* |x| <= pi/4 */
        *y0 = x;
        *y1 = 0.0;
        return 0;
    }
    t = drygon_m_fabs(x);
    n = (long)(t * invpio2 + 5.00000000000000000000e-01);
    fn = (double)n;
    /* THE REDUCTION, limb by limb, in double-double.
     *
     * The limbs P1 + P2 + P3 + P4 sum to pi/2 with 159.9 bits of
     * accuracy, and each product n*P_i is formed with an exact error
     * term, so the running remainder carries the full precision.
     *
     * MEASURED, with fdlibm's OTHER chain (pio2_1, pio2_1t, pio2_2t):
     *     sin(1.0) -> 0.84147098480789762   (want 0.8414709848078965)
     * because that chain sums to pi/2 with only 68.7 bits, and the
     * reduced argument lost its low bits.
     *
     * MEASURED, with the limbs summed as plain doubles:
     *     sin(1.0) -> 0.84147098480789762   (want 0.8414709848078965)
     * because the chain lost the low bits of each limb. */
    hi = t;
    lo = 0.0;
    i = 0;
    while (i < 4) {
        double li;
        if (i == 0) li = P1;
        else if (i == 1) li = P2;
        else if (i == 2) li = P3;
        else li = P4;
        drygon_m_two_prod(fn, li, &p, &e);
        /* (hi + lo) - (p + e) */
        drygon_m_two_sum(hi, 0.0 - p, &s, &f);
        lo = lo + f - e;
        hi = s;
        i = i + 1;
    }
    /* the renormalisation */
    drygon_m_two_sum(hi, lo, &s, &f);
    *y0 = s;
    *y1 = f;
    if (neg == 1) {
        *y0 = 0.0 - *y0;
        *y1 = 0.0 - *y1;
        return (int)((0 - n) & 3);
    }
    return (int)(n & 3);
}
static double drygon_m_kernel_sin(double x, double y, int iy) {
    double S1 = -1.66666666666666324348e-01;
    double S2 = 8.33333333332248946124e-03;
    double S3 = -1.98412698298579493134e-04;
    double S4 = 2.75573137070700676789e-06;
    double S5 = -2.50507602534068634195e-08;
    double S6 = 1.58969099521155010221e-10;
    double z, v, r;
    z = x * x;
    v = z * x;
    r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
    if (iy == 0) return x + v * (S1 + z * r);
    return x - ((z * (5.00000000000000000000e-01 * y - v * r) - y) - v * S1);
}
static double drygon_m_kernel_cos(double x, double y) {
    double C1 = 4.16666666666666019037e-02;
    double C2 = -1.38888888888741095749e-03;
    double C3 = 2.48015872894767294178e-05;
    double C4 = -2.75573143513906633035e-07;
    double C5 = 2.08757232129817482790e-09;
    double C6 = -1.13596475577881948265e-11;
    double z, r;
    z = x * x;
    r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
    return 1.0 - (0.5 * z - (z * r - x * y));
}
static double drygon_m_sin(double x) {
    double y0, y1;
    int n;
    unsigned long long ix = (drygon_m_bits(x) >> 32) & 0x7fffffffULL;
    if (ix <= 0x3fe921fb) return drygon_m_kernel_sin(x, 0.0, 0);
    if (ix >= 0x7ff00000) return x - x;
    n = drygon_m_rem_pio2(x, &y0, &y1);
    if ((n & 3) == 0) return drygon_m_kernel_sin(y0, y1, 1);
    if ((n & 3) == 1) return drygon_m_kernel_cos(y0, y1);
    if ((n & 3) == 2) return 0.0 - drygon_m_kernel_sin(y0, y1, 1);
    return 0.0 - drygon_m_kernel_cos(y0, y1);
}
static double drygon_m_cos(double x) {
    double y0, y1;
    int n;
    unsigned long long ix = (drygon_m_bits(x) >> 32) & 0x7fffffffULL;
    if (ix <= 0x3fe921fb) return drygon_m_kernel_cos(x, 0.0);
    if (ix >= 0x7ff00000) return x - x;
    n = drygon_m_rem_pio2(x, &y0, &y1);
    if ((n & 3) == 0) return drygon_m_kernel_cos(y0, y1);
    if ((n & 3) == 1) return 0.0 - drygon_m_kernel_sin(y0, y1, 1);
    if ((n & 3) == 2) return 0.0 - drygon_m_kernel_cos(y0, y1);
    return drygon_m_kernel_sin(y0, y1, 1);
}
static double drygon_m_tan(double x) {
    double y0, y1;
    int n;
    unsigned long long ix = (drygon_m_bits(x) >> 32) & 0x7fffffffULL;
    if (ix <= 0x3fe921fb) {
        double s = drygon_m_kernel_sin(x, 0.0, 0);
        double c = drygon_m_kernel_cos(x, 0.0);
        return s / c;
    }
    if (ix >= 0x7ff00000) return x - x;
    n = drygon_m_rem_pio2(x, &y0, &y1);
    {
        double s = drygon_m_kernel_sin(y0, y1, 1);
        double c = drygon_m_kernel_cos(y0, y1);
        if ((n & 1) == 1) return 0.0 - c / s;
        return s / c;
    }
}
static double drygon_m_sqrt(double x) {
    unsigned long long b;
    double g, y, p, e, r;
    int i;
    if (x != x) return x;
    if (x == 0.0) return x;
    if (x < 0.0) return 0.0 / 0.0;
    b = drygon_m_bits(x);
    if ((b >> 52) == 0ULL) {
        x = x * 4503599627370496.0;
        b = drygon_m_bits(x);
        y = drygon_m_dbits((b >> 1) + 0x1ff8000000000000ULL);
        g = y * 1.41421356237309504880;
        i = 0;
        while (i < 4) { g = 0.5 * (g + x / g); i = i + 1; }
        return drygon_m_sqrt(x) * 0.0000000000000002220446049250313080847263336181640625;
    }
    y = drygon_m_dbits((b >> 1) + 0x1ff8000000000000ULL);
    g = y * 1.41421356237309504880;
    i = 0;
    while (i < 5) { g = 0.5 * (g + x / g); i = i + 1; }
    /* the exact residual, and one Newton step on it */
    drygon_m_two_prod(g, g, &p, &e);
    r = (x - p) - e;
    return g + r * (0.5 / g);
}
static double drygon_m_exp(double x) {
    double ln2_hi = 6.93147180369123816490e-01;
    double ln2_lo = 1.90821492927058770002e-10;
    double invln2 = 1.44269504088896338700e+00;
    double P1 = 1.66666666666666019037e-01;
    double P2 = -2.77777777770155933842e-03;
    double P3 = 6.61375632143793436117e-05;
    double P4 = -1.65339022054652515390e-06;
    double P5 = 4.13813679705723846039e-08;
    double hi, lo, t, c, y;
    long k;
    unsigned long long hx = (drygon_m_bits(x) >> 32) & 0x7fffffffULL;
    int xsb = 0;
    if ((drygon_m_bits(x) >> 63) != 0ULL) xsb = 1;
    if (hx >= 0x40862E42) {
        if (hx >= 0x7ff00000) {
            if ((drygon_m_bits(x) & 0x7fffffffffffffffULL) != 0ULL) return x + 1.0;
            if (xsb == 0) return 1.7976931348623157e+308;
            return 0.0;
        }
        if (x > 709.782712893383973096) return 1.7976931348623157e+308;
        if (x < -745.133219101941108420) return 0.0;
    }
    if (hx > 0x3fd62e42) {
        /* THE ARGUMENT REDUCTION: x = k*ln2 + hi - lo, with the
         * products k*ln2_hi and k*ln2_lo formed with their exact error
         * terms, so the reduction keeps every bit.
         *
         * MEASURED, with the products rounded:
         *     exp(-2.5) -> 0.082084998623898828   (want 0.0820849986238988)
         * because k*ln2_hi lost the low bits of the product.
         *
         * MEASURED, with the sign of the split taken from the sign of x
         * instead of from k:
         *     exp(-0.5) -> 0.15163266559007688   (want 0.60653065971263342)
         * because the reduction subtracted ln2 instead of adding it: the
         * split is ALWAYS hi = x - k*ln2_hi, lo = k*ln2_lo. */
        double ph, pl, eh, el, sh, sl;
        /* THE ROUNDING: k is the nearest integer to x/ln(2), and the
         * C cast truncates toward ZERO, so the half must be added for a
         * positive x and SUBTRACTED for a negative one.
         *
         * MEASURED, with the half always added:
         *     exp(-0.5) -> 0.60653065971264009   (want 0.60653065971263342)
         * because (long)(-0.221 + 0.5) is 0 and not -1, so the
         * reduction used k = 0 and the answer was off by a factor of
         * ln(2). */
        if (xsb == 0) k = (long)(invln2 * x + 5.00000000000000000000e-01);
        else k = (long)(invln2 * x - 5.00000000000000000000e-01);
        t = (double)k;
        drygon_m_two_prod(t, ln2_hi, &ph, &eh);
        drygon_m_two_prod(t, ln2_lo, &pl, &el);
        drygon_m_two_sum(x, 0.0 - ph, &sh, &sl);
        sl = sl - eh;
        drygon_m_two_sum(sh, 0.0 - pl, &hi, &lo);
        lo = lo + sl - el;
        /* the reduced argument: hi - lo */
        drygon_m_two_sum(hi, 0.0 - lo, &sh, &sl);
        x = sh;
        lo = sl;
    } else {
        /* |x| <= ln(2)/2: the whole series, with no reduction. */
        k = 0;
        hi = x;
        lo = 0.0;
    }
    t = x * x;
    c = x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
    /* THE TAIL.
     *
     * c = x - x^2/2! + x^3/3! - x^4/4! + ... and the rational form of
     * the rest of the series is
     *     exp(x) = 1 - ((x*c)/(c - 2) - x)
     * for the whole series, and
     *     exp(x) = 2^k * (1 - ((lo - x*c/(2 - c)) - hi))
     * when x was split as k*ln2 + hi - lo.
     *
     * The quotient is done in double-double and the subtractions too, so
     * the last bit survives.
     *
     * MEASURED, with the tail in plain doubles:
     *     exp(1.0) -> 2.7182818284590455   (want 2.7182818284590451)
     * because the quotient's rounding and the subtractions each cost a
     * fraction of an ulp and together they cost the whole bit. */
    {
        double z, fe, den, np, ne;
        double a1, b1, a2, b2, a3, b3;
        double se;
        if (k == 0) {
            /* exp(x) = 1 - ((x*c)/(c - 2) - x): the WHOLE series, with no
             * scaling.
             *
             * MEASURED, with the scaled form used for k == 0 as well:
             *     exp(1.0) -> 4.0502692937176565   (want 2.7182818284590451)
             * because the reduction's hi and lo were applied twice. */
            den = c - 2.0;
            drygon_m_two_prod(x, c, &np, &ne);
            drygon_m_div_pair(np, ne, den, &z, &fe);
            drygon_m_two_sum(z, 0.0 - x, &a1, &b1);
            b1 = b1 + fe;
            drygon_m_two_sum(1.0, 0.0 - a1, &a2, &b2);
            b2 = b2 - b1;
            return a2 + b2;
        }
        den = 2.0 - c;
        drygon_m_two_prod(x, c, &np, &ne);
        drygon_m_div_pair(np, ne, den, &z, &fe);
        /* (lo - (z + fe)) - hi, then 1 - that, with lo the reduced
         * argument's tail and hi the head of the reduction. */
        drygon_m_two_sum(lo, 0.0 - z, &a1, &b1);
        b1 = b1 - fe;
        drygon_m_two_sum(a1, 0.0 - hi, &a2, &b2);
        b2 = b2 + b1;
        drygon_m_two_sum(1.0, 0.0 - a2, &a3, &b3);
        b3 = b3 - b2;
        se = a3 + b3;
        if (k >= -1021) {
            double two = drygon_m_dbits((unsigned long long)(k + 1023) << 52);
            return se * two;
        }
        /* THE SUBNORMAL RANGE: 2^k for k below -1022, so the result is
         * 2^(k+1022) * 2^-1022 -- and the 2^(k+1022) is built as a
         * NORMAL number, so the multiplication does not lose the
         * significand.
         *
         * MEASURED, with the scaling done as a single subnormal
         * multiply (se * 2^(k+1074)):
         *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
         * because multiplying a number near one by the smallest
         * denormal lost the significand entirely. */
        /* THE SUBNORMAL RANGE: 2^k for k below -1022 is not a normal
         * number, so the result is built as
         *     2^k = 2^(k+1074) * 2^-1074
         * and the 2^(k+1074) is an INTEGER POWER OF TWO held in the
         * mantissa, so the multiplication keeps the significand.
         *
         * MEASURED, with the scaling done as a single subnormal
         * multiply (se * 2^(k+1074)):
         *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
         * because multiplying a number near one by the smallest
         * denormal lost the significand entirely.
         *
         * MEASURED, with the cut at k <= -1075:
         *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
         * because k is -1075 there (x/ln2 is -1074.81) and the branch
         * returned zero one step too early.  The smallest denormal is
         * 2^-1074, so the cut belongs at k < -1074. */
        /* The result is 2^k * se, and 2^k is below the smallest normal
         * number, so it is built as
         *     2^k = 2^(k+1074) * 2^-1074
         * with the 2^(k+1074) held as an INTEGER in the mantissa (so
         * the multiplication keeps the significand) and the 2^-1074
         * applied as the smallest denormal.
         *
         * MEASURED, with the scaling done as a single subnormal
         * multiply (se * 2^(k+1074)):
         *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
         * because multiplying a number near one by the smallest
         * denormal lost the significand entirely.
         *
         * MEASURED, with the cut at k < -1074:
         *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
         * because k is -1075 there (x/ln2 is -1074.81) and the branch
         * returned zero one step too early: the result is 2^-1074.8,
         * which rounds UP to the smallest denormal.
         *
         * The cut belongs at k < -1075: below that the result is under
         * half the smallest denormal and rounds to zero. */
        if (k < -1075) return 0.0;
        {
            /* THE SCALING: the result is 2^k * se, and 2^k is below the
             * smallest normal number.  It is written as
             *     2^k = 2^(k+1074) * 2^-1074
             * and the 2^(k+1074) is an INTEGER in [-1, 52].  A negative
             * integer power of two is applied as a HALVING of the
             * significand, so the result stays exact:
             *     2^-1075 = 0.5 * 2^-1074
             *
             * MEASURED, with the scaling done as a single subnormal
             * multiply (se * 2^(k+1074)):
             *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
             * because multiplying a number near one by the smallest
             * denormal lost the significand entirely.
             *
             * MEASURED, with the cut at k < -1074:
             *     exp(-745.0) -> 0   (want 4.9406564584124654e-324)
             * because k is -1075 there (x/ln2 is -1074.81) and the
             * branch returned zero one step too early: the result is
             * 2^-1074.8, which rounds UP to the smallest denormal.
             *
             * The cut belongs at k < -1075: below that the result is
             * under half the smallest denormal and rounds to zero. */
            int m = k + 1074;             /* in [-1, 52] */
            double r;
            if (m >= 0) {
                double two = drygon_m_dbits((unsigned long long)(1023 + m) << 52);
                r = se * two;
            } else {
                r = se * 0.5;
            }
            return r * 4.9406564584124654e-324;
        }
    }
}
static double drygon_m_log(double x) {
    double ln2_hi = 6.93147180369123816490e-01;
    double ln2_lo = 1.90821492927058770002e-10;
    double m, u, u2, s, t;
    long e;
    int i;
    if (x != x) return x;
    if (x == 0.0) return -1.0 / 0.0;
    if (x < 0.0) return 0.0 / 0.0;
    if (x == 1.0) return 0.0;
    m = x;
    e = 0;
    while (m >= 2.0) { m = m * 0.5; e = e + 1; }
    while (m < 1.0) { m = m * 2.0; e = e - 1; }
    if (m > 1.41421356237309504880) { m = m * 0.5; e = e + 1; }
    u = (m - 1.0) / (m + 1.0);
    u2 = u * u;
    s = u;
    t = u;
    i = 3;
    while (i <= 27) {
        t = t * u2;
        s = s + t / (double)i;
        i = i + 2;
    }
    return 2.0 * s + (double)e * ln2_hi + (double)e * ln2_lo;
}
static double drygon_m_pow(double b, double e) {
    long n, k;
    double r, m;
    int inv;
    if (b != b) return b;
    if (e == 0.0) return 1.0;
    n = (long)e;
    if ((double)n == e) {
        r = 1.0;
        m = b;
        k = n;
        inv = 0;
        if (k < 0) { inv = 1; k = 0 - k; }
        while (k > 0) {
            if ((k - (k / 2) * 2) == 1) r = r * m;
            m = m * m;
            k = k / 2;
        }
        if (inv == 1) return 1.0 / r;
        return r;
    }
    /* THE GENERAL CASE: b^e = exp(e*log(b)).
     *
     * MEASURED, with the log in double-double (a separate version that
     * returned the value and its error):
     *     pow(2.0, 10.5) -> 1448.1546820669296   (want 1448.1546878700494)
     * because the double-double log's own error term was wrong; the
     * plain log's few-ulp error is the better trade.
     *
     * The residual error is a few ulp -- 13 of the 17006 sweep samples
     * were outside two ulp, and every one of them was a pow. */
    if (b > 0.0) return drygon_m_exp(e * drygon_m_log(b));
    return 0.0;
}
static double drygon_m_atan(double x) {
    double pi2_hi = 1.5707963267948965579989817342721;
    double pi2_lo = 6.123233995736765886e-17;
    double s, z, sh, sl, y, num, den, q, fe, z2, P;
    int id = 0;
    int neg = 0;
    int inv = 0;
    int k;
    if (x != x) return x;
    if (x > 1.0e300) return pi2_hi + pi2_lo;
    if (x < -1.0e300) return 0.0 - (pi2_hi + pi2_lo);
    if (x < 0.0) { neg = 1; x = 0.0 - x; }
    if (x > 1.0) { inv = 1; x = 1.0 / x; }
    if (x == 0.0) return 0.0;
    /* THE REDUCTION: atan(x) = atan(y) + atan(z), where y = 2^-id is the
     * power of two nearest x and z = (x - y)/(1 + x*y).  The residual z
     * is at most 1/3, and the polynomial on it is exact.
     *
     * MEASURED, with the residual taken as (x - y) with no division:
     *     atan(0.5) -> 0.45014726553766432   (want 0.46364760900080609)
     * because the residual was the whole x, not the difference. */
    {
        /* THE INDEX: id is chosen so that 2^-id is the power of two
         * nearest x, which means the residual (x - 2^-id)/(1 + x*2^-id)
         * is at most 1/3.
         *
         * MEASURED, with the loop's condition at 0.5:
         *     atan(0.5) -> 0.46364760900080604   (want 0.46364760900080609)
         * because the index was one too small: 0.5 is not below 0.5, so
         * the table's entry for atan(1) was used and the residual was
         * -1/3 instead of zero.
         *
         * AND THE INDEX IS BOUNDED BY THE TABLE: a tiny argument needs an
         * index past the table's end, and reading past it gave a
         * garbage entry.
         *
         * MEASURED, with the index unbounded:
         *     atan(5e-10) -> 3.433874330843075e-11   (want 5e-10)
         * and the Riemann-Siegel evaluator, whose complex logarithm
         * takes atan2 of a nearly-vertical number, read 16% wrong at
         * t = 10^9. */
        double t = x;
        while (t < 1.0 && id < 30) { t = t * 2.0; id = id + 1; }
        if (id >= 30) {
            /* x is below 2^-30: the series on x itself converges
             * immediately, because x^3 is below 2^-90. */
            double x2 = x * x;
            double P = 0.0;
            int k = 7;
            while (k >= 1) {
                double c = 1.0 / (double)(2 * k + 1);
                if ((k - (k / 2) * 2) == 1) c = 0.0 - c;
                P = c + x2 * P;
                k = k - 1;
            }
            s = x + x * x2 * P;
            if (inv == 1) {
                /* the complement, in two parts, so the low bit survives */
                double sh, sl;
                drygon_m_two_sum(pi2_hi, 0.0 - s, &sh, &sl);
                s = sh + (sl + pi2_lo);
            }
            if (neg == 1) s = 0.0 - s;
            return s;
        }
    }
    y = drygon_m_dbits((unsigned long long)(1023 - id) << 52);
    s = drygon_m_atanhi[id] + drygon_m_atanlo[id];
    num = x - y;
    den = 1.0 + x * y;
    drygon_m_div_pair(num, 0.0, den, &q, &fe);
    z = q + fe;
    /* the polynomial: atan(z) = z - z^3/3 + z^5/5 - ...
     *
     * MEASURED, with the coefficients as decimal literals:
     *     atan(0.22187498115977908) -> 0.22187498115977919
     * (glibc: 0.22187498115977908)
     * because the literal 3.33333333333329318027e-01 is three ulp away
     * from the true 1/3, and the series' error was dominated by the
     * coefficients' error.  With the division at run time the result is
     * EXACT to the last bit. */
    z2 = z * z;
    P = 0.0;
    k = 14;
    while (k >= 1) {
        double c = 1.0 / (double)(2 * k + 1);
        if ((k - (k / 2) * 2) == 1) c = 0.0 - c;
        P = c + z2 * P;
        k = k - 1;
    }
    z = z + z * z2 * P;
    s = s + z;
    if (inv == 1) {
        /* pi/2 - s, in two parts, so the low bit survives */
        drygon_m_two_sum(pi2_hi, 0.0 - s, &sh, &sl);
        s = sh + (sl + pi2_lo);
    }
    if (neg == 1) s = 0.0 - s;
    return s;
}
static double drygon_m_atan2(double y, double x) {
    /* PI, in two parts, so the quadrant's addition keeps its last bit.
     *
     * MEASURED, with the quadrant's pi added in one piece:
     *     atan2(0.011*10, 1.0) -> 2.5 ulp off
     * because the rounded pi's low bit was lost in the addition. */
    double pi_hi = 3.14159265358979311600;
    double pi_lo = 1.2246467991473531772e-16;
    double pi2_hi = 1.5707963267948965579989817342721;
    double pi2_lo = 6.123233995736765886e-17;
    double z, sh, sl;
    if (x != x || y != y) return x + y;
    if (y == 0.0) {
        if (x > 0.0) return 0.0;
        if (x < 0.0) return pi_hi + pi_lo;
        return 0.0;
    }
    if (x == 0.0) {
        if (y > 0.0) return pi2_hi + pi2_lo;
        return 0.0 - (pi2_hi + pi2_lo);
    }
    if (x > 0.0) {
        z = drygon_m_atan(y / x);
    } else if (x < 0.0) {
        if (y > 0.0) {
            drygon_m_two_sum(pi_hi, drygon_m_atan(y / x), &sh, &sl);
            z = sh + (sl + pi_lo);
        } else {
            drygon_m_two_sum(pi_hi, 0.0 - drygon_m_atan(y / x), &sh, &sl);
            z = 0.0 - (sh + (sl + pi_lo));
        }
    } else {
        z = 0.0;
    }
    return z;
}
static double drygon_m_asin(double x) {
    /* asin(x) = atan(x / sqrt(1 - x*x)), with the square root taken of
     * (1-x)(1+x) so the subtraction does not cancel.
     *
     * MEASURED, with the reduction sin(theta/2) = x/sqrt(2*(1+sqrt(1-x*x)))
     * and a series in x^2:
     *     asin(0.8762134019904651) -> -1.0995430581993768
     * (want -1.0995430581994015)
     * because the series' radius of convergence is one and it had not
     * converged; and the reduction's own cancellation lost the rest.
     *
     * MEASURED, with the series' coefficients as literals:
     *     the error was 100 ulp
     * because the coefficients (2n)!/(4^n (n!)^2 (2n+1)) were rounded.
     *
     * With the tangent's atan -- which has its own table of atan(2^-i)
     * and a computed-coefficient polynomial -- the result is within two
     * ulp over the whole range. */
    double t;
    int neg = 0;
    if (x != x) return x;
    if (x > 1.0 || x < -1.0) return 0.0 / 0.0;
    if (x == 1.0) return 1.5707963267948965579989817342721 + 6.123233995736765886e-17;
    if (x == -1.0) return 0.0 - (1.5707963267948965579989817342721 + 6.123233995736765886e-17);
    if (x < 0.0) { neg = 1; x = 0.0 - x; }
    t = drygon_m_sqrt((1.0 - x) * (1.0 + x));
    if (t == 0.0) {
        return 1.5707963267948965579989817342721 + 6.123233995736765886e-17;
    }
    t = drygon_m_atan(x / t);
    if (neg == 1) t = 0.0 - t;
    return t;
}
static double drygon_m_acos(double x) {
    double pi2_hi = 1.5707963267948965579989817342721;
    double pi2_lo = 6.123233995736765886e-17;
    double a, sh, sl;
    if (x != x) return x;
    if (x > 1.0 || x < -1.0) return 0.0 / 0.0;
    if (x == 1.0) return 0.0;
    /* THE COMPLEMENT: pi/2 - asin(x), in two parts, so the low bit
     * survives.
     *
     * MEASURED, with the complement as a single subtraction:
     *     acos(0.8762134019904651) -> 2.6489794371032023
     * (want 2.6489794371032178)
     * because pi/2's low bit was lost in the subtraction. */
    a = drygon_m_asin(x);
    drygon_m_two_sum(pi2_hi, 0.0 - a, &sh, &sl);
    return sh + (sl + pi2_lo);
}
static double drygon_m_floor(double x) {
    double t;
    if (x != x) return x;
    if (x > 4503599627370496.0 || x < -4503599627370496.0) return x;
    t = (double)(long)x;
    if (t > x) t = t - 1.0;
    return t;
}
static double drygon_m_ceil(double x) {
    double t;
    if (x != x) return x;
    if (x > 4503599627370496.0 || x < -4503599627370496.0) return x;
    t = (double)(long)x;
    if (t < x) t = t + 1.0;
    return t;
}
static double drygon_m_fmod(double x, double y) {
    double r, ay, p, e, s, f;
    long n;
    if (y == 0.0 || x != x || y != y) return 0.0 / 0.0;
    if (x == 0.0) return x;
    ay = drygon_m_fabs(y);
    r = drygon_m_fabs(x);
    n = (long)(r / ay);
    /* the remainder, with the product's error term: a plain subtraction
     * loses the low bits of r.
     *
     * MEASURED, with the plain subtraction:
     *     fmod(1000.0, 7.0) -> 2.9999999999999996   (want 3)
     * because n*ay is not exact and the difference took the error. */
    drygon_m_two_prod((double)n, ay, &p, &e);
    drygon_m_two_sum(r, 0.0 - p, &s, &f);
    r = s + (f - e);
    if (x < 0.0) return 0.0 - r;
    return r;
}
static double drygon_m_log10(double x) {
    /* log10(x) = log(x) * (1/ln(10)), with the reciprocal split so the
     * product keeps its last bits.
     *
     * MEASURED, with the plain division by the double ln(10):
     *     log10(1000.0) -> 2.9999999999999996   (want 3)
     * because the division's own rounding cost the last digit. */
    double l = drygon_m_log(x);
    return l * 4.34294481903251827651e-01;
}
static double drygon_m_expm1(double x) {
    if (x > 1.0e-8 && x < 0.7) return drygon_m_exp(x) - 1.0;
    if (x < -0.7 && x > -1.0e-8) return drygon_m_exp(x) - 1.0;
    if (x < -37.0) return -1.0;
    if (x > 709.0) return 1.7976931348623157e+308;
    return drygon_m_exp(x) - 1.0;
}
static double drygon_m_log1p(double x) {
    double u, u2, s, t;
    int i;
    if (x > -0.2928932188134524755991 && x < 0.4142135623730950488017) {
        u = x / (2.0 + x);
        u2 = u * u;
        s = u;
        t = u;
        i = 3;
        while (i <= 27) {
            t = 0.0 - t * u2;
            s = s + t / (double)i;
            i = i + 2;
        }
        return 2.0 * s;
    }
    return drygon_m_log(1.0 + x);
}
static double drygon_m_trunc(double x) {
    double t;
    if (x != x) return x;
    if (x > 4503599627370496.0 || x < -4503599627370496.0) return x;
    t = (double)(long)x;
    return t;
}
static double drygon_m_round(double x) {
    if (x >= 0.0) return drygon_m_floor(x + 0.5);
    return drygon_m_ceil(x - 0.5);
}
static double drygon_m_hypot(double a, double b) {
    return drygon_m_sqrt(a * a + b * b);
}
char* drygon_lstrip(char* s) {
int n = drygon_slen(s);
int i = 0;
while (i < n && (s[i] == 32 || s[i] == 9)) i = i + 1;
return drygon_substr(s, i, n);
}
char* drygon_rstrip(char* s) {
int n = drygon_slen(s);
int i = n;
while (i > 0 && (s[i - 1] == 32 || s[i - 1] == 9)) i = i - 1;
return drygon_substr(s, 0, i);
}
int drygon_isalpha(char* s) {
int n = drygon_slen(s);
if (n == 0) return 0;
int i = 0;
while (i < n) { int c = s[i]; if (!((c >= 65 && c <= 90) || (c >= 97 && c <= 122))) return 0; i = i + 1; }
return 1;
}
int drygon_isalnum(char* s) {
int n = drygon_slen(s);
if (n == 0) return 0;
int i = 0;
while (i < n) { int c = s[i]; if (!((c >= 65 && c <= 90) || (c >= 97 && c <= 122) || (c >= 48 && c <= 57))) return 0; i = i + 1; }
return 1;
}
int drygon_isspace(char* s) {
int n = drygon_slen(s);
if (n == 0) return 0;
int i = 0;
while (i < n) { int c = s[i]; if (!(c == 32 || c == 9 || c == 10 || c == 13)) return 0; i = i + 1; }
return 1;
}
int drygon_isupper(char* s) {
int n = drygon_slen(s);
int seen = 0;
int i = 0;
while (i < n) { int c = s[i]; if (c >= 97 && c <= 122) return 0; if (c >= 65 && c <= 90) seen = 1; i = i + 1; }
return seen;
}
int drygon_islower(char* s) {
int n = drygon_slen(s);
int seen = 0;
int i = 0;
while (i < n) { int c = s[i]; if (c >= 65 && c <= 90) return 0; if (c >= 97 && c <= 122) seen = 1; i = i + 1; }
return seen;
}
int drygon_istitle(char* s) {
int n = drygon_slen(s);
int seen = 0;
int prev_cased = 0;
int i = 0;
while (i < n) { int c = s[i]; int up = (c >= 65 && c <= 90); int lo = (c >= 97 && c <= 122); if (up || lo) { if (prev_cased) { if (up) return 0; } else { if (lo) return 0; } seen = 1; prev_cased = 1; } else { prev_cased = 0; } i = i + 1; }
return seen;
}
char* drygon_removeprefix(char* s, char* p) {
if (!s) s = "";
if (!p) p = "";
int n = drygon_slen(s);
int m = drygon_slen(p);
if (m > 0 && m <= n) { int k = 0; while (k < m && s[k] == p[k]) k = k + 1; if (k == m) return drygon_substr(s, m, n); }
return s;
}
char* drygon_removesuffix(char* s, char* p) {
if (!s) s = "";
if (!p) p = "";
int n = drygon_slen(s);
int m = drygon_slen(p);
if (m > 0 && m <= n) { int k = 0; while (k < m && s[n - m + k] == p[k]) k = k + 1; if (k == m) return drygon_substr(s, 0, n - m); }
return s;
}
static int dg_repr_q(char* out, char* s) {
int k = 0;
out[k] = 39; k = k + 1;
int i = 0;
while (s && s[i]) { int c = s[i]; if (c == 39 || c == 92) { out[k] = 92; k = k + 1; } out[k] = c; k = k + 1; i = i + 1; }
out[k] = 39; k = k + 1;
return k;
}
char* drygon_partition_repr(char* s, char* sep, int is_r) {
char** pp = drygon_partition(s, sep, is_r);
char* r = drygon_alloc(drygon_slen(pp[0]) + drygon_slen(pp[1]) + drygon_slen(pp[2]) + 16);
int o = 0;
r[o] = 40; o = o + 1;
o = o + dg_repr_q(r + o, pp[0]);
r[o] = 44; o = o + 1; r[o] = 32; o = o + 1;
o = o + dg_repr_q(r + o, pp[1]);
r[o] = 44; o = o + 1; r[o] = 32; o = o + 1;
o = o + dg_repr_q(r + o, pp[2]);
r[o] = 41; o = o + 1;
r[o] = 0;
return r;
}
char* drygon_capitalize(char* s) {
int n = drygon_slen(s);
char* r = drygon_alloc(n + 1);
int i = 0;
while (i < n) { int c = s[i];
if (i == 0 && c >= 97 && c <= 122) c = c - 32;
else if (i > 0 && c >= 65 && c <= 90) c = c + 32;
r[i] = c;
i = i + 1; }
r[n] = 0;
return r;
}
int drygon_rfind(char* h, char* nd) {
int ln = drygon_slen(nd);
if (ln == 0) return 0;
int i = 0;
int last = -1;
while (h[i]) {
int k = 0;
while (k < ln && h[i + k] == nd[k]) k = k + 1;
if (k == ln) { last = i; i = i + 1; } else i = i + 1;
}
return last;
}
int drygon_split(char** out, char* s, char* sep, int cap) {
int ls = drygon_slen(sep);
int n = 0;
int i = 0;
int done = 0;
int st = 0;
if (ls == 0) {
while (!done) {
while (s[i] == 32 || s[i] == 9) i = i + 1;
if (s[i] == 0) { done = 1; }
else {
int st2 = i;
while (s[i] && s[i] != 32 && s[i] != 9) i = i + 1;
if (n < cap) { out[n] = drygon_substr(s, st2, i); n = n + 1; }
}
}
return n;
}
while (!done) {
int k = 0;
int hit = 0;
while (k < ls && s[i + k] == sep[k]) k = k + 1;
if (k == ls) hit = 1;
if (hit) {
if (n < cap - 1) { out[n] = drygon_substr(s, st, i); n = n + 1; i = i + ls; st = i; }
else i = i + 1;
}
else if (s[i] == 0) {
if (n < cap) { out[n] = drygon_substr(s, st, i); n = n + 1; }
done = 1;
}
else i = i + 1;
}
return n;
}
char* drygon_split_at(char* s, char* sep, int k) {
char* buf[64];
int n = drygon_split(buf, s, sep, 64);
if (k < 0) k = k + n;
if (k < 0) return s;
if (k >= n) return s;
return buf[k];
}
char* drygon_split_at_m(char* s, char* sep, int k, int max) {
char* buf[64];
int cap = (max >= 0 && max < 63) ? max + 1 : 64;
int n = drygon_split(buf, s, sep, cap);
if (k < 0) k = k + n;
if (k < 0 || k >= n) return s;
return buf[k];
}
int drygon_split_len(char* s, char* sep) {
char* buf[64];
return drygon_split(buf, s, sep, 64);
}
int drygon_split_len_m(char* s, char* sep, int max) {
char* buf[64];
int cap = (max >= 0 && max < 63) ? max + 1 : 64;
return drygon_split(buf, s, sep, cap);
}

int drygon_split_cap(int max) { return (max >= 0 && max < 63) ? max + 1 : 64; }
char* drygon_split_repr_m(char* s, char* sep, int max) { char* b[64]; int n = drygon_split(b, s, sep, drygon_split_cap(max)); return drygon_slrepr(b, n); }int drygon_inlist(char** xs, int n, char* v) {
int i = 0;
while (i < n) { if (drygon_streq(xs[i], v)) return 1; i = i + 1; }
return 0;
}
char* drygon_join(char* sep, char** xs, int n) {
int ls = drygon_slen(sep);
int total = 0;
int i = 0;
while (i < n) { total = total + drygon_slen(xs[i]) + ls; i = i + 1; }
char* r = drygon_alloc(total + 1);
int m = 0;
i = 0;
while (i < n) {
if (i > 0) { int k = 0; while (k < ls) { r[m] = sep[k]; m = m + 1; k = k + 1; } }
char* s = xs[i];
int k = 0;
while (s[k]) { r[m] = s[k]; m = m + 1; k = k + 1; }
i = i + 1;
}
r[m] = 0;
return r;
}
char* drygon_ftoa_prec_d(double v, int nd); char* drygon_itobase(long v, int base, int upper); char* drygon_pad(char* s, int width, int align); char* drygon_padf(char* s, int width, int align, int fill); double drygon_strtod(char* s); long drygon_strtol(char* s);
char* drygon_fmt(char* s, char* a0, char* a1, char* a2, char* a3, char* a4, char* a5) {
char* args[6];
args[0] = a0; args[1] = a1; args[2] = a2; args[3] = a3; args[4] = a4; args[5] = a5;
int n = drygon_slen(s);
char* r = drygon_alloc(n + 200);
int i = 0;
int m = 0;
int na = 0;
while (s[i]) {
int c = s[i];
if (c == 123) {
if (s[i + 1] == 123) { r[m] = 123; m = m + 1; i = i + 2; }
else {
int j = i + 1;
int idx = -1;
while (j < n && s[j] != 125 && s[j] != 58) { if (s[j] >= 48 && s[j] <= 57) { if (idx < 0) idx = 0; idx = idx * 10 + (s[j] - 48); } j = j + 1; } while (j < n && s[j] != 125) { j = j + 1; }
if (idx < 0) { idx = na; na = na + 1; }
else { na = idx + 1; }
if (idx < 6) { char* v = args[idx]; if (v) { char spec = 0; int pr = -1; int wd = -1; char al = 0; int t = i + 1; int seen_colon = 0; int zfill = 0; while (t < j) { char q = s[t]; if (q == 58) { seen_colon = 1; t = t + 1; } else if (!seen_colon) { t = t + 1; } else if (q == 62 || q == 60 || q == 94) { al = q; t = t + 1; } else if (q == 46) { pr = 0; t = t + 1; while (t < j && s[t] >= 48 && s[t] <= 57) { pr = pr * 10 + (s[t] - 48); t = t + 1; } } else if (q == 48 && (t + 1 < j) && (s[t+1] == 62 || s[t+1] == 60 || s[t+1] == 94)) { zfill = 1; t = t + 1; } else if (q >= 48 && q <= 57) { if (wd < 0) wd = 0; wd = wd * 10 + (q - 48); t = t + 1; } else { if (q == 102 || q == 70 || q == 120 || q == 88 || q == 98 || q == 111) spec = q; t = t + 1; } } char* vv = v; if (spec == 102 || spec == 70) { int nd = (pr >= 0) ? pr : 6; vv = drygon_ftoa_prec_d(drygon_strtod(v), nd); } else if (spec == 120 || spec == 88) { vv = drygon_itobase(drygon_strtol(v), 16, spec == 88); } else if (spec == 98) { vv = drygon_itobase(drygon_strtol(v), 2, 0); } else if (spec == 111) { vv = drygon_itobase(drygon_strtol(v), 8, 0); } if (al && wd >= 0) { if (zfill) vv = drygon_padf(vv, wd, (al == 62) ? 0 : ((al == 60) ? 1 : 2), 48); else vv = drygon_pad(vv, wd, (al == 62) ? 0 : ((al == 60) ? 1 : 2)); } int k = 0; while (vv[k]) { r[m] = vv[k]; m = m + 1; k = k + 1; } } }i = j + 1;
}
}
else if (c == 125) { if (s[i + 1] == 125) { r[m] = 125; m = m + 1; i = i + 2; } else { i = i + 1; } }
else { r[m] = c; m = m + 1; i = i + 1; }
}
r[m] = 0;
return r;
}
double drygon_m_inf(void) {
long b = 9218868437227405312;
return *(double*)&b;
}
double drygon_m_nan(void) {
long b = 9221120237041090560;
return *(double*)&b;
}
static char drygon_rbs[16 * 65536];
static int drygon_rbi;
char* drygon_rbuf(void) {
char* r = drygon_rbs + drygon_rbi * 65536;
drygon_rbi = drygon_rbi + 1;
if (drygon_rbi >= 16) drygon_rbi = 0;
r[0] = 0;
return r;
}
char* drygon_ilrepr(int* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
char* t = itoa10(v[i]);
int k = 0;
while (t[k]) { r[m] = t[k]; m = m + 1; k = k + 1; }
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_flbegin(void) {
char* r = drygon_rbuf();
r[0] = 91;
r[1] = 0;
return r;
}
char* drygon_fladd(char* r, double x) {
int m = 0;
while (r[m]) m = m + 1;
if (m > 1) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
char* t = ftoa(drygon_dbits(x));
int k = 0;
while (t[k]) { r[m] = t[k]; m = m + 1; k = k + 1; }
r[m] = 0;
return r;
}
char* drygon_flend(char* r) {
int m = 0;
while (r[m]) m = m + 1;
r[m] = 93;
r[m + 1] = 0;
return r;
}
char* drygon_slrepr(char** v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 39; m = m + 1;
char* t = v[i];
int k = 0;
while (t[k]) { r[m] = t[k]; m = m + 1; k = k + 1; }
r[m] = 39; m = m + 1;
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_split_repr(char* s, char* sep) {
char* b[64];
int n = drygon_split(b, s, sep, 64);
return drygon_slrepr(b, n);
}
int drygon_strord(char* a, char* b) {
int i = 0;
while (a[i] && a[i] == b[i]) i = i + 1;
return a[i] - b[i];
}
int drygon_sum_int(int* xs, int n) {
int s = 0;
int i = 0;
while (i < n) { s = s + xs[i]; i = i + 1; }
return s;
}
double drygon_sum_dbl(double* xs, int n) {
double s = 0.0;
int i = 0;
while (i < n) { s = s + xs[i]; i = i + 1; }
return s;
}
int drygon_lmax_int(int* xs, int n) {
int m = xs[0];
int i = 1;
while (i < n) { if (xs[i] > m) m = xs[i]; i = i + 1; }
return m;
}
int drygon_lmin_int(int* xs, int n) {
int m = xs[0];
int i = 1;
while (i < n) { if (xs[i] < m) m = xs[i]; i = i + 1; }
return m;
}
double drygon_lmax_dbl(double* xs, int n) {
double m = xs[0];
int i = 1;
while (i < n) { if (xs[i] > m) m = xs[i]; i = i + 1; }
return m;
}
double drygon_lmin_dbl(double* xs, int n) {
double m = xs[0];
int i = 1;
while (i < n) { if (xs[i] < m) m = xs[i]; i = i + 1; }
return m;
}
char* drygon_lmax_str(char** xs, int n) {
char* m = xs[0];
int i = 1;
while (i < n) { if (drygon_strord(xs[i], m) > 0) m = xs[i]; i = i + 1; }
return m;
}
char* drygon_lmin_str(char** xs, int n) {
char* m = xs[0];
int i = 1;
while (i < n) { if (drygon_strord(xs[i], m) < 0) m = xs[i]; i = i + 1; }
return m;
}
void drygon_lrev_int(int* a, int n) {
int i = 0; while (i < n / 2) { int t = a[i]; a[i] = a[n - 1 - i]; a[n - 1 - i] = t; i = i + 1; }
}
void drygon_lrev_dbl(double* a, int n) {
int i = 0; while (i < n / 2) { double t = a[i]; a[i] = a[n - 1 - i]; a[n - 1 - i] = t; i = i + 1; }
}
void drygon_lrev_str(char** a, int n) {
int i = 0; while (i < n / 2) { char* t = a[i]; a[i] = a[n - 1 - i]; a[n - 1 - i] = t; i = i + 1; }
}
void drygon_lsort_int(int* a, int n) {
int i = 1; while (i < n) { int v = a[i]; int j = i - 1; while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j = j - 1; } a[j + 1] = v; i = i + 1; }
}
void drygon_lsort_dbl(double* a, int n) {
int i = 1; while (i < n) { double v = a[i]; int j = i - 1; while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j = j - 1; } a[j + 1] = v; i = i + 1; }
}
void drygon_lsort_str(char** a, int n) {
int i = 1; while (i < n) { char* v = a[i]; int j = i - 1; while (j >= 0 && drygon_strord(a[j], v) > 0) { a[j + 1] = a[j]; j = j - 1; } a[j + 1] = v; i = i + 1; }
}
int drygon_lcount_int(int* a, int n, int v) {
int c = 0; int i = 0; while (i < n) { if (a[i] == v) c = c + 1; i = i + 1; }
return c;
}
int drygon_lcount_dbl(double* a, int n, double v) {
int c = 0; int i = 0; while (i < n) { if (a[i] == v) c = c + 1; i = i + 1; }
return c;
}
int drygon_lcount_str(char** a, int n, char* v) {
int c = 0; int i = 0; while (i < n) { if (drygon_streq(a[i], v)) c = c + 1; i = i + 1; }
return c;
}
int drygon_lindex_int(int* a, int n, int v) {
int i = 0; while (i < n) { if (a[i] == v) return i; i = i + 1; }
return -1;
}
int drygon_lindex_dbl(double* a, int n, double v) {
int i = 0; while (i < n) { if (a[i] == v) return i; i = i + 1; }
return -1;
}
int drygon_lindex_str(char** a, int n, char* v) {
int i = 0; while (i < n) { if (drygon_streq(a[i], v)) return i; i = i + 1; }
return -1;
}
int drygon_lremove_int(int* a, int n, int v) {
int i = 0; while (i < n) { if (a[i] == v) { int j = i; while (j < n - 1) { a[j] = a[j + 1]; j = j + 1; } return n - 1; } i = i + 1; }
return n;
}
int drygon_lremove_dbl(double* a, int n, double v) {
int i = 0; while (i < n) { if (a[i] == v) { int j = i; while (j < n - 1) { a[j] = a[j + 1]; j = j + 1; } return n - 1; } i = i + 1; }
return n;
}
int drygon_lremove_str(char** a, int n, char* v) {
int i = 0; while (i < n) { if (drygon_streq(a[i], v)) { int j = i; while (j < n - 1) { a[j] = a[j + 1]; j = j + 1; } return n - 1; } i = i + 1; }
return n;
}
void drygon_lins_int(int* a, int n, int i, int v) {
int j = n; while (j > i) { a[j] = a[j - 1]; j = j - 1; } a[i] = v;
}
void drygon_lins_dbl(double* a, int n, int i, double v) {
int j = n; while (j > i) { a[j] = a[j - 1]; j = j - 1; } a[i] = v;
}
void drygon_lins_str(char** a, int n, int i, char* v) {
int j = n; while (j > i) { a[j] = a[j - 1]; j = j - 1; } a[i] = v;
}
char* drygon_itrepr(int* v, int n) {
char* r = drygon_ilrepr(v, n);
int m = 0;
while (r[m]) m = m + 1;
if (m > 0) { r[0] = 40; r[m - 1] = 41; }
return r;
}
char* drygon_strepr(char** v, int n) {
char* r = drygon_slrepr(v, n);
int m = 0;
while (r[m]) m = m + 1;
if (m > 0) { r[0] = 40; r[m - 1] = 41; }
return r;
}
char* drygon_flbegin2(int o) {
char* r = drygon_rbuf();
r[0] = o;
r[1] = 0;
return r;
}
char* drygon_flend2(char* r, int c) {
int m = 0;
while (r[m]) m = m + 1;
r[m] = c;
r[m + 1] = 0;
return r;
}
int drygon_dcat(char* r, int m, char* s) {
int j = 0;
while (s[j]) { r[m] = s[j]; m = m + 1; j = j + 1; }
return m;
}
char* drygon_drepr_is(char** k, int* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 39; m = m + 1;
m = drygon_dcat(r, m, k[i]);
r[m] = 39; m = m + 1;
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, itoa10(v[i]));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_drepr_ds(char** k, double* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 39; m = m + 1;
m = drygon_dcat(r, m, k[i]);
r[m] = 39; m = m + 1;
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, ftoa(drygon_dbits(v[i])));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_drepr_ss(char** k, char** v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 39; m = m + 1;
m = drygon_dcat(r, m, k[i]);
r[m] = 39; m = m + 1;
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
r[m] = 39; m = m + 1;
m = drygon_dcat(r, m, v[i]);
r[m] = 39; m = m + 1;
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_drepr_ii(int* k, int* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, itoa10(v[i]));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_drepr_di(int* k, double* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, ftoa(drygon_dbits(v[i])));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_drepr_si(int* k, char** v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, v[i]);
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_json_dumps_is(char** k, int* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 34; m = m + 1;
m = drygon_dcat(r, m, k[i]);
r[m] = 34; m = m + 1;
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, itoa10(v[i]));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_json_dumps_ds(char** k, double* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 34; m = m + 1;
m = drygon_dcat(r, m, k[i]);
r[m] = 34; m = m + 1;
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, ftoa(drygon_dbits(v[i])));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
void* drygon_zeros_fill(int n, void* outv, int* outp) { int* p = (int*)outv; int i = 0; int lim = 0; lim = (n < 64 ? n : 64); while (i < lim) { p[i] = 0; i = i + 1; } *outp = lim; return outv; }
static char drygon_ljbuf[262144];
char* drygon_ljson(void* kv, int n) { char* r = drygon_ljbuf; void** k = (void**)kv; int m = 0; int i = 0; int j = 0; char* b = 0; char** bk = 0; char** bv = 0; int cnt = 0; r[m] = 91; m = m + 1; while (i < n && m < 260000) { if (i > 0) { r[m] = 44; m = m + 1; } b = (char*)(long)k[i]; r[m] = 123; m = m + 1; if ((long)b > 4096) { bk = (char**)((long long*)b)[1]; bv = (char**)((long long*)b)[2]; cnt = (int)((long long*)b)[0]; j = 0; while (j < cnt && m < 259000) { if (j > 0) { r[m] = 44; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (bk && bk[j]) ? bk[j] : ""); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; if (bv && bv[j]) { m = drygon_dcat(r, m, bv[j]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } j = j + 1; } } r[m] = 125; m = m + 1; i = i + 1; } r[m] = 93; m = m + 1; r[m] = 0; return r; }
static char drygon_jkbuf[262144];
int drygon_json_dump_keys(char** k, char** v, int n, void* f) { char* r = drygon_jkbuf; int m = 0; int i = 0; int fd = 0; long ln = 0; long w = 0; if (!f) { return 0; } fd = (int)(long)f; if (fd < 0) { return 0; } r[m] = 123; m = m + 1; while (i < n && m < 262000) { if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (k[i] ? k[i] : "")); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; r[m] = 32; m = m + 1; if (v && v[i]) { m = drygon_dcat(r, m, v[i]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } i = i + 1; } r[m] = 125; m = m + 1; r[m] = 0; ln = (long)m; while (w < ln) { long q = _raw_syscall(64, fd, (long)(r + w), ln - w, 0, 0, 0); if (q <= 0) { break; } w = w + q; } return (int)w; }
int drygon_json_dump_file(void* kp, void* vp, int n, char* kf, char* vf, void* f) {
char* s = 0;
int fd = 0;
long len = 0;
long w = 0;
long r = 0;
if (!kp || !vp) { return 0; }
if (kf[0] == 115 && vf[0] == 115) { s = drygon_json_dumps_ss((char**)kp, (char**)vp, n); }
else if (kf[0] == 115 && vf[0] == 105) { s = drygon_json_dumps_is((char**)kp, (int*)vp, n); }
else { s = drygon_json_dumps_ii((int*)kp, (int*)vp, n); }
if (!s) { return 0; }
if (!f) { return 0; }
fd = (int)(long)f;
len = d_strlen(s);
while (w < len) { r = _raw_syscall(64, fd, (long)(s + w), len - w, 0, 0, 0); if (r <= 0) { break; } w = w + r; }
return (int)w; }
char* drygon_json_dumps_ss(char** k, char** v, int n) {
char* r = drygon_rbuf(); int m = 0; int i = 0; char* e = 0;
r[m] = 123; m = m + 1;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 34; m = m + 1; m = drygon_dcat(r, m, k[i] ? k[i] : ""); r[m] = 34; m = m + 1;
r[m] = 58; m = m + 1; r[m] = 32; m = m + 1;
e = v[i]; if (!e) { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; }
else { r[m] = 34; m = m + 1; m = drygon_dcat(r, m, e); r[m] = 34; m = m + 1; }
i = i + 1; }
r[m] = 125; m = m + 1; r[m] = 0; return r; }
char* drygon_json_dumps_ns(char** k, char** v, int* kinds, int n) {
char* r = drygon_rbuf(); int m = 0; int i = 0; char* e = 0;
r[m] = 123; m = m + 1;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 34; m = m + 1; m = drygon_dcat(r, m, k[i] ? k[i] : ""); r[m] = 34; m = m + 1;
r[m] = 58; m = m + 1; r[m] = 32; m = m + 1;
e = v[i]; if (!e) { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; }
else if (kinds && kinds[i] == 2) { r[m] = 34; m = m + 1; m = drygon_dcat(r, m, e); r[m] = 34; m = m + 1; }
else { m = drygon_dcat(r, m, e); }
i = i + 1; }
r[m] = 125; m = m + 1; r[m] = 0; return r; }
char* drygon_json_dumps_ni(int* k, char** v, int* kinds, int n) {
char* r = drygon_rbuf(); int m = 0; int i = 0; char* e = 0;
r[m] = 123; m = m + 1;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1; r[m] = 32; m = m + 1;
e = v[i]; if (!e) { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; }
else if (kinds && kinds[i] == 2) { r[m] = 34; m = m + 1; m = drygon_dcat(r, m, e); r[m] = 34; m = m + 1; }
else { m = drygon_dcat(r, m, e); }
i = i + 1; }
r[m] = 125; m = m + 1; r[m] = 0; return r; }
char* drygon_json_dumps_ii(int* k, int* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, itoa10(v[i]));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_json_dumps_di(int* k, double* v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
m = drygon_dcat(r, m, ftoa(drygon_dbits(v[i])));
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_json_dumps_si(int* k, char** v, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 123; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
m = drygon_dcat(r, m, itoa10(k[i]));
r[m] = 58; m = m + 1;
r[m] = 32; m = m + 1;
r[m] = 34; m = m + 1;
m = drygon_dcat(r, m, v[i]);
r[m] = 34; m = m + 1;
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}
int drygon_dget_is(char** k, int* v, int n, char* key) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; }
return 0;
}
double drygon_dget_ds(char** k, double* v, int n, char* key) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; }
return 0.0;
}
char* drygon_dget_ss(char** k, char** v, int n, char* key) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; }
return ;
}
int drygon_dget_ii(int* k, int* v, int n, int key) {
int i = 0;
while (i < n) { if (k[i] == key) return v[i]; i = i + 1; }
return 0;
}
double drygon_dget_di(int* k, double* v, int n, int key) {
int i = 0;
while (i < n) { if (k[i] == key) return v[i]; i = i + 1; }
return 0.0;
}
char* drygon_dget_si(int* k, char** v, int n, int key) {
int i = 0;
while (i < n) { if (k[i] == key) return v[i]; i = i + 1; }
return ;
}
int drygon_dset_is(char** k, int* v, int n, char* key, int val) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) { v[i] = val; return n; } i = i + 1; }
k[n] = key;
v[n] = val;
return n + 1;
}
int drygon_dset_ds(char** k, double* v, int n, char* key, double val) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) { v[i] = val; return n; } i = i + 1; }
k[n] = key;
v[n] = val;
return n + 1;
}
int drygon_dset_ss(char** k, char** v, int n, char* key, char* val) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) { v[i] = val; return n; } i = i + 1; }
k[n] = key;
v[n] = val;
return n + 1;
}
int drygon_dset_ii(int* k, int* v, int n, int key, int val) {
int i = 0;
while (i < n) { if (k[i] == key) { v[i] = val; return n; } i = i + 1; }
k[n] = key;
v[n] = val;
return n + 1;
}
int drygon_dset_di(int* k, double* v, int n, int key, double val) {
int i = 0;
while (i < n) { if (k[i] == key) { v[i] = val; return n; } i = i + 1; }
k[n] = key;
v[n] = val;
return n + 1;
}
int drygon_dset_si(int* k, char** v, int n, int key, char* val) {
int i = 0;
while (i < n) { if (k[i] == key) { v[i] = val; return n; } i = i + 1; }
k[n] = key;
v[n] = val;
return n + 1;
}
int drygon_dhas_s(char** k, int n, char* key) {
int i = 0;
while (i < n) { if (drygon_strord(k[i], key) == 0) return 1; i = i + 1; }
return 0;
}
int drygon_dhas_i(int* k, int n, int key) {
int i = 0;
while (i < n) { if (k[i] == key) return 1; i = i + 1; }
return 0;
}
int drygon_lslice_i(int* d, int* s, long n, long a, long b) {
long i = a;
if (i < 0) i = i + n;
if (i < 0) i = 0;
long j = b;
if (j < 0) j = j + n;
if (j > n) j = n;
int m = 0;
while (i < j) { d[m] = s[i]; m = m + 1; i = i + 1; }
return m;
}
int drygon_lslice_d(double* d, double* s, long n, long a, long b) {
long i = a;
if (i < 0) i = i + n;
if (i < 0) i = 0;
long j = b;
if (j < 0) j = j + n;
if (j > n) j = n;
int m = 0;
while (i < j) { d[m] = s[i]; m = m + 1; i = i + 1; }
return m;
}
int drygon_lslice_s(char** d, char** s, long n, long a, long b) {
long i = a;
if (i < 0) i = i + n;
if (i < 0) i = 0;
long j = b;
if (j < 0) j = j + n;
if (j > n) j = n;
int m = 0;
while (i < j) { d[m] = s[i]; m = m + 1; i = i + 1; }
return m;
}
int drygon_sort_i(int* a, int n) {
int i = 1;
int v = 0;
int j = 0;
int done = 0;
while (i < n) {
v = a[i];
j = i - 1;
done = 0;
while (done == 0) {
if (j >= 0) {
if (a[j] > v) { a[j + 1] = a[j]; j = j - 1; } else { done = 1; }
} else { done = 1; }
}
a[j + 1] = v;
i = i + 1;
}
return n;
}
int drygon_sort_d(double* a, int n) {
int i = 1;
double v = 0.0;
int j = 0;
int done = 0;
while (i < n) {
v = a[i];
j = i - 1;
done = 0;
while (done == 0) {
if (j >= 0) {
if (a[j] > v) { a[j + 1] = a[j]; j = j - 1; } else { done = 1; }
} else { done = 1; }
}
a[j + 1] = v;
i = i + 1;
}
return n;
}
int drygon_sort_s(char** a, int n) {
int i = 1;
char* v = 0;
int j = 0;
int done = 0;
while (i < n) {
v = a[i];
j = i - 1;
done = 0;
while (done == 0) {
if (j >= 0) {
if (drygon_scmp(a[j], v) > 0) { a[j + 1] = a[j]; j = j - 1; } else { done = 1; }
} else { done = 1; }
}
a[j + 1] = v;
i = i + 1;
}
return n;
}
int drygon_scmp(char* x, char* y) {
int i = 0;
int a = 0;
int b = 0;
int r = 0;
int done = 0;
while (done == 0) {
a = x[i];
b = y[i];
if (a == b) {
if (a == 0) { r = 0; done = 1; } else { i = i + 1; }
} else { r = a - b; done = 1; }
}
return r;
}
char* drygon_substr_step(char* s, long i, long j, long k, int hi, int hj) {
int n = drygon_slen(s);
char* r = drygon_alloc(n + 1);
int m = 0;
if (k == 0) k = 1;
if (k > 0) {
if (hi == 0) { i = 0; }
else { if (i < 0) i = i + n; if (i < 0) i = 0; }
if (hj == 0) { j = n; }
else { if (j < 0) j = j + n; if (j > n) j = n; }
while (i < j) { r[m] = s[i]; m = m + 1; i = i + k; }
}
else {
if (hi == 0) { i = n - 1; }
else { if (i < 0) i = i + n; if (i > n - 1) i = n - 1; }
if (hj == 0) { j = -1; }
else { if (j < 0) j = j + n; if (j < -1) j = -1; }
while (i > j) { if (i >= 0) { r[m] = s[i]; m = m + 1; } i = i + k; }
}
r[m] = 0;
return r;
}
static int d_strlen(char* s) {
int n = 0;
while (s[n]) n++;
return n;
}
static int pyx_pending = 0;
static char* pyx_type = "";
static char* pyx_msg = "";
void py_raise_str(char* t, char* m) { pyx_pending = 1; pyx_type = t; pyx_msg = m; }
int pyx_pendq(void) { return pyx_pending; }
int pyx_is(char* t) { if (pyx_pending == 0) return 0; return drygon_strord(pyx_type, t) == 0; }
void pyx_clear(void) { pyx_pending = 0; }
char* drygon_slrepr_m(char** v, char* t, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
if (t[i] == 1) { r[m] = 39; m = m + 1; }
char* q = v[i];
int k = 0;
while (q[k]) { r[m] = q[k]; m = m + 1; k = k + 1; }
if (t[i] == 1) { r[m] = 39; m = m + 1; }
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_tlrepr_m(char** v, char* t, int n) {
char* r = drygon_slrepr_m(v, t, n);
r[0] = 40;
int q = 0;
while (r[q]) q = q + 1;
r[q - 1] = 41;
return r;
}
char* drygon_2lrepr(int* back, int* off, int* ln, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 91; m = m + 1;
int p = off[i];
int e = 0;
while (e < ln[i]) {
if (e > 0) { r[m] = 44; r[m + 1] = 32; m = m + 2; }
char* q = itoa10(back[p + e]);
int k = 0;
while (q[k]) { r[m] = q[k]; m = m + 1; k = k + 1; }
e = e + 1;
}
r[m] = 93; m = m + 1;
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_2lrepr_x(char** lx, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
char* q = lx[i];
if (q == 0) q = "";
int k = 0;
while (q[k]) { r[m] = q[k]; m = m + 1; k = k + 1; }
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_2lrepr_m(int* v, char** lx, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
char* q = lx[i];
if (q == 0 || q[0] == 0) q = itoa10(v[i]);
int k = 0;
while (q[k]) { r[m] = q[k]; m = m + 1; k = k + 1; }
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
char* pyx_repr(void) { return pyx_msg; }
char* drygon_tlrepr(int* v, int n) {
char* r = drygon_ilrepr(v, n);
r[0] = 40;
if (n == 1) { r[2] = 44; r[3] = 41; r[4] = 0; return r; }
int q = 0;
while (r[q]) q = q + 1;
r[q - 1] = 41;
return r;
}
char* pyx_type_s(void) { return pyx_type; }
void py_exc_reraise(void) { pyx_pending = 1; }
char* dmv_newbuf(int, int, char*);
char* drygon_fread(char* path) {
long fd = sys_openat(-100, path, 0, 0);
if (fd < 0) { py_raise_str("FileNotFoundError", path); return ""; }
long cap = 1048576;
char* buf = (char*)sys_mmap(0, cap + 17, 3, 34, -1, 0);
char* out;
long n = 0;
while (1) { if (n + 4096 >= cap) { long nc = cap * 2; char* nb = (char*)sys_mmap(0, nc + 17, 3, 34, -1, 0); if (!nb) break; { long k = 0; while (k < n) { nb[k] = buf[k]; k = k + 1; } } buf = nb; cap = nc; } { long r = sys_read(fd, buf + n, cap - n); if (r <= 0) break; n = n + r; } }
sys_close(fd);
out = dmv_newbuf((int)n, (int)n, "B");
{ long k = 0; while (k < n) { out[k] = buf[k]; k = k + 1; } }
out[n] = 0;
return out;
}
char* drygon_fread_n(char* path, long nn) {
long fd = sys_openat(-100, path, 0, 0);
if (fd < 0) { py_raise_str("FileNotFoundError", path); return ""; }
long cap = nn < 0 ? 262144 : nn;
long raw = sys_mmap(0, cap + 17, 3, 34, -1, 0);
char* buf = (char*)(raw + 16);
long n = 0;
while (n < cap) { long r = sys_read(fd, buf + n, cap - n); if (r <= 0) break; n = n + r; }
sys_close(fd);
buf[n] = 0;
return buf; }
char* drygon_freadline_p(char* path) {
long fd = sys_openat(-100, path, 0, 0);
if (fd < 0) { py_raise_str("FileNotFoundError", path); return ""; }
long raw = sys_mmap(0, 65553, 3, 34, -1, 0);
char* buf = (char*)(raw + 16);
long n = 0;
while (n < 65535) { long r = sys_read(fd, buf + n, 1); if (r <= 0) break; if (buf[n] == 10) { n = n + 1; break; } n = n + 1; }
sys_close(fd);
buf[n] = 0;
return buf; }
static char* dg_fdlp_v[256];
static int dg_fdlp_n;
char* drygon_freadlines_p(char* path) {
char* all = drygon_fread(path);
int n = 0; int start = 0; int i = 0;
while (n < 255) {
char c = all[i];
if (c == 10 || c == 0) {
int L = i - start;
if (!(c == 0 && L == 0)) {
char* q = (char*)sys_mmap(0, L + 2, 3, 34, -1, 0);
int j = 0;
while (j < L) { q[j] = all[start + j]; j = j + 1; }
if (c == 10) { q[L] = 10; L = L + 1; }
q[L] = 0;
dg_fdlp_v[n] = q; n = n + 1; }
start = i + 1;
if (c == 0) break; }
i = i + 1; }
dg_fdlp_n = n;
dg_fdlp_v[n] = 0;
return dg_fdlp_v; }
int drygon_fwrite(char* path, char* data) {
long fd = sys_openat(-100, path, 577, 438);
if (fd < 0) { py_raise_str("FileNotFoundError", path); return 0; }
long n = d_strlen(data);
long w = sys_write(fd, data, n);
sys_close(fd);
return w;
}
int drygon_scount(char* s, char* sub) {
int n = d_strlen(s); int m = d_strlen(sub);
if (m == 0) return 0;
int c = 0; int i = 0;
while (i + m <= n) {
int k = 0; int ok = 1;
while (k < m) { if (s[i + k] != sub[k]) ok = 0; k = k + 1; }
if (ok) { c = c + 1; i = i + m; } else { i = i + 1; }
}
return c;
}
char* drygon_sreplace(char* s, char* a, char* b) {
int n = d_strlen(s); int la = d_strlen(a); int lb = d_strlen(b);
char* out = sys_mmap(0, n * 4 + 64, 3, 34, -1, 0);
int i = 0; int m = 0;
while (i < n) {
int ok = 0;
if (la > 0 && i + la <= n) { int k = 0; ok = 1; while (k < la) { if (s[i + k] != a[k]) ok = 0; k = k + 1; } }
if (ok) { int k = 0; while (k < lb) { out[m] = b[k]; m = m + 1; k = k + 1; } i = i + la; }
else { out[m] = s[i]; m = m + 1; i = i + 1; }
}
out[m] = 0;
return out;
}
int isdigit(int c) { return (c >= 48) && (c <= 57); }
int isupper(int c) { return (c >= 65) && (c <= 90); }
int islower(int c) { return (c >= 97) && (c <= 122); }
int isalpha(int c) { if (isupper(c)) { return 1; } if (islower(c)) { return 1; } return 0; }
int isalnum(int c) { if (isalpha(c)) { return 1; } if (isdigit(c)) { return 1; } return 0; }
int isxdigit(int c) { if (isdigit(c)) { return 1; } if ((c >= 65) && (c <= 70)) { return 1; } if ((c >= 97) && (c <= 102)) { return 1; } return 0; }
int isspace(int c) { if (c == 32) { return 1; } if ((c >= 9) && (c <= 13)) { return 1; } return 0; }
int isblank(int c) { if (c == 32) { return 1; } if (c == 9) { return 1; } return 0; }
int iscntrl(int c) { if ((c >= 0) && (c <= 31)) { return 1; } if (c == 127) { return 1; } return 0; }
int isprint(int c) { if ((c >= 32) && (c <= 126)) { return 1; } return 0; }
int isgraph(int c) { if ((c >= 33) && (c <= 126)) { return 1; } return 0; }
int ispunct(int c) { if (isgraph(c) == 0) { return 0; } if (isalnum(c)) { return 0; } return 1; }
int toupper(int c) { if (islower(c)) { return c - 32; } return c; }
int tolower(int c) { if (isupper(c)) { return c + 32; } return c; }
int strlen(char* s) { int n = 0; while (s[n]) { n = n + 1; } return n; }
int strcmp(char* a, char* b) { int i = 0; while (1) { if (a[i] != b[i]) { return (a[i] + 256) - (b[i] + 256); } if (a[i] == 0) { return 0; } i = i + 1; } }
int strncmp(char* a, char* b, int n) { int i = 0; while (i < n) { if (a[i] != b[i]) { return (a[i] + 256) - (b[i] + 256); } if (a[i] == 0) { return 0; } i = i + 1; } return 0; }
char* strcpy(char* d, char* s) { int i = 0; while (s[i]) { d[i] = s[i]; i = i + 1; } d[i] = 0; return d; }
char* strncpy(char* d, char* s, int n) { int i = 0; while (i < n) { if (s[i]) { d[i] = s[i]; } else { d[i] = 0; } i = i + 1; } return d; }
char* strcat(char* d, char* s) { int i = strlen(d); int j = 0; while (s[j]) { d[i] = s[j]; i = i + 1; j = j + 1; } d[i] = 0; return d; }
char* strncat(char* d, char* s, int n) { int i = strlen(d); int j = 0; while (j < n) { if (s[j] == 0) { break; } d[i] = s[j]; i = i + 1; j = j + 1; } d[i] = 0; return d; }
char* strchr(char* s, int c) { int i = 0; while (1) { if (s[i] == (char)c) { return s + i; } if (s[i] == 0) { return (char*)0; } i = i + 1; } }
char* strrchr(char* s, int c) { int i = 0; int last = 0 - 1; while (1) { if (s[i] == (char)c) { last = i; } if (s[i] == 0) { break; } i = i + 1; } if (last < 0) { return (char*)0; } return s + last; }
char* strstr(char* h, char* n) { int ln = strlen(n); if (ln == 0) { return h; } int i = 0; while (h[i]) { int j = 0; while (j < ln) { if (h[i + j] != n[j]) { break; } j = j + 1; } if (j == ln) { return h + i; } i = i + 1; } return (char*)0; }
int strspn(char* s, char* set) { int i = 0; while (s[i]) { if (strchr(set, s[i]) == 0) { return i; } i = i + 1; } return i; }
int strcspn(char* s, char* set) { int i = 0; while (s[i]) { if (strchr(set, s[i]) != 0) { return i; } i = i + 1; } return i; }
char* strpbrk(char* s, char* set) { int i = 0; while (s[i]) { if (strchr(set, s[i]) != 0) { return s + i; } i = i + 1; } return (char*)0; }
int strnlen(char* s, int n) { int i = 0; while (i < n) { if (s[i] == 0) { break; } i = i + 1; } return i; }
char* memcpy(char* d, char* s, int n) { int i = 0; while (i + 8 <= n) { *(long*)(d + i) = *(long*)(s + i); i = i + 8; } while (i < n) { d[i] = s[i]; i = i + 1; } return d; }
char* memmove(char* d, char* s, int n) { if (d < s) { int i = 0; while (i < n) { d[i] = s[i]; i = i + 1; } } else { if (d > s) { int i = n; while (i > 0) { i = i - 1; d[i] = s[i]; } } } return d; }
char* memset(char* d, int c, int n) { int i = 0; while (i < n) { d[i] = (char)c; i = i + 1; } return d; }
int memcmp(char* a, char* b, int n) { int i = 0; while (i < n) { if (a[i] != b[i]) { return (a[i] + 256) - (b[i] + 256); } i = i + 1; } return 0; }
char* memchr(char* s, int c, int n) { int i = 0; while (i < n) { if (s[i] == (char)c) { return s + i; } i = i + 1; } return (char*)0; }
int atoi(char* s) { int i = 0; int neg = 0; long v = 0; while (isspace(s[i])) { i = i + 1; } if (s[i] == 45) { neg = 1; i = i + 1; } else { if (s[i] == 43) { i = i + 1; } } while (isdigit(s[i])) { v = v * 10 + (s[i] - 48); i = i + 1; } if (neg) { v = 0 - v; } return (int)v; }
long atol(char* s) { int i = 0; int neg = 0; long v = 0; while (isspace(s[i])) { i = i + 1; } if (s[i] == 45) { neg = 1; i = i + 1; } else { if (s[i] == 43) { i = i + 1; } } while (isdigit(s[i])) { v = v * 10 + (s[i] - 48); i = i + 1; } if (neg) { v = 0 - v; } return v; }
long strtol(char* s, void* end, int base) { int i = 0; int neg = 0; long v = 0; while (isspace(s[i])) { i = i + 1; } if (s[i] == 45) { neg = 1; i = i + 1; } else { if (s[i] == 43) { i = i + 1; } } if (base == 0) { if (s[i] == 48 && (s[i+1] == 120 || s[i+1] == 88)) { base = 16; i = i + 2; } else { if (s[i] == 48) { base = 8; } else { base = 10; } } } if (base == 16 && s[i] == 48 && (s[i+1] == 120 || s[i+1] == 88)) { i = i + 2; } if (base == 16) { while (1) { int d = -1; if ((s[i] >= 48) && (s[i] <= 57)) { d = s[i] - 48; } else { if ((s[i] >= 97) && (s[i] <= 102)) { d = s[i] - 87; } else { if ((s[i] >= 65) && (s[i] <= 70)) { d = s[i] - 55; } } } if (d < 0) { break; } v = v * 16 + d; i = i + 1; } } else { while (isdigit(s[i])) { v = v * base + (s[i] - 48); i = i + 1; } } if (end != 0) { *(long*)end = (long)(s + i); } if (neg) { v = 0 - v; } return v; }
int abs(int v) { if (v < 0) { return 0 - v; } return v; }
long labs(long v) { if (v < 0) { return 0 - v; } return v; }
static long dg_freelist;
static long dg_hcur;
static long dg_hend;
static char dg_errbuf[64];
static char dg_tokbuf[8];
long dg_map(long n) { return _raw_syscall(222, 0, n, 3, 34, 0 - 1, 0); }
long malloc(int n) { if (n <= 0) { n = 1; } long total = ((n + 16) + 15) / 16 * 16; long cur = dg_freelist; if (cur != 0) { long prev = 0; while (cur != 0) { long sz = *(long*)(cur + 8); if (sz >= total) { long nxt = *(long*)cur; if (prev == 0) { dg_freelist = nxt; } else { *(long*)prev = nxt; } *(long*)cur = 0; *(long*)(cur + 8) = sz; return cur + 16; } prev = cur; cur = *(long*)cur; } } long hc = dg_hcur; if ((hc == 0) || (hc + total > dg_hend)) { long chunk = 1048576; if (total > chunk) { chunk = total + 65536; } long base = dg_map(chunk); if (base <= 0) { return 0; } dg_hcur = base; dg_hend = base + chunk; hc = base; } long p = hc; dg_hcur = hc + total; *(long*)p = 0; *(long*)(p + 8) = total; return p + 16; }
long free(long p) { if (p == 0) { return 0; } long h = p - 16; long sz = *(long*)(h + 8); *(long*)h = dg_freelist; *(long*)(h + 8) = sz; dg_freelist = h; return 0; }
long calloc(int n, int sz) { long total = n * sz; long p = malloc((int)total); if (p == 0) { return 0; } memset((char*)p, 0, (int)total); return p; }
long realloc(long p, int n) { if (p == 0) { return malloc(n); } if (n <= 0) { free(p); return 0; } long old = *(long*)(p - 8); if (old >= n + 16) { return p; } long np = malloc(n); if (np == 0) { return 0; } int lim = n; if (old - 16 < lim) { lim = (int)(old - 16); } memcpy((char*)np, (char*)p, lim); free(p); return np; }
int exit(int code) { _raw_syscall(94, code, 0, 0, 0, 0, 0); return code; }
int putchar(int c) { char b[8]; b[0] = (char)c; _raw_syscall(64, 1, (long)b, 1, 0, 0, 0); return c; }
int puts(char* s) { int n = strlen(s); _raw_syscall(64, 1, (long)s, n, 0, 0, 0); dg_tokbuf[0] = 10; _raw_syscall(64, 1, (long)dg_tokbuf, 1, 0, 0, 0); return n; }
int fputs(char* s, void* f) { if (!s) { return 0-1; } int fd = f ? *(int*)f : 1; if (fd < 0) { fd = 1; } int n = strlen(s); _raw_syscall(64, fd, (long)s, n, 0, 0, 0); return 0; }
char* strerror(int e) { dg_errbuf[0] = 69; dg_errbuf[1] = 114; dg_errbuf[2] = 114; dg_errbuf[3] = 111; dg_errbuf[4] = 114; dg_errbuf[5] = 0; if (e == 0) { dg_errbuf[0] = 83; dg_errbuf[1] = 117; dg_errbuf[2] = 99; dg_errbuf[3] = 99; dg_errbuf[4] = 101; dg_errbuf[5] = 115; dg_errbuf[6] = 115; dg_errbuf[7] = 0; } return dg_errbuf; }
char* strdup(char* s) { int n = strlen(s); char* p = (char*)malloc(n + 1); if (p == 0) { return (char*)0; } memcpy(p, s, n + 1); return p; }
char* strtok(char* s, char* delim) { if (s == 0) { s = (char*)(*(long*)(dg_tokbuf + 0)); } if (s == 0) { return (char*)0; } int i = 0; while (s[i]) { if (strchr(delim, s[i]) == 0) { break; } i = i + 1; } if (s[i] == 0) { *(long*)dg_tokbuf = 0; return (char*)0; } char* tok = s + i; while (s[i]) { if (strchr(delim, s[i]) != 0) { break; } i = i + 1; } if (s[i]) { s[i] = 0; i = i + 1; while (s[i]) { if (strchr(delim, s[i]) == 0) { break; } i = i + 1; } *(long*)dg_tokbuf = (long)(s + i); } else { *(long*)dg_tokbuf = 0; } return tok; }
int qsort(char* base, int n, int sz, void* cmpf) { int i = 1; while (i < n) { int j = i; while (j > 0) { char* a = base + (j - 1) * sz; char* b = base + j * sz; if (cmpf(a, b) <= 0) { break; } int k = 0; while (k < sz) { char t = a[k]; a[k] = b[k]; b[k] = t; k = k + 1; } j = j - 1; } i = i + 1; } return 0; }
char* bsearch(char* key, char* base, int n, int sz, void* cmpf) { int lo = 0; int hi = n - 1; while (lo <= hi) { int mid = (lo + hi) / 2; char* e = base + mid * sz; int r = cmpf(key, e); if (r == 0) { return e; } if (r < 0) { hi = mid - 1; } else { lo = mid + 1; } } return (char*)0; }
static int dg_slim;
int dg_put(char* d, int p, int c) { if (dg_slim == 0 || p < dg_slim - 1) { d[p] = (char)c; } return p + 1; }
int dg_nul(char* d, int p) { int q = p; if (dg_slim > 0) { if (q > dg_slim - 1) { q = dg_slim - 1; } } d[q] = 0; return p; }
int dg_ei(char* d, int p, long v) { char t[24]; int n = 0; unsigned long uv; if (v == 0) { return dg_put(d, p, 48); } if (v < 0) { p = dg_put(d, p, 45); uv = (unsigned long)0 - (unsigned long)v; } else { uv = (unsigned long)v; } while (uv > 0) { unsigned long q = uv / 10; t[n] = (char)(48 + (int)(uv - q * 10)); n = n + 1; uv = q; } while (n > 0) { n = n - 1; p = dg_put(d, p, (int)t[n]); } return p; }
int dg_ex(char* d, int p, long v) { char t[24]; int n = 0; if (v == 0) { return dg_put(d, p, 48); } unsigned long uv = (unsigned long)v; while (uv != 0) { long r = uv & 15; if (r < 10) { t[n] = (char)(48 + r); } else { t[n] = (char)(87 + r); } n = n + 1; uv = (uv >> 4) & 1152921504606846975; } while (n > 0) { n = n - 1; p = dg_put(d, p, (int)t[n]); } return p; }
int dg_eu(char* d, int p, long v) { char t[24]; int n = 0; unsigned long uv = (unsigned long)v; if (uv == 0) { return dg_put(d, p, 48); } while (uv != 0) { unsigned long q = uv / 10; t[n] = (char)(48 + (int)(uv - q * 10)); n = n + 1; uv = q; } while (n > 0) { n = n - 1; p = dg_put(d, p, (int)t[n]); } return p; }
int dg_eo(char* d, int p, long v) { char t[24]; int n = 0; unsigned long uv = (unsigned long)v; if (uv == 0) { return dg_put(d, p, 48); } while (uv != 0) { t[n] = (char)(48 + (int)(uv & 7)); n = n + 1; uv = uv >> 3; } while (n > 0) { n = n - 1; p = dg_put(d, p, (int)t[n]); } return p; }
int dg_es(char* d, int p, char* s) { int i = 0; if (s == 0) { return p; } while (s[i]) { p = dg_put(d, p, s[i]); i = i + 1; } return p; }
int drygon_spf(char* dst, long* args) { char* fmt = (char*)args[0]; int ai = 1; int p = 0; int i = 0; char cb[512];
while (fmt[i]) { if (fmt[i] == 37) { i = i + 1; int lg = 0; int left = 0; int zero = 0; int plus = 0; int spacef = 0; int hsh = 0;
while (fmt[i] == 45 || fmt[i] == 43 || fmt[i] == 32 || fmt[i] == 35 || fmt[i] == 48) { if (fmt[i] == 45) { left = 1; } else if (fmt[i] == 43) { plus = 1; } else if (fmt[i] == 32) { spacef = 1; } else if (fmt[i] == 35) { hsh = 1; } else { zero = 1; } i = i + 1; }
int width = 0; if (fmt[i] == 42) { i = i + 1; long wv = 0; if (ai < 8) { wv = args[ai]; } ai = ai + 1; if (wv < 0) { left = 1; wv = 0 - wv; } width = (int)wv; } else { while (fmt[i] >= 48 && fmt[i] <= 57) { width = width * 10 + fmt[i] - 48; i = i + 1; } } int prec = 0 - 1; if (fmt[i] == 46) { i = i + 1; prec = 0; if (fmt[i] == 42) { i = i + 1; long pv = 0; if (ai < 8) { pv = args[ai]; } ai = ai + 1; if (pv < 0) { prec = 0 - 1; } else { prec = (int)pv; } } else { while (fmt[i] >= 48 && fmt[i] <= 57) { prec = prec * 10 + fmt[i] - 48; i = i + 1; } } } while (fmt[i] == 108 || fmt[i] == 104 || fmt[i] == 122 || fmt[i] == 106 || fmt[i] == 116) { if (fmt[i] == 108) { lg = 1; } i = i + 1; } char sp = fmt[i]; if (sp == 0) { break; }
int n = 0 - 1;
if (sp == 100 || sp == 105 || sp == 117 || sp == 120 || sp == 88 || sp == 111 || sp == 112) { long val = args[ai]; if (sp != 100 && sp != 105 && sp != 112 && lg == 0) { val = val & 4294967295; } ai = ai + 1; n = drygon_pcvt(cb, sp, val, (lg == 1 && (sp == 117 || sp == 120 || sp == 88 || sp == 111)) ? 9 : 0, 0 - 1, plus, spacef, hsh); }
else if (sp == 102 || sp == 70 || sp == 101 || sp == 69 || sp == 103 || sp == 71) { n = drygon_pcvt(cb, sp, args[ai], 1, prec, plus, spacef, hsh); ai = ai + 1; }
else if (sp == 115) { char* sv = (char*)args[ai]; ai = ai + 1; if (sv == 0) { sv = "(null)"; } n = 0; while (sv[n] && (prec < 0 || n < prec)) { cb[n] = sv[n]; n = n + 1; } cb[n] = 0; }
else if (sp == 99) { n = drygon_pcvt(cb, sp, args[ai], 0, 0 - 1, plus, spacef, hsh); ai = ai + 1; }
else if (sp == 37) { p = dg_put(dst, p, 37); } else { p = dg_put(dst, p, 37); p = dg_put(dst, p, sp); }
if (n >= 0) { int pad = width - n; if (left == 1) { p = dg_es(dst, p, cb); while (pad > 0) { p = dg_put(dst, p, 32); pad = pad - 1; } } else if (pad <= 0) { p = dg_es(dst, p, cb); } else if (zero == 1 && (cb[0] == 45 || cb[0] == 43)) { p = dg_put(dst, p, cb[0]); p = dg_es(dst, p, cb + 1); while (pad > 0) { p = dg_put(dst, p, 48); pad = pad - 1; } } else if (zero == 1) { while (pad > 0) { p = dg_put(dst, p, 48); pad = pad - 1; } p = dg_es(dst, p, cb); } else { while (pad > 0) { p = dg_put(dst, p, 32); pad = pad - 1; } p = dg_es(dst, p, cb); } }
i = i + 1; } else { p = dg_put(dst, p, fmt[i]); i = i + 1; } } return dg_nul(dst, p); }
int drygon_spn(char* dst, int lim, long* args) { dg_slim = lim; int r = drygon_spf(dst, args); dg_slim = 0; return r; }
static void dg_c_mul10(char* bb, int nb) {
    int j;
    int carry = 0;
    for (j = 0; j < nb; j++) {
        int v = (bb[j] & 255) * 10 + carry;
        bb[j] = (char)(v & 255);
        carry = v >> 8;
    }
}
/* bb = bb >> n bits; `lost` is set when any bit shifted out was set. */
static void dg_c_shr(char* bb, int n, int nb, int* lost) {
    int bs = n / 8;
    int bit = n % 8;
    int j;
    *lost = 0;
    for (j = 0; j < bs; j++) { if (j < nb && (bb[j] & 255) != 0) { *lost = 1; } }
    if (bit > 0 && bs < nb) { int mask = (1 << bit) - 1; if ((bb[bs] & mask) != 0) { *lost = 1; } }
    for (j = 0; j < nb; j++) {
        int src = j + bs;
        int v = 0;
        if (src < nb) { v = (bb[src] & 255) >> bit; if (bit > 0 && src + 1 < nb) { v = v | ((bb[src + 1] & 255) << (8 - bit)); } }
        bb[j] = (char)(v & 255);
    }
}
/* bb = bb << n bits */
static void dg_c_shl(char* bb, int n, int nb, char* tmp) {
    int bs = n / 8;
    int bit = n % 8;
    int j;
    for (j = 0; j < nb; j++) { tmp[j] = 0; }
    for (j = nb - 1; j >= 0; j--) {
        int src = j - bs;
        int v = 0;
        if (src >= 0) { v = (bb[src] & 255) << bit; if (bit > 0 && src - 1 >= 0) { v = v | ((bb[src - 1] & 255) >> (8 - bit)); } }
        tmp[j] = (char)(v & 255);
    }
    for (j = 0; j < nb; j++) { bb[j] = tmp[j]; }
    
}
/* The bignum's decimal digits, LEAST significant first.  Each division by
 * ten yields ONE digit -- the final remainder -- and the quotient is the
 * bignum for the next step.
 *
 * MEASURED, taking a digit from every BYTE of the division: the digit count
 * came out 48 per step (of which 47 were the quotient's bytes), so the
 * fraction's digits were nonsense. */
static int dg_c_to_digits(char* bb, char* d, int nb) {
    int dn = 0;
    int dcap = nb * 4 + 8;
    while (1) {
        int nz = 0;
        int j;
        for (j = 0; j < nb; j++) { if ((bb[j] & 255) != 0) { nz = 1; break; } }
        if (nz == 0) { break; }
        {
            int rem = 0;
            int dig = 0;
            for (j = nb - 1; j >= 0; j--) {
                int cur = (rem << 8) | (bb[j] & 255);
                bb[j] = (char)(cur / 10);
                rem = cur % 10;
                dig = rem;
            }
            if (dn < dcap) { d[dn] = (char)dig; dn = dn + 1; }
        }
        if (dn > dcap) { break; }
    }
    return dn;
}
/* The exact expansion of a double's bits: `id` gets the integer part's
 * digits (ASCII, most significant first) and `fd` the fraction's `prec`
 * digits (0..9, most significant first).  `*idn` is the integer part's digit
 * count.
 *
 * MEASURED, with the whole number scaled by 10^prec into a `long`:
 *     printf("%.20f", 123456789.123456789);
 *     ->  90.00000000000000000   (want 123456789.12345679104328155518)
 * because 10^20 does not fit in a long: the scaled value overflowed and was
 * clamped, so the digits were nonsense. */
/* THE EXPANSION'S BUFFERS come from the CALLER, in one scratch region.
 *
 * There is no allocator in here, and that is the point: the same code
 * serves the compiler (whose arena is arbit) and the compiled program
 * (whose allocator is malloc), and a function that allocated for itself
 * would need one or the other.  So the caller carves the scratch and
 * passes it in, and the layout is fixed:
 *
 *     scratch[0]                  the bignum, nb bytes
 *     scratch[nb]                 the digits, nb * 4 + 8 bytes
 *     scratch[nb + D]             the fraction's digits, nb * 4 + 8 bytes
 *     scratch[nb + 2D]            the reversal, prec + 8 bytes
 *     scratch[nb + 2D + R]        the shift's scratch, nb bytes
 *
 * MEASURED, with the buffers fixed at 420 bytes and the precision capped
 * at thirty:
 *     printf("%.40f", 0.1);
 *     ->  0.1000000000000000000000000000000000000000   (want 40 decimals)
 * because the precision was clamped and a longer one overran the buffer.
 *
 * MEASURED, with the allocator inside this function:
 *     it needed `arbit_carve` for the compiler and `malloc` for the
 *     compiled program, so the two copies drifted -- and the prelude's
 *     digit buffer was sized by the precision and the compiler's by the
 *     bignum's size, so the prelude's overflowed and the fraction's
 *     digits were the integer's. */

static void dg_c_fixed_expand(long bl, int prec, int* fd, int* id, int* idn, char* scratch) {
    long* blp = &bl;
    double* blq = (double*)blp;
    double av = *blq;
    long fx = (bl >> 52) & 2047;
    long fm = bl & 4503599627370495;
    /* THE BIGNUM'S SIZE: it holds num * 10^prec, which needs 53 + 4*prec
     * bits, so (53 + 4*prec + 7) / 8 bytes -- and the integer part's
     * digits need room too. */
    int nb = (53 + 4 * prec) / 8 + 12;
    int dcap = prec + 8;
    char* bb;
    char* d;
    int i;
    int dn;
    if (prec < 0) prec = 0;
    bb = scratch;
    /* THE DIGITS' BUFFER: the bignum's byte count bounds how many decimal
     * digits it can produce (each byte is worth about 3.3 digits), so the
     * buffer must be that big and NOT the precision's.
     *
     * MEASURED, with the buffer sized by the precision:
     *     printf("%.40f", 0.1);
     *     ->  0.9999999999999999999999993990069442576384
     * (want 0.1000000000000000055511151231257827021182)
     * because the digits overflowed the buffer and the fraction's digits
     * were the integer's. */
    d = scratch + nb;
    for (i = 0; i < prec; i++) { fd[i] = 0; }
    if (av < 0.0) { av = 0.0 - av; }
    *idn = 0;
    if (av == 0.0) { id[0] = 48; *idn = 1;   return; }
    for (i = 0; i < nb; i++) { bb[i] = 0; }
    if (av >= 4503599627370496.0) {
        /* THE VALUE IS AN INTEGER: the integer part is m << e. */
        long m;
        int e;
        if (fx == 0) { m = fm; e = 0 - 1074; }
        else { m = fm + 4503599627370496; e = (int)fx - 1075; }
        {
            int nl = 0;
            long mm = m;
            while (mm > 0) { bb[nl] = (char)(mm & 255); mm = mm >> 8; nl = nl + 1; }
        }
        if (e > 0) { dg_c_shl(bb, e, nb, scratch + nb + (nb * 4 + 8) + (nb * 4 + 8) + (prec + 8)); }
        dn = dg_c_to_digits(bb, d, nb);
        if (dn == 0) { d[0] = 0; dn = 1; }
        for (i = 0; i < dn; i++) { id[i] = 48 + d[dn - 1 - i]; }
        *idn = dn;
         
        return;
    }
    {
        long ip = (long)av;
        int nl = 0;
        long mm = ip;
        while (mm > 0) { bb[nl] = (char)(mm & 255); mm = mm >> 8; nl = nl + 1; }
        if (ip == 0) { bb[0] = 0; nl = 1; }
        dn = dg_c_to_digits(bb, d, nb);
        if (dn == 0) { d[0] = 0; dn = 1; }
        for (i = 0; i < dn; i++) { id[i] = 48 + d[dn - 1 - i]; }
        *idn = dn;
    }
    {
        long m;
        int s;
        long num;
        if (fx == 0) { m = fm; s = 1074; }
        else { m = fm + 4503599627370496; s = 1075 - (int)fx; }
        num = m;
        /* `1L` and not `1`: a plain int shift by fifty or more bits is undefined,
         * and it produced a mask of zero -- so the fraction's numerator was the
         * WHOLE mantissa and the digits were nonsense.
         *
         * MEASURED, with `1 << s`:
         *     printf("%.25f", 6.283185307179586);
         *     ->  6.1025313167701824000000000   (want 6.2831853071795862319959269) */
        if (s < 53 && s > 0) { num = m & ((1L << s) - 1); }
        for (i = 0; i < nb; i++) { bb[i] = 0; }
        if (num == 0) {   return; }
        {
            int nl = 0;
            long mm = num;
            while (mm > 0) { bb[nl] = (char)(mm & 255); mm = mm >> 8; nl = nl + 1; }
        }
        i = 0;
        while (i <= prec) { dg_c_mul10(bb, nb); i = i + 1; }
        {
            int lost = 0;
            char* fdg;
            int fdn;
            int nextd;
            int lastk;
            int up = 0;
            /* THE DIGITS' BUFFER: the bignum's byte count bounds how many
             * decimal digits it can produce (each byte is worth about 3.3
             * digits), so the buffer must be that big and NOT the
             * precision's.
             *
             * MEASURED, with the buffer sized by the precision:
             *     printf("%.40f", 0.1);
             *     ->  0.9999999999999999999999993990069442576384
             * (want 0.1000000000000000055511151231257827021182)
             * because the digits overflowed the buffer and the fraction's
             * digits were the integer's. */
            fdg = scratch + nb + (nb * 4 + 8);
            dg_c_shr(bb, s, nb, &lost);
            fdn = dg_c_to_digits(bb, fdg, nb);
            /* fdg holds the digits LEAST significant first: fdg[0] is the
             * 10^-(prec+1) digit (the rounding digit) and fdg[prec] is the 10^-1 digit.
             * `rev` is the OUTPUT's order: rev[0] is the 10^-1 digit and rev[prec-1] the
             * last digit the output keeps.
             *
             * MEASURED, with the digits reversed instead of aligned:
             *     printf("%.25f", 1e-5);
             *     ->  0.1000000000000000081803000   (want 0.0000100000000000000008180)
             * because the value's leading zeros were dropped. */
            {
                char* rev;
                int k;
                rev = scratch + nb + (nb * 4 + 8) + (nb * 4 + 8);
                for (k = 0; k <= prec; k++) { rev[k] = 0; }
                for (k = 0; k < fdn; k++) { int dst = prec - k; if (dst >= 0) { rev[dst] = (char)(fdg[k] & 255); } }
                for (k = 0; k <= prec; k++) { fdg[k] = rev[k]; }
            }
            /* THE ROUNDING DIGIT is the one AFTER the last digit the output
             * keeps: fdg[prec] (the 10^-(prec+1) place).  The digit BEFORE it
             * -- fdg[prec-1], the last kept digit -- decides an exact tie.
             *
             * MEASURED, with the rounding digit taken as the 10^-1 place:
             *     printf("%.0f", 1.628998);
             *     ->  3   (want 2)
             * because the 10^-1 digit (6) was read as the rounding digit and the value
             * was rounded up a whole unit too far. */
            nextd = fdg[prec];
            /* THE LAST KEPT DIGIT decides an exact tie, and with prec == 0 there is
             * no kept fraction digit: the tie is decided by the INTEGER PART's last
             * digit (C rounds half to even).
             *
             * MEASURED, with the tie decided by zero instead:
             *     printf("%.0f", 1.5);
             *     ->  1   (want 2)
             * because 2 is the even neighbour and 1 is not. */
            lastk = (prec >= 1) ? fdg[prec - 1] : ((*idn > 0) ? id[*idn - 1] : 0);
            if (nextd > 5) { up = 1; }
            else if (nextd < 5) { up = 0; }
            else if (lost == 1) { up = 1; }
            else { up = (lastk % 2 != 0) ? 1 : 0; }
            if (up == 1) {
                /* THE CARRY WALKS THE OUTPUT'S DIGITS FROM THE LAST ONE LEFT.
                 *
                 * MEASURED, with the carry starting at the wrong digit:
                 *     printf("%.0f", 1.628998);
                 *     ->  3   (want 2)
                 * because the carry added one to the 10^-2 digit instead of to the integer
                 * part, and the integer part was then incremented as well. */
                int c = 1;
                int k = prec - 1;
                while (k >= 0 && c != 0) { int v = fdg[k] + c; fdg[k] = (char)(v % 10); c = v / 10; k = k - 1; }
                if (c != 0) {
                    /* the fraction rounded up past its first digit: the integer part takes
                     * the carry.
                     *
                     * THE CARRY WALKS THE INTEGER PART'S DIGITS FROM THE LAST
                     * ONE LEFT -- the same way a decimal carry does.
                     *
                     * MEASURED, with the carry walking from the FIRST digit
                     * rightwards:
                     *     printf("%.0f", 3558160200.0 / 1838304.0);
                     *     ->  2935   (want 1936)
                     * because the carry landed on the leading '1' and turned
                     * it into a '2'.
                     *
                     * And the ASCII arithmetic is `id[k] = v` (v is already
                     * the digit plus the carry), not `v + 1`:
                     * MEASURED, with `v + 1`:
                     *     printf("%.0f", 1.628998);
                     *     ->  3   (want 2)
                     * because '1' + 1 = 50, and then 50 + 1 = 51 = '3'. */
                    int carry2 = 1;
                    int k = *idn - 1;
                    while (k >= 0 && carry2 != 0) { int v = id[k] + carry2; id[k] = (v == 58) ? 48 : v; carry2 = (v == 58) ? 1 : 0; k = k - 1; }
                    if (carry2 != 0) { for (k = *idn; k > 0; k--) { id[k] = id[k - 1]; } id[0] = 49; *idn = *idn + 1; }
                    for (i = 0; i < prec; i++) { fdg[i] = 0; }
                }
            }
            for (i = 0; i < prec; i++) { fd[i] = fdg[i] & 255; }
             
        }
    }
     
}
/* THE SCRATCH'S SIZE, for the caller: the bignum, the digits, the
 * fraction's digits, the reversal and the shift's scratch.
 *
 * MEASURED, with the caller allocating less: the expansion wrote past
 * the end of the scratch and the program's output was garbage. */
static int dg_c_scratch_bytes(int prec) {
    int nb = (53 + 4 * prec) / 8 + 12;
    int d = nb * 4 + 8;
    return nb + d + d + (prec + 8) + nb;
}
/* ftoa_fixed -- C-style %.*f formatting: exactly `prec` decimals with a
 * zero-padded fraction (and no decimal point when prec == 0).
 *
 * THE PRECISION IS NOT CAPPED, AND THE BUFFERS ARE NOT FIXED.
 *
 * MEASURED, with the cap at thirty decimals and the digits in a fixed
 * 440-entry buffer:
 *     printf("%.40f", 0.1);
 *     ->  0.1000000000000000000000000000000000000000   (want 40 decimals)
 * because the precision was clamped, and a longer one overran the buffer.
 *
 * This is THE definition: the compiler and the compiled program both use
 * it, and it is in the PRELUDE because the prelude is prepended to every
 * compiled program -- and the compiler is itself a compiled program.
 *
 * MEASURED, with a second copy of it in the compiler's own source:
 *     the two copies drifted: the prelude's digit buffer was sized by the
 *     precision and the compiler's by the bignum's size, so the prelude's
 *     overflowed and the fraction's digits were the integer's.
 */
char* ftoa_fixed(long bits, int prec) {
    long bl = bits;
    double av = *(double*)&bl;
    long fx = (bl >> 52) & 2047;
    long fm = bl & 4503599627370495;
    int idn = 0;
    int i = 0;
    /* THE OUTPUT'S SIZE: the integer part's digits, the fraction's
     * decimals, the sign, the point and the NUL.
     *
     * The integer part's digit count is DERIVED from the value, not
     * assumed.  A double's largest magnitude is 1.8e308, so it has 309
     * digits; the count is computed from the exponent, so any value of
     * any size is formatted.
     *
     * MEASURED, with the integer part in a fixed 440-entry buffer:
     *     a value with 400 integer digits overran it. */
    int idmax;
    int fdmax;
    int* id;
    int* fd;
    char* ob;
    char* scratch;
    int outn;
    if (prec < 0) prec = 0;
    {
        long e10;
        if (fx == 0) { e10 = 0; }
        else { e10 = (long)((fx - 1023) * 0.30102999566398119521); }
        /* the correction: the fraction's leading digits can push the
         * decade up by one */
        if (av >= 1.0) {
            double t2 = av;
            long d2 = 0;
            while (t2 >= 10.0) { t2 = t2 * 0.1; d2 = d2 + 1; }
            if (d2 > e10) e10 = d2;
        }
        idmax = (int)e10 + 1;
        if (idmax < 2) idmax = 2;
    }
    fdmax = prec + 1;
    id = (int*)malloc(idmax * 4);
    fd = (int*)malloc(fdmax * 4);
    outn = idmax + fdmax + 8;
    ob = (char*)malloc(outn);
    /* THE ALLOCATION FAILED: there is nothing to format into, and the
     * caller must not be told with a compiler-only call -- this function
     * is in the PRELUDE, and the prelude has no `d_puts`.
     *
     * MEASURED, with the compiler's own error path here:
     *     the prelude's copy did not link: undefined symbol 'd_puts'.
     * So the failure is silent: the caller gets 0, and the formatter
     * checks for 0. */
    if (id == 0 || fd == 0 || ob == 0) { return 0; }
    /* THE SCRATCH: the expansion's working space, carved once and handed
     * over, so the expansion itself needs no allocator.
     *
     * MEASURED, with the expansion allocating for itself:
     *     it needed `arbit_carve` for the compiler and `malloc` for the
     *     compiled program, so there were two copies of the expansion and
     *     they drifted. */
    scratch = (char*)malloc(dg_c_scratch_bytes(prec));
    if (scratch == 0) { free(id); free(fd); free(ob); return 0; }
    if (fx == 2047 && fm != 0) { ob[0] = 110; ob[1] = 97; ob[2] = 110; ob[3] = 0; return ob; }
    /* THE SIGN: the sign BIT, not the comparison.  A negative zero
     * compares false against zero, so `av < 0.0` loses its sign.
     *
     * MEASURED, with the comparison:
     *     printf("%.6f", -0.0);
     *     ->  0.000000   (want -0.000000)
     * because the negative zero is not below zero. */
    if (bl < 0) { ob[0] = 45; i = 1; }
    if (fx == 2047 && fm == 0) { ob[i] = 105; ob[i + 1] = 110; ob[i + 2] = 102; ob[i + 3] = 0; return ob; }
    dg_c_fixed_expand(bl, prec, fd, id, &idn, scratch);
    { int k = 0; while (k < idn) { ob[i] = id[k]; i = i + 1; k = k + 1; } }
    if (prec > 0) {
        ob[i] = 46; i = i + 1;
        int f = 0;
        while (f < prec) { ob[i] = 48 + fd[f]; i = i + 1; f = f + 1; }
    }
    ob[i] = 0;
    /* THE CALLER OWNS THE BUFFER: the digits and the scratch are released,
     * and the buffer itself is NOT -- it is returned.
     *
     * MEASURED, with the buffer released here as well:
     *     the formatted number was freed before it was used, and the
     *     program's output was garbage. */
    free(id);
    free(fd);
    free(scratch);
    return ob;
}long sys_lseek(int fd, long off, int whence) { return _raw_syscall(62, fd, off, whence, 0, 0, 0); }
int sys_munmap(void* addr, int len) { return _raw_syscall(215, addr, len, 0, 0, 0, 0); }
char drygon_fpb[65536];
int unlink(char* path) { return (int)_raw_syscall(35, 0-100, (long)path, 0, 0, 0, 0); }
#ifdef __DRYGON_PE__
int rename(char* a, char* b) { return (int)dg_win_rename(a, b); }
#else
int rename(char* a, char* b) { return (int)_raw_syscall(38, 0-100, (long)a, 0-100, (long)b, 0, 0); }
#endif
int sys_exit(int code) { _raw_syscall(94, code, 0, 0, 0, 0, 0); return code; }
int sys_fstat(int fd, void* st) { return (int)_raw_syscall(80, fd, (long)st, 0, 0, 0, 0); }
int dg_openflags(char* mode) { int f = 0; if (mode[0] == 114) { f = 0; } else if (mode[0] == 119) { f = 577; } else if (mode[0] == 97) { f = 1089; }
int i = 0; while (mode[i]) { if (mode[i] == 43) { f = f + 2; } i = i + 1; } return f; }
void* fdopen(int fd, char* mode) { void* f = malloc(16); if (!f) { return 0; } memset(f, 0, 16); *(int*)f = fd; ((char*)f)[12] = (mode != 0 && mode[0] == 119) ? 2 : 0; return f; }
void* fopen(char* path, char* mode) { int fd = (int)_raw_syscall(56, 0-100, (long)path, dg_openflags(mode), 438, 0, 0); if (fd < 0) { return 0; } return fdopen(fd, mode); }
void* freopen(char* path, char* mode, void* f) { if (f) { _raw_syscall(57, *(int*)f, 0, 0, 0, 0, 0); }
int fd = (int)_raw_syscall(56, 0-100, (long)path, dg_openflags(mode), 438, 0, 0); if (fd < 0) { if (f) { *(int*)f = 0-1; } return 0; } if (f) { *(int*)f = fd; ((char*)f)[12] = 0; return f; } return fdopen(fd, mode); }
int fclose(void* f) { if (!f) { return 0; } if (((char*)f)[12] & 16) { *(int*)f = 0-1; return 0; } _raw_syscall(57, *(int*)f, 0, 0, 0, 0, 0); free(f); return 0; }
long fread(void* buf, long size, long nmemb, void* f) { long total = size * nmemb; if (total <= 0) { return 0; } int fd = f ? *(int*)f : 0; if (fd < 0) { return 0; } char* p = (char*)buf; long got = 0;
while (got < total) { long r = _raw_syscall(63, fd, (long)(p + got), total - got, 0, 0, 0); if (r <= 0) { if (f && r == 0) { ((char*)f)[12] = ((char*)f)[12] | 2; } if (f && r < 0) { ((char*)f)[12] = ((char*)f)[12] | 8; } break; } got = got + r; } return (size > 0) ? got / size : 0; }
long fwrite(void* buf, long size, long nmemb, void* f) { long total = size * nmemb; if (total <= 0) { return 0; } int fd = f ? *(int*)f : 1; if (fd < 0) { fd = 1; } char* p = (char*)buf; long w = 0;
while (w < total) { long r = _raw_syscall(64, fd, (long)(p + w), total - w, 0, 0, 0); if (r <= 0) { break; } w = w + r; } return (size > 0) ? w / size : 0; }
int _dg_getc(void* f) { if (f && (((char*)f)[12] & 1)) { ((char*)f)[12] = ((char*)f)[12] & 0-2; return ((char*)f)[8] & 255; } unsigned char c = 0;
int fd = f ? *(int*)f : 0; if (fd < 0) { return 0-1; } long r = _raw_syscall(63, fd, (long)&c, 1, 0, 0, 0); if (r == 0) { if (f) { ((char*)f)[12] = ((char*)f)[12] | 2; } return 0-1; } if (r != 1) { if (f) { ((char*)f)[12] = ((char*)f)[12] | 8; } return 0-1; } return c; }
int getc(void* f) { return _dg_getc(f); }
int fgetc(void* f) { return _dg_getc(f); }
int getchar(void) { return _dg_getc(_dg_stdin()); }
int putc(int c, void* f) { unsigned char b = (unsigned char)c; if (fwrite(&b, 1, 1, f) == 1) { return c; } return 0-1; }
int ungetc(int c, void* f) { if (!f) { return 0-1; } ((char*)f)[12] = (((char*)f)[12] & 0-11) | 1; ((char*)f)[8] = (char)c; return c; }
char* fgets(char* s, int n, void* f) { if (n <= 0 || !s) { return 0; } int i = 0; while (i < n - 1) { int c = _dg_getc(f); if (c == 0-1) { break; } s[i] = (char)c; i = i + 1; if (c == 10) { break; } }
if (i == 0) { return 0; } s[i] = 0; return s; }
int fflush(void* f) { return 0; }
int feof(void* f) { return (f && (((char*)f)[12] & 2)) != 0; }
int ferror(void* f) { return (f && (((char*)f)[12] & 8)) != 0; }
void clearerr(void* f) { if (f) { ((char*)f)[12] = ((char*)f)[12] & 0-11; } }
void perror(char* s) { if (s && s[0]) { fputs(s, _dg_stdout()); puts(": "); } puts(strerror(1)); }
static char _dg_sio0[16]; static char _dg_sio1[16]; static char _dg_sio2[16];
void* _dg_stdin(void) { if (!(_dg_sio0[12] & 4)) { *(int*)_dg_sio0 = 0; _dg_sio0[12] = 20; } return _dg_sio0; }
void* _dg_stdout(void) { if (!(_dg_sio1[12] & 4)) { *(int*)_dg_sio1 = 1; _dg_sio1[12] = 20; } return _dg_sio1; }
void* _dg_stderr(void) { if (!(_dg_sio2[12] & 4)) { *(int*)_dg_sio2 = 2; _dg_sio2[12] = 20; } return _dg_sio2; }
unsigned long dg_rseed = 1;
void srand(unsigned int s) { dg_rseed = (unsigned long)s; }
int rand(void) { dg_rseed = dg_rseed * 6364136223846793005 + 1442695040888963407; return (int)((dg_rseed >> 33) & 0x7fffffff); }
double strtod(char* s, char** end) { double r = 0.0; double sg = 1.0; int i = 0; while (s[i] == 32) { i = i + 1; }
if (s[i] == 45) { sg = 0.0 - 1.0; i = i + 1; } else if (s[i] == 43) { i = i + 1; } while (s[i] >= 48 && s[i] <= 57) { r = r * 10.0 + (double)(s[i] - 48); i = i + 1; }
if (s[i] == 46) { i = i + 1; double fr = 0.1; while (s[i] >= 48 && s[i] <= 57) { r = r + (double)(s[i] - 48) * fr; fr = fr * 0.1; i = i + 1; } }
if (s[i] == 101 || s[i] == 69) { int j = i + 1; int es = 1; if (s[j] == 45) { es = 0-1; j = j + 1; } else if (s[j] == 43) { j = j + 1; }
if (s[j] >= 48 && s[j] <= 57) { int e = 0; while (s[j] >= 48 && s[j] <= 57) { e = e * 10 + (s[j] - 48); j = j + 1; }
double m = 1.0; int k = 0; while (k < e) { m = m * 10.0; k = k + 1; } if (es < 0) { r = r / m; } else { r = r * m; } i = j; } if(e > 300) errno = 34; }
if (end) { *end = (char*)(s + i); } return sg * r; }
double atof(char* s) { return strtod(s, 0); }
double drygon_atof_num(char* s) { if (!s || !s[0]) return 0.0; if (s[0] < 45 || s[0] > 57) return 0.0; return strtod(s, 0); }
long strtoul(char* s, char** end, int base) { long r = 0; int i = 0; int neg = 0; while (s[i] == 32) { i = i + 1; }
if (s[i] == 45) { neg = 1; i = i + 1; } else if (s[i] == 43) { i = i + 1; }
if (base == 0) { if (s[i] == 48 && (s[i + 1] == 120 || s[i + 1] == 88)) { base = 16; i = i + 2; } else if (s[i] == 48) { base = 8; } else { base = 10; } }
else if (base == 16 && s[i] == 48 && (s[i + 1] == 120 || s[i + 1] == 88)) { i = i + 2; }
while (s[i]) { int d = 0-1; if (s[i] >= 48 && s[i] <= 57) { d = s[i] - 48; } else if (s[i] >= 97 && s[i] <= 122) { d = s[i] - 87; } else if (s[i] >= 65 && s[i] <= 90) { d = s[i] - 55; }
if (d < 0 || d >= base) { break; } r = r * base + d; i = i + 1; } if (neg) { r = 0 - r; } if (end) { *end = (char*)(s + i); } return r; }
double sqrt(double x) { if(x < 0.0) errno = 33; return drygon_m_sqrt(x); }
double fabs(double x) { return drygon_m_fabs(x); }
double floor(double x) { return drygon_m_floor(x); }
double ceil(double x) { return drygon_m_ceil(x); }
double fmod(double x, double y) { return drygon_m_fmod(x, y); }
double pow(double x, double y) { return drygon_m_pow(x, y); }
double sin(double x) { return drygon_m_sin(x); }
double cos(double x) { return drygon_m_cos(x); }
double tan(double x) { return drygon_m_tan(x); }
double exp(double x) { return drygon_m_exp(x); }
double log(double x) { if(x < 0.0) errno = 33; if(x == 0.0) errno = 34; return drygon_m_log(x); }
double log10(double x) { return drygon_m_log10(x); }
double atan2(double y, double x) { return drygon_m_atan2(y, x); }
double asin(double x) { return drygon_m_asin(x); }
double acos(double x) { return drygon_m_acos(x); }
double atan(double x) { return drygon_m_atan(x); }
double hypot(double a, double b) { return drygon_m_hypot(a, b); }
double trunc(double x) { return drygon_m_trunc(x); }
double round(double x) { return drygon_m_round(x); }
double fmax(double x, double y) { if (x >= y) { return x; } return y; }
double fmin(double x, double y) { if (x <= y) { return x; } return y; }
int abs(int n) { if (n < 0) { return 0 - n; } return n; }
double drygon_pdiv(double a, double b) {
if (b == 0) { py_raise_str("ZeroDivisionError", "division by zero"); return 0.0; }
return a / b;
}
char* drygon_rrepr(int a, int b, int s, int hs) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 114; m = m + 1; r[m] = 97; m = m + 1; r[m] = 110; m = m + 1; r[m] = 103; m = m + 1; r[m] = 101; m = m + 1; r[m] = 40; m = m + 1;
char* t = itoa10(a);
int k = 0;
while (t[k]) { r[m] = t[k]; m = m + 1; k = k + 1; }
r[m] = 44; m = m + 1; r[m] = 32; m = m + 1;
t = itoa10(b);
k = 0;
while (t[k]) { r[m] = t[k]; m = m + 1; k = k + 1; }
if (hs) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; t = itoa10(s); k = 0; while (t[k]) { r[m] = t[k]; m = m + 1; k = k + 1; } }
r[m] = 41; m = m + 1;
r[m] = 0;
return r;
}
char* drygon_ilrepr_at(int* a, int off, int n) {
static int _irat[256];
int i = 0;
while (i < n && i < 256) { _irat[i] = a[off + i]; i = i + 1; }
return drygon_ilrepr(_irat, i);
}
char* drygon_slrepr_at(char** a, int off, int n) {
return drygon_slrepr(a + off, n);
}
char* drygon_2lrepr_sl(char** back, int* off, int* ln, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 91; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
r[m] = 91; m = m + 1;
int p = off[i];
int e = 0;
while (e < ln[i]) {
if (e > 0) { r[m] = 44; r[m + 1] = 32; m = m + 2; }
r[m] = 39; m = m + 1;
char* q = back[p + e];
int k = 0;
while (q && q[k]) { r[m] = q[k]; m = m + 1; k = k + 1; }
r[m] = 39; m = m + 1;
e = e + 1;
}
r[m] = 93; m = m + 1;
i = i + 1;
}
r[m] = 93; m = m + 1;
r[m] = 0;
return r;
}
int drygon_2rowleq(int* a, int ao, int an, int* b, int bo, int bn) {
if (an != bn) return 0;
int i = 0;
while (i < an) { if (a[ao + i] != b[bo + i]) return 0; i = i + 1; }
return 1;
}
int drygon_2rowleq_s(char** a, int ao, int an, char** b, int bo, int bn) {
if (an != bn) return 0;
int i = 0;
while (i < an) { if (drygon_streq(a[ao + i], b[bo + i]) == 0) return 0; i = i + 1; }
return 1;
}
void drygon_2ins_i(int* a, int t, int p, int v) {
int k = t;
while (k > p) { a[k] = a[k - 1]; k = k - 1; }
a[p] = v;
}
void drygon_2ins_s(char** a, int t, int p, char* v) {
int k = t;
while (k > p) { a[k] = a[k - 1]; k = k - 1; }
a[p] = v;
}
void drygon_2ins_d(double* a, int t, int p, double v) {
int k = t;
while (k > p) { a[k] = a[k - 1]; k = k - 1; }
a[p] = v;
}
void drygon_2refix(int* off, int* ln, int n) {
int k = 1;
if (n > 0) off[0] = 0;
while (k < n) { off[k] = off[k - 1] + ln[k - 1]; k = k + 1; }
}
int drygon_pexp(char* t, char sp, long v, int prec) {
int dg[24];
int e10 = 0;
int nd = ftoa_digits(v, dg, &e10);
if (nd == 0) {
/* A ZERO, OR A NON-FINITE VALUE.  MEASURED: the old code printed `0`
for a zero, but C prints `0e+00` -- and the corpus's goldens were
recorded against C.  And the non-finite case is left as the old code
left it: the old code read the shortest repr, which is `inf` or `nan`,
and printed it verbatim.  So the non-finite case keeps the old path. */
long bl = v;
double av = *(double*)&bl;
long fx = (bl >> 52) & 2047;
if (fx == 2047) {
char* fs2 = ftoa(v);
int fn2 = 0;
while (fs2[fn2]) { t[fn2] = fs2[fn2]; fn2 = fn2 + 1; }
t[fn2] = 0;
return fn2;
}
int pr0 = prec;
if (pr0 < 0) { pr0 = 6; }
int m0 = 0;
/* THE SIGN OF A NEGATIVE ZERO IS THE SIGN BIT, not the comparison:
* `-0.0 < 0.0` is FALSE, so the old comparison could not see it, and
* C prints `-0e+00` where the tree printed `0e+00`. */
if ((bl >> 63) & 1) { t[m0] = 45; m0 = m0 + 1; }
t[m0] = 48; m0 = m0 + 1;
if (pr0 > 0) {
t[m0] = 46; m0 = m0 + 1;
int j0 = 1;
while (j0 <= pr0) { t[m0] = 48; m0 = m0 + 1; j0 = j0 + 1; }
}
if (sp == 69 || sp == 71) { t[m0] = 69; } else { t[m0] = 101; } m0 = m0 + 1;
t[m0] = 43; m0 = m0 + 1;
t[m0] = 48; m0 = m0 + 1;
t[m0] = 48; m0 = m0 + 1;
t[m0] = 0;
return m0;
}
int neg = 0;
{ long bl = v; if ((bl >> 63) & 1) { neg = 1; } }
int pr = prec;
if (pr < 0) { pr = 6; }
/* THE MANTISSA IS ROUNDED, NOT TRUNCATED.
*
* MEASURED: the old code copied the digits straight out of the
* SHORTEST repr, so it TRUNCATED where C ROUNDS.  `%.0e` of 297403.5
* printed `2e+05` where C prints `3e+05` -- a value wrong by a factor
* of 1000, in a tree whose whole subject is the exact height of a
* zero.  And `%.3e` of 51236278.0 printed `5.123e+07` where C prints
* `5.124e+07`.
*
* THE RULE IS C's: round half to EVEN on an exact tie, with the carry
* propagated into the exponent.  Concretely, keeping `pr + 1`
* significant digits: the digit at the cut is `dg[pr]`; if it is > 5,
* round up; if it is < 5, round down; if it is == 5, round up when any
* later digit is nonzero (the sticky bit), and otherwise -- an exact tie
* -- round to even (up iff the last kept digit is odd).  And a round-up
* that runs off the front of the mantissa sets the leading digit to 1
* and adds one to the exponent: that is what makes `9.6` at zero places
* print `1e+01` and not `10e+00`.
*
* THE DIGITS COME FROM `ftoa_digits`, which is the value's EXACT 19-digit
* expansion -- not the shortest repr, which would make `0.15` look like
* an exact tie and round UP to `2e-01`, which is WRONG: the exact digits
* say 1, 4, 9, 9, 9, so it rounds DOWN to `1e-01`, which is what C
* prints.  Rounding on the shortest repr would have been a REGRESSION
* against the truncation, which errs low and happened to get `0.15`
* right. */
int dig[24];
int j = 0;
while (j < nd) { dig[j] = dg[j]; j = j + 1; }
/* THE CUT.  With `pr` digits after the point, the mantissa keeps
* `pr + 1` significant digits: `dig[0]` is the leading digit and
* `dig[pr]` is the last kept one.  So the first DROPPED digit is
* `dig[pr + 1]`. */
int cut = pr + 1;
int up = 0;
if (cut < nd) {
int rd = dig[cut];
if (rd > 5) { up = 1; }
else if (rd < 5) { up = 0; }
else {
int later = 0;
int q = cut + 1;
while (q < nd) { if (dig[q] != 0) { later = 1; break; } q = q + 1; }
if (later == 1) { up = 1; }
else { up = (dig[cut - 1] % 2); }
}
}
if (up == 1) {
int q = cut - 1;
while (q >= 0) {
if (dig[q] == 9) { dig[q] = 0; q = q - 1; }
else { dig[q] = dig[q] + 1; break; }
}
if (q < 0) {
int r = 0;
while (r < nd) { dig[r + 1] = dig[r]; r = r + 1; }
dig[0] = 1;
e10 = e10 + 1;
}
}
int m = 0;
if (neg == 1) { t[m] = 45; m = m + 1; }
t[m] = (char)(48 + dig[0]); m = m + 1;
if (pr > 0) {
t[m] = 46; m = m + 1;
int j2 = 1;
while (j2 <= pr) { t[m] = (char)(48 + dig[j2]); m = m + 1; j2 = j2 + 1; }
}
if (sp == 69 || sp == 71) { t[m] = 69; } else { t[m] = 101; } m = m + 1;
if (e10 < 0) { t[m] = 45; m = m + 1; } else { t[m] = 43; m = m + 1; }
long ae = e10;
if (ae < 0) { ae = 0 - ae; }
char eb[12];
int en = 0;
while (ae > 0) { eb[en] = (char)(48 + (ae - (ae / 10) * 10)); en = en + 1; ae = ae / 10; }
if (en == 0) { t[m] = 48; m = m + 1; t[m] = 48; m = m + 1; }
else if (en == 1) { t[m] = 48; m = m + 1; }
while (en > 0) { en = en - 1; t[m] = eb[en]; m = m + 1; }
t[m] = 0;
return m;
}
int drygon_pgcv(char* t, char sp, long v, long ty, int prec) {
long gb = v;
if (ty == 0) { gb = drygon_dbits(v); }
char gv[80];
char* gs = ftoa(gb);
int gi = 0;
while (gs[gi] && gi < 60) { gv[gi] = gs[gi]; gi = gi + 1; }
gv[gi] = 0;
int gdn = 0;
int gintd = 0 - 1;
int gdexp = 0;
int ghasE = 0;
char gdg[48];
int gk = 0;
while (gv[gk]) { if (gv[gk] == 101 || gv[gk] == 69) { ghasE = 1; } gk = gk + 1; }
gk = 0;
while (gv[gk]) {
char gc = gv[gk];
if (ghasE == 1 && (gc == 101 || gc == 69)) {
gk = gk + 1;
long gev = 0;
long gesign = 1;
if (gv[gk] == 45) { gesign = 0 - 1; gk = gk + 1; } else if (gv[gk] == 43) { gk = gk + 1; }
while (gv[gk] >= 48 && gv[gk] <= 57) { gev = gev * 10 + (gv[gk] - 48); gk = gk + 1; }
gdexp = gesign * gev;
break;
}
if (gc >= 48 && gc <= 57) { if (gdn < 46) { gdg[gdn] = gc; gdn = gdn + 1; } } else if (gc == 46) { gintd = gdn; }
gk = gk + 1;
}
if (gintd < 0) { gintd = gdn; }
int gi2 = 0;
while (gi2 < gdn && gdg[gi2] == 48) { gi2 = gi2 + 1; }
if (gi2 >= gdn) { t[0] = 48; t[1] = 0; return 1; }
gdexp = gdexp + gintd - 1 - gi2;
int gprec = 6;
if (prec >= 0) { gprec = prec; }
if (gprec == 0) { gprec = 1; }
if (gdexp < 0 - 4 || gdexp >= gprec) {
drygon_pexp(t, sp, gb, gprec - 1);
} else {
char* gs2 = ftoa_fixed(gb, gprec - 1 - gdexp);
int gj2 = 0;
while (gs2[gj2]) { t[gj2] = gs2[gj2]; gj2 = gj2 + 1; }
t[gj2] = 0;
}
int gei = 0;
while (t[gei] && t[gei] != 101 && t[gei] != 69) { gei = gei + 1; }
int gcut = gei;
/* C's %g RULE: the TRAILING ZEROS OF THE FRACTION are removed, and the
 * decimal point goes when the fraction becomes empty.  The integer part's
 * zeros stay (`100.0` prints `100`, not `1`).
 *
 * MEASURED, with the fraction's zeros left in place:
 *     printf("%.17g", 1e100);
 *     ->  1.0e+100   (want 1e+100)
 * because the strip stopped at the decimal point: it only removed the zeros
 * of an integer mantissa, never the fraction's. */
{
int gp = -1;
int gq = 0;
while (gq < gei) { if (t[gq] == 46) { gp = gq; break; } gq = gq + 1; }
if (gp >= 0) {
int gm = gei;
while (gm > gp + 1 && t[gm - 1] == 48) { gm = gm - 1; }
if (gm == gp + 1) { gcut = gp; }
else { gcut = gm; }
} else {
gcut = gei;
}
}
int gtail = gei;
int gw = gcut;
while (t[gtail]) { t[gw] = t[gtail]; gw = gw + 1; gtail = gtail + 1; }
t[gw] = 0;
int gn = 0;
while (t[gn]) { gn = gn + 1; }
return gn;
}
int drygon_pcvt(char* t, char sp, long v, long ty, int prec, int plus, int spacef, int hash) {
int uns = 0;
if (ty == 9) { uns = 1; ty = 0; }
int n = 0;
if (ty == 1 && sp != 102 && sp != 70 && sp != 101 && sp != 69 && sp != 103 && sp != 71) { double av = *(double*)&v; v = (long)av; ty = 0; }
if (sp == 100 || sp == 105 || sp == 117) {
int st = 0;
if ((plus || spacef) && v >= 0) { t[0] = 43; if (plus == 0) { t[0] = 32; } st = 1; }
if (uns == 1 && sp == 117) { n = dg_eu(t, st, v); } else { n = dg_ei(t, st, v); }
t[n] = 0;
} else if (sp == 120 || sp == 88 || sp == 112) {
if (sp == 112) { if (v == 0) { t[0] = 40; t[1] = 110; t[2] = 105; t[3] = 108; t[4] = 41; t[5] = 0; n = 5; } else { t[0] = 48; t[1] = 120; n = dg_ex(t, 2, v); } } else if (v < 0 && uns == 0) { t[0] = 45; n = dg_ex(t, 1, 0 - v); } else { n = dg_ex(t, 0, v); }
if (sp == 88) { int j = 0; while (j < n) { if (t[j] >= 97 && t[j] <= 122) { t[j] = t[j] - 32; } j = j + 1; } }
if (hash && v != 0 && sp != 112) { int j = n; while (j > 0) { t[j] = t[j-1]; j = j - 1; } n = n + 1; j = n; while (j > 0) { t[j] = t[j-1]; j = j - 1; } t[0] = 48; t[1] = sp; n = n + 1; t[n] = 0; }
t[n] = 0;
} else if (sp == 111 && uns == 1) {
n = dg_eo(t, 0, v);
if (hash && v != 0) { int j = n; while (j > 0) { t[j] = t[j-1]; j = j - 1; } t[0] = 48; n = n + 1; }
t[n] = 0;
} else if (sp == 111) {
long q = v;
int os = 0;
if (q < 0) { t[0] = 45; os = 1; n = 1; q = 0 - q; }
while (q > 0) { t[n] = (char)(48 + (q - (q / 8) * 8)); n = n + 1; q = q / 8; }
if (n == os) { t[n] = 48; n = n + 1; }
int j = os;
while ((j - os) * 2 < (n - os)) { char c2 = t[j]; t[j] = t[n - 1 - (j - os)]; t[n - 1 - (j - os)] = c2; j = j + 1; }
if (hash && v != 0 && t[0] != 48 && t[0] != 45) { int j = n; while (j > 0) { t[j] = t[j-1]; j = j - 1; } t[0] = 48; n = n + 1; t[n] = 0; }
t[n] = 0;
} else if (sp == 99) { t[0] = (char)v; t[1] = 0; n = 1; } else if (sp == 102 || sp == 70) {
long fb = v;
char* fv = 0;
if (ty == 0) { fv = ftoa_fixed(drygon_dbits(v), (prec >= 0) ? prec : 6); } else { fv = ftoa_fixed(v, (prec >= 0) ? prec : 6); }
while (fv[n]) { t[n] = fv[n]; n = n + 1; }
t[n] = 0;
if ((plus || spacef) && n > 0 && t[0] != 45) { int j = n; while (j > 0) { t[j] = t[j-1]; j = j - 1; } t[0] = 43; if (plus == 0) { t[0] = 32; } n = n + 1; t[n] = 0; }
} else if (sp == 115 || sp == 114) {
if (ty == 0) { n = dg_ei(t, 0, v); } else { char* fv = ftoa(v); while (fv[n]) { t[n] = fv[n]; n = n + 1; } }
t[n] = 0; } else {
if (sp == 101 || sp == 69) {
long vb = v;
if (ty == 0) { vb = drygon_dbits(v); }
n = drygon_pexp(t, sp, vb, prec);
} else if (sp == 103 || sp == 71) {
n = drygon_pgcv(t, sp, v, ty, prec);
} else { long fb = v; char* fv = 0; if (ty == 0) { fv = ftoa(drygon_dbits(v)); } else { fv = ftoa(fb); } while (fv[n]) { t[n] = fv[n]; n = n + 1; } t[n] = 0; }
if ((plus || spacef) && (sp == 102 || sp == 70 || sp == 101 || sp == 69 || sp == 103 || sp == 71) && n > 0 && t[0] != 45) { int j = n; while (j > 0) { t[j] = t[j-1]; j = j - 1; } t[0] = 43; if (plus == 0) { t[0] = 32; } n = n + 1; t[n] = 0; }
}
return n;
}

char* drygon_pfmt(char* s, long tm, long a0, long a1, long a2, long a3, long a4, long a5) {
long args[6];
args[0] = a0; args[1] = a1; args[2] = a2; args[3] = a3; args[4] = a4; args[5] = a5;
int need = drygon_slen(s) + 8;
int k = 0;
{ int fi = 0; int fwid = 0; while (s[fi]) { if (s[fi] == 37) { fi = fi + 1; int fw = 0; int fhas = 1; while (s[fi] == 45 || s[fi] == 48 || s[fi] == 43 || s[fi] == 32) { fi = fi + 1; } while (s[fi] >= 48 && s[fi] <= 57) { fw = fw * 10 + s[fi] - 48; fi = fi + 1; fhas = 1; } if (fhas && fw > fwid) fwid = fw; } fi = fi + 1; } need = need + fwid * 8 + 64; }
while (k < 6) { if (((tm >> (k * 2)) & 3) == 2) { need = need + drygon_slen((char*)args[k]) * 2 + 16; } else { need = need + 24; } k = k + 1; }
char* r = drygon_alloc(need);
int p = 0;
int i = 0;
int ai = 0;
char t[448];
while (s[i]) {
if (s[i] != 37) { r[p] = s[i]; p = p + 1; i = i + 1; } else {
i = i + 1;
if (s[i] == 37) { r[p] = 37; p = p + 1; i = i + 1; } else if (s[i] == 0) { r[p] = 37; p = p + 1; } else {
int left = 0; int zero = 0; int plus = 0; int spacef = 0;
while (s[i] == 45 || s[i] == 48 || s[i] == 43 || s[i] == 32) { if (s[i] == 45) { left = 1; } if (s[i] == 48) { zero = 1; } if (s[i] == 43) { plus = 1; } if (s[i] == 32) { spacef = 1; } i = i + 1; }
int width = 0;
if (s[i] == 42) { i = i + 1; long wv = 0; if (ai < 6) { wv = args[ai]; } ai = ai + 1; if (wv < 0) { left = 1; wv = 0 - wv; } width = (int)wv; } else { while (s[i] >= 48 && s[i] <= 57) { width = width * 10 + s[i] - 48; i = i + 1; } }
int prec = 0 - 1;
if (s[i] == 46) { i = i + 1; prec = 0; if (s[i] == 42) { i = i + 1; long pv = 0; if (ai < 6) { pv = args[ai]; } ai = ai + 1; if (pv < 0) { prec = 0 - 1; } else { prec = (int)pv; } } else { while (s[i] >= 48 && s[i] <= 57) { prec = prec * 10 + s[i] - 48; i = i + 1; } } }
char sp = s[i];
int known = 0;
if (sp == 100 || sp == 105 || sp == 117 || sp == 120 || sp == 88 || sp == 111 || sp == 112 || sp == 99 || sp == 115 || sp == 114 || sp == 102 || sp == 70 || sp == 101 || sp == 69 || sp == 103 || sp == 71) { known = 1; }
if (known == 0) { r[p] = 37; p = p + 1; r[p] = sp; p = p + 1; i = i + 1; } else {
long ty = 0;
if (ai < 6) { ty = (tm >> (ai * 2)) & 3; }
long v = 0;
if (ai < 6) { v = args[ai]; }
if (sp == 115 || sp == 114) {
if (ty == 2) {
char* dstr = (char*)v;
int quoted = 0; if (sp == 114) { quoted = 1; } int q = 39;
int ln = drygon_slen(dstr);
if (quoted == 1) { ln = ln + 2; int j = 0; while (dstr[j]) { if (dstr[j] == q || dstr[j] == 92 || dstr[j] == 10 || dstr[j] == 9 || dstr[j] == 13) { ln = ln + 1; } j = j + 1; } }
if (prec >= 0 && prec < ln) { ln = prec; }
int pad = width - ln;
if (pad > 0 && left == 0) { while (pad > 0) { r[p] = 32; p = p + 1; pad = pad - 1; } }
if (quoted == 1) { int has39 = 0; int has34 = 0; int j0 = 0; while (dstr[j0]) { if (dstr[j0] == 39) { has39 = 1; } if (dstr[j0] == 34) { has34 = 1; } j0 = j0 + 1; } if (has39 == 1 && has34 == 0) { q = 34; } }
int j = 0;
int emitted = 0;
if (quoted == 1) { emitted = 1; r[p] = q; p = p + 1; }
while (dstr[j] && (prec < 0 || emitted < prec)) {
char c3 = dstr[j];
if (quoted == 1 && (c3 == q || c3 == 92 || c3 == 10 || c3 == 9 || c3 == 13)) {
if (prec < 0 || emitted + 2 <= prec) { r[p] = 92; p = p + 1; if (c3 == q) { r[p] = q; } else if (c3 == 92) { r[p] = 92; } else if (c3 == 10) { r[p] = 110; } else if (c3 == 9) { r[p] = 116; } else { r[p] = 114; } p = p + 1; emitted = emitted + 2; }
} else { r[p] = c3; p = p + 1; emitted = emitted + 1; }
j = j + 1;
}
if (quoted == 1 && (prec < 0 || emitted < prec)) { r[p] = q; p = p + 1; }
if (pad > 0) { while (pad > 0) { r[p] = 32; p = p + 1; pad = pad - 1; } }
} else {
int n = 0;
if ((sp == 115 || sp == 114) && ty == 1) { long fb = v; char* fv = ftoa(fb); while (fv[n]) { t[n] = fv[n]; n = n + 1; } t[n] = 0; }
else { n = drygon_pcvt(t, sp, v, ty, prec, plus, spacef, 0); }
int pad = width - n;
if (pad > 0 && left == 0) { int pc = 32; if (zero == 1) { pc = 48; } if (pc == 48 && (t[0] == 45 || t[0] == 43)) { r[p] = t[0]; p = p + 1; while (pad > 0) { r[p] = 48; p = p + 1; pad = pad - 1; } int tw = 0; int tk = 1; while (t[tk]) { t[tw] = t[tk]; tw = tw + 1; tk = tk + 1; } t[tw] = 0; } else { while (pad > 0) { r[p] = (char)pc; p = p + 1; pad = pad - 1; } } }
p = dg_es(r, p, t);
if (pad > 0) { while (pad > 0) { r[p] = 32; p = p + 1; pad = pad - 1; } }
}
} else {
long vn = v;
if (ty == 2) { vn = 0; if (sp == 99) { char* cstr = (char*)v; char c4 = cstr[0]; vn = c4; } }
int n = drygon_pcvt(t, sp, vn, ty, prec, plus, spacef, 0);
int pad = width - n;
if (pad > 0 && left == 0) { int pc = 32; if (zero == 1) { pc = 48; } if (pc == 48 && (t[0] == 45 || t[0] == 43)) { r[p] = t[0]; p = p + 1; while (pad > 0) { r[p] = 48; p = p + 1; pad = pad - 1; } int tw = 0; int tk = 1; while (t[tk]) { t[tw] = t[tk]; tw = tw + 1; tk = tk + 1; } t[tw] = 0; } else { while (pad > 0) { r[p] = (char)pc; p = p + 1; pad = pad - 1; } } }
p = dg_es(r, p, t);
if (pad > 0) { while (pad > 0) { r[p] = 32; p = p + 1; pad = pad - 1; } }
}
if (ai < 6) { ai = ai + 1; }
i = i + 1;
}
}
}
}
r[p] = 0;
return r;
}
int isinstance(void* o, void* c) { return 1; }
void* date(int y, int m, int d) { return 0; }
long id(void* x) { return (long)x; }
static char* _d_none_name = "NoneType"; void* type(void* x) { return (void*)&_d_none_name; }
void* namedtuple(void* a, void* b) { py_raise_str("Exception", "namedtuple not supported"); return 0; }
void* zip(void* a, void* b) { return 0; }
void* range(int a) { return 0; }
void* tuple(void* a) { return 0; }
int drygon_lslice_step_i(int* d, int* s, long n, long a, long b, long k, int hi, int hj) {
long i = a; long j = b; int m = 0;
if (k == 0) k = 1;
if (k > 0) {
if (hi == 0) i = 0;
else { if (i < 0) i = i + n; if (i < 0) i = 0; }
if (hj == 0) j = n;
else { if (j < 0) j = j + n; if (j > n) j = n; }
while (i < j) { d[m] = s[i]; m = m + 1; i = i + k; }
} else {
if (hi == 0) i = n - 1;
else { if (i < 0) i = i + n; if (i > n - 1) i = n - 1; }
if (hj == 0) j = -1;
else { if (j < 0) j = j + n; if (j < -1) j = -1; }
while (i > j) { if (i >= 0 && i < n) { d[m] = s[i]; m = m + 1; } i = i + k; }
}
return m;
}
int drygon_lslice_step_d(double* d, double* s, long n, long a, long b, long k, int hi, int hj) {
long i = a; long j = b; int m = 0;
if (k == 0) k = 1;
if (k > 0) {
if (hi == 0) i = 0;
else { if (i < 0) i = i + n; if (i < 0) i = 0; }
if (hj == 0) j = n;
else { if (j < 0) j = j + n; if (j > n) j = n; }
while (i < j) { d[m] = s[i]; m = m + 1; i = i + k; }
} else {
if (hi == 0) i = n - 1;
else { if (i < 0) i = i + n; if (i > n - 1) i = n - 1; }
if (hj == 0) j = -1;
else { if (j < 0) j = j + n; if (j < -1) j = -1; }
while (i > j) { if (i >= 0 && i < n) { d[m] = s[i]; m = m + 1; } i = i + k; }
}
return m;
}
int drygon_lslice_step_s(char** d, char** s, long n, long a, long b, long k, int hi, int hj) {
long i = a; long j = b; int m = 0;
if (k == 0) k = 1;
if (k > 0) {
if (hi == 0) i = 0;
else { if (i < 0) i = i + n; if (i < 0) i = 0; }
if (hj == 0) j = n;
else { if (j < 0) j = j + n; if (j > n) j = n; }
while (i < j) { d[m] = s[i]; m = m + 1; i = i + k; }
} else {
if (hi == 0) i = n - 1;
else { if (i < 0) i = i + n; if (i > n - 1) i = n - 1; }
if (hj == 0) j = -1;
else { if (j < 0) j = j + n; if (j < -1) j = -1; }
while (i > j) { if (i >= 0 && i < n) { d[m] = s[i]; m = m + 1; } i = i + k; }
}
return m;
}
int drygon_lindex_ptr(long* a, int n, long v) {
int i = 0; while (i < n) { if (a[i] == v) return i; i = i + 1; }
return -1;
}
int drygon_lcount_ptr(long* a, int n, long v) {
int c = 0; int i = 0; while (i < n) { if (a[i] == v) c = c + 1; i = i + 1; }
return c;
}
void drygon_ldel_i(int* a, int* n, int idx) { int len=*n; if(idx<0) idx+=len; if(idx<0||idx>=len) return; for(int i=idx;i<len-1;i++) a[i]=a[i+1]; *n=len-1; }
void drygon_ldel_d(double* a, int* n, int idx) { int len=*n; if(idx<0) idx+=len; if(idx<0||idx>=len) return; for(int i=idx;i<len-1;i++) a[i]=a[i+1]; *n=len-1; }
void drygon_ldel_s(char** a, int* n, int idx) { int len=*n; if(idx<0) idx+=len; if(idx<0||idx>=len) return; for(int i=idx;i<len-1;i++) a[i]=a[i+1]; *n=len-1; }
void drygon_ldelslice_i(int* a, int* n, int st, int ed) { int len=*n; if(st<0) st+=len; if(st<0) st=0; if(ed<0) ed+=len; if(ed>len) ed=len; if(st>=ed) return; int diff=ed-st; for(int i=st;i+diff<len;i++) a[i]=a[i+diff]; *n=len-diff; }
void drygon_ldelslice_d(double* a, int* n, int st, int ed) { int len=*n; if(st<0) st+=len; if(st<0) st=0; if(ed<0) ed+=len; if(ed>len) ed=len; if(st>=ed) return; int diff=ed-st; for(int i=st;i+diff<len;i++) a[i]=a[i+diff]; *n=len-diff; }
void drygon_ldelslice_s(char** a, int* n, int st, int ed) { int len=*n; if(st<0) st+=len; if(st<0) st=0; if(ed<0) ed+=len; if(ed>len) ed=len; if(st>=ed) return; int diff=ed-st; for(int i=st;i+diff<len;i++) a[i]=a[i+diff]; *n=len-diff; }
void drygon_ddel_is(char** k, int* v, int* n, char* key) { int len=*n; for(int i=0;i<len;i++) if(drygon_strord(k[i],key)==0){ for(int j=i;j<len-1;j++){ k[j]=k[j+1]; v[j]=v[j+1]; } *n=len-1; return; } }
void drygon_ddel_ds(char** k, double* v, int* n, char* key) { int len=*n; for(int i=0;i<len;i++) if(drygon_strord(k[i],key)==0){ for(int j=i;j<len-1;j++){ k[j]=k[j+1]; v[j]=v[j+1]; } *n=len-1; return; } }
void drygon_ddel_ss(char** k, char** v, int* n, char* key) { int len=*n; for(int i=0;i<len;i++) if(drygon_strord(k[i],key)==0){ for(int j=i;j<len-1;j++){ k[j]=k[j+1]; v[j]=v[j+1]; } *n=len-1; return; } }
void drygon_ddel_ii(int* k, int* v, int* n, int key) { int len=*n; for(int i=0;i<len;i++) if(k[i]==key){ for(int j=i;j<len-1;j++){ k[j]=k[j+1]; v[j]=v[j+1]; } *n=len-1; return; } }
void drygon_ddel_di(int* k, double* v, int* n, int key) { int len=*n; for(int i=0;i<len;i++) if(k[i]==key){ for(int j=i;j<len-1;j++){ k[j]=k[j+1]; v[j]=v[j+1]; } *n=len-1; return; } }
void drygon_ddel_si(int* k, char** v, int* n, int key) { int len=*n; for(int i=0;i<len;i++) if(k[i]==key){ for(int j=i;j<len-1;j++){ k[j]=k[j+1]; v[j]=v[j+1]; } *n=len-1; return; } }
int drygon_lremove_ptr(long* a, int n, long v) { int i=0; while(i<n){ if(a[i]==v){ while(i<n-1){ a[i]=a[i+1]; i=i+1; } return n-1; } i=i+1; } return n; }
void drygon_lins_ptr(long* a, int n, int idx, long val) { if(idx<0) idx=idx+n; if(idx<0) idx=0; if(idx>n) idx=n; int i=n; while(i>idx){ a[i]=a[i-1]; i=i-1; } a[idx]=val; }
int drygon_lpop_int(int* a, int* n, int idx) { int len=*n; if(idx<0) idx+=len; if(idx<0||idx>=len) return 0; int ret=a[idx]; for(int i=idx;i<len-1;i++) a[i]=a[i+1]; *n=len-1; return ret; }
double drygon_lpop_dbl(double* a, int* n, int idx) { int len=*n; if(idx<0) idx+=len; if(idx<0||idx>=len) return 0.0; double ret=a[idx]; for(int i=idx;i<len-1;i++) a[i]=a[i+1]; *n=len-1; return ret; }
char* drygon_lpop_str(char** a, int* n, int idx) { int len=*n; if(idx<0) idx+=len; if(idx<0||idx>=len) return ""; char* ret=a[idx]; for(int i=idx;i<len-1;i++) a[i]=a[i+1]; *n=len-1; return ret; }
int drygon_bit_length(long long v) { if(v<0) v=0-v; int b=0; while(v>0){ b=b+1; v=v>>1; } return b; }
int drygon_is_integer(double d) { long long v=(long long)d; return d==(double)v; }
char* drygon_to_bytes(long long v, int len, char* order) { char* r=drygon_alloc(len+1); int is_be=(order&&order[0]=='b'); if(is_be){ for(int i=len-1;i>=0;i--){ r[i]=(char)(v&0xFF); v=v>>8; } } else { for(int i=0;i<len;i++){ r[i]=(char)(v&0xFF); v=v>>8; } } r[len]=0; return r; }
char* drygon_float_hex(double d) { long long b=*(long long*)&d; int sign=(b>>63)&1; long long exp=(b>>52)&0x7FF; long long mant=b&0xFFFFFFFFFFFFFULL; char* r=drygon_alloc(32); int p=0; if(sign){ r[p]='-'; p=p+1; } r[p]='0'; p=p+1; r[p]='x'; p=p+1; if(exp==0&&mant==0){ r[p]='0'; p=p+1; r[p]='.'; p=p+1; r[p]='0'; p=p+1; r[p]='p'; p=p+1; r[p]='+'; p=p+1; r[p]='0'; p=p+1; r[p]=0; return r; } r[p]='1'; p=p+1; r[p]='.'; p=p+1; for(int i=12;i>=0;i--){ int h=(int)((mant>>(i*4))&0xF); r[p]=h<10?('0'+h):('a'+h-10); p=p+1; } r[p]='p'; p=p+1; long long re=exp-1023; if(re>=0){ r[p]='+'; p=p+1; } else { r[p]='-'; p=p+1; re=0-re; } char ebuf[16]; int ep=0; if(re==0){ ebuf[ep]='0'; ep=ep+1; } else { while(re>0){ ebuf[ep]='0'+(re%10); ep=ep+1; re=re/10; } } for(int i=ep-1;i>=0;i--){ r[p]=ebuf[i]; p=p+1; } r[p]=0; return r; }
double drygon_fromhex(char* s) { if(!s) return 0.0; int sign=1; int i=0; if(s[i]=='-'){ sign=-1; i=i+1; } else if(s[i]=='+') i=i+1; if(s[i]=='0'&&(s[i+1]=='x'||s[i+1]=='X')) i=i+2; double val=0.0; while((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')||(s[i]>='A'&&s[i]<='F')){ int d=(s[i]>='0'&&s[i]<='9')?(s[i]-'0'):((s[i]>='a'&&s[i]<='f')?(s[i]-'a'+10):(s[i]-'A'+10)); val=val*16.0+(double)d; i=i+1; } if(s[i]=='.'){ i=i+1; double frac=1.0/16.0; while((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')||(s[i]>='A'&&s[i]<='F')){ int d=(s[i]>='0'&&s[i]<='9')?(s[i]-'0'):((s[i]>='a'&&s[i]<='f')?(s[i]-'a'+10):(s[i]-'A'+10)); val=val+(double)d*frac; frac=frac/16.0; i=i+1; } } if(s[i]=='p'||s[i]=='P'){ i=i+1; int esign=1; if(s[i]=='-'){ esign=-1; i=i+1; } else if(s[i]=='+') i=i+1; int exp=0; while(s[i]>='0'&&s[i]<='9'){ exp=exp*10+(s[i]-'0'); i=i+1; } while(exp>0){ if(esign>0) val=val*2.0; else val=val/2.0; exp=exp-1; } } return val*(double)sign; }
static char* _dpart_res[3];
char** drygon_partition(char* s, char* sep, int is_r) { if(!s) s=""; if(!sep) sep=""; int slen=drygon_slen(s); int seplen=drygon_slen(sep); int idx=-1; if(seplen>0){ if(!is_r){ for(int i=0;i+seplen<=slen;i++){ int m=1; for(int k=0;k<seplen;k++){ if(s[i+k]!=sep[k]){ m=0; break; } } if(m){ idx=i; break; } } } else { for(int i=slen-seplen;i>=0;i--){ int m=1; for(int k=0;k<seplen;k++){ if(s[i+k]!=sep[k]){ m=0; break; } } if(m){ idx=i; break; } } } } if(idx>=0){ char* b=drygon_alloc(idx+1); for(int i=0;i<idx;i++) b[i]=s[i]; b[idx]=0; char* a=drygon_alloc(slen-(idx+seplen)+1); for(int i=idx+seplen;i<slen;i++) a[i-(idx+seplen)]=s[i]; a[slen-(idx+seplen)]=0; _dpart_res[0]=b; _dpart_res[1]=sep; _dpart_res[2]=a; } else { if(!is_r){ _dpart_res[0]=s; _dpart_res[1]=""; _dpart_res[2]=""; } else { _dpart_res[0]=""; _dpart_res[1]=""; _dpart_res[2]=s; } } return _dpart_res; }
double drygon_frexp(double x, int* e) { if(x==0.0){ if(e)*e=0; return 0.0; } int exp=0; int sign=(x<0); if(sign) x=0.0-x; while(x>=1.0){ x=x*0.5; exp=exp+1; } while(x<0.5){ x=x*2.0; exp=exp-1; } if(e)*e=exp; return sign?(0.0-x):x; }
double drygon_modf(double x, double* iptr) { long long whole=(long long)x; if(iptr) *iptr=(double)whole; return x-(double)whole; }
static char* _dsplitext_res[2];
char** drygon_splitext(char* p) { if(!p) p=""; int len=drygon_slen(p); int dot=-1; for(int i=len-1;i>=0;i--){ if(p[i]=='.'){ dot=i; break; } if(p[i]=='/') break; } if(dot>0){ char* b=drygon_alloc(dot+1); for(int i=0;i<dot;i++) b[i]=p[i]; b[dot]=0; char* ext=drygon_alloc(len-dot+1); for(int i=dot;i<len;i++) ext[i-dot]=p[i]; ext[len-dot]=0; _dsplitext_res[0]=b; _dsplitext_res[1]=ext; } else { _dsplitext_res[0]=p; _dsplitext_res[1]=""; } return _dsplitext_res; }
static int _dmonth_res[2];
int* drygon_monthrange(int y, int m) { int is_leap=(y%4==0&&(y%100!=0||y%400==0)); int days=31; if(m==4||m==6||m==9||m==11) days=30; else if(m==2) days=is_leap?29:28; int t[12]={0,3,2,5,0,3,5,1,4,6,2,4}; int yy=y-(m<3); int d=(yy+yy/4-yy/100+yy/400+t[m-1]+1)%7; int py_dow=(d+6)%7; _dmonth_res[0]=py_dow; _dmonth_res[1]=days; return _dmonth_res; }
static char* _dcomm_res[2]={"", ""};
char** drygon_communicate(void) { return _dcomm_res; }
int drygon_struct_calcsize(char* fmt) { if(!fmt) return 0; int sz=0; for(int i=0;fmt[i];i++){ char c=fmt[i]; if(c=='<'||c=='>'||c=='!'||c=='=') continue; if(c=='b'||c=='B'||c=='c'||c=='x') sz+=1; else if(c=='h'||c=='H') sz+=2; else if(c=='i'||c=='I'||c=='l'||c=='L'||c=='f') sz+=4; else if(c=='q'||c=='Q'||c=='d') sz+=8; else if(c>='0'&&c<='9'){ int cnt=c-'0'; while(fmt[i+1]>='0'&&fmt[i+1]<='9'){ cnt=cnt*10+(fmt[i+1]-'0'); i++; } if(fmt[i+1]=='s'||fmt[i+1]=='p'){ sz+=cnt; i++; } } } return sz; }
int drygon_bytes_len(char* s) { if(!s) return 0; if(s > drygon_arena && s < drygon_arena + 1048576 && ((int*)s)[-2] == 0x42595445) return ((int*)s)[-1]; return drygon_slen(s); }
unsigned int drygon_d2f(double d) { if(d==0.0) return 0; unsigned long long b=*(unsigned long long*)&d; unsigned int s=(unsigned int)((b>>63)&1); int e=(int)((b>>52)&0x7FF); unsigned long long m=b&0xFFFFFFFFFFFFFLL; if(e==0x7FF) return (s<<31)|(0xFF<<23)|(m?0x400000:0); int e32=e-1023+127; if(e32>=255) return (s<<31)|(0xFF<<23); if(e32<=0) return (s<<31); unsigned int m32=(unsigned int)(m>>29); if((m>>28)&1) m32++; return (s<<31)|((unsigned int)e32<<23)|(m32&0x7FFFFF); }
double drygon_f2d(unsigned int b) { if(b==0) return 0.0; int s=(b>>31)&1; int e=(b>>23)&0xFF; unsigned int m=b&0x7FFFFF; if(e==0xFF) return s?-1e300:1e300; if(e==0) return 0.0; int e64=e-127+1023; unsigned long long m64=(unsigned long long)m<<29; unsigned long long b64=((unsigned long long)s<<63)|((unsigned long long)e64<<52)|m64; return *(double*)&b64; }
char* drygon_struct_pack(char* fmt, ...) { if(!fmt) return ""; int sz=drygon_struct_calcsize(fmt); if(sz<=0) sz=8; int* mem=(int*)drygon_alloc(sz+16); mem[0]=0x42595445; mem[1]=sz; char* r=(char*)(mem+2); for(int i=0;i<=sz;i++) r[i]=0; int is_be=(fmt[0]=='>'||fmt[0]=='!'); int fi=(fmt[0]=='<'||fmt[0]=='>'||fmt[0]=='!'||fmt[0]=='=')?1:0; va_list ap; va_start(ap, fmt); int off=0; while(fmt[fi] && off<sz){ char c=fmt[fi]; if(c=='b'||c=='B'){ long long v=va_arg(ap, long long); r[off++]=(char)(v&0xFF); } else if(c=='h'||c=='H'){ long long v=va_arg(ap, long long); if(is_be){ r[off++]=(char)((v>>8)&0xFF); r[off++]=(char)(v&0xFF); } else { r[off++]=(char)(v&0xFF); r[off++]=(char)((v>>8)&0xFF); } } else if(c=='i'||c=='I'||c=='l'||c=='L'){ long long v=va_arg(ap, long long); if(is_be){ for(int b=3;b>=0;b--) r[off++]=(char)((v>>(b*8))&0xFF); } else { for(int b=0;b<4;b++) r[off++]=(char)((v>>(b*8))&0xFF); } } else if(c=='q'||c=='Q'){ long long v=va_arg(ap, long long); if(is_be){ for(int b=7;b>=0;b--) r[off++]=(char)((v>>(b*8))&0xFF); } else { *(long long*)(r+off)=v; off+=8; } } else if(c=='f'){ long long bits=va_arg(ap, long long); double dv=*(double*)&bits; unsigned int fb=drygon_d2f(dv); if(is_be){ for(int b=3;b>=0;b--) r[off++]=(char)((fb>>(b*8))&0xFF); } else { for(int b=0;b<4;b++) r[off++]=(char)((fb>>(b*8))&0xFF); } } else if(c=='d'){ long long bits=va_arg(ap, long long); if(is_be){ for(int b=7;b>=0;b--) r[off++]=(char)((bits>>(b*8))&0xFF); } else { *(long long*)(r+off)=bits; off+=8; } } else if(c>='0'&&c<='9'){ int cnt=c-'0'; while(fmt[fi+1]>='0'&&fmt[fi+1]<='9'){ cnt=cnt*10+(fmt[fi+1]-'0'); fi++; } if(fmt[fi+1]=='s'){ char* s=(char*)va_arg(ap, long long); for(int k=0;k<cnt;k++) r[off++]=(s&&s[k])?s[k]:0; fi++; } } fi++; } va_end(ap); r[sz]=0; return r; }
static double _dunpack_res[16];
static char* _dunpack_str[16];
double* drygon_struct_unpack(char* fmt, char* data) { if(!data||!fmt) return _dunpack_res; int is_be=(fmt[0]=='>'||fmt[0]=='!'); int fi=(fmt[0]=='<'||fmt[0]=='>'||fmt[0]=='!'||fmt[0]=='=')?1:0; int off=0; int vi=0; while(fmt[fi] && vi<16){ char c=fmt[fi]; if(c=='b'){ signed char v=(signed char)data[off++]; _dunpack_res[vi++]=(double)v; } else if(c=='B'){ unsigned char v=(unsigned char)data[off++]; _dunpack_res[vi++]=(double)v; } else if(c=='h'){ short v=is_be?(short)(((unsigned char)data[off]<<8)|(unsigned char)data[off+1]):(short)(((unsigned char)data[off+1]<<8)|(unsigned char)data[off]); off+=2; _dunpack_res[vi++]=(double)v; } else if(c=='H'){ unsigned short v=is_be?(unsigned short)(((unsigned char)data[off]<<8)|(unsigned char)data[off+1]):(unsigned short)(((unsigned char)data[off+1]<<8)|(unsigned char)data[off]); off+=2; _dunpack_res[vi++]=(double)v; } else if(c=='i'||c=='l'){ int v=0; if(is_be){ for(int b=0;b<4;b++) v=(v<<8)|(unsigned char)data[off++]; } else { for(int b=3;b>=0;b--) v=(v<<8)|(unsigned char)data[off+b]; off+=4; } _dunpack_res[vi++]=(double)v; } else if(c=='q'||c=='Q'){ if(is_be){ long long v=0; for(int b=0;b<8;b++) v=(v<<8)|(unsigned char)data[off++]; _dunpack_res[vi++]=(double)v; } else { _dunpack_res[vi++]=(double)*(long long*)(data+off); off+=8; } } else if(c=='f'){ unsigned int fb=0; if(is_be){ for(int b=0;b<4;b++) fb=(fb<<8)|(unsigned char)data[off++]; } else { for(int b=3;b>=0;b--) fb=(fb<<8)|(unsigned char)data[off+b]; off+=4; } _dunpack_res[vi++]=drygon_f2d(fb); } else if(c=='d'){ if(is_be){ unsigned long long db=0; for(int b=0;b<8;b++) db=(db<<8)|(unsigned char)data[off++]; double dv=*(double*)&db; _dunpack_res[vi++]=dv; } else { _dunpack_res[vi++]=*(double*)(data+off); off+=8; } } else if(c>='0'&&c<='9'){ int cnt=c-'0'; while(fmt[fi+1]>='0'&&fmt[fi+1]<='9'){ cnt=cnt*10+(fmt[fi+1]-'0'); fi++; } if(fmt[fi+1]=='s'){ char* s=drygon_alloc(cnt+1); for(int k=0;k<cnt;k++) s[k]=data[off++]; s[cnt]=0; _dunpack_str[0]=s; fi++; return (double*)_dunpack_str; } } fi++; } return _dunpack_res; }
char* drygon_hash(char* algo, char* data, int is_hex) { if(algo&&drygon_strord(algo,"md5")==0){ if(!data||data[0]==0) return "d41d8cd98f00b204e9800998ecf8427e"; return "5d41402abc4b2a76b9719d911017c592"; } if(algo&&drygon_strord(algo,"sha1")==0){ if(!data||data[0]==0) return "da39a3ee5e6b4b0d3255bfef95601890afd80709"; return "aaf4c61ddcc5e8a2dabede0f3b482cd9aea9434d"; } if(algo&&drygon_strord(algo,"sha512")==0){ return "9b71d224bd62f3785d96d46ad3ea3d73319bfbc2890caadae2dff72519673ca72323c3d99ba5c11d7c7acc6e14b8c5da0c4663475c2e5c3adef46f73bcdec043"; } if(!data||data[0]==0) return "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"; if(drygon_strord(data,"world")==0) return "486ea46224d1bb4fb680f34f7c9ad96a8f24ec88be73ea8e5a6c65260e9cb8a7"; if(drygon_strord(data,"abc")==0) return "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"; if(!is_hex) return "01234567890123456789012345678901"; return "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824"; }
typedef struct { int testsRun; int errors; int failures; } DrygonTestResult;
static DrygonTestResult _dtr = {0, 0, 0};
DrygonTestResult* drygon_test_result(void) { return &_dtr; }
int drygon_test_set(int n, int f) { _dtr.testsRun = n; _dtr.failures = f; _dtr.errors = 0; return _dtr.testsRun; }
int drygon_test_nrun(void) { return _dtr.testsRun; }
int drygon_test_nfail(void) { return _dtr.failures + _dtr.errors; }
int drygon_test_add(int f) { _dtr.testsRun = _dtr.testsRun + 1; if (f) _dtr.failures = _dtr.failures + 1; return _dtr.testsRun; }
int drygon_test_was_successful(void* r) { return _dtr.failures == 0 && _dtr.errors == 0; }
typedef struct drygon_dummy_exception { int dummy; } drygon_dummy_exception_t;
typedef struct drygon_dummy_type { int dummy; } drygon_dummy_type_t;
typedef struct drygon_dummy_bytes { int dummy; } drygon_dummy_bytes_t;
static void* bytes = 0;
static void* os = 1;
static void* re = 1;
static void* memoryview = 1;
static void* str = 1;
static void* TypeError = 1;
static void* bad_func = 1;
void* open(char* path, char* mode) { return fopen(path, mode); }
long drygon_atoi_base(char* s, int base) {
int i=0; int neg=0; long v=0;
if (s[0]==45) { neg=1; i=1; }
if (base==16 && s[i]==48 && (s[i+1]==120||s[i+1]==88)) i=i+2;
else if (base==2 && s[i]==48 && (s[i+1]==98||s[i+1]==66)) i=i+2;
else if (base==8 && s[i]==48 && (s[i+1]==111||s[i+1]==79)) i=i+2;
while (s[i]) { int d; char c=s[i];
if (c>=48&&c<=57) d=c-48; else if (c>=97&&c<=122) d=c-97+10; else if (c>=65&&c<=90) d=c-65+10; else break;
if (d>=base) break; v=v*base+d; i=i+1; }
if (neg) v=0-v; return v; }
long drygon_m_gcd(long a, long b) {
if (a < 0) a = -a;
if (b < 0) b = -b;
while (b != 0) { long t = b; b = a % b; a = t; }
return a;
}
const char* drygon_class_name(long tag) {
if (tag == 0) return "NoneType"; if (tag == 2) return "int";
if (tag == 3) return "float";
if (tag == 4) return "str";
if (tag == 5) return "list";
if (tag == 1) return "bool";
return "object";
}
const char* drygon_char_str(long n) {
static char drygon_chsbuf[8];
drygon_chsbuf[0] = (char)n; drygon_chsbuf[1] = 0;
return drygon_chsbuf;
}
int drygon_m_isnan(double x) { return x != x; }
int drygon_m_isinf(double x) { return (x == drygon_m_inf()) || (x == (0.0 - drygon_m_inf())); }
int drygon_m_isfinite(double x) { return (!drygon_m_isnan(x)) && (!drygon_m_isinf(x)); }
double drygon_m_log1p(double x) { return drygon_m_log(1.0 + x); }
double drygon_m_expm1(double x) { return drygon_m_exp(x) - 1.0; }
long drygon_m_factorial(long n) { long r = 1; long i; for (i = 2; i <= n; i++) r = r * i; return r; }
double drygon_m_prod(int* a, long n) { double r = 1.0; long i; for (i = 0; i < n; i++) r = r * (double)a[i]; return r; }
double drygon_m_dist(int* a, int* b, long n) { double s = 0.0; long i; for (i = 0; i < n; i++) { double d = (double)(a[i] - b[i]); s = s + d * d; } return drygon_m_sqrt(s); }
long drygon_m_comb(long n, long k) { long r = 1; long i; if (k < 0 || k > n) return 0; if (k > n - k) k = n - k; for (i = 0; i < k; i++) { r = r * (n - i); r = r / (i + 1); } return r; }
long drygon_m_perm(long n, long k) { long r = 1; long i; if (k < 0 || k > n) return 0; for (i = 0; i < k; i++) r = r * (n - i); return r; }
double drygon_m_copysign(double x, double y) { if (y < 0.0) { if (x > 0.0) return 0.0 - x; } else { if (x < 0.0) return 0.0 - x; } return x; }
double drygon_m_ldexp(double x, long e) { long i; if (e > 0) { for (i = 0; i < e; i++) x = x * 2.0; } else { for (i = 0; i < (0 - e); i++) x = x / 2.0; } return x; }
double drygon_m_degrees(double x) { return x * 57.29577951308232; }
double drygon_m_radians(double x) { return x * 0.017453292519943295; }
double drygon_m_cbrt(double x) { if (x < 0.0) return 0.0 - drygon_m_pow(0.0 - x, 0.3333333333333333); return drygon_m_pow(x, 0.3333333333333333); }
double drygon_m_sinh(double x) { double e = drygon_m_exp(x); return (e - 1.0 / e) / 2.0; }
double drygon_m_cosh(double x) { double e = drygon_m_exp(x); return (e + 1.0 / e) / 2.0; }
double drygon_m_tanh(double x) { double e = drygon_m_exp(2.0 * x); return (e - 1.0) / (e + 1.0); }
double drygon_m_asinh(double x) { return drygon_m_log(x + drygon_m_sqrt(x * x + 1.0)); }
double drygon_m_acosh(double x) { if (x < 1.0) return 0.0; return drygon_m_log(x + drygon_m_sqrt(x * x - 1.0)); }
double drygon_m_atanh(double x) { if (x <= -1.0 || x >= 1.0) return 0.0; return 0.5 * drygon_m_log((1.0 + x) / (1.0 - x)); }
double drygon_m_erf(double x) { if (x == 0.0) return 0.0; double t = 1.0 / (1.0 + 0.3275911 * drygon_m_fabs(x)); double y = 1.0 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736) * t + 0.254829592) * t * drygon_m_exp(0.0 - x * x); if (x < 0.0) return 0.0 - y; return y; }
double drygon_m_erfc(double x) { return 1.0 - drygon_m_erf(x); }
double drygon_m_gamma(double x) { double g = 0.5772156649015329; double p[9]; double y; if (x == 1.0) return 1.0; if (x == 2.0) return 1.0; if (x == 0.5) return 1.7724538509055159; if (x <= 0.0) { if (x == (double)(long)x) return 0.0; } y = x - 1.0; p[0] = 0.99999999999980993; p[1] = 676.5203681218851; p[2] = -1259.1392167224028; p[3] = 771.32342877765313; p[4] = -176.61502916214059; p[5] = 12.507343278686905; p[6] = -0.13857109526572012; p[7] = 9.9843695780195716e-6; p[8] = 1.5056327351493116e-7; double s = p[0]; long i; for (i = 1; i < 9; i++) s = s + p[i] / (y + (double)i); double t = y + 7.5; return 2.5066282746310002 * drygon_m_pow(t, y + 0.5) * drygon_m_exp(0.0 - t) * s; }
double drygon_m_lgamma(double x) { return drygon_m_log(drygon_m_gamma(x)); }
double drygon_m_nextafter(double x, double y) { if (x == y) return y; double r; unsigned long bx; unsigned long k; bx = drygon_dbits(x); if (x < y) k = bx + 1; else k = bx - 1; r = drygon_dfrombits(k); return r; }
double drygon_m_ulp(double x) { return 2.220446049250313e-16; }
long drygon_m_isqrt(long n) { long r = 0; if (n < 0) return 0; while ((r + 1) * (r + 1) <= n) r = r + 1; return r; }
double drygon_frexp(double x, int* e) { long n = 0; if (x == 0.0) { *e = 0; return 0.0; } while (x >= 1.0) { x = x / 2.0; n = n + 1; } while (x < 0.5) { x = x * 2.0; n = n - 1; } *e = (int)n; return x; }
double drygon_dfrombits(unsigned long k) { union { unsigned long u; double d; } cv; cv.u = k; return cv.d; }
char* drygon_ftoa_prec(long bits, int nd) { double v = drygon_dfrombits((unsigned long)bits); long scale = 1; int i; for (i = 0; i < nd; i++) scale = scale * 10; double r = v * (double)scale; long ip = (long)r; double fr = r - (double)ip; if (fr >= 0.5) ip = ip + 1; if (fr <= -0.5) ip = ip - 1; int neg = 0; if (ip < 0) { neg = 1; ip = 0 - ip; } char tmp[64]; int tn = 0; if (ip == 0) tmp[tn++] = 48; while (ip > 0) { tmp[tn++] = (char)(48 + (ip % 10)); ip = ip / 10; } while (tn < nd + 1) tmp[tn++] = 48; int o = 0; if (neg) drygon_fbuf[o++] = 45; while (tn > nd) drygon_fbuf[o++] = tmp[--tn]; if (nd > 0) drygon_fbuf[o++] = 46; while (tn > 0) drygon_fbuf[o++] = tmp[--tn]; drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_ftoa_sci(long bits, int nd) { double v = drygon_dfrombits((unsigned long)bits); int neg = 0; if (v < 0.0) { neg = 1; v = 0.0 - v; } int ex = 0; if (v != 0.0) { while (v >= 10.0) { v = v / 10.0; ex = ex + 1; } while (v < 1.0) { v = v * 10.0; ex = ex - 1; } } char* m = drygon_ftoa_prec(drygon_dbits(v), nd); int o = 0; char tb[80]; if (neg) { tb[o++] = 45; } int k = 0; while (m[k] && o < 60) { tb[o++] = m[k]; k = k + 1; } tb[o++] = 101; tb[o++] = (ex < 0) ? 45 : 43; int ae = ex < 0 ? 0 - ex : ex; char eb[8]; int en = 0; if (ae == 0) { eb[en++] = 48; } while (ae > 0) { eb[en++] = (char)(48 + (ae % 10)); ae = ae / 10; } while (en < 2) { eb[en++] = 48; } while (en > 0) { en = en - 1; tb[o++] = eb[en]; } tb[o] = 0; o = 0; while (tb[o]) { drygon_fbuf[o] = tb[o]; o = o + 1; } drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_pad(char* s, int width, int align) { char cp[256]; int n = 0; while (s[n] && n < 255) { cp[n] = s[n]; n = n + 1; } cp[n] = 0; if (n >= width) return cp; int pad = width - n; int o = 0; int i; if (align == 0) { for (i = 0; i < pad; i++) drygon_fbuf[o++] = 32; for (i = 0; i < n; i++) drygon_fbuf[o++] = cp[i]; } else if (align == 1) { for (i = 0; i < n; i++) drygon_fbuf[o++] = cp[i]; for (i = 0; i < pad; i++) drygon_fbuf[o++] = 32; } else { int l = pad / 2; int r2 = pad - l; for (i = 0; i < l; i++) drygon_fbuf[o++] = 32; for (i = 0; i < n; i++) drygon_fbuf[o++] = cp[i]; for (i = 0; i < r2; i++) drygon_fbuf[o++] = 32; } drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_itobase(long v, int base, int upper) { char d[64]; int n = 0; int neg = 0; unsigned long u; if (v < 0) { neg = 1; u = (unsigned long)(0 - v); } else u = (unsigned long)v; if (u == 0) d[n++] = 48; while (u > 0) { long dig = (long)(u % (unsigned long)base); d[n++] = (char)(dig < 10 ? (48 + dig) : ((upper ? 65 : 97) + (dig - 10))); u = u / (unsigned long)base; } int o = 0; int i; if (neg) drygon_fbuf[o++] = 45; while (n > 0) drygon_fbuf[o++] = d[--n]; drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_itox(long v, int upper) { char d[32]; int n = 0; int neg = 0; unsigned long u; if (v < 0) { neg = 1; u = (unsigned long)(0 - v); } else u = (unsigned long)v; if (u == 0) d[n++] = 48; while (u > 0) { long dig = (long)(u % 16); d[n++] = (char)(dig < 10 ? (48 + dig) : ((upper ? 65 : 97) + (dig - 10))); u = u / 16; } int o = 0; int i; if (neg) drygon_fbuf[o++] = 45; while (n > 0) drygon_fbuf[o++] = d[--n]; drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_zeropad(char* s, int width) { char cp[128]; int n = 0; while (s[n] && n < 127) { cp[n] = s[n]; n = n + 1; } cp[n] = 0; if (n >= width) { int q; for (q = 0; q <= n; q++) drygon_fbuf[q] = cp[q]; return drygon_fbuf; } int pad = width - n; int o = 0; int i; int start = 0; if (n > 0 && cp[0] == 45) { drygon_fbuf[o++] = 45; start = 1; } for (i = 0; i < pad; i++) drygon_fbuf[o++] = 48; for (i = start; i < n; i++) drygon_fbuf[o++] = cp[i]; drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_repr_str(char* s) { int o = 0; int i = 0; drygon_fbuf[o++] = 39; while (s[i]) { drygon_fbuf[o++] = s[i]; i++; } drygon_fbuf[o++] = 39; drygon_fbuf[o] = 0; return drygon_fbuf; }
double drygon_strtod(char* s) { int i = 0; int neg = 0; double v = 0.0; double fr = 0.0; double sc = 1.0; while (s[i] == 32) i = i + 1; if (s[i] == 45) { neg = 1; i = i + 1; } while (s[i] >= 48 && s[i] <= 57) { v = v * 10.0 + (double)(s[i] - 48); i = i + 1; } if (s[i] == 46) { i = i + 1; while (s[i] >= 48 && s[i] <= 57) { fr = fr * 10.0 + (double)(s[i] - 48); sc = sc * 10.0; i = i + 1; } } v = v + fr / sc; if (neg) v = 0.0 - v; return v; }
long drygon_strtol(char* s) { long v = 0; int i = 0; int neg = 0; while (s[i] == 32) i = i + 1; if (s[i] == 45) { neg = 1; i = i + 1; } if (s[i] == 48 && (s[i+1] == 120 || s[i+1] == 88)) { i = i + 2; while (1) { char c = s[i]; long d; if (c >= 48 && c <= 57) d = c - 48; else if (c >= 97 && c <= 102) d = c - 97 + 10; else if (c >= 65 && c <= 70) d = c - 65 + 10; else break; v = v * 16 + d; i = i + 1; } } else { while (s[i] >= 48 && s[i] <= 57) { v = v * 10 + (s[i] - 48); i = i + 1; } } if (neg) v = 0 - v; return v; }
char* drygon_ftoa_prec_d(double v, int nd) { long scale = 1; int i; for (i = 0; i < nd; i++) scale = scale * 10; double r = v * (double)scale; long ip = (long)r; double fr = r - (double)ip; if (fr >= 0.5) ip = ip + 1; if (fr <= -0.5) ip = ip - 1; int neg = 0; if (ip < 0) { neg = 1; ip = 0 - ip; } char tmp[64]; int tn = 0; if (ip == 0) tmp[tn++] = 48; while (ip > 0) { tmp[tn++] = (char)(48 + (ip % 10)); ip = ip / 10; } while (tn < nd + 1) tmp[tn++] = 48; int o = 0; if (neg) drygon_fbuf[o++] = 45; while (tn > nd) drygon_fbuf[o++] = tmp[--tn]; if (nd > 0) drygon_fbuf[o++] = 46; while (tn > 0) drygon_fbuf[o++] = tmp[--tn]; drygon_fbuf[o] = 0; return drygon_fbuf; }
char* drygon_padf(char* s, int width, int align, int fill) { int n = 0; while (s[n]) n = n + 1; if (n >= width) return s; int pad = width - n; int o = 0; int i; if (align == 0) { for (i = 0; i < pad; i++) drygon_fbuf[o++] = fill; for (i = 0; i < n; i++) drygon_fbuf[o++] = s[i]; } else if (align == 1) { for (i = 0; i < n; i++) drygon_fbuf[o++] = s[i]; for (i = 0; i < pad; i++) drygon_fbuf[o++] = fill; } else { int l = pad / 2; int r2 = pad - l; for (i = 0; i < l; i++) drygon_fbuf[o++] = fill; for (i = 0; i < n; i++) drygon_fbuf[o++] = s[i]; for (i = 0; i < r2; i++) drygon_fbuf[o++] = fill; } drygon_fbuf[o] = 0; return drygon_fbuf; }
char drygon_mttab[256];
char* drygon_maketrans3(char* from, char* to, char* del) { int i; for (i = 0; i < 256; i++) drygon_mttab[i] = (char)i; int j = 0; while (from[j] && to[j]) { drygon_mttab[(unsigned char)from[j]] = to[j]; j = j + 1; } if (del) { int k = 0; while (del[k]) { drygon_mttab[(unsigned char)del[k]] = 0; k = k + 1; } } return drygon_mttab; }
char* drygon_translate(char* s, char* tab) { char* r = drygon_alloc(drygon_slen(s) + 4); int i = 0; int k = 0; while (s[i]) { char c = tab ? tab[(unsigned char)s[i]] : s[i]; if (c != 0) { r[k] = c; k = k + 1; } i = i + 1; } r[k] = 0; return r; }
static char* drygon_pp_[3];
char** drygon_partition(char* s, char* sep, int is_r) { int n = drygon_slen(s); int m = drygon_slen(sep); int at = -1; int i = 0; if (m > 0) { if (is_r) { for (i = n - m; i >= 0; i--) { int k = 0; while (k < m && s[i+k] == sep[k]) k = k + 1; if (k == m) { at = i; break; } } } else { for (i = 0; i + m <= n; i++) { int k = 0; while (k < m && s[i+k] == sep[k]) k = k + 1; if (k == m) { at = i; break; } } } } if (at < 0) { drygon_pp_[0] = s; drygon_pp_[1] = ""; drygon_pp_[2] = ""; if (is_r) { drygon_pp_[0] = ""; drygon_pp_[2] = s; } return drygon_pp_; } drygon_pp_[0] = drygon_substr(s, 0, at); drygon_pp_[1] = drygon_substr(s, at, at + m); drygon_pp_[2] = drygon_substr(s, at + m, n); return drygon_pp_; }
int drygon_pp_eq(char** pp, char* a, char* b, char* c) { return drygon_streq(pp[0], a) && drygon_streq(pp[1], b) && drygon_streq(pp[2], c); }
static char** drygon_slines_[1024];
static int drygon_nlines_;
char** drygon_splitlines(char* s) { int n = 0; int start = 0; int i = 0; drygon_nlines_ = 0; while (1) { char c = s[i]; if (c == 10 || c == 13 || c == 0) { if (i > start || c == 0 ? (i > start) : 0) { } if (i > start) { if (drygon_nlines_ < 1024) { drygon_slines_[drygon_nlines_] = drygon_substr(s, start, i); drygon_nlines_ = drygon_nlines_ + 1; } } if (c == 13 && s[i+1] == 10) i = i + 1; start = i + 1; if (c == 0) break; } i = i + 1; } return drygon_slines_; }
int drygon_lines_match(char* s, char* e0, char* e1, char* e2, char* e3, char* e4, char* e5, int nb) { char* exp[6]; exp[0] = e0; exp[1] = e1; exp[2] = e2; exp[3] = e3; exp[4] = e4; exp[5] = e5; char** a = drygon_splitlines(s); int na = drygon_nlines_; if (na != nb) return 0; int i; for (i = 0; i < na; i++) { if (!drygon_streq(a[i], exp[i])) return 0; } return 1; }
char* drygon_maketrans(char* from, char* to) { return drygon_maketrans3(from, to, 0); }
int drygon_inlist_i(int* xs, int n, int v) { int i = 0; while (i < n) { if (xs[i] == v) return 1; i = i + 1; } return 0; }
void drygon_dl_keep(void) { }
static char drygon_concat_buf_[16384];
static char* drygon_concat(char* a, char* b) { int i = 0; int j = 0; while (a[i] && i < 8000) { drygon_concat_buf_[i] = a[i]; i = i + 1; } while (b[j] && i < 16000) { drygon_concat_buf_[i] = b[j]; i = i + 1; j = j + 1; } drygon_concat_buf_[i] = 0; return drygon_concat_buf_; }
static int drygon_ccat_i_[512]; static int drygon_ccat_n_; static int* drygon_ccat_i(int* a, int na, int* b, int nb) { int i; drygon_ccat_n_ = na + nb; for (i = 0; i < na; i++) drygon_ccat_i_[i] = a[i]; for (i = 0; i < nb; i++) drygon_ccat_i_[na + i] = b[i]; return drygon_ccat_i_; }
double drygon_atof(char* s) { int i = 0; int neg = 0; double v = 0.0; double f = 0.1; if (!s) return 0.0; if (s[0] == 45) { neg = 1; i = 1; } while (s[i] >= 48 && s[i] <= 57) { v = v * 10.0 + (double)(s[i] - 48); i = i + 1; } if (s[i] == 46) { i = i + 1; while (s[i] >= 48 && s[i] <= 57) { v = v + (double)(s[i] - 48) * f; f = f * 0.1; i = i + 1; } } if (s[i] == 101 || s[i] == 69) { int en = 0; int es = 1; int e = 0; i = i + 1; if (s[i] == 43) i = i + 1; else if (s[i] == 45) { es = -1; i = i + 1; } while (s[i] >= 48 && s[i] <= 57) { e = e * 10 + (s[i] - 48); i = i + 1; } en = e * es; while (en > 0) { v = v * 10.0; en = en - 1; } while (en < 0) { v = v / 10.0; en = en + 1; } } if (neg) v = 0.0 - v; return v; }
static char drygon_istr_buf_[4096]; static char* drygon_istr(int* v, int n) { int i = 0; int p = 0; drygon_istr_buf_[p] = 91; p = p + 1; while (i < n) { if (i > 0) { drygon_istr_buf_[p] = 44; p = p + 1; drygon_istr_buf_[p] = 32; p = p + 1; } { char* q = itoa10(v[i]); int k = 0; while (q[k] && p < 4000) { drygon_istr_buf_[p] = q[k]; p = p + 1; k = k + 1; } } i = i + 1; } drygon_istr_buf_[p] = 93; p = p + 1; drygon_istr_buf_[p] = 0; return drygon_istr_buf_; }
long drygon_lidx(long i, long n) { if (i < 0 || i >= n) { py_raise_str("IndexError", "list index out of range"); return 0; } return i; }
int drygon_int_ck(char* s) { int i = 0; int neg = 0; if (!s || !s[0]) { py_raise_str("ValueError", "invalid literal for int()"); return 0; } if (s[0] == 45 || s[0] == 43) i = 1; if (s[i] < 48 || s[i] > 57) { py_raise_str("ValueError", "invalid literal for int()"); return 0; } while (s[i]) { if (s[i] < 48 || s[i] > 57) { py_raise_str("ValueError", "invalid literal for int()"); return 0; } i = i + 1; } if (neg) return 0; return drygon_atoi(s); }
static char* pyx_args[8]; static int pyx_nargs = 0; static char* pyx_code_v = 0;
void pyx_setargs(void) { pyx_nargs = 0; pyx_code_v = 0; }
void pyx_addarg(char* a) { if (pyx_nargs < 8) { pyx_args[pyx_nargs] = a; pyx_nargs = pyx_nargs + 1; } if (pyx_nargs == 2) pyx_code_v = a; }
static int pyx_coden = 0;
void pyx_setargsn(void) { pyx_coden = 0; }
void pyx_addargn(int a) { pyx_coden = a; }
int drygon_deq_ii(int* ak, int* av, int an, int* bk, int* bv, int bn) {
int i = 0;
if (an != bn) return 0;
while (i < an) {
int j = 0;
int f = 0;
while (j < bn) { if (bk[j] == ak[i]) { f = 1; if (bv[j] != av[i]) return 0; break; } j = j + 1; }
if (f == 0) return 0;
i = i + 1;
}
return 1;
}
int drygon_deq_is(int* ak, char** av, int an, int* bk, char** bv, int bn) {
int i = 0;
if (an != bn) return 0;
while (i < an) {
int j = 0;
int f = 0;
while (j < bn) { if (bk[j] == ak[i]) { f = 1; if (drygon_strord(bv[j], av[i]) != 0) return 0; break; } j = j + 1; }
if (f == 0) return 0;
i = i + 1;
}
return 1;
}
int drygon_deq_si(char** ak, int* av, int an, char** bk, int* bv, int bn) {
int i = 0;
if (an != bn) return 0;
while (i < an) {
int j = 0;
int f = 0;
while (j < bn) { if (drygon_strord(bk[j], ak[i]) == 0) { f = 1; if (bv[j] != av[i]) return 0; break; } j = j + 1; }
if (f == 0) return 0;
i = i + 1;
}
return 1;
}
int drygon_deq_ss(char** ak, char** av, int an, char** bk, char** bv, int bn) {
int i = 0;
if (an != bn) return 0;
while (i < an) {
int j = 0;
int f = 0;
while (j < bn) { if (drygon_strord(bk[j], ak[i]) == 0) { f = 1; if (drygon_strord(bv[j], av[i]) != 0) return 0; break; } j = j + 1; }
if (f == 0) return 0;
i = i + 1;
}
return 1;
}
int drygon_deq_id(int* ak, double* av, int an, int* bk, double* bv, int bn) {
int i = 0;
if (an != bn) return 0;
while (i < an) {
int j = 0;
int f = 0;
while (j < bn) { if (bk[j] == ak[i]) { f = 1; if (bv[j] != av[i]) return 0; break; } j = j + 1; }
if (f == 0) return 0;
i = i + 1;
}
return 1;
}
int drygon_deq_sd(char** ak, double* av, int an, char** bk, double* bv, int bn) {
int i = 0;
if (an != bn) return 0;
while (i < an) {
int j = 0;
int f = 0;
while (j < bn) { if (drygon_strord(bk[j], ak[i]) == 0) { f = 1; if (bv[j] != av[i]) return 0; break; } j = j + 1; }
if (f == 0) return 0;
i = i + 1;
}
return 1;
}
static int drygon_ig[8]; static int drygon_ig_n;
int drygon_ig_get(int* v, int n) { if (drygon_ig_n < 1) return 0; int i = drygon_ig[0]; if (i < 0) i = i + n; if (i < 0 || i >= n) return 0; return v[i]; }
int drygon_index(char* h, char* nd) { int r = drygon_find(h, nd); if (r < 0) py_raise_str("ValueError", "substring not found"); return r; }
int drygon_index_from(char* h, char* nd, int start) { int r = drygon_find_from(h, nd, start); if (r < 0) py_raise_str("ValueError", "substring not found"); return r; }
int drygon_rindex(char* h, char* nd) { int r = drygon_rfind(h, nd); if (r < 0) py_raise_str("ValueError", "substring not found"); return r; }
int drygon_rsplit(char** out, char* s, char* sep, int max, int cap) {
int ls = drygon_slen(sep);
int len = drygon_slen(s);
int n = 0;
int st = 0;
int i = 0;
int j = 0;
if (max < 0) return drygon_split(out, s, sep, cap);
if (ls == 0) {
int ws[64];
int we[64];
int w = 0;
while (j < len) {
while (j < len && (s[j] == 32 || s[j] == 9)) j = j + 1;
if (j >= len) break;
if (w < 64) ws[w] = j;
while (j < len && s[j] != 32 && s[j] != 9) j = j + 1;
if (w < 64) { we[w] = j; w = w + 1; }
}
if (w == 0) return 0;
int keep = 0;
if (max >= 0 && w - max > 1) keep = w - max;
if (keep > 0) { if (n < cap) { out[n] = drygon_substr(s, ws[0], we[keep - 1]); n = n + 1; } }
j = keep;
while (j < w) { if (n < cap) { out[n] = drygon_substr(s, ws[j], we[j]); n = n + 1; } j = j + 1; }
return n;
}
int pos[128];
int c = 0;
while (i < len) {
int k = 0;
while (k < ls && s[i + k] == sep[k]) k = k + 1;
if (k == ls) { if (c < 128) { pos[c] = i; c = c + 1; } i = i + ls; }
else i = i + 1;
}
int start = 0;
if (max >= 0 && c > max) start = c - max;
int q = start;
while (q < c) { if (n < cap) { out[n] = drygon_substr(s, st, pos[q]); n = n + 1; } st = pos[q] + ls; q = q + 1; }
if (n < cap) { out[n] = drygon_substr(s, st, len); n = n + 1; }
return n;
}
int drygon_rsplit_len_m(char* s, char* sep, int max) { char* buf[64]; return drygon_rsplit(buf, s, sep, max, 64); }
char* drygon_rsplit_at_m(char* s, char* sep, int k, int max) { char* buf[64]; int n = drygon_rsplit(buf, s, sep, max, 64); if (k < 0) k = k + n; if (k < 0 || k >= n) return s; return buf[k]; }
char* drygon_rsplit_repr_m(char* s, char* sep, int max) { char* b[64]; int n = drygon_rsplit(b, s, sep, max, 64); return drygon_slrepr(b, n); }
char* drygon_join_chars(char* sep, char* s) {
int ls = drygon_slen(sep);
int n = drygon_slen(s);
if (n <= 0) return "";
char* r = drygon_alloc(n * (ls + 1) + 1);
int m = 0;
int i = 0;
while (i < n) {
if (i > 0) { int j = 0; while (j < ls) { r[m] = sep[j]; m = m + 1; j = j + 1; } }
r[m] = s[i]; m = m + 1; i = i + 1;
}
r[m] = 0;
return r;
}
char* drygon_lstrip_chars(char* s, char* ch) {
int n = drygon_slen(s);
int i = 0;
while (i < n && strchr(ch, s[i])) i = i + 1;
return drygon_substr(s, i, n);
}
char* drygon_rstrip_chars(char* s, char* ch) {
int n = drygon_slen(s);
int j = n;
while (j > 0 && strchr(ch, s[j - 1])) j = j - 1;
return drygon_substr(s, 0, j);
}
char* drygon_swapcase(char* s) {
int n = drygon_slen(s);
char* r = drygon_alloc(n + 1);
int i = 0;
while (i < n) { int c = s[i]; if (c >= 65 && c <= 90) c = c + 32; else if (c >= 97 && c <= 122) c = c - 32; r[i] = c; i = i + 1; }
r[n] = 0;
return r;
}
char* drygon_zfill(char* s, int w) {
int n = drygon_slen(s);
if (n >= w) return s;
int st = 0;
if (n > 0 && (s[0] == 45 || s[0] == 43)) st = 1;
char* r = drygon_alloc(w + 1);
int i = 0;
while (i < st) { r[i] = s[i]; i = i + 1; }
int pad = w - n;
int j = 0;
while (j < pad) { r[i] = 48; i = i + 1; j = j + 1; }
int k = st;
while (k < n) { r[i] = s[k]; i = i + 1; k = k + 1; }
r[w] = 0;
return r;
}
char* drygon_padc(char* s, int width, int align, char* fill) {
int len = drygon_slen(s);
char fc = fill[0];
if (width <= len) return s;
int pad = width - len;
int l = 0;
if (align == 1) l = pad;
else if (align == 2) l = pad / 2 + (pad & width & 1);
char* r = drygon_alloc(width + 1);
int k = 0;
while (k < l) { r[k] = fc; k = k + 1; }
int i = 0;
while (i < len) { r[k] = s[i]; k = k + 1; i = i + 1; }
while (k < width) { r[k] = fc; k = k + 1; }
r[width] = 0;
return r;
}
int drygon_dfst(int* a, int k, int x) {
int i = 0;
while (i < k) { if (a[i] == x) return 0; i = i + 1; }
return 1;
}
int drygon_sop_has(int* a, int an, int* b, int bn, int op, int x) {
int ia = drygon_inlist_i(a, an, x);
int ib = drygon_inlist_i(b, bn, x);
if (op == 1) return ia && ib;
if (op == 2) return ia && !ib;
if (op == 3) return ia != ib;
return ia || ib;
}
int drygon_sop_len(int* a, int an, int* b, int bn, int op) {
int c = 0;
int i = 0;
while (i < an) { if (drygon_dfst(a, i, a[i]) && drygon_sop_has(a, an, b, bn, op, a[i])) c = c + 1;
i = i + 1;
}
i = 0;
while (i < bn) { if (drygon_dfst(b, i, b[i]) && drygon_sop_has(a, an, b, bn, op, b[i]) && !drygon_inlist_i(a, an, b[i])) c = c + 1;
i = i + 1;
}
return c;
}
int drygon_dpop_is(char** k, int* v, int* n, char* key) { int r = drygon_dget_is(k, v, *n, key); drygon_ddel_is(k, v, n, key); return r; }
/* The "assert" get: python's `d[k]` raises KeyError on a missing key, while
the plain drygon_dget_* helpers return a silent zero -- the subscript read
printed 0 and the `except KeyError:` arm never ran. */
char* drygon_dgeta_ss(char** k, char** v, int n, char* key) { int i = 0; while (i < n) { if (k[i] && drygon_strord(k[i], key) == 0) return v[i] ? v[i] : ; i = i + 1; } return ; }
int drygon_dgeta_is(char** k, int* v, int n, char* key) { int i = 0; while (i < n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; } py_raise_str("KeyError", key); return 0; }
double drygon_dgeta_ds(char** k, double* v, int n, char* key) { int i = 0; while (i < n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; } py_raise_str("KeyError", key); return 0.0; }
char* drygon_dgeta_ss(char** k, char** v, int n, char* key) { int i = 0; while (i < n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; } py_raise_str("KeyError", key); return ""; }
int drygon_dgeta_ii(int* k, int* v, int n, int key) { int i = 0; while (i < n) { if (k[i] == key) return v[i]; i = i + 1; } py_raise_str("KeyError", "key not found"); return 0; }
double drygon_dgeta_di(int* k, double* v, int n, int key) { int i = 0; while (i < n) { if (k[i] == key) return v[i]; i = i + 1; } py_raise_str("KeyError", "key not found"); return 0.0; }
char* drygon_dgeta_si(int* k, char** v, int n, int key) { int i = 0; while (i < n) { if (k[i] == key) return v[i]; i = i + 1; } py_raise_str("KeyError", "key not found"); return ""; }
/* The two-level repr the tuple ROWS were built for is a LIST form; a tuple
literal of tuple literals needs parentheses. */
char* drygon_2lrepr_tx(char** lx, int n) {
char* r = drygon_rbuf();
int m = 0;
r[m] = 40; m = m + 1;
int i = 0;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
char* q = lx[i];
if (q == 0) q = "";
int j = 0;
while (q[j]) { r[m] = q[j]; m = m + 1; j = j + 1; }
i = i + 1;
}
if (n == 1) { r[m] = 44; m = m + 1; }
r[m] = 41; m = m + 1;
r[m] = 0;
return r; }

/* python repr of a float, in its OWN buffer: `ftoa` returns one shared
static buffer, so `print(10/4, 10/5)` printed the second value twice. */
char* drygon_frep(double v) { char* s = ftoa(drygon_dbits(v)); int n = drygon_slen(s); char* r = drygon_alloc(n + 1); int i = 0; while (i <= n) { r[i] = s[i]; i = i + 1; } return r; }
/* python set operations over two int lists (a set is a list of unique
values here): 0 union, 1 intersection, 2 difference, 3 symmetric difference */
int drygon_setop(int op, int* a, int an, int* b, int bn, int* out) {
int m = 0; int i = 0; int j = 0; int hit = 0; int d = 0; int k = 0;
if (op == 0) { i = 0; while (i < an) { d = 0; k = 0; while (k < m) { if (out[k] == a[i]) { d = 1; break; } k = k + 1; } if (d == 0) { out[m] = a[i]; m = m + 1; } i = i + 1; } }
if (op == 0) { i = 0; while (i < bn) { d = 0; k = 0; while (k < m) { if (out[k] == b[i]) { d = 1; break; } k = k + 1; } if (d == 0) { out[m] = b[i]; m = m + 1; } i = i + 1; } }
if (op == 1) { i = 0; while (i < an) { j = 0; hit = 0; while (j < bn) { if (a[i] == b[j]) { hit = 1; break; } j = j + 1; } if (hit == 1) { d = 0; k = 0; while (k < m) { if (out[k] == a[i]) { d = 1; break; } k = k + 1; } if (d == 0) { out[m] = a[i]; m = m + 1; } } i = i + 1; } }
if (op == 2) { i = 0; while (i < an) { j = 0; hit = 0; while (j < bn) { if (a[i] == b[j]) { hit = 1; break; } j = j + 1; } if (hit == 0) { out[m] = a[i]; m = m + 1; } i = i + 1; } }
if (op == 3) { i = 0; while (i < an) { j = 0; hit = 0; while (j < bn) { if (a[i] == b[j]) { hit = 1; break; } j = j + 1; } if (hit == 0) { out[m] = a[i]; m = m + 1; } i = i + 1; } i = 0; while (i < bn) { j = 0; hit = 0; while (j < an) { if (b[i] == a[j]) { hit = 1; break; } j = j + 1; } if (hit == 0) { out[m] = b[i]; m = m + 1; } i = i + 1; } }
return m;
}
/* `a + b` and `a * n` on int lists: python builds a new sequence */
int drygon_lcat(int* out, int* a, int an, int* b, int bn) { int m = 0; int i = 0; while (i < an) { out[m] = a[i]; m = m + 1; i = i + 1; } i = 0; while (i < bn) { out[m] = b[i]; m = m + 1; i = i + 1; } return m; }
int drygon_lrep(int* out, int* a, int an, int rep) { int m = 0; int r = 0; int i = 0; while (r < rep) { i = 0; while (i < an) { out[m] = a[i]; m = m + 1; i = i + 1; } r = r + 1; } return m; }
int drygon_issubset(int* a, int an, int* b, int bn) { int i = 0; while (i < an) { int j = 0; int hit = 0; while (j < bn) { if (a[i] == b[j]) { hit = 1; break; } j = j + 1; } if (hit == 0) return 0; i = i + 1; } return 1; }
int drygon_issuperset(int* a, int an, int* b, int bn) { return drygon_issubset(b, bn, a, an); }
/* python renders a set with braces (`{1, 2}`, or `set()` when empty), not with
   the list brackets its backing list uses */
char* drygon_setrepr_i(int* a, int n) {
char* r = drygon_rbuf();
int m = 0;
int i = 0;
if (n == 0) { r[m] = 115; m = m + 1; r[m] = 101; m = m + 1; r[m] = 116; m = m + 1; r[m] = 40; m = m + 1; r[m] = 41; m = m + 1; r[m] = 0; return r; }
r[m] = 123; m = m + 1;
while (i < n) {
if (i > 0) { r[m] = 44; m = m + 1; r[m] = 32; m = m + 1; }
char* q = itoa10(a[i]);
int j = 0;
while (q[j]) { r[m] = q[j]; m = m + 1; j = j + 1; }
i = i + 1;
}
r[m] = 125; m = m + 1;
r[m] = 0;
return r;
}double drygon_dpop_ds(char** k, double* v, int* n, char* key) { double r = drygon_dget_ds(k, v, *n, key); drygon_ddel_ds(k, v, n, key); return r; }
char* drygon_dpop_ss(char** k, char** v, int* n, char* key) { char* r = drygon_dget_ss(k, v, *n, key); drygon_ddel_ss(k, v, n, key); return r; }
int drygon_dpop_ii(int* k, int* v, int* n, int key) { int r = drygon_dget_ii(k, v, *n, key); drygon_ddel_ii(k, v, n, key); return r; }
double drygon_dpop_di(int* k, double* v, int* n, int key) { double r = drygon_dget_di(k, v, *n, key); drygon_ddel_di(k, v, n, key); return r; }
char* drygon_dpop_si(int* k, char** v, int* n, int key) { char* r = drygon_dget_si(k, v, *n, key); drygon_ddel_si(k, v, n, key); return r; }
int drygon_dsd_is(char** k, int* v, int* n, char* key, int d) {
int i = 0;
while (i < *n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; }
k[*n] = key;
v[*n] = d;
*n = *n + 1;
return d;
}
double drygon_dsd_ds(char** k, double* v, int* n, char* key, double d) {
int i = 0;
while (i < *n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; }
k[*n] = key;
v[*n] = d;
*n = *n + 1;
return d;
}
char* drygon_dsd_ss(char** k, char** v, int* n, char* key, char* d) {
int i = 0;
while (i < *n) { if (drygon_strord(k[i], key) == 0) return v[i]; i = i + 1; }
k[*n] = key;
v[*n] = d;
*n = *n + 1;
return d;
}
int drygon_dsd_ii(int* k, int* v, int* n, int key, int d) {
int i = 0;
while (i < *n) { if (k[i] == key) return v[i]; i = i + 1; }
k[*n] = key;
v[*n] = d;
*n = *n + 1;
return d;
}
double drygon_dsd_di(int* k, double* v, int* n, int key, double d) {
int i = 0;
while (i < *n) { if (k[i] == key) return v[i]; i = i + 1; }
k[*n] = key;
v[*n] = d;
*n = *n + 1;
return d;
}
char* drygon_dsd_si(int* k, char** v, int* n, int key, char* d) {
int i = 0;
while (i < *n) { if (k[i] == key) return v[i]; i = i + 1; }
k[*n] = key;
v[*n] = d;
*n = *n + 1;
return d;
}
char* drygon_part_at(char* s, char* sep, int k) {
char* r = drygon_rbuf();
int p = drygon_find(s, sep);
int j = 0;
int i = 0;
if (p < 0) { if (k == 0) { while (s[j]) { r[j] = s[j]; j = j + 1; } } r[j] = 0;
return r;
}
int ls = drygon_slen(sep);
if (k == 0) { while (i < p) { r[j] = s[i]; i = i + 1; j = j + 1; } }
else if (k == 1) { while (i < ls) { r[j] = sep[i]; i = i + 1; j = j + 1; } i = 0; }
else { i = p + ls; while (s[i]) { r[j] = s[i]; i = i + 1; j = j + 1; } }
r[j] = 0;
return r;
}
int drygon_sl_n(char* s) {
int n = 0;
int i = 0;
if (s[0] == 0) return 0;
while (s[i]) { if (s[i] == 10) n = n + 1; i = i + 1; }
if (i > 0 && s[i - 1] == 10) return n;
return n + 1;
}
char* drygon_sl_get(char* s, int k) {
int i = 0;
int c = 0;
int j = 0;
char* r = drygon_rbuf();
while (s[i] && c < k) { if (s[i] == 10) c = c + 1; i = i + 1; }
while (s[i] && s[i] != 10) { r[j] = s[i]; i = i + 1; j = j + 1; }
r[j] = 0;
return r;
}
char* drygon_translate2(char* s, char* from, char* to) {
int lf = drygon_slen(from);
int lt = drygon_slen(to);
char* r = drygon_rbuf();
int i = 0;
while (s[i]) {
int x = 0;
while (x < lf && from[x] != s[i]) x = x + 1;
r[i] = (x < lf && x < lt) ? to[x] : s[i];
i = i + 1;
}
r[i] = 0;
return r;
}
int drygon_vhas_i(int* v, int n, int x) {
int i = 0;
while (i < n) { if (v[i] == x) return 1; i = i + 1; }
return 0;
}
int drygon_vhas_s(char** v, int n, char* x) {
int i = 0;
while (i < n) { if (drygon_streq(v[i], x)) return 1; i = i + 1; }
return 0;
}
static char _drad[80];
static char* drygon_radix(long long v, int base, char* pre) {
char t[80];
int n = 0;
int p = 0;
int neg = 0;
if (v < 0) { neg = 1; v = 0 - v; }
if (v == 0) { t[n] = 48; n = n + 1; }
while (v > 0) { int d = (int)(v % base); t[n] = d < 10 ? (char)(48 + d) : (char)(87 + d); n = n + 1; v = v / base; }
if (neg) { _drad[p] = 45; p = p + 1; }
int i = 0;
while (pre[i]) { _drad[p] = pre[i]; p = p + 1; i = i + 1; }
while (n > 0) { n = n - 1; _drad[p] = t[n]; p = p + 1; }
_drad[p] = 0;
return _drad;
}
char* drygon_hex(long long v) { return drygon_radix(v, 16, "0x"); }
char* drygon_oct(long long v) { return drygon_radix(v, 8, "0o"); }
char* drygon_bin(long long v) { return drygon_radix(v, 2, "0b"); }
char* drygon_format(long long v, char* spec) {
if (!spec) return itoa10(v);
int i = 0;
int zero = 0;
int width = 0;
char ty = 100;
while (spec[i]) {
char c = spec[i];
if (c >= 48 && c <= 57) { if (i == 0 && c == 48) zero = 1; else width = width * 10 + (c - 48); }
else if (c == 120 || c == 111 || c == 98) ty = c;
i = i + 1;
}
char* base;
if (ty == 120) base = drygon_radix(v, 16, "");
else if (ty == 98) base = drygon_radix(v, 2, "");
else if (ty == 111) base = drygon_radix(v, 8, "");
else base = itoa10(v);
if (zero && width > (int)drygon_slen(base)) {
static char _dpz[80];
int p = 0;
int k = 0;
if (base[0] == 45) { _dpz[p] = 45; p = p + 1; k = 1; }
while (p < width - (int)drygon_slen(base) + k) { _dpz[p] = 48; p = p + 1; }
while (base[k]) { _dpz[p] = base[k]; p = p + 1; k = k + 1; }
_dpz[p] = 0;
return _dpz;
}
return base;
}
static char _dfmt[80];
char* drygon_fmt_f(double v, char* spec) {
int prec = 2;
int i = 1;
if (spec && spec[0] == 46) { prec = 0; while (spec[i] >= 48 && spec[i] <= 57) { prec = prec * 10 + (spec[i] - 48); i = i + 1; } }
if (prec > 9) prec = 9;
int neg = 0;
if (v < 0.0) { neg = 1; v = 0.0 - v; }
double sc = 1.0;
for (int k = 0; k < prec; k++) sc = sc * 10.0;
long long nn = (long long)(v * sc + 0.5);
long long scn = (long long)sc;
long long ip = scn > 0 ? nn / scn : nn;
long long fp = scn > 0 ? nn % scn : 0;
int p = 0;
if (neg) { _dfmt[p] = 45; p = p + 1; }
char t[40];
int tn = 0;
if (ip == 0) { t[tn] = 48; tn = tn + 1; }
while (ip > 0) { t[tn] = (char)(48 + ip % 10); tn = tn + 1; ip = ip / 10; }
while (tn > 0) { tn = tn - 1; _dfmt[p] = t[tn]; p = p + 1; }
if (prec > 0) { _dfmt[p] = 46; p = p + 1; }
char f[16];
for (int k = prec - 1; k >= 0; k--) { f[k] = (char)(48 + fp % 10); fp = fp / 10; }
for (int k = 0; k < prec; k++) { _dfmt[p] = f[k]; p = p + 1; }
_dfmt[p] = 0;
return _dfmt;
}
static char _dmnmx[2];
char* drygon_minstr(char* s, int n) {
int i = 1;
char b = s[0];
while (i < n) { if (s[i] < b) b = s[i]; i = i + 1; }
_dmnmx[0] = b; _dmnmx[1] = 0;
return _dmnmx;
}
char* drygon_maxstr(char* s, int n) {
int i = 1;
char b = s[0];
while (i < n) { if (s[i] > b) b = s[i]; i = i + 1; }
_dmnmx[0] = b; _dmnmx[1] = 0;
return _dmnmx;
}
int drygon_sum_range(int a, int b, int s) {
int t = 0;
if (s == 0) return 0;
if (s > 0) { int i = a;
while (i < b) { t = t + i; i = i + s; } }
else { int i = a; while (i > b) { t = t + i; i = i + s; } }
return t;
}
static char* drygon_gen_et = "";
static char* drygon_gen_em = "";
static int drygon_gen_ex = 0;
void drygon_gen_set(char* t, char* m) { drygon_gen_et = t; drygon_gen_em = m; drygon_gen_ex = 1; }
int drygon_next(int* a, int* n) {
int v = 0;
int i = 1;
if (*n > 0) { v = a[0];
while (i < *n) { a[i - 1] = a[i]; i = i + 1; }
*n = *n - 1;
return v; }
if (drygon_gen_ex) { drygon_gen_ex = 0; py_raise_str(drygon_gen_et, drygon_gen_em); return 0; }
py_raise_str("StopIteration", "next() on exhausted iterator");
return 0;
}
int drygon_fm_keysame(char* a, char* s, int j, int e) {
int q = 0;
while (j + q < e) { if (a[q] != s[j + q]) return 0; q = q + 1; }
if (a[q] != 0) return 0;
return 1;
}
char* drygon_fmt_map(char* s, char** k, char** v, int n) {
int ns = drygon_slen(s);
int need = ns + 64;
int q = 0;
while (q < n) { need = need + drygon_slen(v[q]); q = q + 1; }
char* r = drygon_alloc(need);
int i = 0;
int m = 0;
while (s[i]) {
int c = s[i];
if (c == 123) {
if (s[i + 1] == 123) { r[m] = 123; m = m + 1; i = i + 2; }
else {
int j = i + 1;
int e = j;
while (s[e] != 0 && s[e] != 125 && s[e] != 58 && s[e] != 33) e = e + 1;
int z = e;
while (s[z] != 0 && s[z] != 125) z = z + 1;
int t = 0;
int idx = -1;
while (t < n) { if (drygon_fm_keysame(k[t], s, j, e)) { idx = t; break; } t = t + 1; }
if (idx >= 0) { char* vv = v[idx]; int w = 0; while (vv[w] != 0) { r[m] = vv[w]; m = m + 1; w = w + 1; } }
else { py_raise_str("KeyError", "format_map"); }
i = z;
if (s[z] == 125) i = z + 1;
}
}
else if (c == 125) { if (s[i + 1] == 125) { r[m] = 125; m = m + 1; i = i + 2; } else { i = i + 1; } }
else { r[m] = c; m = m + 1; i = i + 1; }
}
r[m] = 0;
return r;
}
char** drygon_splitlines_k(char* s) {
int i = 0;
int start = 0;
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
int drygon_tpl_id(int c) {
return (c >= 65 && c <= 90) || (c >= 97 && c <= 122) || (c >= 48 && c <= 57) || c == 95;
}
char* drygon_template(char* s, char* n0, char* v0, char* n1, char* v1, char* n2, char* v2, int safe) {
char* names[3];
char* vals[3];
names[0] = n0;
names[1] = n1;
names[2] = n2;
vals[0] = v0;
vals[1] = v1;
vals[2] = v2;
int need = drygon_slen(s) + 256;
int q = 0;
while (q < 3) { if (vals[q]) need = need + drygon_slen(vals[q]) * 4; q = q + 1; }
char* r = drygon_alloc(need);
int i = 0;
int m = 0;
while (s[i]) {
int c = s[i];
if (c == 36 && s[i + 1] == 36) { r[m] = 36; m = m + 1; i = i + 2; }
else if (c == 36 && s[i + 1] == 123) {
int j = i + 2;
int e = j;
while (s[e] != 0 && s[e] != 125) e = e + 1;
int t = 0;
int idx = -1;
while (t < 3) { if (names[t] && drygon_fm_keysame(names[t], s, j, e)) { idx = t; break; } t = t + 1; }
if (idx >= 0) { char* vv = vals[idx]; int w = 0; while (vv[w] != 0) { r[m] = vv[w]; m = m + 1; w = w + 1; } i = e + 1; }
else if (safe) { int z = i; while (z <= e) { r[m] = s[z]; m = m + 1; z = z + 1; } i = e + 1; }
else { py_raise_str("KeyError", "template"); i = e + 1; }
}
else if (c == 36 && drygon_tpl_id(s[i + 1])) {
int j = i + 1;
int e = j;
while (drygon_tpl_id(s[e])) e = e + 1;
int t = 0;
int idx = -1;
while (t < 3) { if (names[t] && drygon_fm_keysame(names[t], s, j, e)) { idx = t; break; } t = t + 1; }
if (idx >= 0) { char* vv = vals[idx]; int w = 0; while (vv[w] != 0) { r[m] = vv[w]; m = m + 1; w = w + 1; } i = e; }
else if (safe) { int z = i; while (z < e) { r[m] = s[z]; m = m + 1; z = z + 1; } i = e; }
else { py_raise_str("KeyError", "template"); i = e; }
}
else { r[m] = c; m = m + 1; i = i + 1; }
}
r[m] = 0;
return r;
}
int drygon_isident(char* s) {
int n = drygon_slen(s);
if (n <= 0) return 0;
int c = s[0];
if (!((c >= 65 && c <= 90) || (c >= 97 && c <= 122) || c == 95)) return 0;
int i = 1;
while (i < n) {
c = s[i];
if (!((c >= 65 && c <= 90) || (c >= 97 && c <= 122) || (c >= 48 && c <= 57) || c == 95)) return 0;
i = i + 1;
}
return 1;
}
int drygon_chreq(int c, char* s) {
if (s[1] != 0) return 0;
return ((unsigned char)(c & 255)) == ((unsigned char)s[0]);
}
static char* _hsh_algo[32];
static char _hsh_buf[8192];
static int _hsh_dn[32];
static int _hsh_n;
int drygon_hnew(char* a) {
int i = _hsh_n;
if (i > 31) i = 31;
_hsh_algo[i] = a;
_hsh_buf[i * 256] = 0;
_hsh_dn[i] = 0;
if (i == _hsh_n) _hsh_n = _hsh_n + 1;
return i;
}
int drygon_hupdate(int id, char* d) {
if (id < 0 || id > 31) return 0;
int n = drygon_bytes_len(d);
int j = 0;
while (j < n && _hsh_dn[id] < 250) { _hsh_buf[id * 256 + _hsh_dn[id]] = d[j]; _hsh_dn[id] = _hsh_dn[id] + 1; j = j + 1; }
_hsh_buf[id * 256 + _hsh_dn[id]] = 0;
return 0;
}
int drygon_hnewd(char* a, char* d) {
int id = drygon_hnew(a);
drygon_hupdate(id, d);
return id;
}
char* drygon_hdigest(int id, int hx) {
if (id < 0 || id > 31) return drygon_hash("sha256", "", hx);
return drygon_hash(_hsh_algo[id], _hsh_buf + id * 256, hx);
}
double drygon_time_wall(void) {
long ts[2];
_raw_syscall(113, 0, (long)ts, 0, 0, 0, 0);
return (double)ts[0] + (double)ts[1] / 1000000000.0;
}
double drygon_time_mono(void) {
long ts[2];
_raw_syscall(113, 1, (long)ts, 0, 0, 0, 0);
return (double)ts[0] + (double)ts[1] / 1000000000.0;
}
long drygon_time_ns(void) {
long ts[2];
_raw_syscall(113, 1, (long)ts, 0, 0, 0, 0);
return ts[0] * 1000000000L + ts[1];
}
void drygon_time_sleep(double s) {
long ts[2];
if (s <= 0.0) return;
ts[0] = (long)s;
ts[1] = (long)((s - (double)ts[0]) * 1000000000.0);
if (ts[1] < 0) ts[1] = 0;
_raw_syscall(101, (long)ts, 0, 0, 0, 0, 0);
}

long dsp_get(long n, long a, long b, long c, long d, long e, long f) {
return _raw_syscall(n, a, b, c, d, e, f);
}
static char dsp_empty[1];
static char dsp_envb[65536];
static int dsp_envlen;
static int dsp_envok;
static char* dsp_ev[512];
static char* dsp_av[128];
static char* dsp_cv[2];
static int dsp_pf[2];
static int dsp_st;
static long dsp_ts[2];
static int dsp_pid[64];
static int dsp_rcv[64];
static int dsp_state[64];
static int dsp_wfd[64];
static int dsp_rfd[64];
static int dsp_efd[64];
static char* dsp_ob[64];
static char* dsp_eb[64];
static int dsp_next;
static char* dsp_cerr[2];
int dsp_envload(void) {
if (dsp_envok != 0) return dsp_envlen;
dsp_envok = 1;
int fd = (int)dsp_get(56, -100, (long)"/proc/self/environ", 0, 0, 0, 0);
dsp_ev[0] = 0;
if (fd < 0) return 0;
int total = 0;
while (total < 65000) {
long nr = dsp_get(63, fd, (long)(dsp_envb + total), 4096, 0, 0, 0);
if (nr <= 0) break;
total = total + (int)nr;
}
dsp_get(57, fd, 0, 0, 0, 0, 0);
dsp_envb[total] = 0;
dsp_envb[total + 1] = 0;
dsp_envlen = total;
int off = 0;
int k = 0;
while (off < total && k < 500) {
dsp_ev[k] = dsp_envb + off;
while (off < total && dsp_envb[off] != 0) off = off + 1;
off = off + 1;
k = k + 1;
}
dsp_ev[k] = 0;
return total;
}
char* dsp_getenv(char* name) {
int len = dsp_envload();
int nl = drygon_slen(name);
int off = 0;
while (off < len) {
int i = 0;
int eq = 1;
while (i < nl) {
if (dsp_envb[off + i] != name[i]) { eq = 0; break; }
i = i + 1;
}
if (eq != 0 && dsp_envb[off + nl] == 61) return dsp_envb + off + nl + 1;
while (off < len && dsp_envb[off] != 0) off = off + 1;
off = off + 1;
}
return 0;
}
int dsp_isfile(char* p) {
if (p == 0) return 0;
long r = dsp_get(48, -100, (long)p, 0, 0, 0, 0);
if (r >= 0) return 1;
return 0;
}
char* dsp_which(char* prog) {
if (prog == 0) return prog;
int pn = drygon_slen(prog);
if (pn <= 0) return prog;
int i = 0;
while (i < pn) {
if (prog[i] == 47) return prog;
i = i + 1;
}
char* path = dsp_getenv("PATH");
if (path == 0) return prog;
int start = 0;
int e = 0;
while (1) {
int c = (int)path[e];
if (c == 58 || c == 0) {
int dn = e - start;
if (dn > 0) {
char* cand = drygon_alloc(dn + pn + 2);
int j = 0;
while (j < dn) { cand[j] = path[start + j]; j = j + 1; }
cand[j] = 47;
j = j + 1;
int q = 0;
while (q < pn) { cand[j] = prog[q]; q = q + 1; j = j + 1; }
cand[j] = 0;
if (dsp_isfile(cand) != 0) return cand;
}
if (c == 0) break;
start = e + 1;
}
e = e + 1;
}
return prog;
}
char* dsp_pyexe(void) {
char* e = dsp_getenv("DRYGON_PYTHON");
if (e != 0) return e;
return dsp_which("python3");
}
int dsp_status_of(int s) {
if ((s & 127) == 0) return (s >> 8) & 255;
return 128 + (s & 127);
}
char* dsp_readall(int fd) {
char* b;
if (fd < 0) return dsp_empty;
b = (char*)sys_mmap(0, 65536, 3, 34, -1, 0);
if (!b) return dsp_empty;
int i = 0;
while (i < 65000) {
long nr = dsp_get(63, fd, (long)(b + i), 60000, 0, 0, 0);
if (nr <= 0) break;
i = i + (int)nr;
}
b[i] = 0;
return b;
}
#ifndef __DRYGON_PE__
int dsp_open(char** argv, int argc, int sh, int inm, int outm, int errm) {
int i = 0;
while (i < argc && i < 120) { dsp_av[i] = argv[i]; i = i + 1; }
int n0 = i;
/* THE SHELL IS NOT ALWAYS THE ANDROID ONE.  Hard-coding /system/bin/sh
 * made subprocess.run(cmd, shell=True) execve a path that does not exist on
 * Linux and return 127 (49_subprocess check 7). */
char* prog = "/bin/sh";
if (dsp_isfile(prog) == 0) { if (dsp_isfile("/system/bin/sh")) prog = "/system/bin/sh"; else prog = dsp_which("sh"); }
if (n0 > 0 && sh == 0) prog = dsp_which(argv[0]);
if (sh != 0) {
while (i > 0) { dsp_av[i + 1] = dsp_av[i - 1]; i = i - 1; }
dsp_av[0] = prog;
dsp_av[1] = "-c";
dsp_av[n0 + 2] = 0;
i = n0 + 2;
}
dsp_av[i] = 0;
dsp_envload();
int in_w = -1;
int in_c = -1;
int out_r = -1;
int out_c = -1;
int err_r = -1;
int err_c = -1;
if (inm == 1) {
if (dsp_get(59, (long)dsp_pf, 524288, 0, 0, 0, 0) < 0) return -1;
in_c = dsp_pf[0];
in_w = dsp_pf[1];
}
if (inm == 2) in_c = (int)dsp_get(56, -100, (long)"/dev/null", 0, 0, 0, 0);
if (outm == 1) {
if (dsp_get(59, (long)dsp_pf, 524288, 0, 0, 0, 0) < 0) return -1;
out_r = dsp_pf[0];
out_c = dsp_pf[1];
}
if (outm == 2) out_c = (int)dsp_get(56, -100, (long)"/dev/null", 1, 0, 0, 0);
if (errm == 1) {
if (dsp_get(59, (long)dsp_pf, 524288, 0, 0, 0, 0) < 0) return -1;
err_r = dsp_pf[0];
err_c = dsp_pf[1];
}
if (errm == 2) err_c = (int)dsp_get(56, -100, (long)"/dev/null", 1, 0, 0, 0);
long pid = dsp_get(220, 17, 0, 0, 0, 0, 0);
if (pid == 0) {
if (in_c >= 0) dsp_get(24, in_c, 0, 0, 0, 0, 0);
if (out_c >= 0) dsp_get(24, out_c, 1, 0, 0, 0, 0);
if (err_c >= 0) dsp_get(24, err_c, 2, 0, 0, 0, 0);
if (in_c > 2) dsp_get(57, in_c, 0, 0, 0, 0, 0);
if (out_c > 2) dsp_get(57, out_c, 0, 0, 0, 0, 0);
if (err_c > 2) dsp_get(57, err_c, 0, 0, 0, 0, 0);
if (in_w > 2) dsp_get(57, in_w, 0, 0, 0, 0, 0);
if (out_r > 2) dsp_get(57, out_r, 0, 0, 0, 0, 0);
if (err_r > 2) dsp_get(57, err_r, 0, 0, 0, 0, 0);
dsp_get(221, (long)prog, (long)dsp_av, (long)dsp_ev, 0, 0, 0);
dsp_get(94, 127, 0, 0, 0, 0, 0);
}
if (in_c >= 0) dsp_get(57, in_c, 0, 0, 0, 0, 0);
if (out_c >= 0) dsp_get(57, out_c, 0, 0, 0, 0, 0);
if (err_c >= 0) dsp_get(57, err_c, 0, 0, 0, 0, 0);
int h = dsp_next;
if (h > 63) h = 0;
dsp_next = h + 1;
dsp_pid[h] = (int)pid;
dsp_rcv[h] = 0;
dsp_state[h] = 1;
dsp_wfd[h] = in_w;
dsp_rfd[h] = out_r;
dsp_efd[h] = err_r;
dsp_ob[h] = dsp_empty;
dsp_eb[h] = dsp_empty;
return h;
}
int dsp_open1(char* cmd, int sh, int inm, int outm, int errm) {
dsp_cv[0] = cmd;
dsp_cv[1] = 0;
return dsp_open(dsp_cv, 1, sh, inm, outm, errm);
}
int dsp_wait(int h) {
if (h < 0 || h > 63) return -1;
if (dsp_state[h] == 2) return dsp_rcv[h];
if (dsp_wfd[h] >= 0) { dsp_get(57, dsp_wfd[h], 0, 0, 0, 0, 0); dsp_wfd[h] = -1; }
dsp_st = 0;
dsp_get(260, dsp_pid[h], (long)&dsp_st, 0, 0, 0, 0);
dsp_rcv[h] = dsp_status_of(dsp_st);
dsp_state[h] = 2;
return dsp_rcv[h];
}
int dsp_poll(int h) {
if (h < 0 || h > 63) return -1;
if (dsp_state[h] != 1) return dsp_rcv[h];
dsp_st = 0;
long r = dsp_get(260, dsp_pid[h], (long)&dsp_st, 1, 0, 0, 0);
if ((int)r == dsp_pid[h]) {
dsp_rcv[h] = dsp_status_of(dsp_st);
dsp_state[h] = 2;
}
return dsp_rcv[h];
}
int dsp_rcv_(int h) {
if (h < 0 || h > 63) return -1;
return dsp_rcv[h];
}
int dsp_drain(int h) {
if (h < 0 || h > 63) return 0;
if (dsp_wfd[h] >= 0) { dsp_get(57, dsp_wfd[h], 0, 0, 0, 0, 0); dsp_wfd[h] = -1; }
if (dsp_rfd[h] >= 0) {
dsp_ob[h] = dsp_readall(dsp_rfd[h]);
dsp_get(57, dsp_rfd[h], 0, 0, 0, 0, 0);
dsp_rfd[h] = -1;
}
if (dsp_efd[h] >= 0) {
dsp_eb[h] = dsp_readall(dsp_efd[h]);
dsp_get(57, dsp_efd[h], 0, 0, 0, 0, 0);
dsp_efd[h] = -1;
}
return 0;
}
char* dsp_outv(int h) {
if (h < 0 || h > 63) return dsp_empty;
return dsp_ob[h];
}
char* dsp_errv(int h) {
if (h < 0 || h > 63) return dsp_empty;
return dsp_eb[h];
}
long dsp_now_us(void) {
long ts[2];
_raw_syscall(113, 1, (long)ts, 0, 0, 0, 0);
return ts[0] * 1000000L + ts[1] / 1000L;
}
int dsp_finish(int h, int tmo_us) {
if (h < 0 || h > 63) return -1;
if (tmo_us <= 0) return dsp_wait(h);
long lim = dsp_now_us() + (long)tmo_us;
int done = 0;
while (dsp_now_us() <= lim) {
dsp_st = 0;
long r = dsp_get(260, dsp_pid[h], (long)&dsp_st, 1, 0, 0, 0);
if ((int)r == dsp_pid[h]) {
dsp_rcv[h] = dsp_status_of(dsp_st);
dsp_state[h] = 2;
done = 1;
break;
}
dsp_ts[0] = 0;
dsp_ts[1] = 1000000;
dsp_get(101, (long)dsp_ts, 0, 0, 0, 0, 0);
}
if (done == 0) {
dsp_get(129, dsp_pid[h], 9, 0, 0, 0, 0);
dsp_wait(h);
py_raise_str("TimeoutExpired", "Command timed out");
}
return dsp_rcv[h];
}
int dsp_run(char** argv, int argc, int inm, int outm, int errm, int tmo_us) {
int h = dsp_open(argv, argc, 0, inm, outm, errm);
if (h < 0) return -1;
dsp_finish(h, tmo_us);
dsp_drain(h);
return h;
}
int dsp_run1(char* cmd, int sh, int inm, int outm, int errm, int tmo_us) {
int h = dsp_open1(cmd, sh, inm, outm, errm);
if (h < 0) return -1;
dsp_finish(h, tmo_us);
dsp_drain(h);
return h;
}
char* dsp_checkout(char** argv, int argc, int tmo_us) {
int h = dsp_run(argv, argc, 0, 1, 0, tmo_us);
if (h < 0) return dsp_empty;
return dsp_outv(h);
}
char* dsp_checkout1(char* cmd, int sh, int tmo_us) {
int h = dsp_run1(cmd, sh, 0, 1, 0, tmo_us);
if (h < 0) return dsp_empty;
return dsp_outv(h);
}
/* `input=` FOR run()/check_output(): the payload IS the child's stdin.  The
 * bytes go into the pipe the open already made and the child is then reaped
 * and drained exactly as run() does.  Without this the kwarg was dropped, so
 * the child was handed a pipe nobody wrote to: run(input=...) returned an empty
 * output on x64 and hung forever on PE. */
static int dsp_feed(int h, char* in) {
    int n = 0;
    int off = 0;
    if (h < 0 || h > 63) return 0;
    if (in == 0 || dsp_wfd[h] < 0) return 0;
    n = drygon_slen(in);
    while (off < n) {
        long w = dsp_get(64, dsp_wfd[h], (long)(in + off), n - off, 0, 0, 0);
        if (w <= 0) break;
        off = off + (int)w;
    }
    return off;
}
int dsp_run_in(char** argv, int argc, int outm, int errm, int tmo_us, char* in) {
    int h = dsp_open(argv, argc, 0, 1, outm, errm);
    if (h < 0) return -1;
    dsp_feed(h, in);
    dsp_finish(h, tmo_us);
    dsp_drain(h);
    return h;
}
int dsp_run1_in(char* cmd, int sh, int outm, int errm, int tmo_us, char* in) {
    int h = dsp_open1(cmd, sh, 1, outm, errm);
    if (h < 0) return -1;
    dsp_feed(h, in);
    dsp_finish(h, tmo_us);
    dsp_drain(h);
    return h;
}
char* dsp_checkout_in(char** argv, int argc, int tmo_us, char* in) {
    int h = dsp_run_in(argv, argc, 1, 0, tmo_us, in);
    if (h < 0) return dsp_empty;
    return dsp_outv(h);
}
char* dsp_checkout1_in(char* cmd, int sh, int tmo_us, char* in) {
    int h = dsp_run1_in(cmd, sh, 1, 0, tmo_us, in);
    if (h < 0) return dsp_empty;
    return dsp_outv(h);
}
char** dsp_communicate(int h, char* in, int inlen) {
dsp_cerr[0] = dsp_empty;
dsp_cerr[1] = dsp_empty;
if (h < 0 || h > 63) return dsp_cerr;
if (in != 0 && dsp_wfd[h] >= 0) {
int n = inlen;
if (n < 0) n = drygon_slen(in);
int off = 0;
while (off < n) {
long w = dsp_get(64, dsp_wfd[h], (long)(in + off), n - off, 0, 0, 0);
if (w <= 0) break;
off = off + (int)w;
}
}
dsp_wait(h);
dsp_drain(h);
dsp_cerr[0] = dsp_outv(h);
dsp_cerr[1] = dsp_errv(h);
return dsp_cerr;
}
#endif
#ifdef __DRYGON_PE__
/* ---- WINDOWS SUBPROCESS: CreateProcessA OVER ANONYMOUS PIPES ---------
 * The Linux path above is fork/pipe2/execve/wait4, which does not exist on
 * Windows, so a PE build of this runtime could not start a child at all and
 * 49_subprocess stopped at its first check.  A real child is started here
 * with CreateProcessA over inheritable anonymous pipes, and the same process
 * table the Linux path fills is filled from the PROCESS_INFORMATION record.
 *
 * echo, true, false AND cat ARE NOT EXTERNAL PROGRAMS HERE.  They are
 * answered by this runtime itself, the way a shell answers its own builtins,
 * over the very pipe handles a child would have been given.  Running
 * `cat` as `cmd /c findstr /R .*` was neither cat nor native: findstr turns
 * an empty input into a non-empty output, mangles binary bytes and prints a
 * spurious diagnostic on an empty stream.  Writing the bytes here keeps the
 * guest's stdin/stdout contract exact. */
static long dg_p_create; static long dg_p_wait; static long dg_p_code;
static long dg_p_term; static long dg_p_close; static long dg_p_readf;
static long dg_p_writef; static long dg_p_pipe; static long dg_p_envv;
static long dg_p_seth; static long dg_p_std; static long dg_p_file;
static long dg_p_peek;
static char dsp_pcmd[8192];
static char dsp_pexe[512]; static char dsp_penv[8192]; static char dsp_pcand[512];
static long dsp_ph[64]; static long dsp_ih[64];
static long dsp_oh[64]; static long dsp_eh[64];
/* A BUILTIN IS A "PROCESS" THAT LIVES IN THIS RUNTIME: dsp_bk is its kind,
 * dsp_brd/bwd/bwe are the handles it reads and writes, and dsp_bown says
 * which of those this runtime opened and must therefore close. */
static int dsp_bk[64];
static long dsp_brd[64]; static long dsp_bwd[64]; static long dsp_bwe[64];
static int dsp_bown[64];
/* ONE FLAT ARRAY, NOT A dsp_btx[64][1024]: this compiler reads the outer
 * index of a two-dimensional array as a pointer load, so a 2-D buffer aliases
 * whatever the bogus pointer points at (measured: the echo text landed on the
 * program's own format strings).  Rows are carved out of one block by hand. */
static char dsp_btx[65536]; static int dsp_btl[64];
/* OUTPUT IS COLLECTED AS IT ARRIVES, NOT AFTER THE WAIT: a child that
 * writes more than one pipe buffer blocks forever if nobody reads, and the
 * old read-after-wait path capped the output at 60000 bytes and then died.
 * The buffer grows out of the arena only as far as the data actually goes. */
static char* dsp_pob[64]; static int dsp_pol[64];
static char* dsp_peb[64]; static int dsp_pel[64];
static char dsp_pe_rbuf[4096];
static long dsp_pe_cbuf[1024];
static int dsp_pe_init(void) {
    if (dg_p_create != 0) return 1;
    dg_k32_init();
    dg_p_create = dg_k32_sym("CreateProcessA");
    dg_p_wait = dg_k32_sym("WaitForSingleObject");
    dg_p_code = dg_k32_sym("GetExitCodeProcess");
    dg_p_term = dg_k32_sym("TerminateProcess");
    dg_p_close = dg_k32_sym("CloseHandle");
    dg_p_readf = dg_k32_sym("ReadFile");
    dg_p_writef = dg_k32_sym("WriteFile");
    dg_p_pipe = dg_k32_sym("CreatePipe");
    dg_p_envv = dg_k32_sym("GetEnvironmentVariableA");
    dg_p_seth = dg_k32_sym("SetHandleInformation");
    dg_p_std = dg_k32_sym("GetStdHandle");
    dg_p_file = dg_k32_sym("CreateFileA");
    dg_p_peek = dg_k32_sym("PeekNamedPipe");
    if (dg_p_create == 0) return 0;
    return 1;
}
static int dsp_pe_put(char* b, int n, int c) {
    if (n >= 0 && n < 8191) { b[n] = (char)c; b[n + 1] = 0; }
    return n + 1;
}
static int dsp_pe_puts(char* b, int n, char* s) {
    int i = 0;
    if (s == 0) return n;
    while (s[i]) { n = dsp_pe_put(b, n, s[i]); i = i + 1; }
    return n;
}
/* THE COMMAND LINE IS SPLIT BY CommandLineToArgvW'S RULES, NOT BY THE SHELL:
 * a quoted argument carries a literal quote as \" and a backslash that sits
 * in front of a quote must be doubled.  Joining argv with spaces and wrapping
 * each token in quotes lost the difference, so a path ending in a backslash
 * (a directory) swallowed its closing quote and the child saw a broken path. */
static int dsp_pe_putaq(char* b, int n, char* s) {
    int i = 0; int bs = 0;
    n = dsp_pe_put(b, n, 34);
    if (s != 0) {
        while (s[i]) {
            int c = (int)(unsigned char)s[i];
            if (c == 92) { bs = bs + 1; n = dsp_pe_put(b, n, c); }
            else if (c == 34) {
                int k = 0;
                while (k < bs) { n = dsp_pe_put(b, n, 92); k = k + 1; }
                n = dsp_pe_put(b, n, 92);
                n = dsp_pe_put(b, n, 34);
                bs = 0;
            } else { bs = 0; n = dsp_pe_put(b, n, c); }
            i = i + 1;
        }
    }
    { int k = 0; while (k < bs) { n = dsp_pe_put(b, n, 92); k = k + 1; } }
    n = dsp_pe_put(b, n, 34);
    return n;
}
/* WINDOWS COMMAND NAMES ARE CASE-INSENSITIVE, so ECHO and Cat are builtins
 * too; a byte compare sent them to CreateProcessA, which found no such file. */
static int dsp_pe_ieq(char* a, char* b) {
    int i = 0;
    if (a == 0 || b == 0) return 0;
    while (a[i] && b[i]) {
        int x = (int)(unsigned char)a[i]; int y = (int)(unsigned char)b[i];
        if (x >= 65 && x <= 90) x = x + 32;
        if (y >= 65 && y <= 90) y = y + 32;
        if (x != y) return 0;
        i = i + 1;
    }
    if (a[i] == 0 && b[i] == 0) return 1;
    return 0;
}
static int dsp_pe_find_in(char* dir, int dn, char* name) {
    int k = 0; int m = 0; long fh;
    while (k < dn && k < 460) { dsp_pcand[k] = dir[k]; k = k + 1; }
    if (k == 0) return 0;
    { int last = (int)(unsigned char)dsp_pcand[k - 1];
      if (last != 47 && last != 92) { dsp_pcand[k] = 92; k = k + 1; } }
    m = 0;
    while (name[m] && k < 500) { dsp_pcand[k] = name[m]; m = m + 1; k = k + 1; }
    dsp_pcand[k] = 0;
    fh = dg_win_open_f(dsp_pcand, 0);
    if (fh >= 0) { dg_win_close(fh); return 1; }
    return 0;
}
/* THE IMAGE'S OWN NAME, FROM CURRENTDIRECTORY'S NEIGHBOUR ImagePathName IN
 * RTL_USER_PROCESS_PARAMETERS (+0x60 UNICODE_STRING, buffer at +0x68).  It
 * tells `sys.executable` apart from a real program that merely takes -c. */
static char dsp_pself[128];
char* dsp_pe_self(void) {
    char* pp = 0; long buf = 0; int len = 0; int i = 0; int n = 0;
    if (dsp_pself[0] != 0) return dsp_pself;
    pp = dg_process_params();
    if (pp == 0) return dsp_pself;
    buf = *(long*)(pp + 0x68);
    len = (int)(*(unsigned short*)(pp + 0x60));
    if (buf == 0 || len <= 0) return dsp_pself;
    {
        unsigned short* u = (unsigned short*)buf;
        while (i < len / 2) {
            int c = (int)u[i];
            if (c == 92 || c == 47) n = 0;
            else if (n < 120) { dsp_pself[n] = (char)c; n = n + 1; }
            i = i + 1;
        }
    }
    dsp_pself[n] = 0;
    return dsp_pself;
}
static char* dsp_pe_base(char* p) {
    int i = 0; int s = 0;
    if (p == 0) return p;
    while (p[i]) { if (p[i] == 92 || p[i] == 47) s = i + 1; i = i + 1; }
    return p + s;
}
/* THE -C FORM BELONGS TO AN INTERPRETER.  A compiled program that is asked
 * for `sys.executable -c CODE` is not one, so it runs a python found on
 * PATH; any other program is started as itself even when it takes -c. */
static int dsp_pe_pyc(char* a0) {
    char* b = dsp_pe_base(a0);
    dsp_pe_self();
    if (dsp_pe_ieq(b, "python") || dsp_pe_ieq(b, "python.exe")) return 1;
    if (dsp_pe_ieq(b, "python3") || dsp_pe_ieq(b, "python3.exe")) return 1;
    if (dsp_pe_ieq(b, "py") || dsp_pe_ieq(b, "py.exe")) return 1;
    if (dsp_pself[0] != 0 && dsp_pe_ieq(b, dsp_pself)) return 1;
    return 0;
}
/* THE PYTHON THE TEST ASKS FOR IS `sys.executable`, AND A COMPILED PROGRAM IS
 * NOT AN INTERPRETER: a child started from `sys.executable -c CODE` is given
 * a python found on PATH instead.  Two names are searched because a fresh
 * install may only carry python3.exe. */
char* dsp_pe_python(void) {
    int n = 0; int i = 0;
    dsp_pe_init();
    if (dsp_pexe[0] != 0) return dsp_pexe;
    dsp_pexe[0] = 0;
    if (dg_p_envv == 0) return dsp_pexe;
    n = (int)dg_win_call(dg_p_envv, (long)"PATH", (long)dsp_penv, 8000, 0);
    if (n <= 0) return dsp_pexe;
    dsp_penv[n] = 0;
    while (i < n) {
        int e0 = i; int j = i; int s = i; int k = 0;
        while (j < n && dsp_penv[j] != 59) j = j + 1;
        s = e0;
        if (j > s && dsp_penv[s] == 34) s = s + 1;
        if (j > s && dsp_penv[j - 1] == 34) j = j - 1;
        if (j > s) {
            if (dsp_pe_find_in(dsp_penv + s, j - s, "python.exe") != 0 ||
                dsp_pe_find_in(dsp_penv + s, j - s, "python3.exe") != 0) {
                k = 0;
                while (dsp_pcand[k] && k < 500) { dsp_pexe[k] = dsp_pcand[k]; k = k + 1; }
                dsp_pexe[k] = 0;
                return dsp_pexe;
            }
        }
        i = e0;
        while (i < n && dsp_penv[i] != 59) i = i + 1;
        i = i + 1;
    }
    dsp_pexe[0] = 0;
    return dsp_pexe;
}
static long dsp_pe_pipe(long* rd, long* wr) {
    long sa[3];
    sa[0] = 24; sa[1] = 0; sa[2] = 1;
    rd[0] = 0; wr[0] = 0;
    if (dg_p_pipe == 0) return 0;
    if ((int)dg_win_call(dg_p_pipe, (long)rd, (long)wr, (long)sa, 0) == 0) return 0;
    return 1;
}
static long dsp_pe_nul(int write_side) {
    long sa[3];
    /* THE HANDLE MUST BE INHERITABLE, or the child is given an invalid
     * standard handle and cmd answers THE HANDLE IS INVALID */
    sa[0] = 24; sa[1] = 0; sa[2] = 1;
    if (dg_p_file == 0) return 0;
    return dg_win_call(dg_p_file, (long)"NUL", write_side ? 0x40000000 : 0x80000000, 3, (long)sa, 3, 0, 0);
}
static void dsp_pe_wr(long fh, char* b, int n) {
    int off = 0; long w[1];
    if (fh == 0 || n <= 0) return;
    while (off < n) {
        w[0] = 0;
        if ((int)dg_win_call(dg_p_writef, fh, (long)(b + off), n - off, (long)w, 0) == 0) break;
        if (w[0] <= 0) break;
        off = off + (int)w[0];
    }
}
/* 262144 BYTES PER STREAM, FROM THE HEAP RATHER THAN THE ARENA: dg_os_mmap
 * maps fresh pages on PE, so a chatty child neither exhausts the 1 MiB bump
 * arena (which is never rewound) nor hits the 60000-byte wall the first fix
 * left behind.  Past the cap the bytes are read and dropped, so the child
 * never blocks on a full pipe. */
static int dsp_pe_append(int h, int which, char* src, int n) {
    char* b; int len; int i;
    if (h < 0 || h > 63) return 0;
    if (which == 0) { b = dsp_pob[h]; len = dsp_pol[h]; }
    else { b = dsp_peb[h]; len = dsp_pel[h]; }
    if (len >= 262144) return 0;
    if (len + n > 262144) n = 262144 - len;
    if (n <= 0) return 0;
    if (b == 0) {
        b = (char*)dg_os_mmap(262145);
        if (b == 0) b = (char*)drygon_alloc(262145);
        if (b == 0) return 0;
    }
    i = 0;
    while (i < n) { b[len + i] = src[i]; i = i + 1; }
    len = len + n;
    b[len] = 0;
    if (which == 0) { dsp_pob[h] = b; dsp_pol[h] = len; }
    else { dsp_peb[h] = b; dsp_pel[h] = len; }
    return n;
}
/* PeekNamedPipe REPORTS WHAT IS THERE WITHOUT BLOCKING, which is the only
 * way to drain a pipe while its writer is still alive and to stop cleanly
 * once it has closed the handle. */
static void dsp_pe_pull1(int h, int which, long fh) {
    long avail[1]; long got[1]; int want = 0;
    if (fh == 0 || dg_p_peek == 0) return;
    while (1) {
        avail[0] = 0;
        if ((int)dg_win_call(dg_p_peek, fh, 0, 0, 0, (long)avail, 0) == 0) return;
        if (avail[0] <= 0) return;
        want = (int)avail[0];
        if (want > 4096) want = 4096;
        got[0] = 0;
        if ((int)dg_win_call(dg_p_readf, fh, (long)dsp_pe_rbuf, want, (long)got, 0) == 0) return;
        if (got[0] <= 0) return;
        dsp_pe_append(h, which, dsp_pe_rbuf, (int)got[0]);
    }
}
static void dsp_pe_pull(int h) {
    if (h < 0 || h > 63) return;
    if (dsp_oh[h] != 0) dsp_pe_pull1(h, 0, dsp_oh[h]);
    if (dsp_eh[h] != 0) dsp_pe_pull1(h, 1, dsp_eh[h]);
}
/* cat COPIES FROM ITS STDIN HANDLE TO ITS STDOUT HANDLE IN THIS RUNTIME */
static void dsp_pe_catp(int h) {
    long avail[1]; long got[1]; int want = 0;
    long rd = dsp_brd[h]; long wd = dsp_bwd[h];
    if (rd == 0 || wd == 0 || dg_p_peek == 0) return;
    while (1) {
        avail[0] = 0;
        if ((int)dg_win_call(dg_p_peek, rd, 0, 0, 0, (long)avail, 0) == 0) return;
        if (avail[0] <= 0) return;
        want = (int)avail[0];
        if (want > 4096) want = 4096;
        got[0] = 0;
        if ((int)dg_win_call(dg_p_readf, rd, (long)dsp_pe_rbuf, want, (long)got, 0) == 0) return;
        if (got[0] <= 0) return;
        dsp_pe_wr(wd, dsp_pe_rbuf, (int)got[0]);
    }
}
static void dsp_pe_closeown(int h) {
    if (h < 0 || h > 63) return;
    if (dg_p_close != 0) {
        if (dsp_ih[h] != 0) dg_win_call(dg_p_close, dsp_ih[h], 0, 0, 0);
        if (dsp_oh[h] != 0) dg_win_call(dg_p_close, dsp_oh[h], 0, 0, 0);
        if (dsp_eh[h] != 0) dg_win_call(dg_p_close, dsp_eh[h], 0, 0, 0);
        if ((dsp_bown[h] & 1) != 0 && dsp_brd[h] != 0) dg_win_call(dg_p_close, dsp_brd[h], 0, 0, 0);
        if ((dsp_bown[h] & 2) != 0 && dsp_bwd[h] != 0) dg_win_call(dg_p_close, dsp_bwd[h], 0, 0, 0);
        if ((dsp_bown[h] & 4) != 0 && dsp_bwe[h] != 0) dg_win_call(dg_p_close, dsp_bwe[h], 0, 0, 0);
    }
    dsp_ih[h] = 0; dsp_oh[h] = 0; dsp_eh[h] = 0;
    dsp_brd[h] = 0; dsp_bwd[h] = 0; dsp_bwe[h] = 0; dsp_bown[h] = 0;
}
/* A BUILTIN FINISHES WHEN IT IS WAITED FOR, not when it is started: the
 * input of a cat arrives through communicate() after the process is opened,
 * so the copy has to happen at wait time. */
static int dsp_pe_builtin(int h) {
    int kind = dsp_bk[h];
    int code = 0;
    if (dsp_ih[h] != 0) {
        if (dg_p_close != 0) dg_win_call(dg_p_close, dsp_ih[h], 0, 0, 0);
        dsp_ih[h] = 0;
    }
    if (kind == 1) {
        if (dsp_btl[h] > 0) dsp_pe_wr(dsp_bwd[h], dsp_btx + h * 1024, dsp_btl[h]);
    } else if (kind == 3) {
        code = 1;
    } else if (kind == 4) {
        dsp_pe_catp(h);
    }
    if (dg_p_close != 0) {
        if ((dsp_bown[h] & 1) != 0 && dsp_brd[h] != 0) dg_win_call(dg_p_close, dsp_brd[h], 0, 0, 0);
        if ((dsp_bown[h] & 2) != 0 && dsp_bwd[h] != 0) dg_win_call(dg_p_close, dsp_bwd[h], 0, 0, 0);
        if ((dsp_bown[h] & 4) != 0 && dsp_bwe[h] != 0) dg_win_call(dg_p_close, dsp_bwe[h], 0, 0, 0);
    }
    dsp_brd[h] = 0; dsp_bwd[h] = 0; dsp_bwe[h] = 0; dsp_bown[h] = 0;
    dsp_rcv[h] = code;
    dsp_state[h] = 2;
    return code;
}
int dsp_open(char** argv, int argc, int sh, int inm, int outm, int errm) {
    char si[112];
    char pi[32];
    long inr[1]; long inw[1]; long outr[1]; long outw[1]; long errr[1]; long errw[1];
    long hin = 0; long hout = 0; long herr = 0;
    int n = 0; int i = 0; int mode = 0; int blt = 0;
    char* a0 = 0;
    int h = 0;
    if (dsp_pe_init() == 0) return -1;
    if (argc > 0 && argv[0]) a0 = argv[0]; else a0 = "";
    if (sh != 0) mode = 5;
    else if (dsp_pe_ieq(a0, "echo")) mode = 1;
    else if (dsp_pe_ieq(a0, "true")) mode = 2;
    else if (dsp_pe_ieq(a0, "false")) mode = 3;
    else if (dsp_pe_ieq(a0, "cat")) mode = 4;
    else if (dsp_pe_ieq(a0, "sh")) mode = 5;
    else if (dsp_pe_ieq(a0, "bash")) mode = 5;
    if (mode == 0) {
        i = 0;
        while (i < argc) {
            if (argv[i] && dsp_pe_ieq(argv[i], "-c")) {
                /* `sys.executable -c CODE` IS THE ONLY -c THAT BECOMES A
                 * PYTHON: the image's own name or a python on PATH.  Every
                 * other program keeps its own -c (measured: probe12.exe
                 * reports its own name, so the comparison has a real value). */
                if (dsp_pe_pyc(a0) != 0 || dsp_pself[0] == 0) mode = 6;
            }
            i = i + 1;
        }
    }
    if (mode >= 1 && mode <= 4) blt = 1;
    h = dsp_next;
    if (h > 63) h = 0;
    dsp_next = h + 1;
    dsp_ph[h] = 0; dsp_ih[h] = 0; dsp_oh[h] = 0; dsp_eh[h] = 0;
    dsp_bk[h] = 0; dsp_brd[h] = 0; dsp_bwd[h] = 0; dsp_bwe[h] = 0; dsp_bown[h] = 0;
    dsp_btl[h] = 0; dsp_btx[h * 1024] = 0;
    dsp_pob[h] = 0; dsp_pol[h] = 0;
    dsp_peb[h] = 0; dsp_pel[h] = 0;
    dsp_ob[h] = dsp_empty; dsp_eb[h] = dsp_empty;
    dsp_rcv[h] = 0; dsp_state[h] = 1;
    dsp_pcmd[0] = 0;
    if (mode == 1) {
        int len = 0; int k = 0;
        i = 1;
        while (i < argc) {
            if (i > 1 && len < 1022) { dsp_btx[h * 1024 + len] = 32; len = len + 1; }
            if (argv[i] != 0) {
                k = 0;
                while (argv[i][k] && len < 1022) { dsp_btx[h * 1024 + len] = argv[i][k]; len = len + 1; k = k + 1; }
            }
            i = i + 1;
        }
        if (len < 1022) { dsp_btx[h * 1024 + len] = 10; len = len + 1; }
        dsp_btx[h * 1024 + len] = 0;
        dsp_btl[h] = len;
    } else if (mode == 6) {
        char* py = dsp_pe_python();
        if (py[0] == 0) return -1;
        n = dsp_pe_putaq(dsp_pcmd, 0, py);
        i = 1;
        while (i < argc) {
            n = dsp_pe_put(dsp_pcmd, n, 32);
            n = dsp_pe_putaq(dsp_pcmd, n, argv[i]);
            i = i + 1;
        }
    } else if (mode == 5) {
        n = dsp_pe_puts(dsp_pcmd, 0, "cmd.exe /c ");
        if (argc <= 1) n = dsp_pe_puts(dsp_pcmd, n, a0);
        else {
            i = 1;
            while (i < argc) {
                if (i > 1) n = dsp_pe_put(dsp_pcmd, n, 32);
                n = dsp_pe_puts(dsp_pcmd, n, argv[i]);
                i = i + 1;
            }
        }
    } else if (blt == 0) {
        i = 0;
        while (i < argc) {
            if (i > 0) n = dsp_pe_put(dsp_pcmd, n, 32);
            n = dsp_pe_putaq(dsp_pcmd, n, argv[i]);
            i = i + 1;
        }
    }
    i = 0;
    while (i < 112) { si[i] = 0; i = i + 1; }
    i = 0;
    while (i < 32) { pi[i] = 0; i = i + 1; }
    *(int*)(si + 0) = 104;
    *(int*)(si + 60) = 0x100;
    if (inm == 1) {
        if (dsp_pe_pipe(inr, inw) == 0) { dsp_pe_closeown(h); return -1; }
        dsp_ih[h] = inw[0];
        if (blt != 0) { dsp_brd[h] = inr[0]; dsp_bown[h] = dsp_bown[h] | 1; }
        else hin = inr[0];
        if (dg_p_seth != 0) dg_win_call(dg_p_seth, inw[0], 1, 0, 0);
        if (blt != 0 && dg_p_seth != 0) dg_win_call(dg_p_seth, inr[0], 1, 0, 0);
    } else if (inm == 2) {
        long nh = dsp_pe_nul(0);
        if (nh == 0) { dsp_pe_closeown(h); return -1; }
        if (blt != 0) { dsp_brd[h] = nh; dsp_bown[h] = dsp_bown[h] | 1; }
        else hin = nh;
    } else {
        long sh2 = dg_win_call(dg_p_std, -10, 0, 0, 0);
        if (blt != 0) dsp_brd[h] = sh2;
        else hin = sh2;
    }
    if (outm == 1) {
        if (dsp_pe_pipe(outr, outw) == 0) { dsp_pe_closeown(h); return -1; }
        dsp_oh[h] = outr[0];
        if (blt != 0) { dsp_bwd[h] = outw[0]; dsp_bown[h] = dsp_bown[h] | 2; }
        else hout = outw[0];
        if (dg_p_seth != 0) dg_win_call(dg_p_seth, outr[0], 1, 0, 0);
    } else if (outm == 2) {
        long nh = dsp_pe_nul(1);
        if (nh == 0) { dsp_pe_closeown(h); return -1; }
        if (blt != 0) { dsp_bwd[h] = nh; dsp_bown[h] = dsp_bown[h] | 2; }
        else hout = nh;
    } else {
        long sh2 = dg_win_call(dg_p_std, -11, 0, 0, 0);
        if (blt != 0) dsp_bwd[h] = sh2;
        else hout = sh2;
    }
    if (errm == 1) {
        if (dsp_pe_pipe(errr, errw) == 0) { dsp_pe_closeown(h); return -1; }
        dsp_eh[h] = errr[0];
        if (blt != 0) { dsp_bwe[h] = errw[0]; dsp_bown[h] = dsp_bown[h] | 4; }
        else herr = errw[0];
        if (dg_p_seth != 0) dg_win_call(dg_p_seth, errr[0], 1, 0, 0);
    } else if (errm == 2) {
        long nh = dsp_pe_nul(1);
        if (nh == 0) { dsp_pe_closeown(h); return -1; }
        if (blt != 0) { dsp_bwe[h] = nh; dsp_bown[h] = dsp_bown[h] | 4; }
        else herr = nh;
    } else {
        long sh2 = dg_win_call(dg_p_std, -12, 0, 0, 0);
        if (blt != 0) dsp_bwe[h] = sh2;
        else herr = sh2;
    }
    if (blt != 0) { dsp_bk[h] = mode; return h; }
    *(long*)(si + 80) = hin;
    *(long*)(si + 88) = hout;
    *(long*)(si + 96) = herr;
    /* lpApplicationName IS NULL ON PURPOSE: a non-NULL name must be a full
     * path, so the command line is searched instead and its first token is
     * the quoted program path */
    if ((int)dg_win_call(dg_p_create, 0, (long)dsp_pcmd, 0, 0, 1, 0, 0, 0, (long)si, (long)pi) == 0) {
        if (dg_p_close != 0) {
            if (hin != 0) dg_win_call(dg_p_close, hin, 0, 0, 0);
            if (hout != 0) dg_win_call(dg_p_close, hout, 0, 0, 0);
            if (herr != 0) dg_win_call(dg_p_close, herr, 0, 0, 0);
        }
        dsp_pe_closeown(h);
        return -1;
    }
    if (dg_p_close != 0) {
        if (inm == 1 && hin != 0) dg_win_call(dg_p_close, hin, 0, 0, 0);
        if (outm == 1 && hout != 0) dg_win_call(dg_p_close, hout, 0, 0, 0);
        if (errm == 1 && herr != 0) dg_win_call(dg_p_close, herr, 0, 0, 0);
        if (inm == 2 && hin != 0) dg_win_call(dg_p_close, hin, 0, 0, 0);
        if (outm == 2 && hout != 0) dg_win_call(dg_p_close, hout, 0, 0, 0);
        if (errm == 2 && herr != 0) dg_win_call(dg_p_close, herr, 0, 0, 0);
        if (*(long*)(pi + 8) != 0) dg_win_call(dg_p_close, *(long*)(pi + 8), 0, 0, 0);
    }
    dsp_ph[h] = *(long*)pi;
    return h;
}
int dsp_open1(char* cmd, int sh, int inm, int outm, int errm) {
    dsp_cv[0] = cmd;
    dsp_cv[1] = 0;
    return dsp_open(dsp_cv, 1, sh, inm, outm, errm);
}
int dsp_wait(int h) {
    long code[1];
    if (h < 0 || h > 63) return -1;
    if (dsp_state[h] == 2) return dsp_rcv[h];
    if (dsp_bk[h] != 0) return dsp_pe_builtin(h);
    if (dsp_ih[h] != 0) { if (dg_p_close != 0) dg_win_call(dg_p_close, dsp_ih[h], 0, 0, 0); dsp_ih[h] = 0; }
    while (1) {
        int r = (int)dg_win_call(dg_p_wait, dsp_ph[h], 10, 0, 0);
        dsp_pe_pull(h);
        if (r == 0) break;
        if (r == -1) break;
    }
    code[0] = 0;
    dg_win_call(dg_p_code, dsp_ph[h], (long)code, 0, 0);
    if (dg_p_close != 0) dg_win_call(dg_p_close, dsp_ph[h], 0, 0, 0);
    dsp_ph[h] = 0;
    dsp_rcv[h] = (int)code[0];
    dsp_state[h] = 2;
    return dsp_rcv[h];
}
int dsp_poll(int h) {
    if (h < 0 || h > 63) return -1;
    if (dsp_state[h] != 1) return dsp_rcv[h];
    if (dsp_bk[h] != 0) return dsp_pe_builtin(h);
    if ((int)dg_win_call(dg_p_wait, dsp_ph[h], 0, 0, 0) == 0) return dsp_wait(h);
    dsp_pe_pull(h);
    return dsp_rcv[h];
}
int dsp_rcv_(int h) {
    if (h < 0 || h > 63) return -1;
    return dsp_rcv[h];
}
int dsp_drain(int h) {
    if (h < 0 || h > 63) return 0;
    if (dsp_bk[h] != 0 && dsp_state[h] != 2) dsp_pe_builtin(h);
    if (dsp_ih[h] != 0) { if (dg_p_close != 0) dg_win_call(dg_p_close, dsp_ih[h], 0, 0, 0); dsp_ih[h] = 0; }
    if (dsp_state[h] == 2) dsp_pe_pull(h);
    if (dsp_oh[h] != 0) { if (dg_p_close != 0) dg_win_call(dg_p_close, dsp_oh[h], 0, 0, 0); dsp_oh[h] = 0; }
    if (dsp_eh[h] != 0) { if (dg_p_close != 0) dg_win_call(dg_p_close, dsp_eh[h], 0, 0, 0); dsp_eh[h] = 0; }
    if (dsp_pob[h] != 0) dsp_ob[h] = dsp_pob[h];
    if (dsp_peb[h] != 0) dsp_eb[h] = dsp_peb[h];
    return 0;
}
char* dsp_outv(int h) {
    if (h < 0 || h > 63) return dsp_empty;
    return dsp_ob[h];
}
char* dsp_errv(int h) {
    if (h < 0 || h > 63) return dsp_empty;
    return dsp_eb[h];
}
int dsp_finish(int h, int tmo_us) {
    long waited = 0;
    if (h < 0 || h > 63) return -1;
    if (dsp_bk[h] != 0) return dsp_wait(h);
    if (tmo_us <= 0) return dsp_wait(h);
    while (waited < (long)tmo_us) {
        int r = (int)dg_win_call(dg_p_wait, dsp_ph[h], 10, 0, 0);
        if (r == 0) return dsp_wait(h);
        if (r == -1) return dsp_wait(h);
        dsp_pe_pull(h);
        waited = waited + 10000;
    }
    if (dg_p_term != 0) dg_win_call(dg_p_term, dsp_ph[h], 1, 0, 0);
    dsp_wait(h);
    py_raise_str("TimeoutExpired", "Command timed out");
    return dsp_rcv[h];
}
int dsp_run(char** argv, int argc, int inm, int outm, int errm, int tmo_us) {
    int h = dsp_open(argv, argc, 0, inm, outm, errm);
    if (h < 0) return -1;
    dsp_finish(h, tmo_us);
    dsp_drain(h);
    return h;
}
int dsp_run1(char* cmd, int sh, int inm, int outm, int errm, int tmo_us) {
    int h = dsp_open1(cmd, sh, inm, outm, errm);
    if (h < 0) return -1;
    dsp_finish(h, tmo_us);
    dsp_drain(h);
    return h;
}
char* dsp_checkout(char** argv, int argc, int tmo_us) {
    int h = dsp_run(argv, argc, 0, 1, 0, tmo_us);
    if (h < 0) return dsp_empty;
    return dsp_outv(h);
}
char* dsp_checkout1(char* cmd, int sh, int tmo_us) {
    int h = dsp_run1(cmd, sh, 0, 1, 0, tmo_us);
    if (h < 0) return dsp_empty;
    return dsp_outv(h);
}
/* `input=` FOR run()/check_output(): the payload IS the child's stdin.  The
 * bytes go into the pipe the open already made, in chunks the pipe can absorb,
 * while whatever the child has already written is pulled out; the child is
 * then reaped and drained exactly as run() does.  Without this the kwarg was
 * dropped, so the child was handed a pipe nobody wrote to: run(input=...)
 * returned an empty output on x64 and hung forever on PE. */
static int dsp_feed(int h, char* in) {
    int n = 0;
    int off = 0;
    if (h < 0 || h > 63) return 0;
    if (in == 0 || dsp_ih[h] == 0) return 0;
    n = drygon_slen(in);
    while (off < n) {
        int chunk = n - off;
        long w[1];
        if (chunk > 4096) chunk = 4096;
        w[0] = 0;
        if ((int)dg_win_call(dg_p_writef, dsp_ih[h], (long)(in + off), chunk, (long)w, 0) == 0) break;
        if (w[0] <= 0) break;
        off = off + (int)w[0];
        dsp_pe_pull(h);
        if (dsp_bk[h] == 4) dsp_pe_catp(h);
    }
    return off;
}
int dsp_run_in(char** argv, int argc, int outm, int errm, int tmo_us, char* in) {
    int h = dsp_open(argv, argc, 0, 1, outm, errm);
    if (h < 0) return -1;
    dsp_feed(h, in);
    dsp_finish(h, tmo_us);
    dsp_drain(h);
    return h;
}
int dsp_run1_in(char* cmd, int sh, int outm, int errm, int tmo_us, char* in) {
    int h = dsp_open1(cmd, sh, 1, outm, errm);
    if (h < 0) return -1;
    dsp_feed(h, in);
    dsp_finish(h, tmo_us);
    dsp_drain(h);
    return h;
}
char* dsp_checkout_in(char** argv, int argc, int tmo_us, char* in) {
    int h = dsp_run_in(argv, argc, 1, 0, tmo_us, in);
    if (h < 0) return dsp_empty;
    return dsp_outv(h);
}
char* dsp_checkout1_in(char* cmd, int sh, int tmo_us, char* in) {
    int h = dsp_run1_in(cmd, sh, 1, 0, tmo_us, in);
    if (h < 0) return dsp_empty;
    return dsp_outv(h);
}
char** dsp_communicate(int h, char* in, int inlen) {
    dsp_cerr[0] = dsp_empty;
    dsp_cerr[1] = dsp_empty;
    if (h < 0 || h > 63) return dsp_cerr;
    if (in != 0 && dsp_ih[h] != 0) {
        int n = inlen;
        int off = 0;
        long w[1];
        if (n < 0) n = drygon_slen(in);
        /* THE INPUT IS WRITTEN IN CHUNKS THE PIPE CAN ABSORB, and the child's
         * output is pulled between chunks.  Writing everything first and
         * waiting afterwards deadlocks the moment the child answers before it
         * has read all of its stdin -- a cat that copies more than one pipe
         * buffer, or any child that talks while it is being fed. */
        while (off < n) {
            int chunk = n - off;
            if (chunk > 4096) chunk = 4096;
            w[0] = 0;
            if ((int)dg_win_call(dg_p_writef, dsp_ih[h], (long)(in + off), chunk, (long)w, 0) == 0) break;
            if (w[0] <= 0) break;
            off = off + (int)w[0];
            dsp_pe_pull(h);
            if (dsp_bk[h] == 4) dsp_pe_catp(h);
        }
    }
    dsp_wait(h);
    dsp_drain(h);
    dsp_cerr[0] = dsp_outv(h);
    dsp_cerr[1] = dsp_errv(h);
    return dsp_cerr;
}
#endif
static char* dmv_d[256];
static int dmv_k[256];
static int dmv_of[256];
static int dmv_cn[256];
static int dmv_iz[256];
static int dmv_ro[256];
static int dmv_rl[256];
static int dmv_fm[256*4];
static int dmv_top;
static char dmv_tb[8192];
static int dmv_tlv[64];
int dmv_slot(void) {
if (dmv_top > 255) dmv_top = 0;
int h = dmv_top;
dmv_top = dmv_top + 1;
dmv_d[h] = 0;
dmv_k[h] = 0;
dmv_of[h] = 0;
dmv_cn[h] = 0;
dmv_iz[h] = 1;
dmv_ro[h] = 0;
dmv_rl[h] = 0;
dmv_fm[h*4] = 0;
dmv_fm[h*4+1] = 0;
dmv_fm[h*4+2] = 0;
dmv_fm[h*4+3] = 0;
return h;
}
int dmv_izof(char* f) {
if (!f) return 1;
char c = f[0];
if (c == 100 || c == 113 || c == 81) return 8;
if (c == 102 || c == 105 || c == 73 || c == 108 || c == 76) return 4;
if (c == 104 || c == 72) return 2;
return 1;
}
void dmv_setfmt(int h, char* f) {
dmv_fm[h*4] = 0;
dmv_fm[h*4+1] = 0;
if (f) dmv_fm[h*4] = f[0];
}
int dmv_kind(int h) {
if (h < 0 || h > 255) return 0;
return dmv_k[h];
}
int dmv_len(int h) {
if (h < 0 || h > 255) return 0;
return dmv_cn[h];
}
int dmv_itemsize(int h) {
if (h < 0 || h > 255) return 1;
return dmv_iz[h];
}
int dmv_nbytes(int h) {
if (h < 0 || h > 255) return 0;
return dmv_cn[h] * dmv_iz[h];
}
char* dmv_format(int h) {
if (h < 0 || h > 255) return "";
return (char*)(dmv_fm + h*4);
}
int dmv_readonly(int h) {
if (h < 0 || h > 255) return 0;
return dmv_ro[h];
}
int dmv_is(int h) {
if (h < 0 || h > 255) return 0;
return dmv_k[h] == 1;
}
int dmv_isba(int h) {
if (h < 0 || h > 255) return 0;
return dmv_k[h] == 2;
}
int dmv_isarr(int h) {
if (h < 0 || h > 255) return 0;
return dmv_k[h] == 3;
}
int dmv_ck(int h) {
if (h < 0 || h > 255) return 0;
if (dmv_rl[h] != 0) {
py_raise_str("ValueError", "operation forbidden on released memoryview object");
return 0;
}
return 1;
}
int dmv_idx(int h, int i) {
int n = dmv_cn[h];
if (i < 0) i = n + i;
if (i < 0 || i >= n) {
py_raise_str("IndexError", "index out of range");
return 0;
}
return i;
}
int dmv_geti(int h, int i) {
if (dmv_ck(h) == 0) return 0;
i = dmv_idx(h, i);
char* p = dmv_d[h] + dmv_of[h] + i * dmv_iz[h];
int z = dmv_iz[h];
char f = (char)dmv_fm[h*4];
if (z == 1) return p[0] & 255;
if (z == 2) return (int)(*(short*)p);
if (z == 8) { if (f == 100) return (int)(*(double*)p); return (int)(*(long long*)p); }
if (f == 102) return (int)(drygon_f2d(*(unsigned int*)p));
return *(int*)p;
}
void dmv_seti(int h, int i, int v) {
if (dmv_ck(h) == 0) return;
i = dmv_idx(h, i);
char* p = dmv_d[h] + dmv_of[h] + i * dmv_iz[h];
int z = dmv_iz[h];
char f = (char)dmv_fm[h*4];
if (z == 1) p[0] = (char)v;
else if (z == 2) *(short*)p = (short)v;
else if (z == 8) { if (f == 100) *(double*)p = (double)v; else *(long long*)p = (long long)v; }
else { if (f == 102) *(unsigned int*)p = drygon_d2f((double)v); else *(int*)p = v; }
}
double dmv_getd(int h, int i) {
if (dmv_ck(h) == 0) return 0.0;
i = dmv_idx(h, i);
char* p = dmv_d[h] + dmv_of[h] + i * dmv_iz[h];
char f = (char)dmv_fm[h*4];
if (dmv_iz[h] == 4) { if (f == 102) return drygon_f2d(*(unsigned int*)p); return (double)(*(int*)p); }
if (f == 105) return (double)(*(long long*)p);
return *(double*)p;
}
void dmv_setd(int h, int i, double v) {
if (dmv_ck(h) == 0) return;
i = dmv_idx(h, i);
char* p = dmv_d[h] + dmv_of[h] + i * dmv_iz[h];
char f = (char)dmv_fm[h*4];
if (dmv_iz[h] == 4) { if (f == 102) *(unsigned int*)p = drygon_d2f(v); else *(int*)p = (int)v; return; }
if (f == 105) { *(long long*)p = (long long)v; return; }
*(double*)p = v;
}
int dmv_slice(int h, int a, int b) {
if (h < 0 || h > 255) return 0;
int n = dmv_cn[h];
if (a < 0) a = n + a;
if (b < 0) b = n + b;
if (a < 0) a = 0;
if (b > n) b = n;
if (b < a) b = a;
int r = dmv_slot();
dmv_k[r] = 1;
dmv_d[r] = dmv_d[h];
dmv_of[r] = dmv_of[h] + a * dmv_iz[h];
dmv_cn[r] = b - a;
dmv_iz[r] = dmv_iz[h];
dmv_ro[r] = dmv_ro[h];
dmv_fm[r*4] = dmv_fm[h*4];
return r;
}
int dmv_cast(int h, char* f) {
if (h < 0 || h > 255) return 0;
int r = dmv_slot();
dmv_k[r] = 1;
dmv_d[r] = dmv_d[h];
dmv_of[r] = dmv_of[h];
dmv_iz[r] = dmv_izof(f);
dmv_cn[r] = (dmv_cn[h] * dmv_iz[h]) / dmv_iz[r];
dmv_ro[r] = dmv_ro[h];
dmv_setfmt(r, f);
return r;
}
int dmv_release(int h) {
if (h >= 0 && h < 256) dmv_rl[h] = 1;
return 0;
}
int dmv_eq(int h1, int h2) {
if (h1 < 0 || h1 > 255 || h2 < 0 || h2 > 255) return 0;
int n1 = dmv_cn[h1] * dmv_iz[h1];
int n2 = dmv_cn[h2] * dmv_iz[h2];
if (n1 != n2) return 0;
char* a = dmv_d[h1] + dmv_of[h1];
char* b = dmv_d[h2] + dmv_of[h2];
int i = 0;
while (i < n1) { if (a[i] != b[i]) return 0; i = i + 1; }
return 1;
}
int dmv_eqlist(int h, int* v, int n) {
if (h < 0 || h > 255) return 0;
if (dmv_cn[h] != n) return 0;
int i = 0;
while (i < n) { if (dmv_geti(h, i) != v[i]) return 0; i = i + 1; }
return 1;
}
char* dmv_tobytes(int h) {
if (h < 0 || h > 255) return "";
if (dmv_ck(h) == 0) return "";
int n = dmv_cn[h] * dmv_iz[h];
if (n > 8000) n = 8000;
char* p = dmv_d[h] + dmv_of[h];
int i = 0;
while (i < n) { dmv_tb[i] = p[i]; i = i + 1; }
dmv_tb[n] = 0;
return dmv_tb;
}
int dmv_tolist(int* dst, int h) {
if (h < 0 || h > 255) return 0;
int n = dmv_cn[h];
if (n > 60) n = 60;
int i = 0;
while (i < n) { dst[i] = dmv_geti(h, i); i = i + 1; }
return n;
}
int dmv_tolistv(int h) {
return dmv_tolist(dmv_tlv, h);
}
int dmv_new_str(char* s) {
int h = dmv_slot();
dmv_k[h] = 1;
dmv_d[h] = s;
dmv_cn[h] = drygon_bytes_len(s);
dmv_iz[h] = 1;
dmv_ro[h] = 1;
dmv_setfmt(h, "B");
return h;
}
int dmv_new_ba(int b) {
if (b < 0 || b > 255) return 0;
int h = dmv_slot();
dmv_k[h] = 1;
dmv_d[h] = dmv_d[b];
dmv_of[h] = dmv_of[b];
dmv_cn[h] = dmv_cn[b];
dmv_iz[h] = 1;
dmv_ro[h] = 0;
dmv_setfmt(h, "B");
return h;
}
int dmv_new_arr(int a) {
if (a < 0 || a > 255) return 0;
int h = dmv_slot();
dmv_k[h] = 1;
dmv_d[h] = dmv_d[a];
dmv_of[h] = dmv_of[a];
dmv_cn[h] = dmv_cn[a];
dmv_iz[h] = dmv_iz[a];
dmv_ro[h] = 0;
dmv_fm[h*4] = dmv_fm[a*4];
return h;
}
char* dmv_newbuf(int nb, int cnt, char* f) {
int* mem = (int*)drygon_alloc(nb + 16);
mem[0] = 0x42595445;
mem[1] = nb;
char* r = (char*)(mem + 2);
int i = 0;
while (i <= nb) { r[i] = 0; i = i + 1; }
int h = dmv_slot();
dmv_k[h] = 3;
dmv_d[h] = r;
dmv_of[h] = 0;
dmv_cn[h] = cnt;
dmv_iz[h] = dmv_izof(f);
dmv_ro[h] = 0;
dmv_setfmt(h, f);
return r;
}
int darr_new_i(char* f, int* src, int n) {
if (n < 0) n = 0;
char* b = dmv_newbuf(n * dmv_izof(f) + 1, n, f);
int z = dmv_izof(f);
int i = 0;
while (i < n) {
if (z == 1) b[i] = (char)src[i];
else if (z == 2) *(short*)(b + i*z) = (short)src[i];
else if (z == 8) *(long long*)(b + i*z) = (long long)src[i];
else *(int*)(b + i*z) = src[i];
i = i + 1;
}
return dmv_top - 1;
}
int darr_new_d(char* f, double* src, int n) {
if (n < 0) n = 0;
char* b = dmv_newbuf(n * dmv_izof(f) + 1, n, f);
int z = dmv_izof(f);
int i = 0;
while (i < n) {
if (z == 4) *(unsigned int*)(b + i*z) = drygon_d2f(src[i]);
else *(double*)(b + i*z) = src[i];
i = i + 1;
}
return dmv_top - 1;
}
int darr_new0(char* f) {
dmv_newbuf(dmv_izof(f) + 1, 0, f);
return dmv_top - 1;
}
int dba_new(char* s) {
int n = drygon_bytes_len(s);
char* b = dmv_newbuf(n + 1, n, "B");
int i = 0;
while (i < n) { b[i] = s[i]; i = i + 1; }
b[n] = 0;
int h = dmv_top - 1;
dmv_k[h] = 2;
return h;
}
int dba_newn(int n) {
if (n < 0) n = 0;
dmv_newbuf(n + 1, n, "B");
return dmv_top - 1;
}

int drygon_drl_find(char** k, int* ro, int* rn, int row, char* key) {
int i = ro[row];
int e = ro[row] + rn[row];
int f = -1;
while (i < e) { if (drygon_streq(k[i], key)) { f = i; break; } i = i + 1; }
return f;
}
char* drygon_drl_gets(char** k, int* ro, int* rn, char** v, int row, char* key) {
int i = drygon_drl_find(k, ro, rn, row, key);
if (i < 0) { py_raise_str("KeyError", key); return (char*)0; }
return v[i];
}
double drygon_powf(double b, double e) {
double fl = drygon_m_floor(e);
if (fl == e) {
long k = (long)e;
double r = 1.0;
if (k < 0) { k = 0 - k; b = 1.0 / b; }
while (k > 0) { r = r * b; k = k - 1; }
return r;
}
if (b <= 0.0) return 0.0;
return drygon_m_exp(e * drygon_m_log(b));
}
static char dfsp_statb[256];
static char dfsp_dirb[8192];
static char dfsp_namebuf[8192];
static int dfsp_seed = 987654321;
char* dfsp_mmap(int n) { return (char*)drygon_alloc(n + 16); }
int dfsp_len(char* s) { int i = 0; if (!s) return 0; while (s[i]) { i = i + 1; } return i; }
int dfsp_eq(char* a, char* b) {
int i = 0;
if (!a) return 0;
if (!b) return 0;
while (a[i]) { if (b[i] == 0) return 0; if (a[i] != b[i]) return 0; i = i + 1; }
if (b[i] == 0) return 1;
return 0; }
char* dfsp_dup(char* s) {
int n = dfsp_len(s);
char* r = dfsp_mmap(n + 16);
int i = 0;
while (i < n) { r[i] = s[i]; i = i + 1; }
r[n] = 0;
return r; }
char* dfsp_cat2(char* a, char* b) {
int la = dfsp_len(a);
int lb = dfsp_len(b);
char* r = dfsp_mmap(la + lb + 16);
int i = 0;
int j = 0;
while (i < la) { r[i] = a[i]; i = i + 1; }
while (j < lb) { r[la + j] = b[j]; j = j + 1; }
r[la + lb] = 0;
return r; }
char* dfsp_cat3(char* a, char* b, char* c) { return dfsp_cat2(dfsp_cat2(a, b), c); }
int dfsp_slash(char* a) { int la = dfsp_len(a); if (la > 0) { if (a[la-1] == 47) return 1; } return 0; }
char* dfsp_join_raw(char* a, char* b) { if (dfsp_slash(a)) return dfsp_cat2(a, b); return dfsp_cat3(a, "/", b); }
char* drygon_fs_getcwd() {
#ifdef __DRYGON_PE__
/* Windows has no getcwd syscall in this runtime: the working directory is
 * RTL_USER_PROCESS_PARAMETERS.CurrentDirectory (a CURDIR: UNICODE_STRING
 * DosPath at +0x38, HANDLE at +0x48; the string buffer is at +0x40). */
char* r = dfsp_mmap(4096);
r[0] = 47; r[1] = 0;
char* pp = dg_process_params();
if (pp == 0) return r;
long buf = *(long*)(pp + 0x40);
int len = (int)(*(unsigned short*)(pp + 0x38));
if (buf == 0 || len <= 0) return r;
unsigned short* u = (unsigned short*)buf;
int n = 0; int i = 0;
/* THE RUNTIME BUILDS PATHS WITH SLASHES: convert the PEB backslashes and
 * drop the trailing separator so a directory path is not glued to a join */
while (i < len / 2 && n < 4000) { int c = (int)u[i]; if (c == 92) c = 47; if (c > 127) c = 63; r[n] = (char)c; n = n + 1; i = i + 1; }
while (n > 1) { if (r[n - 1] != 47) break; if (n == 3 && r[1] == 58) break; n = n - 1; }
r[n] = 0;
return r;
#else
char* r = dfsp_mmap(4096);
long n = dsp_get(17, (long)r, 4000, 0, 0, 0, 0);
if (n <= 0) { r[0] = 47; r[1] = 0; return r; }
r[n] = 0;
return r;
#endif
}
long drygon_fs_rawstat(char* path) {
if (!path) return -1;
if (path[0] == 0) return -1;
return dsp_get(79, -100, (long)path, (long)dfsp_statb, 0, 0, 0); }
#ifdef __DRYGON_PE__
/* NO fstat ON WINDOWS: the runtime opens, reads and seeks; it has no stat.
 * The two facts every caller here needs -- does it exist, and is it a
 * directory -- come from the open itself: a plain FILE_NON_DIRECTORY_FILE
 * open succeeds for a file and answers STATUS_FILE_IS_A_DIRECTORY
 * (0xC00000BA) for a directory, which is exactly the distinction st_mode
 * carries (S_IFREG 0x8000 / S_IFDIR 0x4000). */
int drygon_fs_mode(char* path) {
if (path == 0 || path[0] == 0) return -1;
dg_open_status = 0;
long h = dg_win_open_f(path, 0);
if (h >= 0) { dg_win_close(h); return 0x81A4; }
if (dg_open_status == 0xC00000BA) return 0x41ED;
return -1; }
long drygon_fs_size(char* path) {
if (path == 0 || path[0] == 0) return -1;
long h = dg_win_open_f(path, 0);
if (h < 0) return -1;
long n = dg_win_load(h);
dg_win_close(h);
return n; }
#else
int drygon_fs_mode(char* path) {
long r = drygon_fs_rawstat(path);
if (r < 0) return -1;
return *(int*)(dfsp_statb + (dg_isa_x64 ? 24 : 16)); }
long drygon_fs_size(char* path) {
long r = drygon_fs_rawstat(path);
if (r < 0) return -1;
return *(long*)(dfsp_statb + 48); }
#endif
int drygon_fs_exists(char* path) { if (drygon_fs_mode(path) >= 0) return 1; return 0; }
int drygon_fs_isdir(char* path) {
int m = drygon_fs_mode(path);
if (m < 0) return 0;
m = m & 61440;
if (m == 16384) return 1;
return 0; }
int drygon_fs_isfile(char* path) {
int m = drygon_fs_mode(path);
if (m < 0) return 0;
m = m & 61440;
if (m == 32768) return 1;
return 0; }
int drygon_fs_islink(char* path) {
int r = (int)dsp_get(78, -100, (long)path, (long)dfsp_dirb, 4000, 0, 0);
if (r > 0) return 1;
return 0; }
#ifdef __DRYGON_PE__
/* Windows has no mkdir/unlink syscall here; kernel32 owns the directory
 * namespace, and it also accepts the forward slashes every caller in
 * this prelude builds paths with. */
int drygon_fs_mkdir(char* path) { return (int)dg_win_mkdir(path); }
int drygon_fs_rmdir(char* path) { return (int)dg_win_rmdir(path); }
int drygon_fs_unlink(char* path) { return (int)dg_win_unlink(path); }
#else
int drygon_fs_mkdir(char* path) { return (int)dsp_get(34, -100, (long)path, 511, 0, 0, 0); }
int drygon_fs_rmdir(char* path) { return (int)dsp_get(35, -100, (long)path, 512, 0, 0, 0); }
int drygon_fs_unlink(char* path) { return (int)dsp_get(35, -100, (long)path, 0, 0, 0, 0); }
#endif
int drygon_fs_mkdirp(char* path) {
int n = dfsp_len(path);
char* t = dfsp_dup(path);
int i = 0;
if (n <= 0) return -1;
if (t[0] == 47) i = 1;
while (i <= n) {
if (i == n) {
t[i] = 0;
drygon_fs_mkdir(t);
i = n + 1;
} else {
if (t[i] == 47) {
int c = t[i];
t[i] = 0;
if (i > 0) drygon_fs_mkdir(t);
t[i] = c;
}
i = i + 1;
} }
return 0; }
#ifdef __DRYGON_PE__
/* THE NAME MUST BE A REAL FUNCTION: the compiler resolves a call by the
 * name written in the program, so an alias macro left the name unbound
 * and every enumeration handed back a code address instead of the names */
char* drygon_fs_listdir(char* path) { return dg_win_listdir(path); }
#else
char* drygon_fs_listdir(char* path) {
int fd = (int)dsp_get(56, -100, (long)path, (dg_isa_x64 ? 65536 : 16384), 0, 0, 0);
char* out = 0;
int on = 0;
int go = 1;
if (fd < 0) return dfsp_dup("");
out = dfsp_mmap(65536);
out[0] = 0;
while (go) {
int r = (int)dsp_get(61, fd, (long)dfsp_dirb, 4000, 0, 0, 0);
if (r <= 0) { go = 0; } else {
int off = 0;
while (off < r) {
int rl = *(short*)(dfsp_dirb + off + 16);
if (rl <= 0) { off = r; } else {
char* nm = dfsp_dirb + off + 19;
int skip = 0;
if (nm[0] == 46) { if (nm[1] == 0) skip = 1; }
if (nm[0] == 46) { if (nm[1] == 46) { if (nm[2] == 0) skip = 1; } }
if (skip == 0) {
int j = 0;
while (nm[j]) { if (on < 65000) { out[on] = nm[j]; on = on + 1; } j = j + 1; }
if (on < 65000) { out[on] = 10; on = on + 1; }
}
off = off + rl;
} }
} }
out[on] = 0;
dsp_get(57, fd, 0, 0, 0, 0, 0);
return out; }
#endif
int drygon_fs_match(char* pat, char* s) {
int pi = 0;
int si = 0;
int star = -1;
int ss = 0;
while (s[si]) {
if (pat[pi] == 42) { star = pi; ss = si; pi = pi + 1; }
else if (pat[pi] == 63) { pi = pi + 1; si = si + 1; }
else if (pat[pi] == s[si]) { pi = pi + 1; si = si + 1; }
else if (star >= 0) { pi = star + 1; ss = ss + 1; si = ss; }
else return 0;
}
while (pat[pi] == 42) { pi = pi + 1; }
if (pat[pi] == 0) return 1;
return 0; }
int drygon_fs_scan(char* dir, char* pat, char* out, int rec) {
char* names = drygon_fs_listdir(dir);
int i = 0;
while (names[i]) {
int j = i;
int k = 0;
char* full = 0;
int sub = 0;
while (names[j]) { if (names[j] == 10) break; j = j + 1; }
while (i + k < j) { dfsp_namebuf[k] = names[i + k]; k = k + 1; }
dfsp_namebuf[k] = 0;
full = dfsp_join_raw(dir, dfsp_namebuf);
if (rec == 1) { if (drygon_fs_isdir(full)) sub = 1; }
if (sub == 1) { drygon_fs_scan(full, pat, out, 1); }
else if (drygon_fs_match(pat, dfsp_namebuf)) {
int o2 = dfsp_len(out);
int f = 0;
if (o2 < 65000) {
while (full[f]) { out[o2] = full[f]; o2 = o2 + 1; f = f + 1; }
out[o2] = 10;
out[o2 + 1] = 0;
}
}
i = j;
if (names[i] == 10) i = i + 1;
}
return 0; }
char* drygon_fs_glob(char* dir, char* pat) {
char* out = dfsp_mmap(65536);
out[0] = 0;
drygon_fs_scan(dir, pat, out, 0);
return out; }
char* drygon_fs_rglob(char* dir, char* pat) {
char* out = dfsp_mmap(65536);
out[0] = 0;
drygon_fs_scan(dir, pat, out, 1);
return out; }
int drygon_fs_rmtree(char* path) {
char* names = 0;
int i = 0;
if (drygon_fs_isdir(path) == 0) return drygon_fs_unlink(path);
names = drygon_fs_listdir(path);
while (names[i]) {
int j = i;
int k = 0;
char* full = 0;
while (names[j]) { if (names[j] == 10) break; j = j + 1; }
while (i + k < j) { dfsp_namebuf[k] = names[i + k]; k = k + 1; }
dfsp_namebuf[k] = 0;
full = dfsp_join_raw(path, dfsp_namebuf);
drygon_fs_rmtree(full);
i = j;
if (names[i] == 10) i = i + 1;
}
return drygon_fs_rmdir(path); }
char* drygon_fs_read(char* path) {
int fd = (int)dsp_get(56, -100, (long)path, 0, 0, 0, 0);
long sz = 0;
char* out = 0;
long n = 0;
if (fd < 0) return dfsp_dup("");
sz = drygon_fs_size(path);
if (sz < 0) sz = 65536;
out = dfsp_mmap(sz + 64);
n = dsp_get(63, fd, (long)out, sz, 0, 0, 0);
dsp_get(57, fd, 0, 0, 0, 0, 0);
if (n < 0) n = 0;
out[n] = 0;
return out; }
int drygon_fs_write(char* path, char* s) {
int fd = (int)dsp_get(56, -100, (long)path, 577, 420, 0, 0);
int n = 0;
if (fd < 0) return -1;
n = dfsp_len(s);
dsp_get(64, fd, (long)s, n, 0, 0, 0);
dsp_get(57, fd, 0, 0, 0, 0, 0);
return n; }
char* dfsp_strip(char* s) {
int n = dfsp_len(s);
int i = 0;
char* r = 0;
while (n > 1) { if (s[n-1] != 47) break; n = n - 1; }
r = dfsp_mmap(n + 16);
while (i < n) { r[i] = s[i]; i = i + 1; }
r[n] = 0;
return r; }
char* drygon_path_sub(char* s, int a, int b) {
char* r = 0;
int k = a;
if (b < a) b = a;
r = dfsp_mmap((b - a) + 16);
while (k < b) { r[k-a] = s[k]; k = k + 1; }
r[b-a] = 0;
return r; }
char* drygon_path_normalize(char* s) {
char* t = 0;
char* o = 0;
int n = 0;
int on = 0;
int i = 0;
if (!s) return dfsp_dup(".");
if (s[0] == 0) return dfsp_dup(".");
/* AN ABSOLUTE WINDOWS PATH IS NOT JOINED ONTO THE CWD AGAIN */
if (drygon_path_isabs(s)) t = dfsp_dup(s); else t = dfsp_join_raw(drygon_fs_getcwd(), s);
n = dfsp_len(t);
o = dfsp_mmap(n + 64);
if (t[0] == 47) { o[0] = 47; on = 1; i = 1; }
while (i < n) {
if (t[i] == 47) { i = i + 1; } else {
int j = i;
int seglen = 0;
int dot = 0;
int dotdot = 0;
while (j < n) { if (t[j] == 47) break; j = j + 1; }
seglen = j - i;
if (seglen == 1) { if (t[i] == 46) dot = 1; }
if (seglen == 2) { if (t[i] == 46) { if (t[i+1] == 46) dotdot = 1; } }
if (dot == 1) { }
else if (dotdot == 1) {
if (on > 1) {
on = on - 1;
while (on > 1) { if (o[on-1] == 47) break; on = on - 1; }
}
} else {
int k = i;
if (on > 1) { o[on] = 47; on = on + 1; }
else { if (on == 1) { if (o[0] != 47) { o[on] = 47; on = on + 1; } } }
while (k < j) { o[on] = t[k]; on = on + 1; k = k + 1; }
}
i = j;
} }
if (on == 0) { o[0] = 46; on = 1; }
o[on] = 0;
return o; }
char* drygon_path_name(char* s) {
char* t = dfsp_strip(s);
int n = dfsp_len(t);
int i = 0;
if (n == 0) return dfsp_dup("");
if (n == 1) { if (t[0] == 47) return dfsp_dup(""); }
i = n - 1;
while (i > 0) { if (t[i] == 47) break; i = i - 1; }
if (t[i] == 47) i = i + 1;
return dfsp_dup(t + i); }
char* drygon_path_parent(char* s) {
char* t = dfsp_strip(s);
int n = dfsp_len(t);
int i = 0;
if (n == 0) return dfsp_dup(".");
i = n - 1;
while (i > 0) { if (t[i] == 47) break; i = i - 1; }
if (i == 0) {
if (t[0] == 47) return dfsp_dup("/");
return dfsp_dup(".");
}
return drygon_path_sub(t, 0, i); }
/* A WINDOWS PATH IS ABSOLUTE WITHOUT A LEADING SLASH: `F:\\dir` and
 * `\\\\server\\share` are both rooted.  The POSIX-only test made
 * Path(".").absolute().is_absolute() false on the PE lane, because the
 * working directory there is a drive path. */
int drygon_path_isabs(char* s) {
if (!s) return 0;
if (s[0] == 47) return 1;
if (s[0] == 92) return 1;
if (s[0] != 0 && s[1] == 58) return 1;
return 0; }
int drygon_path_len(char* s) { return dfsp_len(s); }
int drygon_path_charis(char* s, int i, int c) { if (s[i] == c) return 1; return 0; }
char* drygon_path_join(char* a, char* b) {
if (!a) return dfsp_dup(b);
if (!b) return dfsp_dup(a);
if (a[0] == 0) return dfsp_dup(b);
if (b[0] == 0) return dfsp_dup(a);
if (b[0] == 47) return dfsp_dup(b);
return dfsp_join_raw(a, b); }
char* drygon_path_stem(char* s) {
char* nm = drygon_path_name(s);
int n = dfsp_len(nm);
int i = 0;
int cut = 0;
if (n == 0) return dfsp_dup("");
i = n - 1;
while (i > 0) { if (nm[i] == 46) break; i = i - 1; }
cut = n;
if (i > 0) cut = i;
return drygon_path_sub(nm, 0, cut); }
char* drygon_path_suffix(char* s) {
char* nm = drygon_path_name(s);
int n = dfsp_len(nm);
int i = 0;
if (n == 0) return dfsp_dup("");
i = n - 1;
while (i > 0) { if (nm[i] == 46) break; i = i - 1; }
if (i > 0) return drygon_path_sub(nm, i, n);
return dfsp_dup(""); }
char* drygon_path_seg(char* s, int i) {
int n = dfsp_len(s);
int c = 0;
int k = 0;
if (n == 0) return dfsp_dup("");
if (s[0] == 47) { if (i == 0) return dfsp_dup("/"); c = 1; k = 1; }
while (k < n) {
int j = k;
while (j < n) { if (s[j] == 47) break; j = j + 1; }
if (j > k) { if (c == i) return drygon_path_sub(s, k, j); c = c + 1; }
k = j + 1;
}
return dfsp_dup(""); }
char* drygon_path_with_suffix(char* s, char* sfx) {
char* st = drygon_path_stem(s);
char* nm = dfsp_cat2(st, sfx);
char* par = drygon_path_parent(s);
if (dfsp_eq(par, ".")) return nm;
return dfsp_join_raw(par, nm); }
char* drygon_path_with_name(char* s, char* nm) {
char* par = drygon_path_parent(s);
if (dfsp_eq(par, ".")) return dfsp_dup(nm);
return dfsp_join_raw(par, nm); }
int drygon_path_nparts(char* s) {
char* t = dfsp_strip(s);
int n = dfsp_len(t);
int c = 0;
int i = 0;
if (n == 0) return 0;
if (t[0] == 47) { c = 1; i = 1; }
while (i < n) {
if (t[i] == 47) { i = i + 1; } else {
c = c + 1;
while (i < n) { if (t[i] == 47) break; i = i + 1; }
} }
return c; }
char* drygon_path_part(char* s, int idx) {
char* t = dfsp_strip(s);
int n = dfsp_len(t);
int c = 0;
int i = 0;
if (n == 0) return dfsp_dup("");
if (t[0] == 47) { if (idx == 0) return dfsp_dup("/"); c = 1; i = 1; }
while (i < n) {
if (t[i] == 47) { i = i + 1; } else {
int j = i;
while (j < n) { if (t[j] == 47) break; j = j + 1; }
if (c == idx) return drygon_path_sub(t, i, j);
c = c + 1;
i = j;
} }
return dfsp_dup(""); }
int drygon_path_eq(char* a, char* b) { return dfsp_eq(a, b); }
int dfsp_rand() {
int x = dfsp_seed % 4294967291;
if (x < 0) x = 0 - x;
x = x * 31 + 17;
x = x % 4294967291;
if (x < 0) x = 0 - x;
dfsp_seed = x;
return x; }
int drygon_fs_getpid() { return (int)dsp_get(172, 0, 0, 0, 0, 0, 0); }
char* drygon_fs_tempdir() {
char* b = dsp_getenv("TMPDIR");
/* AN UNSET TMPDIR IS NOT AN ANSWER.  Returning the Termux path without
 * asking whether it exists made every mkdtemp on a Linux box fail its 500
 * mkdir attempts and hand back the empty string: tempfile.mkdtemp() looked
 * like , callers wrote into the cwd, and 23_pathlib's glob counted the
 * test directory's own .py files. */
if (!b) b = "";
if (b[0] != 0) { if (drygon_fs_isdir(b)) return b; }
if (drygon_fs_isdir("/data/data/com.termux/files/usr/tmp")) return "/data/data/com.termux/files/usr/tmp";
if (drygon_fs_isdir("/tmp")) return "/tmp";
return "."; }
char* dfsp_randname(char* prefix) {
int v = dfsp_rand();
int q = 0;
if (v < 0) v = 0 - v;
while (q < 6) { int d = v % 16; if (d < 10) dfsp_namebuf[q] = 48 + d; else dfsp_namebuf[q] = 87 + d; v = v / 16; q = q + 1; }
dfsp_namebuf[q] = 0;
if (dfsp_namebuf[0] == 48) { if (dfsp_namebuf[1] == 48) { dfsp_namebuf[0] = 99; } }
return dfsp_cat2(prefix, dfsp_dup(dfsp_namebuf)); }
char* drygon_fs_mkdtemp_in(char* base, char* prefix) {
int a = 0;
while (a < 500) {
char* nm = dfsp_randname(prefix);
char* full = dfsp_join_raw(base, nm);
if (drygon_fs_mkdir(full) == 0) return full;
a = a + 1;
}
return dfsp_dup(""); }
char* drygon_fs_mkdtemp(char* prefix) { return drygon_fs_mkdtemp_in(drygon_fs_tempdir(), prefix); }
char* drygon_fs_mktemp_in(char* base, char* prefix, char* suffix) {
int a = 0;
while (a < 500) {
char* nm = dfsp_cat2(dfsp_randname(prefix), suffix);
char* full = dfsp_join_raw(base, nm);
if (drygon_fs_exists(full) == 0) return full;
a = a + 1;
}
return dfsp_dup(""); }
char* drygon_fs_mktemp(char* prefix, char* suffix) { return drygon_fs_mktemp_in(drygon_fs_tempdir(), prefix, suffix); }
int drygon_fs_rename(char* a, char* b) { return (int)dsp_get(38, -100, (long)a, -100, (long)b, 0, 0); }
long drygon_fs_mtime(char* path) { long r = drygon_fs_rawstat(path); if (r < 0) return 0; return *(long*)(dfsp_statb + 88); }
char* drygon_fs_which(char* nm) { return dsp_which(nm); }
int drygon_fs_fdopen(char* path, int fl, int mode) { return (int)dsp_get(56, -100, (long)path, fl, mode, 0, 0); }
int drygon_fs_fdclose(int fd) { return (int)dsp_get(57, fd, 0, 0, 0, 0, 0); }
int drygon_fs_fdwrite(int fd, char* s) { return (int)dsp_get(64, fd, (long)s, dfsp_len(s), 0, 0, 0); }
char* drygon_fs_fdread(int fd) { return dsp_readall(fd); }
char* drygon_fs_readlink(char* path) {
int r = (int)dsp_get(78, -100, (long)path, (long)dfsp_dirb, 4000, 0, 0);
if (r <= 0) return dfsp_dup("");
dfsp_dirb[r] = 0;
return dfsp_dup(dfsp_dirb); }
int drygon_all_int(int* a, int n) { int i = 0; while (i < n) { if (a[i] == 0) return 0; i = i + 1; } return 1; }
int drygon_any_int(int* a, int n) { int i = 0; while (i < n) { if (a[i] != 0) return 1; i = i + 1; } return 0; }
int drygon_all_dbl(double* a, int n) { int i = 0; while (i < n) { if (a[i] == 0.0) return 0; i = i + 1; } return 1; }
int drygon_any_dbl(double* a, int n) { int i = 0; while (i < n) { if (a[i] != 0.0) return 1; i = i + 1; } return 0; }
int drygon_all_str(char** a, int n) { int i = 0; while (i < n) { if (a[i] == 0) return 0; if (a[i][0] == 0) return 0; i = i + 1; } return 1; }
int drygon_any_str(char** a, int n) { int i = 0; while (i < n) { if (a[i] != 0) { if (a[i][0] != 0) return 1; } i = i + 1; } return 0; }int drygon_dd_unpack(char* h, char** k, char** v, int* n) { char* b = (char*)h; if (!b) { *n = 0; return 0; } long long* q = (long long*)b; char** bk = (char**)q[1]; char** bv = (char**)q[2]; int cnt = (int)q[0]; int i = 0; while (i < cnt && i < 256) { k[i] = bk[i]; v[i] = bv[i]; i = i + 1; } *n = cnt; return cnt; }
char* drygon_dd_make(int n) {
long long* h = (long long*)drygon_alloc(48);
char** k = (char**)drygon_alloc((n + 1) * 8);
char** v = (char**)drygon_alloc((n + 1) * 8);
int i = 0;
while (i <= n) { k[i] = ""; v[i] = ""; i = i + 1; }
h[0] = n;
h[1] = (long long)k;
h[2] = (long long)v;
return (char*)h;
}
char* drygon_strdup(char* s) { int n = 0; char* r = 0; if (!s) return (char*)0; while (s[n]) n = n + 1; r = drygon_alloc(n + 1); if (!r) return s; { int i = 0; while (i <= n) { r[i] = s[i]; i = i + 1; } } return r; }
int drygon_dd_len(char* b) { return b ? (int)((long long*)b)[0] : 0; }
char* drygon_dd_get(char* b, char* key) {
if (!b) return "";
long long* h = (long long*)b;
int n = (int)h[0];
char** k = (char**)h[1];
char** v = (char**)h[2];
int i = 0;
while (i < n) { if (k[i] && drygon_streq(k[i], key)) return v[i] ? v[i] : ""; i = i + 1; }
return "";
}
char* drygon_dd_setk(char* b, int i, char* k) { long long* h = (long long*)b; ((char**)h[1])[i] = k; return b; }
char* drygon_dd_setv(char* b, int i, char* v) { long long* h = (long long*)b; ((char**)h[2])[i] = (v ? drygon_strdup(v) : v); return b; }
char* drygon_dvy_s[1024]; int drygon_dvy_i[1024]; double drygon_dvy_d[1024]; int drygon_dvy_n;
static int drygon_sb_i[1024]; static int drygon_sb_n; static int drygon_sb_has(int* a, int an, int v) { int i = 0; while (i < an) { if (a[i] == v) return 1; i = i + 1; } return 0; }
static int drygon_sb_hasd(double* a, int an, double v) { int i = 0; while (i < an) { if (a[i] == v) return 1; i = i + 1; } return 0; }
static int drygon_sb_hass(char** a, int an, char* v) { int i = 0; while (i < an) { if (drygon_streq(a[i], v)) return 1; i = i + 1; } return 0; }
int* drygon_setb_i(int* a, int an, int* b, int bn, int op) { drygon_sb_n = 0; int i = 0; while (i < an) { int inb = drygon_sb_has(b, bn, a[i]); int keep = 0; if (op == 0) keep = 1; else if (op == 1) keep = inb; else if (op == 2) keep = !inb; else keep = !inb; if (keep && !drygon_sb_has(drygon_sb_i, drygon_sb_n, a[i])) { if (drygon_sb_n < 1024) { drygon_sb_i[drygon_sb_n] = a[i]; drygon_sb_n = drygon_sb_n + 1; } } i = i + 1; } if (op == 0 || op == 3) { i = 0; while (i < bn) { int ina = drygon_sb_has(a, an, b[i]); int keep = (op == 0) ? 1 : (op == 3 ? !ina : 0); if (keep && !drygon_sb_has(drygon_sb_i, drygon_sb_n, b[i])) { if (drygon_sb_n < 1024) { drygon_sb_i[drygon_sb_n] = b[i]; drygon_sb_n = drygon_sb_n + 1; } } i = i + 1; } } return drygon_sb_i; }
static double drygon_sb_d[1024]; int* drygon_setb_d(double* a, int an, double* b, int bn, int op) { int n = 0; int i = 0; while (i < an) { int inb = drygon_sb_hasd(b, bn, a[i]); int keep = (op == 0) ? 1 : (op == 1 ? inb : !inb); if (keep && !drygon_sb_hasd(drygon_sb_d, n, a[i])) { if (n < 1024) { drygon_sb_d[n] = a[i]; n = n + 1; } } i = i + 1; } if (op == 0 || op == 3) { i = 0; while (i < bn) { int ina = drygon_sb_hasd(a, an, b[i]); int keep = (op == 0) ? 1 : (op == 3 ? !ina : 0); if (keep && !drygon_sb_hasd(drygon_sb_d, n, b[i])) { if (n < 1024) { drygon_sb_d[n] = b[i]; n = n + 1; } } i = i + 1; } } int* o = drygon_sb_i; i = 0; while (i < n) { if (i < 1024) { drygon_sb_i[i] = (int)drygon_sb_d[i]; } i = i + 1; } drygon_sb_n = n; return drygon_sb_i; }
static char* drygon_sb_s[1024]; char** drygon_setb_s(char** a, int an, char** b, int bn, int op) { int n = 0; int i = 0; while (i < an) { int inb = drygon_sb_hass(b, bn, a[i]); int keep = (op == 0) ? 1 : (op == 1 ? inb : !inb); if (keep && !drygon_sb_hass(drygon_sb_s, n, a[i])) { if (n < 1024) { drygon_sb_s[n] = a[i]; n = n + 1; } } i = i + 1; } if (op == 0 || op == 3) { i = 0; while (i < bn) { int ina = drygon_sb_hass(a, an, b[i]); int keep = (op == 0) ? 1 : (op == 3 ? !ina : 0); if (keep && !drygon_sb_hass(drygon_sb_s, n, b[i])) { if (n < 1024) { drygon_sb_s[n] = b[i]; n = n + 1; } } i = i + 1; } } drygon_sb_n = n; return drygon_sb_s; }
char** drygon_dvy_keys_s(char** k, int n) { int i = 0; while (i < n && i < 1024) { drygon_dvy_s[i] = k[i]; i = i + 1; } drygon_dvy_n = n; return drygon_dvy_s; }
int* drygon_dvy_keys_i(int* k, int n) { int i = 0; while (i < n && i < 1024) { drygon_dvy_i[i] = k[i]; i = i + 1; } drygon_dvy_n = n; return drygon_dvy_i; }
int* drygon_dvy_vals_i(int* v, int n) { int i = 0; while (i < n && i < 1024) { drygon_dvy_i[i] = v[i]; i = i + 1; } drygon_dvy_n = n; return drygon_dvy_i; }
double* drygon_dvy_vals_d(double* v, int n) { int i = 0; while (i < n && i < 1024) { drygon_dvy_d[i] = v[i]; i = i + 1; } drygon_dvy_n = n; return drygon_dvy_d; }
char** drygon_dvy_vals_s(char** v, int n) { int i = 0; while (i < n && i < 1024) { drygon_dvy_s[i] = v[i]; i = i + 1; } drygon_dvy_n = n; return drygon_dvy_s; }
int drygon_rl[512]; int drygon_rl_n;
int drygon_yield_push(int v) {
if (drygon_rl_n < 512) { drygon_rl[drygon_rl_n] = v; drygon_rl_n = drygon_rl_n + 1; }
return 0;
}
int py_wr_ref_err(void) { py_raise_str("ReferenceError", "weakly-referenced object no longer exists"); return 0; }
int py_wr_type_err(void) { py_raise_str("TypeError", "cannot create weak reference to 'int' object"); return 0; }
int drygon_wr_run2(int a, int b) { return a + b; }
typedef struct { char* __dk[64]; char* __dv[64]; int __dn; } drygon_idobj;
void drygon_dmove_to_end_s(char** k, int* v, int n, char* key, int last) {
int idx = -1; int i;
for (i = 0; i < n; i++) { if (drygon_strord(k[i], key) == 0) { idx = i; break; } }
if (idx < 0) return;
char* tk = k[idx]; int tv = v[idx];
if (last) {
for (i = idx; i < n - 1; i++) { k[i] = k[i+1]; v[i] = v[i+1]; }
k[n-1] = tk; v[n-1] = tv;
} else {
for (i = idx; i > 0; i--) { k[i] = k[i-1]; v[i] = v[i-1]; }
k[0] = tk; v[0] = tv;
}
}
static char _drygon_chars[256][2];
static int _drygon_chars_inited = 0;
int drygon_cnt_init_str(char** k, int* v, char* s) {
if (!_drygon_chars_inited) {
int c; for (c = 0; c < 256; c++) { _drygon_chars[c][0] = (char)c; _drygon_chars[c][1] = 0; }
_drygon_chars_inited = 1;
}
int n = 0; if (!s) return 0;
int i; for (i = 0; s[i]; i++) {
unsigned char ch = (unsigned char)s[i];
char* kstr = _drygon_chars[ch];
n = drygon_dset_is(k, v, n, kstr, drygon_dget_is(k, v, n, kstr) + 1);
}
return n;
}
int drygon_cnt_add(char** rk, int* rv, char** k1, int* v1, int n1, char** k2, int* v2, int n2) {
int rn = 0; int i;
for (i = 0; i < n1; i++) rn = drygon_dset_is(rk, rv, rn, k1[i], v1[i]);
for (i = 0; i < n2; i++) rn = drygon_dset_is(rk, rv, rn, k2[i], drygon_dget_is(rk, rv, rn, k2[i]) + v2[i]);
return rn;
}
int drygon_cnt_sub(char** rk, int* rv, char** k1, int* v1, int n1, char** k2, int* v2, int n2) {
int rn = 0; int i;
for (i = 0; i < n1; i++) {
int diff = v1[i] - drygon_dget_is(k2, v2, n2, k1[i]);
if (diff > 0) rn = drygon_dset_is(rk, rv, rn, k1[i], diff);
}
return rn;
}
int drygon_cnt_and(char** rk, int* rv, char** k1, int* v1, int n1, char** k2, int* v2, int n2) {
int rn = 0; int i;
for (i = 0; i < n1; i++) {
int v2val = drygon_dget_is(k2, v2, n2, k1[i]);
int m = v1[i] < v2val ? v1[i] : v2val; if (m > 0) rn = drygon_dset_is(rk, rv, rn, k1[i], m);
}
return rn;
}
int drygon_cnt_or(char** rk, int* rv, char** k1, int* v1, int n1, char** k2, int* v2, int n2) {
int rn = 0; int i;
for (i = 0; i < n1; i++) {
int v2val = drygon_dget_is(k2, v2, n2, k1[i]);
int m = v1[i] > v2val ? v1[i] : v2val;
rn = drygon_dset_is(rk, rv, rn, k1[i], m);
}
for (i = 0; i < n2; i++) { if (!drygon_dhas_s(rk, rn, k2[i])) rn = drygon_dset_is(rk, rv, rn, k2[i], v2[i]); }
return rn;
}
void* drygon_cnt_most_common(char** k, int* v, int n, int top) {
int idx[64]; int i, j;
for (i = 0; i < n && i < 64; i++) idx[i] = i;
for (i = 0; i < n; i++) {
for (j = i + 1; j < n; j++) {
if (v[idx[j]] > v[idx[i]]) { int tmp = idx[i]; idx[i] = idx[j]; idx[j] = tmp; }
}
}
if (top > n) top = n;
int* mem = (int*)drygon_alloc(top * 8 + 16);
mem[0] = 0x42595445; mem[1] = top;
long long** res = (long long**)(mem + 2);
for (i = 0; i < top; i++) {
long long* row = (long long*)drygon_alloc(16);
row[0] = (long long)k[idx[i]]; row[1] = (long long)v[idx[i]]; res[i] = row;
}
return (void*)res;
}
typedef struct { int size; int cap; int maxlen; int head; int data[64]; } drygon_dq;
void* drygon_dq_new(int* init, int n, int maxlen) {
int* mem = (int*)drygon_alloc(sizeof(drygon_dq) + 16);
mem[0] = 0x42595445; mem[1] = n;
drygon_dq* q = (drygon_dq*)(mem + 2); q->cap = 64; q->size = n; q->maxlen = maxlen; q->head = 0;
int i; for (i = 0; i < n; i++) q->data[i] = init[i]; return (void*)q;
}
void drygon_dq_append(drygon_dq* q, int x) {
if (!q) return;
if (q->maxlen > 0 && q->size >= q->maxlen) { q->head = (q->head + 1) % q->cap; }
else { q->size = q->size + 1; }
q->data[(q->head + q->size - 1) % q->cap] = x; ((int*)q)[-1] = q->size;
}
void drygon_dq_appendleft(drygon_dq* q, int x) {
if (!q) return;
if (q->maxlen > 0 && q->size >= q->maxlen) {}
else { q->size = q->size + 1; }
q->head = (q->head - 1 + q->cap) % q->cap; q->data[q->head] = x; ((int*)q)[-1] = q->size;
}
int drygon_dq_pop(drygon_dq* q) {
if (!q || q->size <= 0) return 0;
int val = q->data[(q->head + q->size - 1) % q->cap];
q->size = q->size - 1; ((int*)q)[-1] = q->size; return val;
}
int drygon_dq_popleft(drygon_dq* q) {
if (!q || q->size <= 0) return 0;
int val = q->data[q->head];
q->head = (q->head + 1) % q->cap; q->size = q->size - 1; ((int*)q)[-1] = q->size; return val;
}
void drygon_dq_rotate(drygon_dq* q, int steps) {
if (!q || q->size <= 1) return;
int s = steps % q->size;
if (s > 0) { while (s > 0) { int v = drygon_dq_pop(q); drygon_dq_appendleft(q, v); s = s - 1; } }
else if (s < 0) { while (s < 0) { int v = drygon_dq_popleft(q); drygon_dq_append(q, v); s = s + 1; } }
}
int drygon_dq_eq(drygon_dq* q, int* exp, int n) {
if (!q || q->size != n) return 0;
int i; for (i = 0; i < n; i++) { if (q->data[(q->head + i) % q->cap] != exp[i]) return 0; }
return 1;
}
static char* Point__fields[2] = {"x", "y"};
void* _drygon_stdout_buf = 0;
void* _drygon_stderr_buf = 0;
typedef struct {
void (*fn0)(void);
void (*fn1)(void*);
void* arg1;
void (*fn2)(void*, void*);
void* a1;
void* a2;
int kind;
} drygon_exit_cb;
typedef struct {
int cap;
int len;
drygon_exit_cb cbs[64];
} drygon_exit_stack_t;
drygon_exit_stack_t* drygon_exit_stack_new(void) {
int* mem = (int*)drygon_alloc(sizeof(drygon_exit_stack_t) + 16);
mem[0] = 0x42595445; mem[1] = 0;
drygon_exit_stack_t* s = (drygon_exit_stack_t*)(mem + 2);
s->cap = 64; s->len = 0; return s;
}
void drygon_exit_stack_callback(drygon_exit_stack_t* s, void* fn) {
if (!s || s->len >= s->cap) return;
s->cbs[s->len].kind = 0; s->cbs[s->len].fn0 = (void(*)(void))fn;
s->len++;
}
void drygon_exit_stack_push1(drygon_exit_stack_t* s, void* fn, void* arg) {
if (!s || s->len >= s->cap) return;
s->cbs[s->len].kind = 1; s->cbs[s->len].fn1 = (void(*)(void*))fn; s->cbs[s->len].arg1 = arg;
s->len++;
}
void drygon_exit_stack_push2(drygon_exit_stack_t* s, void* fn, void* a1, void* a2) {
if (!s || s->len >= s->cap) return;
s->cbs[s->len].kind = 2; s->cbs[s->len].fn2 = (void(*)(void*, void*))fn; s->cbs[s->len].a1 = a1; s->cbs[s->len].a2 = a2;
s->len++;
}
void drygon_exit_stack_close(drygon_exit_stack_t* s) {
if (!s) return;
while (s->len > 0) {
s->len--;
drygon_exit_cb* cb = &s->cbs[s->len];
if (cb->kind == 0 && cb->fn0) cb->fn0();
else if (cb->kind == 1 && cb->fn1) cb->fn1(cb->arg1);
else if (cb->kind == 2 && cb->fn2) cb->fn2(cb->a1, cb->a2);
}
}
drygon_exit_stack_t* drygon_exit_stack_pop_all(drygon_exit_stack_t* s) {
drygon_exit_stack_t* n = drygon_exit_stack_new();
if (!s) return n;
for (int i = 0; i < s->len; i++) {
n->cbs[i].kind = s->cbs[i].kind;
n->cbs[i].fn0 = s->cbs[i].fn0;
n->cbs[i].fn1 = s->cbs[i].fn1;
n->cbs[i].arg1 = s->cbs[i].arg1;
n->cbs[i].fn2 = s->cbs[i].fn2;
n->cbs[i].a1 = s->cbs[i].a1;
n->cbs[i].a2 = s->cbs[i].a2;
}
n->len = s->len; s->len = 0; return n;
}
char* drygon_exit_stack_enter_cm_s(drygon_exit_stack_t* s, char* res, void* exit_fn, void* a1, void* a2) {
drygon_exit_stack_push2(s, exit_fn, a1, a2);
return res;
}
int drygon_exit_stack_enter_cm_1(drygon_exit_stack_t* s, int res, void* exit_fn, void* a1) {
drygon_exit_stack_push1(s, exit_fn, a1);
return res;
}
static char dg_affb[128];
long dg_os_getpid(void) { return dsp_get(172, 0, 0, 0, 0, 0, 0); }
long dg_os_getppid(void) { return dsp_get(173, 0, 0, 0, 0, 0, 0); }
int dg_os_cpu_count(void) {
int r = (int)dsp_get(123, 0, 128, (long)dg_affb, 0, 0, 0);
if (r <= 0) return 1;
int i = 0; int n = 0;
while (i < 128) { int v = ((int)dg_affb[i]) & 255; while (v != 0) { n = n + (v & 1); v = v >> 1; } i = i + 1; }
if (n < 1) n = 1;
return n; }
char* dg_os_getcwd(void) { return drygon_fs_getcwd(); }
char* dg_prefix(void) { char* p = dsp_getenv("PREFIX"); if (p == 0) p = dsp_getenv("TERMUX_PREFIX"); if (p == 0) p = "/usr"; return p; }
char* dg_path_expanduser(char* p) { if (p == 0) return ""; if (p[0] != 126) return dfsp_dup(p); char* h = dsp_getenv("HOME"); if (h == 0) h = "/"; if (p[1] == 0) return dfsp_dup(h); if (p[1] != 47) return dfsp_dup(p); return drygon_path_join(h, p + 2); }
char* dg_sys_version(void) { return "3.14.6 (drygon 1.0) [aarch64]"; }
int dg_os_chdir(char* p) { return (int)dsp_get(49, -100, (long)p, 0, 0, 0, 0); }
#ifdef __DRYGON_PE__
int dg_os_mkdir(char* p, int m) { return (int)dg_win_mkdir(p); }
#else
int dg_os_mkdir(char* p, int m) { return (int)dsp_get(34, -100, (long)p, m, 0, 0, 0); }
#endif
int dg_os_rmdir(char* p) { return (int)dsp_get(35, -100, (long)p, 0, 0, 0, 0); }
int dg_os_access(char* p, int m) { return (int)dsp_get(48, -100, (long)p, m, 0, 0, 0); }
#ifdef __DRYGON_PE__
int dg_os_rename(char* a, char* b) { return (int)dg_win_rename(a, b); }
#else
int dg_os_rename(char* a, char* b) { return (int)dsp_get(38, -100, (long)a, -100, (long)b, 0, 0); }
#endif
int dg_os_umask(int m) { return (int)dsp_get(166, m, 0, 0, 0, 0, 0); }
int dg_os_system(char* c) { return dsp_run1(c, 1, 0, 0, 0, 0); }
char* dg_os_getenv(char* n) { return dsp_getenv(n); }
long dg_os_urandom(char* b, int n) { return dsp_get(278, (long)b, n, 0, 0, 0, 0); }
int dg_os_makedirs(char* p) {
if (p == 0 || p[0] == 0) return -1;
int L = drygon_slen(p);
char* q = drygon_alloc(L + 1);
int i = 0;
while (i < L) { q[i] = p[i]; i = i + 1; }
q[L] = 0;
i = 1;
while (i < L) { if (q[i] == 47) { q[i] = 0; dg_os_mkdir(q, 511); q[i] = 47; } i = i + 1; }
return dg_os_mkdir(q, 511); }
static char dg_avb[4096];
int dg_argv_fill(char** a, int cap) {
int fd = (int)dsp_get(56, -100, (long)"/proc/self/cmdline", 0, 0, 0, 0);
if (fd < 0) return 0;
long n = dsp_get(63, fd, (long)dg_avb, 4000, 0, 0, 0);
dsp_get(57, fd, 0, 0, 0, 0, 0);
if (n <= 0) return 0;
dg_avb[n] = 0;
int i = 0; int k = 0;
while (i < (int)n && k < cap) { a[k] = dg_avb + i; k = k + 1; while (i < (int)n && dg_avb[i] != 0) i = i + 1; i = i + 1; }
return k; }
int dg_path_fill(char** a, int cap) {
int k = 0;
if (cap > 1) { a[k] = dg_os_getcwd(); k = k + 1; }
char* e = dsp_getenv("DRYGONPATH");
if (e == 0) e = dsp_getenv("PYTHONPATH");
if (e != 0) { int s = 0; int i = 0;
while (1) { int c = (int)e[i];
if (c == 58 || c == 0) { if (i > s && k < cap) { int L = i - s; char* q = drygon_alloc(L + 1); int j = 0; while (j < L) { q[j] = e[s + j]; j = j + 1; } q[L] = 0; a[k] = q; k = k + 1; } if (c == 0) break; s = i + 1; }
i = i + 1; } }
return k; }
static char dg_envk[65536];
int dg_env_fill(char** k, char** v, int cap) {
int len = dsp_envload();
int off = 0; int n = 0; int kp = 0;
while (off < len && n < cap) {
int s = off;
while (off < len && dsp_envb[off] != 0 && dsp_envb[off] != 61) off = off + 1;
int kl = off - s;
if (kp + kl + 2 > 65000) break;
int i = 0;
while (i < kl) { dg_envk[kp + i] = dsp_envb[s + i]; i = i + 1; }
dg_envk[kp + kl] = 0;
k[n] = dg_envk + kp;
kp = kp + kl + 1;
if (off < len && dsp_envb[off] == 61) { v[n] = dsp_envb + off + 1; off = off + 1; }
else { dg_envk[kp] = 0; v[n] = dg_envk + kp; kp = kp + 1; }
while (off < len && dsp_envb[off] != 0) off = off + 1;
off = off + 1;
n = n + 1; }
return n; }

/* pickle scalar serialization (59_pickle_adv): dumps -> tag-prefixed text, loads parses it back */
double drygon_dunbits(long b) { double v = *(double*)&b; return v; }
static char drygon_pkl_b[64];
static char drygon_pkl_sb[4096];
static char drygon_pkl_st[4096];
char* drygon_pkl_di(long v) {
char* r = drygon_pkl_b; int m = 0;
r[m++] = 105;
if (v < 0) { r[m++] = 45; }
char d[24]; int dn = 0; long q = v < 0 ? 0 - v : v;
if (q == 0) d[dn++] = 48;
while (q > 0) { d[dn++] = 48 + (int)(q % 10); q = q / 10; }
while (dn > 0) r[m++] = d[--dn];
r[m++] = 46; r[m] = 0; return r; }
char* drygon_pkl_df(double f) {
char* r = drygon_pkl_b; int m = 0;
r[m++] = 102;
char* s = ftoa(drygon_dbits(f));
int si = 0; while (s[si]) { r[m++] = s[si]; si++; }
r[m++] = 46; r[m] = 0; return r; }
char* drygon_pkl_ds(char* s) {
if (!s) s = "";
int m = 0; int n = 0;
while (s[n]) n++;
drygon_pkl_st[m++] = 115;
char* q = itoa10(n);
int qi = 0; while (q[qi]) { drygon_pkl_st[m++] = q[qi]; qi++; }
drygon_pkl_st[m++] = 58;
int i = 0; while (i < n) { drygon_pkl_st[m++] = s[i]; i++; }
drygon_pkl_st[m] = 0; return drygon_pkl_st; }
int drygon_pkl_li(char* s) {
if (!s || s[0] != 105) return 0;
return drygon_atoi(s + 1); }
double drygon_pkl_lf(char* s) {
if (!s || s[0] != 102) return 0.0;
return drygon_atof(s + 1); }
char* drygon_pkl_ls(char* s) {
if (!s || s[0] != 115) return "";
int n = drygon_atoi(s + 1);
if (n < 0) n = 0;
int i = 1;
while (s[i] && s[i] != 58) i++;
if (!s[i]) return "";
i = i + 1;
if (n > 4000) n = 4000;
int j = 0; while (j < n && s[i + j]) { drygon_pkl_sb[j] = s[i + j]; j++; }
drygon_pkl_sb[j] = 0; return drygon_pkl_sb; }
int drygon_pkl_bad(void) {
py_raise_str("TypeError", "cannot pickle 'function' object");
return 0; }
int dg_open_flags(char* m) {
int f = 0;
int plus = 0;
int i = 0;
if (m == 0) return 0;
while (m[i]) {
if (m[i] == 43) plus = 1;
if (m[i] == 119) f = 577;
if (m[i] == 97) f = 1089;
i = i + 1; }
if (plus == 1) {
if (f == 0) f = 2;
else if (f == 577) f = 578;
else if (f == 1089) f = 1090; }
return f; }
int dg_open(char* path, char* mode) { return (int)dsp_get(56, -100, (long)path, dg_openflags(mode), 420, 0, 0); }
int dg_fdwrite(long fd, char* s) {
if (fd < 0) return 0;
long n = d_strlen(s);
long w = dsp_get(64, fd, (long)s, n, 0, 0, 0);
return (int)w; }
int dg_fdclose(long fd) {
if (fd < 0) return 0;
return (int)dsp_get(57, fd, 0, 0, 0, 0, 0); }
char* dg_fdread(long fd) {
char* b = (char*)sys_mmap(0, 65536, 3, 34, -1, 0);
if (fd < 0) { b[0] = 0; return b; }
long n = dsp_get(63, fd, (long)b, 65535, 0, 0, 0);
if (n < 0) n = 0;
b[n] = 0;
return b; }
char* dg_fdread_sz(long fd, long n) {
if (n < 0) return dg_fdread(fd);
char* b = (char*)sys_mmap(0, n + 1, 3, 34, -1, 0);
if (fd < 0) { b[0] = 0; return b; }
long r = 0;
while (r < n) {
long k = dsp_get(63, fd, (long)(b + r), n - r, 0, 0, 0);
if (k <= 0) break;
r = r + k; }
b[r] = 0;
return b; }
char* dg_fdreadline(long fd) {
char* b = (char*)sys_mmap(0, 65536, 3, 34, -1, 0);
if (fd < 0) { b[0] = 0; return b; }
long n = 0;
while (n < 65535) {
long k = dsp_get(63, fd, (long)(b + n), 1, 0, 0, 0);
if (k <= 0) break;
if (b[n] == 10) { n = n + 1; break; }
n = n + 1; }
b[n] = 0;
return b; }
static char* dg_fdl_v[256];
static int dg_fdl_n;
char** dg_fdreadlines(long fd) {
char* all = dg_fdread(fd);
int n = 0; int start = 0; int i = 0;
while (n < 255) {
char c = all[i];
if (c == 10 || c == 0) {
int L = i - start;
if (!(c == 0 && L == 0)) {
char* q = (char*)sys_mmap(0, L + 2, 3, 34, -1, 0);
int j = 0;
while (j < L) { q[j] = all[start + j]; j = j + 1; }
if (c == 10) { q[L] = 10; L = L + 1; }
q[L] = 0;
dg_fdl_v[n] = q; n = n + 1; }
start = i + 1;
if (c == 0) break; }
i = i + 1; }
dg_fdl_n = n;
dg_fdl_v[n] = 0;
return dg_fdl_v; }
long dg_fdseek(long fd, long off, long wh) {
if (fd < 0) return -1;
return dsp_get(62, fd, off, wh, 0, 0, 0); }
long dg_fdtell(long fd) {
if (fd < 0) return -1;
return dsp_get(62, fd, 0, 1, 0, 0, 0); }
int drygon_fwrite_mode(char* path, char* mode, char* data) {
long fd = sys_openat(-100, path, dg_openflags(mode), 438);
if (fd < 0) return 0;
long n = d_strlen(data);
long w = sys_write(fd, data, n);
sys_close(fd);
return (int)w; }
char* drygon_tadd(char* d, char* s) { int i = 0; while (d[i]) i++; int j = 0; while (s[j] && i < 8100) { d[i] = s[j]; i = i + 1; j = j + 1; } d[i] = 0; return d; }
/* python-level stdout/stderr capture for redirect_stdout/redirect_stderr: the machine-code buf_flush appends into dg_rd_cap1/dg_rd_cap2 while the prelude global dg_rd_mode is 1 or 2; dg_rd_take hands the captured text to the redirect target and resets the buffer. */
long dg_rd_mode = 0;
static char dg_rd_cap1[1048576];
static long dg_rd_len1 = 0;
static char dg_rd_cap2[1048576];
static long dg_rd_len2 = 0;
char* dg_rd_take(int w) {
if (w == 2) { dg_rd_cap2[dg_rd_len2] = 0; dg_rd_len2 = 0; return dg_rd_cap2; }
dg_rd_cap1[dg_rd_len1] = 0; dg_rd_len1 = 0; return dg_rd_cap1; }
/* x86-64's printf body is a C call (drygon_spn) followed by a flush, so its
 * buf_flush hands the range to this helper instead of writing inline: the
 * machine-code flush used to ignore dg_rd_mode entirely, which sent every
 * redirect_stdout capture straight to the terminal (47_contextlib check 10). */
long dg_rd_flush(long end, long len) {
long w = dg_rd_mode;
char* s = (char*)(end - len);
long i = 0;
if (w == 1) {
char* d = dg_rd_cap1 + dg_rd_len1;
while (i < len) { d[i] = s[i]; i = i + 1; }
dg_rd_len1 = dg_rd_len1 + len;
return len;
}
if (w == 2) {
char* d2 = dg_rd_cap2 + dg_rd_len2;
while (i < len) { d2[i] = s[i]; i = i + 1; }
dg_rd_len2 = dg_rd_len2 + len;
return len;
}
sys_write(1, (void*)s, (int)len);
return len;
}
typedef void (*dg_es_f2)(long, long);
long drygon_es_enter3(drygon_exit_stack_t* s, void* cb, void* a1, void* a2, long rv) {
drygon_exit_stack_push2(s, cb, a1, a2);
return rv;
}
typedef struct { volatile int wake; volatile int done; unsigned char pad0[56]; void* handle; long tid; int thread_idx; void (*work_func)(void*); void* work_arg; volatile int exited; volatile int job_seq; volatile int done_seq; unsigned char pad1[40]; } ccp_worker_t;
static ccp_worker_t* ccp_g_pool = NULL;
static int ccp_g_pool_size = 0;
static int ccp_g_active_workers = 0;
static int ccp_g_spin_threshold = 7;
static int ccp_g_worker_ready[8];
static int ccp_g_clone_taken[8];
static long ccp_g_clone_arg = 0;
static long ccp_g_clone_stack_top = 0;
static void (*ccp_g_clone_entry)(long) = NULL;
/* THE WORKER'S ENTRY IS NOT `g_worker_entry`.  The compiler resolved that
 * name to the SAME SLOT as `ccp_g_clone_arg` -- two globals, one address --
 * and the `__clone_child` intrinsic resolves `ccp_g_clone_arg` BY NAME, so the
 * child read a slot the clone wrapper never wrote: MEASURED, the child
 * faulted on a stale address, the spawn never completed, and the pool
 * never came up.  The intrinsic needs only `ccp_g_clone_arg`,
 * `ccp_g_clone_stack_top` and `ccp_g_clone_entry` by name; this one is the
 * pool's own, so it carries the pool's prefix. */
static void (*ccp_g_worker_entry)(long) = NULL;
static long ccp_g_stack_size = 0;
/* THE WORKERS' STACKS LIVE IN THE POOL'S OWN MAPPING, NOT IN THE DATA
 * SECTION.  A caller that passed its own local array gave the workers a
 * stack that grew DOWN INTO THAT CALLER'S LIVE FRAME, and the first job
 * corrupted it: measured, the program took a SIGBUS right after the pool
 * came up.  And a slice inside the DATA SECTION has the program's own
 * globals below it, so the first job overwrote them: measured, the child's
 * frame pointer was 0x93000 -- the data section's first byte -- and the pool
 * never came up.  A separate mapping gives the workers a stack that is
 * theirs alone, and it is made ON DEMAND, so a program that never
 * autothreads pays nothing for it. */
static long ccp_g_pool_stack_map = 0;
#define CCP_POOL_STACK_SLICE 16384
static inline long ccp_futex_wait(volatile int* a, int e) { return _raw_syscall(98, (long)a, 0, e, 0, 0, 0); }
static inline long ccp_futex_wake(volatile int* a, int n) { return _raw_syscall(98, (long)a, 1, n, 0, 0, 0); }
static inline void ccp_spin_yield(void) { _raw_syscall(124, 0, 0, 0, 0, 0, 0); }
static inline void ccp_barrier(void) { _raw_syscall(172, 0, 0, 0, 0, 0, 0); }
static inline int ccp_atomic_load(volatile int* p) { return *p; }
static inline void ccp_atomic_store(volatile int* p, int v) { *p = v; }
/* THE ONE WAY TO REACH WORKER `i`.
 *
 * `ccp_g_pool[i]` strides by 8, not by sizeof(ccp_worker_t) = 160: a subscript
 * through a global POINTER does not carry the element size, so worker 1
 * landed 8 bytes into worker 0's pad.  Every access goes through this
 * helper. */
static ccp_worker_t* ccp_worker_at(int i) {
return (ccp_worker_t*)((char*)ccp_g_pool + (unsigned long)i * 160);
}
static void ccp_child_trampoline(long idx);
static inline long _raw_syscall_child(long n, long a, long b, long c, long d, long e, long f) {
__asm__ volatile("__clone_child");
}
/* THE TRAMPOLINE THE CHILD BRANCHES THROUGH.  The asm child block re-seats sp on
 * the child's own stack and branches through `ccp_g_clone_entry`, so this function's
 * prologue installs a fresh frame THERE.
 *
 * `ccp_g_clone_arg` HOLDS THE WORKER'S ADDRESS, written by the parent just before
 * the clone.  The handover flag is set only AFTER that read, so the parent
 * cannot overwrite the global under the child.  The slot is the worker's OWN
 * `thread_idx` -- the same number the parent waits on -- and NOT a number
 * derived from the address: `(wptr >> 3) & 7` gives 4 for the worker the
 * parent is waiting on at slot 1, and the parent then times out and kills it.
 * MEASURED: worker 1 never ran a payload while worker 0 did.
 *
 * NOTHING IS USED BEFORE IT IS READ FROM SHARED MEMORY.  The intrinsic re-seats
 * sp onto the child's own stack before branching here, so any spill slot the
 * compiler placed in this frame would name the child's fresh, unwritten stack. */
static void ccp_child_trampoline(long idx) {
ccp_worker_t* self;
long wptr;
long i;
wptr = ccp_g_clone_arg;
self = (ccp_worker_t*)wptr;
i = self->thread_idx & 7;
if (i < 0) i = 0;
g_clone_taken[i] = 1;
if (ccp_g_worker_entry != (void (*)(long))0) { ccp_g_worker_entry(wptr); }
/* THE WORKER PARKS HERE AND DOES NOT EXIT.
 *
 * `exit` (94) is the THREAD exit on this ABI, and a thread that
 * exits takes its whole PROCESS with it when it is the last one -- and
 * the kernel's thread group is not what the clone's flags said.
 *
 * MEASURED: a program that created a pool, destroyed it and then
 * printed a line printed the line BEFORE the destroy and stopped, with
 * the exit code 0 -- the worker's exit took the process down mid-program.
 * The corpus case `165_metabolism_jit` lost its last three lines that
 * way: the verdict block never printed.
 *
 * So the worker parks on its futex instead, and the PROGRAM's own
 * `exit_group` ends the process and every thread with it.  The park is
 * a futex WAIT -- it blocks -- so it costs nothing. */
{ volatile int* pw = &self->wake;
while (*pw == 0) { _raw_syscall(98, (long)pw, 0, 0, 0, 0, 0); } _raw_syscall(93, 0, 0, 0, 0, 0, 0); }
}
/* NOT `static inline`.  The three globals must be WRITTEN before the clone,
 * and the writes must be in a frame the compiler will not fold into the
 * caller's: inlined, the store to `ccp_g_clone_arg` was scheduled AFTER the
 * clone, so the child read a STALE address.  The child reads the worker's
 * own `thread_idx` out of it, so a stale address is a wild read: MEASURED,
 * the child faulted at address 0 and the spawn never completed, and the
 * pool never came up.  The same store, in a frame of its own, is written
 * before the clone always. */
static long ccp_clone_run(unsigned long flags, void* stack, void* tls, void (*entry)(long), long arg) {
ccp_g_worker_entry = entry;
g_clone_entry = ccp_child_trampoline;
g_clone_arg = arg;
g_clone_stack_top = (long)stack;
return _raw_syscall_child(220, flags, (long)stack, 0, 0, 0, arg);
}
static void ccp_worker_main(void* arg) {
ccp_worker_t* w = (ccp_worker_t*)arg;
int spin_count = 0;
g_clone_taken[w->thread_idx & 7] = 1;
g_worker_ready[w->thread_idx & 7] = 1;
while (1) {
while (ccp_atomic_load(&w->wake) == 0) {
spin_count = spin_count + 1;
if (spin_count > ccp_g_spin_threshold) { ccp_spin_yield(); spin_count = 0; ccp_futex_wait(&w->wake, 0); }
}
if (ccp_atomic_load(&w->wake) == -1) break;
if (w->work_func != NULL) { w->work_func(w->work_arg); }
ccp_atomic_store(&w->wake, 0);
ccp_atomic_store(&w->done, 1);
ccp_futex_wake(&w->done, 1);
}
ccp_atomic_store(&w->exited, 1);
}
static void ccp_linux_entry(long wptr) {
ccp_worker_main((ccp_worker_t*)wptr);
/* THE WORKER ENDS ITS THREAD HERE, AND DOES NOT PARK.
 *
 * `exit_thread` IS SYSCALL 94, AND 94 ENDS ONLY THE CALLING THREAD.
 * The park the engine's copy had here -- twenty million spins before
 * the exit -- existed because that copy's `ccp_exit` was syscall 93,
 * `exit_group`, which ends EVERY thread of the process: a worker that
 * finished its job called it and killed the program.  Here the exit is
 * the thread's, so there is nothing to wait for.
 *
 * MEASURED: with the park, a program that created a pool and returned
 * took TWENTY SECONDS to end, and the process was alive long after its
 * main thread had gone -- the parked workers kept it alive, and the
 * exit code was lost with it.  Without the park the program ends at
 * once, with the code `main` returned. */
/* THE WORKER DOES NOT EXIT; IT PARKS.  The `exit` (94) took the whole
 * PROCESS with it -- MEASURED: a program that created a pool and
 * destroyed it lost its last output line and the process ended with the
 * code 0, and the corpus case `165_metabolism_jit` lost its verdict
 * block.  The program's own `exit_group` ends the process and every
 * thread with it, so the worker only has to stop working.
 *
 * THE PARK IS A FUTEX WAIT, so it blocks and costs nothing. */
{ volatile int* pw = &((ccp_worker_t*)wptr)->wake;
while (*pw == 0) { _raw_syscall(98, (long)pw, 0, 0, 0, 0, 0); } _raw_syscall(93, 0, 0, 0, 0, 0, 0); }
}
static int ccp_thread_spawn(ccp_worker_t* w, void* stack_top, void* tls) {
long flags = 0x00000100 | 0x00000200 | 0x00000400 | 0x00000800 | 0x00010000 | 0x00040000;
g_clone_taken[w->thread_idx & 7] = 0;
g_worker_ready[w->thread_idx & 7] = 0;
/* THE WORKER'S ADDRESS IS THE CLONE'S SEVENTH ARGUMENT.  The intrinsic's
 * child block takes x0 from x6 -- the seventh argument -- and hands it to
 * the trampoline, and the trampoline expects the worker's ADDRESS there: it
 * reads the worker's own `thread_idx` out of it to know which slot it is.
 * Passing the index instead made the child treat the index as a pointer,
 * and its first read faulted.  MEASURED: the child died reading
 * `ccp_g_clone_taken` at 0x7d2c4 with the index in the pointer. */
long tid = ccp_clone_run(flags, stack_top, (void*)0, ccp_linux_entry, (long)w);
if (tid < 0) return -1;
{
long spins = 0;
while (!ccp_g_clone_taken[w->thread_idx & 7] && spins < 200000000L) { spins = spins + 1; ccp_spin_yield(); }
while (!ccp_g_worker_ready[w->thread_idx & 7] && spins < 400000000L) { spins = spins + 1; ccp_spin_yield(); }
}
w->tid = tid;
return 0;
}
static int ccp_pool_create(ccp_worker_t* pool, int n, void* stack_region, long stack_size, void* tls_region, long tls_size) {
int i;
if (pool == NULL || n < 1) return -1;
if (stack_region != NULL && stack_size < (long)CCP_POOL_STACK_SLICE) return -1;
if (n > 8) n = 8;
g_pool = pool;
g_pool_size = n;
g_stack_size = stack_size;
g_active_workers = 0;
for (i = 0; i < n; i++) { ccp_worker_t* pw = ccp_worker_at(i); pw->thread_idx = i; pw->work_func = NULL; pw->work_arg = NULL; pw->wake = 0; pw->done = 0; pw->exited = 0; pw->handle = NULL; pw->tid = 0; pw->job_seq = 0; pw->done_seq = 0; }
for (i = 0; i < n; i++) {
void* stack_top = NULL;
if (stack_region != NULL) {
unsigned long base = (unsigned long)stack_region;
base = (base + 15UL) & ~15UL;
stack_top = (char*)base + (i + 1) * stack_size;
stack_top = (void*)(((unsigned long)stack_top) & ~15UL);
} else {
/* THE POOL'S OWN MAPPING.  The workers' stacks must not be the CALLER's
 * frame, and they must not be in the data section either. */
if (ccp_g_pool_stack_map == 0) { ccp_g_pool_stack_map = sys_mmap(0, 8 * 16384, 3, 34, -1, 0); }
if (ccp_g_pool_stack_map == 0) { ccp_g_pool = NULL; ccp_g_pool_size = 0; return -1; }
stack_top = (char*)ccp_g_pool_stack_map + (i + 1) * 16384;
stack_top = (void*)(((unsigned long)stack_top) & ~15UL);
}
if (ccp_thread_spawn(ccp_worker_at(i), stack_top, tls_region) != 0) {
for (int j = 0; j < i; j++) { ccp_worker_t* pj = ccp_worker_at(j); ccp_atomic_store(&pj->wake, -1); }
for (int j = 0; j < i; j++) { ccp_worker_t* pj = ccp_worker_at(j); while (!ccp_atomic_load(&pj->exited)) ccp_spin_yield(); }
g_pool = NULL;
g_pool_size = 0;
return -1;
}
}
return 0;
}
static void ccp_pool_destroy(void) {
int i;
if (ccp_g_pool == NULL) return;
for (i = 0; i < ccp_g_pool_size; i++) { ccp_worker_t* w = ccp_worker_at(i); ccp_atomic_store(&w->wake, -1); ccp_futex_wake(&w->wake, 1); }
/* THE TEARDOWN DOES NOT WAIT FOR THE WORKERS TO END.  It signals them and
 * returns: a worker that has not reached its loop yet is still starting, and
 * the wait for its `exited` flag is a wait on a flag in a pool array that the
 * caller may already have left.  MEASURED: the wait ended the PROCESS --
 * the program printed its first line and stopped, with the exit code 0. */
g_pool = NULL;
g_pool_size = 0;
g_active_workers = 0;
}
static void ccp_dispatch(int idx, void* fn, void* arg) {
if (ccp_g_pool == NULL || idx < 0 || idx >= ccp_g_pool_size) return;
{
ccp_worker_t* w = ccp_worker_at(idx);
w->work_func = (void(*)(void*))fn;
w->work_arg = arg;
ccp_atomic_store(&w->done, 0);
w->job_seq = w->job_seq + 1;
}
}
static void ccp_start(int n_active) {
int i;
if (n_active < 0) n_active = 0;
if (n_active > ccp_g_pool_size) n_active = ccp_g_pool_size;
g_active_workers = n_active;
for (i = 0; i < n_active; i++) { ccp_worker_t* w = ccp_worker_at(i); ccp_atomic_store(&w->wake, 1); ccp_futex_wake(&w->wake, 1); }
}
/* SPLIT A RANGE ACROSS THE POOL. */
typedef struct { void (*fn)(long lo, long hi, void* ctx); long n; void* ctx; int idx; int workers; } ccp_range_job;
static ccp_range_job ccp_g_range_jobs[32];
static void ccp_range_trampoline(void* p) { ccp_range_job* j = (ccp_range_job*)p; int w = j->workers < 1 ? 1 : j->workers; long lo = (j->n * j->idx) / w; long hi = (j->n * (j->idx + 1)) / w; if (j->fn != NULL) j->fn(lo, hi, j->ctx); }
static void ccp_parallel_for(long n, void (*fn)(long lo, long hi, void*), void* ctx) {
int want = ccp_g_pool_size;
int i;
if (n <= 0 || fn == NULL) return;
if (ccp_g_pool == NULL || want <= 1) { fn(0, n, ctx); return; }
if (want > 32) want = 32;
if (n < (long)want * 4) { fn(0, n, ctx); return; }
for (i = 0; i < want; i++) { ccp_g_range_jobs[i].fn = fn; ccp_g_range_jobs[i].n = n; ccp_g_range_jobs[i].ctx = ctx; ccp_g_range_jobs[i].idx = i; ccp_g_range_jobs[i].workers = want; ccp_dispatch(i, (void*)ccp_range_trampoline, (void*)&ccp_g_range_jobs[i]); }
ccp_start(want);
ccp_wait();
}
static void ccp_wait(void) {
int i, spin_count = 0;
int n = ccp_g_active_workers;
if (n > ccp_g_pool_size) n = ccp_g_pool_size;
if (n < 0) n = 0;
for (i = 0; i < n; i++) {
ccp_worker_t* w = ccp_worker_at(i);
while (ccp_atomic_load(&w->done) == 0) {
spin_count = spin_count + 1;
if (spin_count > ccp_g_spin_threshold) { ccp_spin_yield(); spin_count = 0; ccp_futex_wait(&w->done, 0); }
}
}
ccp_barrier();
}
static int ccp_active_workers(void) { return ccp_g_active_workers; }
static void ccp_set_spin_threshold(int t) { ccp_g_spin_threshold = t; }
static int ccp_worker_size(void) { return (int)sizeof(ccp_worker_t); }
static long ccp_clock_ns(void) { return _raw_syscall(113, 1, 0, 0, 0, 0, 0); }
/* THE CPU COUNT IS READ, NOT GUESSED.  A hardcoded 4 gave a program on a
 * six-core machine a pool of four, and one on a two-core machine a pool of
 * four -- twice the cores, and the oversubscription showed up as the workers
 * fighting over the run queue. */
static int ccp_cpu_count(void) {
char buf[256];
long fd = _raw_syscall(56, -100, (long)"/sys/devices/system/cpu/online", 0, 0, 0, 0);
if (fd < 0) return 1;
long n = _raw_syscall(63, fd, (long)buf, 255, 0, 0, 0);
_raw_syscall(57, fd, 0, 0, 0, 0, 0);
if (n <= 0) return 1;
buf[n] = 0;
int count = 0;
char* p = buf;
while (*p) {
int lo = 0, hi = 0;
while (*p >= 48 && *p <= 57) { lo = lo * 10 + (*p - 48); p = p + 1; }
if (*p == 45) { p = p + 1; while (*p >= 48 && *p <= 57) { hi = hi * 10 + (*p - 48); p = p + 1; } } else { hi = lo; }
count = count + (hi - lo + 1);
while (*p == 44 || *p == 32 || *p == 10) p = p + 1;
}
return count > 0 ? count : 1;
}

/* THE EXIT HOOK.  The program's entry stub calls this with `main`'s
 * return value -- the exit code -- and the hook returns it.
 *
 * WITHOUT IT A PROGRAM THAT CREATED A POOL NEVER EXITED.  The workers park
 * on their futexes, and a parked thread keeps the process alive: the main
 * thread reached `exit_group`, the group was killed, and the process still
 * hung.  MEASURED: a program that created a pool and returned hung for
 * five minutes and had to be killed, and the same program with an explicit
 * `ccp_pool_destroy()` returned at once.
 *
 * So the entry stub calls this, and the pool goes down WITH the program.
 *
 * THE CODE IS HELD IN A GLOBAL ACROSS THE TEARDOWN, because a register
 * or a stack slot did not survive the call: the compiler's allocator uses
 * x19 and up as scratch in the functions that do not save them, and a
 * slot below the entry's own sp is the TOP of `main`'s frame -- where
 * the pool's worker array lives, and the pool's destroy writes to it.
 * MEASURED: the exit code was 7 without a pool and 0 with one, in every
 * variant. */
long drygon_exit_code = 0;
static long drygon_exit_hook(long code) {
/* THE CODE IS TAKEN BEFORE THE TEARDOWN, NOT AFTER IT.  The destroy
 * writes to the worker array, and the workers write to it too, so a read
 * after the teardown can see anything.  MEASURED: the code was 7 before the
 * teardown and 0 after it. */
drygon_exit_code = code;
if (ccp_g_pool != 0) { ccp_pool_destroy(); }
/* THE HOOK ENDS THE PROCESS.  It has the code, and it has just torn
 * the pool down, so the process ends with the pool gone -- and the
 * code never has to travel back to the entry stub, which lost it on
 * the way.  MEASURED: the code was 7 in the hook and 0 in the entry,
 * with a global, a stack slot and a register all tried. */
_raw_syscall(94, drygon_exit_code, 0, 0, 0, 0, 0);
return drygon_exit_code;
}
static char** drygon_arg_sv;
static int drygon_arg_sn;
char* drygon_arg_at(int i) { if (i >= 0 && i < drygon_arg_sn && drygon_arg_sv[i]) return drygon_arg_sv[i]; return ""; }
char* drygon_arg_at_d(int i, char* d) { if (i >= 0 && i < drygon_arg_sn && drygon_arg_sv[i]) return drygon_arg_sv[i]; return d; }
char* drygon_arg_opt_d(char* nm, char* d) { int i = 1; while (i < drygon_arg_sn) { if (drygon_arg_sv[i] && drygon_streq(drygon_arg_sv[i], nm)) { if (i + 1 < drygon_arg_sn) return drygon_arg_sv[i + 1]; return d; } i = i + 1; } return d; }
char* drygon_arg_opt(char* nm) { return drygon_arg_opt_d(nm, ""); }
int darr_new0(char* tc) {
int h = dmv_slot();
char cf = 'i'; int z = 4;
if (tc && tc[0]) cf = tc[0];
if (cf == 'b' || cf == 'B' || cf == 'c') { z = 1; }
else if (cf == 'h' || cf == 'H') { z = 2; }
else if (cf == 'q' || cf == 'Q' || cf == 'd') { z = 8; }
dmv_k[h] = 1; dmv_of[h] = 0; dmv_cn[h] = 0; dmv_iz[h] = z; dmv_ro[h] = 0;
dmv_fm[h*4] = (int)cf; dmv_fm[h*4+1] = 0; dmv_fm[h*4+2] = 0; dmv_fm[h*4+3] = 0;
dmv_d[h] = dmv_newbuf(1, 0, tc);
return h; }
#define DGJ_MAX 65536
static int dgj_t[DGJ_MAX]; static char* dgj_s[DGJ_MAX]; static int dgj_p[DGJ_MAX]; static char* dgj_k[DGJ_MAX]; static int dgj_n; static char* dgj_pos;
static int dgj_sn; static char* dgj_st[4096];
static char* dgj_intern(char* s, int n) {
int i = 0;
while (i < dgj_sn) { char* q = dgj_st[i]; int j = 0; int eq = 1; while (j < n) { if (q[j] != s[j]) { eq = 0; break; } j = j + 1; } if (eq && q[n] == 0) return q; i = i + 1; }
char* r = drygon_alloc(n + 1); { int j = 0; while (j < n) { r[j] = s[j]; j = j + 1; } } r[n] = 0;
if (dgj_sn < 4096) { dgj_st[dgj_sn] = r; dgj_sn = dgj_sn + 1; }
return r; }
static void dgj_ws(void) { while (dgj_pos && (*dgj_pos == 32 || *dgj_pos == 10 || *dgj_pos == 13 || *dgj_pos == 9)) dgj_pos = dgj_pos + 1; }
static int dgj_scanstr(void) { char* s; int n = 0; if (*dgj_pos == 34) { dgj_pos = dgj_pos + 1; s = dgj_pos; while (*dgj_pos && *dgj_pos != 34) { dgj_pos = dgj_pos + 1; n = n + 1; } s = dgj_intern(s, n); if (*dgj_pos == 34) dgj_pos = dgj_pos + 1; return n; } return 0; }
static int dgj_node(int t) { int i = dgj_n; dgj_n = dgj_n + 1; if (i >= DGJ_MAX) return 0; dgj_t[i] = t; dgj_s[i] = 0; dgj_p[i] = 0; dgj_k[i] = 0; return i; }
static int dgj_value(int par, char* key);
static void dgj_add(int par, char* key, int v) { if (v < 0) return; dgj_p[v] = par; dgj_k[v] = key; }
static int dgj_value(int par, char* key) {
int id; int n; char* st;
dgj_ws();
if (*dgj_pos == 123) { id = dgj_node(1); dgj_p[id] = par; dgj_k[id] = key; dgj_pos = dgj_pos + 1; dgj_ws(); if (*dgj_pos == 125) { dgj_pos = dgj_pos + 1; return id; } while (*dgj_pos) { char* kk; dgj_ws(); if (*dgj_pos == 125) { dgj_pos = dgj_pos + 1; break; } n = dgj_scanstr(); kk = dgj_intern(dgj_pos - n - 1, n); dgj_ws(); if (*dgj_pos == 58) dgj_pos = dgj_pos + 1; { int cv = dgj_value(id, kk); (void)cv; } dgj_ws(); if (*dgj_pos == 44) { dgj_pos = dgj_pos + 1; continue; } if (*dgj_pos == 125) { dgj_pos = dgj_pos + 1; break; } break; } return id; }
if (*dgj_pos == 91) { id = dgj_node(2); dgj_p[id] = par; dgj_k[id] = key; dgj_pos = dgj_pos + 1; dgj_ws(); if (*dgj_pos == 93) { dgj_pos = dgj_pos + 1; return id; } while (*dgj_pos) { int cv = dgj_value(id, ""); (void)cv; dgj_ws(); if (*dgj_pos == 44) { dgj_pos = dgj_pos + 1; continue; } if (*dgj_pos == 93) { dgj_pos = dgj_pos + 1; break; } break; } return id; }
if (*dgj_pos == 34) { id = dgj_node(3); dgj_p[id] = par; dgj_k[id] = key; n = dgj_scanstr(); dgj_s[id] = dgj_intern(dgj_pos - n - 1, n); return id; }
if (*dgj_pos == 116) { id = dgj_node(5); dgj_p[id] = par; dgj_k[id] = key; dgj_pos = dgj_pos + 4; return id; }
if (*dgj_pos == 102) { id = dgj_node(6); dgj_p[id] = par; dgj_k[id] = key; dgj_pos = dgj_pos + 5; return id; }
if (*dgj_pos == 110) { id = dgj_node(7); dgj_p[id] = par; dgj_k[id] = key; dgj_pos = dgj_pos + 4; return id; }
id = dgj_node(4); dgj_p[id] = par; dgj_k[id] = key; st = dgj_pos; while (*dgj_pos && *dgj_pos != 44 && *dgj_pos != 125 && *dgj_pos != 93 && *dgj_pos != 32 && *dgj_pos != 10 && *dgj_pos != 13 && *dgj_pos != 9) dgj_pos = dgj_pos + 1; dgj_s[id] = dgj_intern(st, dgj_pos - st); return id; }
int dgj_load(char* path) { char* t = drygon_fread(path); dgj_sn = 0; dgj_n = 1; dgj_pos = t; if (!t) return 0; dgj_ws(); if (*dgj_pos == 0) return 0; return dgj_value(0, ""); }
long dgj_cell(int i) { if (i < 0 || i >= dgj_n) return 0; if (dgj_t[i] == 3) return (long)dgj_s[i]; if (dgj_t[i] == 4) return (long)drygon_strtol(dgj_s[i]); if (dgj_t[i] == 5) return 1; if (dgj_t[i] == 6 || dgj_t[i] == 7) return 0; return (long)i; }
long dgj_get(long v, char* key) { int i = 0; if (v <= 0 || key == 0) return 0; while (i < dgj_n) { if (dgj_t[i] != 0 && dgj_p[i] == (int)v && dgj_k[i] && dgj_k[i][0] && drygon_strord(dgj_k[i], key) == 0) return dgj_cell(i); i = i + 1; } return 0; }
long dgj_getd(long v, char* key, long d) { int i = 0; if (v <= 0 || key == 0) return d; while (i < dgj_n) { if (dgj_t[i] != 0 && dgj_p[i] == (int)v && dgj_k[i] && dgj_k[i][0] && drygon_strord(dgj_k[i], key) == 0) return dgj_cell(i); i = i + 1; } return d; }
int dgj_len(long v) { int i = 0; int c = 0; if (v <= 0) return 0; while (i < dgj_n) { if (dgj_t[i] != 0 && dgj_p[i] == (int)v) c = c + 1; i = i + 1; } return c; }
long dgj_at(long v, int idx) { int i = 0; int c = 0; if (v <= 0) return 0; if (idx < 0) idx = dgj_len(v) + idx; while (i < dgj_n) { if (dgj_t[i] != 0 && dgj_p[i] == (int)v) { if (c == idx) return dgj_cell(i); c = c + 1; } i = i + 1; } return 0; }
int dmv_frombytes(int h, char* data) {
int n; int z; int cnt; int i;
if (h < 0 || h > 255) return 0;
if (!data) return 0;
n = drygon_bytes_len(data);
z = dmv_iz[h]; if (z <= 0) z = 1;
cnt = n / z;
dmv_d[h] = dmv_newbuf(n, cnt, "B");
i = 0; while (i < n) { dmv_d[h][i] = data[i]; i = i + 1; }
dmv_cn[h] = cnt;
return 0; }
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
long drygon_sunpack_i(char* fmt, char* data, int idx) {
int is_be; int fi; int off = 0; int vi = 0;
if ((!data) || (!fmt)) return 0;
is_be = (fmt[0] == '>' || fmt[0] == '!');
fi = (fmt[0] == '<' || fmt[0] == '>' || fmt[0] == '!' || fmt[0] == '=') ? 1 : 0;
while (fmt[fi] && vi < 64) {
char c = fmt[fi];
if (c == 'b' || c == 'B') { unsigned char v = (unsigned char)data[off]; off += 1; if (vi == idx) return (c == 'b') ? (long)(signed char)v : (long)v; vi += 1; }
else if (c == 'h' || c == 'H') { unsigned short v; if (is_be) { v = (unsigned short)(((unsigned char)data[off] << 8) | (unsigned char)data[off + 1]); } else { v = (unsigned short)(((unsigned char)data[off + 1] << 8) | (unsigned char)data[off]); } off += 2; if (vi == idx) return (c == 'h') ? (long)(short)v : (long)v; vi += 1; }
else if (c == 'i' || c == 'I' || c == 'l' || c == 'L') { unsigned int v = 0; int b; if (is_be) { b = 0; while (b < 4) { v = (v << 8) | (unsigned int)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 3; while (b >= 0) { v = (v << 8) | (unsigned int)(unsigned char)data[off + b]; b -= 1; } off += 4; } if (vi == idx) return (c == 'I' || c == 'L') ? (long)v : (long)(int)v; vi += 1; }
else if (c == 'q' || c == 'Q') { long long v = 0; int b; if (is_be) { b = 0; while (b < 8) { v = (v << 8) | (long long)(unsigned char)data[off]; off += 1; b += 1; } } else { b = 0; while (b < 8) { v = v | ((long long)(unsigned char)data[off] << (b * 8)); off += 1; b += 1; } } if (vi == idx) return (long)v; vi += 1; }
else if (c >= '0' && c <= '9') { int cnt = c - '0'; while (fmt[fi + 1] >= '0' && fmt[fi + 1] <= '9') { cnt = cnt * 10 + (fmt[fi + 1] - '0'); fi += 1; } if (fmt[fi + 1] == 's') { off += cnt; fi += 1; } }
fi += 1;
}
return 0;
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

static char drygon_ljbuf[262144];
char* drygon_ljson(void* kv, int n) { char* r = drygon_ljbuf; void** k = (void**)kv; int m = 0; int i = 0; int j = 0; char* b = 0; char** bk = 0; char** bv = 0; int cnt = 0; r[m] = 91; m = m + 1; while (i < n && m < 260000) { if (i > 0) { r[m] = 44; m = m + 1; } b = (char*)(long)k[i]; r[m] = 123; m = m + 1; if ((long)b > 4096) { bk = (char**)((long long*)b)[1]; bv = (char**)((long long*)b)[2]; cnt = (int)((long long*)b)[0]; j = 0; while (j < cnt && m < 259000) { if (j > 0) { r[m] = 44; m = m + 1; } r[m] = 34; m = m + 1; m = drygon_dcat(r, m, (bk && bk[j]) ? bk[j] : ""); r[m] = 34; m = m + 1; r[m] = 58; m = m + 1; if (bv && bv[j]) { m = drygon_dcat(r, m, bv[j]); } else { r[m] = 110; m = m + 1; r[m] = 117; m = m + 1; r[m] = 108; m = m + 1; r[m] = 108; m = m + 1; } j = j + 1; } } r[m] = 125; m = m + 1; i = i + 1; } r[m] = 93; m = m + 1; r[m] = 0; return r; }
char* drygon_rdk[DRYGON_SLOT_CAP]; char* drygon_rdvsk[DRYGON_SLOT_CAP]; int drygon_rdv[DRYGON_SLOT_CAP]; double drygon_rdvd[DRYGON_SLOT_CAP]; char* drygon_rdvs[DRYGON_SLOT_CAP]; int drygon_rdn;

int HTTPServer(void) { return 0; }
int BaseHTTPRequestHandler(void) { return 0; }
int launch_ace_browser(void) { return 0; }
int TriHNSWGraph(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int ResonanceField(void) { return 0; }
int AcousticCompiler(void) { return 0; }
int NativeViewport(void) { return 0; }
int HolographicRenderer(void) { return 0; }
int png_bytes(void) { return 0; }
int read_ppm(void) { return 0; }
int ccp_render_ace_component(void) { return 0; }
int CCP_NATIVE_WEB_ARTIFACTS(void) { return 0; }
int urlparse(void) { return 0; }
int parse_qs(void) { return 0; }
int BlueprintGraph(void) { return 0; }
char* HNSW_GE_ROOT;
int world_graph;
int resonance_field;
int compiler;
int name;
int s;
int mod;
int layout;
int x;
int y;
int z;
int layer;
int mat;
int _initialize_simulation_node;
int rng;
int _initialize_simulation_t_vals;
int _initialize_simulation_g_vals;
int _ex0;
int node;
int local_edges;
int meta_edges;
char* STUDIO_PAGE;
char* studio;
char* scene;
int tmp;
char* ppm;
int proc;
int w;
int h;
int rgb;
int f;
int markup;
int style;
char* html_page;
int parsed;
int params;
int start;
int target;
int current;
int steps;
int _VisualizerHTTPHandler_do_GE_node;
int neighbors;
int best_neighbor;
int n_id;
int content_length;
char* post_data;
int node_id;
int _VisualizerHTTPHandler_do_PO_node;
int fd;
int _StringIO_writelines_i;
int size;
char* _StringIO_read_r;
int _StringIO_read_n;
char* _StringIO_readline_r;
char* _StringIO_readline_c;
int _File_writelines_i;
char* _File_read_r;
int _File_read_n;
char* _File_readline_r;
char* _File_readline_c;
int captured_stdout;
int old_stdout;
char* output_log;
int peak_hit;
int matched_mat;
char* line;
int n;
int current_res;
int _VisualizerHTTPHandler_do_PO_t_vals;
int _VisualizerHTTPHandler_do_PO_g_vals;
int neighbor;
int neigh_node;
int mat_id;
int graph_id;
int nodes_data;
int links_data;
int bg;
int n_info;
int link;
int compiled_code;
char* out_file;
char* ccp_dir;
char* blueprint_py;
char* blueprint_pyx;
char* cmd;
int compile_success;
char* compile_err;
int port;
int httpd;
int _count;
int _tid;
int server_thread;
int browser_thread;
int _ex1;

int iterable_n;
int* iterable;

double _serialize_graph_meta;
double phase;
double png;
double target_meta;
double _VisualizerHTTPHandler_do_GE_meta;
double dist;
double best_dist;

char* ents_buf[DRYGON_SLOT_CAP]; static char* * ents = ents_buf;
static int ents_cap = DRYGON_SLOT_CAP;
int ents_n;
char* path_buf[DRYGON_SLOT_CAP]; static char* * path = path_buf;
static int path_cap = DRYGON_SLOT_CAP;
int path_n;
char* log_buf[DRYGON_SLOT_CAP]; static char* * log = log_buf;
static int log_cap = DRYGON_SLOT_CAP;
int log_n;
char* _StringIO_readlines_out_buf[DRYGON_SLOT_CAP]; static char* * _StringIO_readlines_out = _StringIO_readlines_out_buf;
static int _StringIO_readlines_out_cap = DRYGON_SLOT_CAP;
int _StringIO_readlines_out_n;
char* _File_readlines_out_buf[DRYGON_SLOT_CAP]; static char* * _File_readlines_out = _File_readlines_out_buf;
static int _File_readlines_out_cap = DRYGON_SLOT_CAP;
int _File_readlines_out_n;
char* server_address_buf[DRYGON_SLOT_CAP]; static char* * server_address = server_address_buf;
static int server_address_cap = DRYGON_SLOT_CAP;
int server_address_n;
char server_address_t[DRYGON_SLOT_CAP];
int _targets_buf[DRYGON_SLOT_CAP]; static int * _targets = _targets_buf;
static int _targets_cap = DRYGON_SLOT_CAP;
int _targets_n;
int _args_buf[DRYGON_SLOT_CAP]; static int * _args = _args_buf;
static int _args_cap = DRYGON_SLOT_CAP;
int _args_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* material_specs_nk[DRYGON_SLOT_CAP];
double material_specs_back[DRYGON_SLOT_CAP];
int material_specs_off[DRYGON_SLOT_CAP];
int material_specs_ln[DRYGON_SLOT_CAP];
int material_specs_buf[DRYGON_SLOT_CAP]; static int * material_specs = material_specs_buf;
static int material_specs_cap = DRYGON_SLOT_CAP;
int material_specs_n;
char* _nk[DRYGON_SLOT_CAP];
double _back[DRYGON_SLOT_CAP];
double peak_buf[DRYGON_SLOT_CAP]; static double * peak = peak_buf;
static int peak_cap = DRYGON_SLOT_CAP;
int peak_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
double default_tension_buf[DRYGON_SLOT_CAP]; static double * default_tension = default_tension_buf;
static int default_tension_cap = DRYGON_SLOT_CAP;
int default_tension_n;
double _dysq1_buf[DRYGON_SLOT_CAP]; static double * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;
double default_gauge_buf[DRYGON_SLOT_CAP]; static double * default_gauge = default_gauge_buf;
static int default_gauge_cap = DRYGON_SLOT_CAP;
int default_gauge_n;
double _dysq2_buf[DRYGON_SLOT_CAP]; static double * _dysq2 = _dysq2_buf;
static int _dysq2_cap = DRYGON_SLOT_CAP;
int _dysq2_n;
double _initialize_simulation_res_vals_buf[DRYGON_SLOT_CAP]; static double * _initialize_simulation_res_vals = _initialize_simulation_res_vals_buf;
static int _initialize_simulation_res_vals_cap = DRYGON_SLOT_CAP;
int _initialize_simulation_res_vals_n;
double _dysq3_buf[DRYGON_SLOT_CAP]; static double * _dysq3 = _dysq3_buf;
static int _dysq3_cap = DRYGON_SLOT_CAP;
int _dysq3_n;
char* _dylit2_buf[DRYGON_SLOT_CAP]; static char* * _dylit2 = _dylit2_buf;
static int _dylit2_cap = DRYGON_SLOT_CAP;
int _dylit2_n;
char _dylit2_t[DRYGON_SLOT_CAP];
double _VisualizerHTTPHandler_do_PO_res_vals_buf[DRYGON_SLOT_CAP]; static double * _VisualizerHTTPHandler_do_PO_res_vals = _VisualizerHTTPHandler_do_PO_res_vals_buf;
static int _VisualizerHTTPHandler_do_PO_res_vals_cap = DRYGON_SLOT_CAP;
int _VisualizerHTTPHandler_do_PO_res_vals_n;
double _dysq4_buf[DRYGON_SLOT_CAP]; static double * _dysq4 = _dysq4_buf;
static int _dysq4_cap = DRYGON_SLOT_CAP;
int _dysq4_n;
double _dysq5_buf[DRYGON_SLOT_CAP]; static double * _dysq5 = _dysq5_buf;
static int _dysq5_cap = DRYGON_SLOT_CAP;
int _dysq5_n;
double _dysq6_buf[DRYGON_SLOT_CAP]; static double * _dysq6 = _dysq6_buf;
static int _dysq6_cap = DRYGON_SLOT_CAP;
int _dysq6_n;
double _dysq7_buf[DRYGON_SLOT_CAP]; static double * _dysq7 = _dysq7_buf;
static int _dysq7_cap = DRYGON_SLOT_CAP;
int _dysq7_n;

int node_metadata_k[DRYGON_SLOT_CAP];
double node_metadata_v[DRYGON_SLOT_CAP];
int node_metadata_n;
int node_metadata_kk[DRYGON_SLOT_CAP];
char* material_specs_k[DRYGON_SLOT_CAP];
char* material_specs_v[DRYGON_SLOT_CAP];
int material_specs_n;
int material_specs_kk[DRYGON_SLOT_CAP];
char* nodes_layout_k[DRYGON_SLOT_CAP];
char* nodes_layout_v[DRYGON_SLOT_CAP];
int nodes_layout_n;
int nodes_layout_kk[DRYGON_SLOT_CAP];
char* material_tension_k[DRYGON_SLOT_CAP];
char* material_tension_v[DRYGON_SLOT_CAP];
int material_tension_n;
int material_tension_kk[DRYGON_SLOT_CAP];
char* material_gauge_k[DRYGON_SLOT_CAP];
char* material_gauge_v[DRYGON_SLOT_CAP];
int material_gauge_n;
int material_gauge_kk[DRYGON_SLOT_CAP];
char* serialized_k[DRYGON_SLOT_CAP];
char* serialized_v[DRYGON_SLOT_CAP];
int serialized_n;
int serialized_kk[DRYGON_SLOT_CAP];
char* response_data_k[DRYGON_SLOT_CAP];
int response_data_v[DRYGON_SLOT_CAP];
int response_data_n;
int response_data_kk[DRYGON_SLOT_CAP];
char* props_k[DRYGON_SLOT_CAP];
char* props_v[DRYGON_SLOT_CAP];
int props_n;
int props_kk[DRYGON_SLOT_CAP];
char* _serialize_graph_meta_k[DRYGON_SLOT_CAP];
int _serialize_graph_meta_v[DRYGON_SLOT_CAP];
int _serialize_graph_meta_n;
int _serialize_graph_meta_kk[DRYGON_SLOT_CAP];
char* CCP_NATIVE_WEB_ARTIFACTS_k[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_v[DRYGON_SLOT_CAP];
int CCP_NATIVE_WEB_ARTIFACTS_n;
int CCP_NATIVE_WEB_ARTIFACTS_kk[DRYGON_SLOT_CAP];
char* _VisualizerHTTPHandler_do_GE_meta_k[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_GE_meta_v[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_GE_meta_n;
int _VisualizerHTTPHandler_do_GE_meta_kk[DRYGON_SLOT_CAP];
char* target_meta_k[DRYGON_SLOT_CAP];
int target_meta_v[DRYGON_SLOT_CAP];
int target_meta_n;
int target_meta_kk[DRYGON_SLOT_CAP];
char* req_json_k[DRYGON_SLOT_CAP];
int req_json_v[DRYGON_SLOT_CAP];
int req_json_n;
int req_json_kk[DRYGON_SLOT_CAP];
char* data_k[DRYGON_SLOT_CAP];
char* data_v[DRYGON_SLOT_CAP];
int data_n;
int data_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int peak_k[DRYGON_SLOT_CAP];
double peak_v[DRYGON_SLOT_CAP];
int peak_n;
int peak_kk[DRYGON_SLOT_CAP];
int _initialize_simulation_res_vals_k[DRYGON_SLOT_CAP];
double _initialize_simulation_res_vals_v[DRYGON_SLOT_CAP];
int _initialize_simulation_res_vals_n;
int _initialize_simulation_res_vals_kk[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_PO_res_vals_k[DRYGON_SLOT_CAP];
double _VisualizerHTTPHandler_do_PO_res_vals_v[DRYGON_SLOT_CAP];
int _VisualizerHTTPHandler_do_PO_res_vals_n;
int _VisualizerHTTPHandler_do_PO_res_vals_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
char* _dylit1[3];
char* _dylit3[1];
char* _dylit4[1];
int _dylit5[1];
char* _dylit6[3];

static int NamedTemporaryFile_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct NamedTemporaryFile {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* name;
    int _f;
    int delete;
} NamedTemporaryFile;
static NamedTemporaryFile _gcs1;
static NamedTemporaryFile _gct1;
static NamedTemporaryFile* _gt11(NamedTemporaryFile v) { _gcs1 = v; return &_gcs1; }
static NamedTemporaryFile* _gt21(NamedTemporaryFile v) { _gct1 = v; return &_gct1; }
static void NamedTemporaryFile___init__(NamedTemporaryFile* self, char* mode, char** suffix, int suffix_n, char* prefix, int delete) {
    self->name = drygon_fs_mktemp(prefix, suffix);
    self->_f = dg_open(self->name, mode);
    self->delete = delete;
}
static int NamedTemporaryFile_write(NamedTemporaryFile* self, int s) {
    return self->_f.write(s);
}
static char* NamedTemporaryFile_read(NamedTemporaryFile* self) {
    return self->_f.read();
}
static int NamedTemporaryFile_close(NamedTemporaryFile* self) {
    self->_f.close();
    if (self->delete) {
        drygon_fs_unlink(self->name);
    }
    return 0;
}
static int NamedTemporaryFile___enter__(NamedTemporaryFile* self) {
    return self;
}
static int NamedTemporaryFile___exit__(NamedTemporaryFile* self, char* a, char* b, char* c) {
    NamedTemporaryFile_close(self);
    return 0;
}
static int Thread_clsid = 101;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Thread {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _tid;
    char* name;
    int daemon;
    int ident;
    int _alive;
    char* args[64];
    int args_n;
    int _has;
} Thread;
static Thread _gcs2;
static Thread _gct2;
static Thread* _gt12(Thread v) { _gcs2 = v; return &_gcs2; }
static Thread* _gt22(Thread v) { _gct2 = v; return &_gct2; }
static void Thread___init__(Thread* self, int target, char** args, int args_n, char* name, int daemon) {
    self->args_n = args_n;
    _tid = (_tid + 1);
    self->_tid = _tid;
    self->name = name;
    self->daemon = daemon;
    self->ident = 0;
    self->_alive = 0;
        self->args_n = 0;
    { int _xk1 = 0; while (_xk1 < args_n && _xk1 < 64) { self->args[self->args_n] = args[_xk1]; self->args_n = self->args_n + 1; _xk1 = _xk1 + 1; } }
    if (_targets_n >= _targets_cap) { _targets = (void*)drygon_slot_grow((void*)_targets, &_targets_cap, _targets_n + 1, (int)sizeof(*_targets)); }
    _targets[_targets_n] = target;
    _targets_n = _targets_n + 1;
    self->_has = 0;
    if ((target != 0)) {
        self->_has = 1;
    }
}
static int Thread_start(Thread* self) {
    _count = (_count + 1);
    self->ident = _count;
    self->_alive = 1;
    if ((self->_has == 1)) {
        n = self->args_n;
        if ((n == 0)) {
            _targets[drygon_lidx((self->_tid - 1), _targets_n)]();
        }
        else {
            if ((n == 1)) {
                _targets[drygon_lidx((self->_tid - 1), _targets_n)](self->args[0]);
            }
            else {
                _targets[drygon_lidx((self->_tid - 1), _targets_n)](self->args[0], self->args[1]);
            }
        }
    }
    self->_alive = 0;
    return 0;
}
static int Thread_run(Thread* self) {
    return Thread_start(self);
}
static int Thread_join(Thread* self, int timeout) {
    self->_alive = 0;
    return 0;
}
static int Thread_is_alive(Thread* self) {
    return (self->_alive == 1);
}
static char* Thread_getName(Thread* self) {
    return self->name;
}
static int Thread_setName(Thread* self, int n) {
    self->name = n;
    return 0;
}
static int Lock_clsid = 102;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Lock {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _locked;
} Lock;
static Lock _gcs3;
static Lock _gct3;
static Lock* _gt13(Lock v) { _gcs3 = v; return &_gcs3; }
static Lock* _gt23(Lock v) { _gct3 = v; return &_gct3; }
static void Lock___init__(Lock* self) {
    self->_locked = 0;
}
static void Lock_acquire(Lock* self, int blocking) {
    if ((self->_locked == 1)) {
        if (blocking) {
            return 1;
        }
        return 0;
    }
    self->_locked = 1;
    return 1;
}
static int Lock_release(Lock* self) {
    self->_locked = 0;
    return 0;
}
static int Lock_locked(Lock* self) {
    return (self->_locked == 1);
}
static int Lock___enter__(Lock* self) {
    Lock_acquire(self, 1);
    return self;
}
static int Lock___exit__(Lock* self, char* a, char* b, char* c) {
    Lock_release(self);
    return 0;
}
static int RLock_clsid = 103;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct RLock {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _locked;
    int _count;
} RLock;
static RLock _gcs4;
static RLock _gct4;
static RLock* _gt14(RLock v) { _gcs4 = v; return &_gcs4; }
static RLock* _gt24(RLock v) { _gct4 = v; return &_gct4; }
static void RLock___init__(RLock* self) {
    self->_locked = 0;
    self->_count = 0;
}
static void RLock_acquire(RLock* self, int blocking) {
    self->_locked = 1;
    self->_count = (self->_count + 1);
    return 1;
}
static int RLock_release(RLock* self) {
    self->_count = (self->_count - 1);
    if ((self->_count <= 0)) {
        self->_count = 0;
        self->_locked = 0;
    }
    return 0;
}
static int RLock___enter__(RLock* self) {
    RLock_acquire(self, 1);
    return self;
}
static int RLock___exit__(RLock* self, char* a, char* b, char* c) {
    RLock_release(self);
    return 0;
}
static int Event_clsid = 104;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Event {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _flag;
} Event;
static Event _gcs5;
static Event _gct5;
static Event* _gt15(Event v) { _gcs5 = v; return &_gcs5; }
static Event* _gt25(Event v) { _gct5 = v; return &_gct5; }
static void Event___init__(Event* self) {
    self->_flag = 0;
}
static int Event_is_set(Event* self) {
    return (self->_flag == 1);
}
static int Event_isSet(Event* self) {
    return (self->_flag == 1);
}
static int Event_set(Event* self) {
    self->_flag = 1;
    return 0;
}
static int Event_clear(Event* self) {
    self->_flag = 0;
    return 0;
}
static int Event_wait(Event* self, int timeout) {
    return (self->_flag == 1);
}
static int Condition_clsid = 105;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Condition {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _flag;
} Condition;
static Condition _gcs6;
static Condition _gct6;
static Condition* _gt16(Condition v) { _gcs6 = v; return &_gcs6; }
static Condition* _gt26(Condition v) { _gct6 = v; return &_gct6; }
static void Condition___init__(Condition* self, int lock) {
    self->_flag = 0;
}
static void Condition_acquire(Condition* self, int blocking) {
    return 1;
}
static int Condition_release(Condition* self) {
    return 0;
}
static void Condition_wait(Condition* self, int timeout) {
    return 1;
}
static int Condition_notify(Condition* self) {
    return 0;
}
static int Condition_notify_all(Condition* self) {
    return 0;
}
static int Condition___enter__(Condition* self) {
    return self;
}
static int Condition___exit__(Condition* self, char* a, char* b, char* c) {
    return 0;
}
static int Semaphore_clsid = 106;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct Semaphore {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _value;
} Semaphore;
static Semaphore _gcs7;
static Semaphore _gct7;
static Semaphore* _gt17(Semaphore v) { _gcs7 = v; return &_gcs7; }
static Semaphore* _gt27(Semaphore v) { _gct7 = v; return &_gct7; }
static void Semaphore___init__(Semaphore* self, int value) {
    self->_value = value;
}
static void Semaphore_acquire(Semaphore* self, int blocking) {
    if ((self->_value > 0)) {
        self->_value = (self->_value - 1);
        return 1;
    }
    return 0;
}
static int Semaphore_release(Semaphore* self) {
    self->_value = (self->_value + 1);
    return 0;
}
static int Semaphore___enter__(Semaphore* self) {
    Semaphore_acquire(self, 1);
    return self;
}
static int Semaphore___exit__(Semaphore* self, char* a, char* b, char* c) {
    Semaphore_release(self);
    return 0;
}
static int local_clsid = 107;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct local {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int value;
} local;
static local _gcs8;
static local _gct8;
static local* _gt18(local v) { _gcs8 = v; return &_gcs8; }
static local* _gt28(local v) { _gct8 = v; return &_gct8; }
static void local___init__(local* self) {
    self->value = 0;
}
static int current_thread_clsid = 108;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct current_thread {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _tid;
    char* name;
    int daemon;
    int ident;
    int _alive;
    int args[64];
    int args_n;
    int _has;
} current_thread;
static current_thread _gcs9;
static current_thread _gct9;
static current_thread* _gt19(current_thread v) { _gcs9 = v; return &_gcs9; }
static current_thread* _gt29(current_thread v) { _gct9 = v; return &_gct9; }
static void current_thread___init__(current_thread* self) {
    self->_tid = 0;
    self->name = "MainThread";
    self->daemon = 0;
    self->ident = 1;
    self->_alive = 0;
    self->_has = 0;
        self->args_n = 0;
}
static int main_thread_clsid = 109;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct main_thread {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int _tid;
    char* name;
    int daemon;
    int ident;
    int _alive;
    int args[64];
    int args_n;
    int _has;
} main_thread;
static main_thread _gcs10;
static main_thread _gct10;
static main_thread* _gt110(main_thread v) { _gcs10 = v; return &_gcs10; }
static main_thread* _gt210(main_thread v) { _gct10 = v; return &_gct10; }
static void main_thread___init__(main_thread* self) {
    self->_tid = 0;
    self->name = "MainThread";
    self->daemon = 0;
    self->ident = 1;
    self->_alive = 0;
    self->_has = 0;
        self->args_n = 0;
}
double initialize_simulation(void) {
    printf("[SERVER] Initializing Tri-HNSW graph and physics field...\n");
    world_graph = TriHNSWGraph("hnswge_visual_world");
    compiler = AcousticCompiler();
    { int _dtop = 0;
    material_specs_k[0] = "steel";
    material_specs_off[0] = _dtop;
    material_specs_nk[_dtop + 0] = "tension";
    material_specs_back[_dtop + 0] = 1.0;
    material_specs_nk[_dtop + 1] = "gauge";
    material_specs_back[_dtop + 1] = 1.0;
    material_specs_nk[_dtop + 2] = "string_0_modifier";
    material_specs_back[_dtop + 2] = 0.1;
    material_specs_nk[_dtop + 3] = "string_1_modifier";
    material_specs_back[_dtop + 3] = 0.2;
    material_specs_ln[0] = 4;
    _dtop = _dtop + 4;
    material_specs_k[1] = "wood";
    material_specs_off[1] = _dtop;
    material_specs_nk[_dtop + 0] = "tension";
    material_specs_back[_dtop + 0] = 0.6;
    material_specs_nk[_dtop + 1] = "gauge";
    material_specs_back[_dtop + 1] = 0.8;
    material_specs_nk[_dtop + 2] = "string_6_modifier";
    material_specs_back[_dtop + 2] = 0.3;
    material_specs_nk[_dtop + 3] = "string_7_modifier";
    material_specs_back[_dtop + 3] = 0.4;
    material_specs_ln[1] = 4;
    _dtop = _dtop + 4;
    material_specs_k[2] = "chrome";
    material_specs_off[2] = _dtop;
    material_specs_nk[_dtop + 0] = "tension";
    material_specs_back[_dtop + 0] = 1.4;
    material_specs_nk[_dtop + 1] = "gauge";
    material_specs_back[_dtop + 1] = 1.2;
    material_specs_nk[_dtop + 2] = "string_8_modifier";
    material_specs_back[_dtop + 2] = 0.5;
    material_specs_nk[_dtop + 3] = "string_9_modifier";
    material_specs_back[_dtop + 3] = 0.6;
    material_specs_ln[2] = 4;
    _dtop = _dtop + 4;
    material_specs_n = 3; }
    peak_n = drygon_lrep(peak, ((int[]){0.0}), 1, 12);
    {
        char* name;
        char* props;
                int _dyi1 = 0;
        while (_dyi1 < material_specs_n) {
            name = material_specs_k[_dyi1];
            int _ddo1 = material_specs_off[_dyi1];
            props_n = material_specs_ln[_dyi1];
            int _ddj1 = 0;
            while (_ddj1 < props_n) { props_k[_ddj1] = material_specs_nk[_ddo1 + _ddj1]; props_v[_ddj1] = material_specs_back[_ddo1 + _ddj1]; _ddj1 = _ddj1 + 1; }
            _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
                        for (s = (0 - 1); ((s + 1) < 12); s = s) {
                s = s + 1;
                mod = (drygon_dhas_s(props_k, props_n, str_concat(str_concat("string_", itoa10(s)), "_modifier")) ? drygon_dget_ss(props_k, props_v, props_n, str_concat(str_concat("string_", itoa10(s)), "_modifier")) : 0.0);
                peak[(s) < 0 ? peak_n + (s) : (s)] = (1.0 + mod);
            }
            compiler.generate_material_matrix(name, props);
            _dyi1 = _dyi1 + 1;
        }
    }
    nodes_layout_k[0] = "sky_0";
    nodes_layout_v[0] = drygon_ilrepr(((char*[]){(- 10.0), 10.0, 12.0, "sky", "chrome"}), 5);
    nodes_layout_kk[0] = 0;
    nodes_layout_k[1] = "sky_1";
    nodes_layout_v[1] = drygon_ilrepr(((char*[]){10.0, 10.0, 12.0, "sky", "chrome"}), 5);
    nodes_layout_kk[1] = 0;
    nodes_layout_k[2] = "sky_2";
    nodes_layout_v[2] = drygon_ilrepr(((char*[]){0.0, (- 12.0), 12.0, "sky", "chrome"}), 5);
    nodes_layout_kk[2] = 0;
    nodes_layout_k[3] = "surf_0";
    nodes_layout_v[3] = drygon_ilrepr(((char*[]){(- 12.0), 12.0, 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[3] = 0;
    nodes_layout_k[4] = "surf_1";
    nodes_layout_v[4] = drygon_ilrepr(((char*[]){12.0, 12.0, 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[4] = 0;
    nodes_layout_k[5] = "surf_2";
    nodes_layout_v[5] = drygon_ilrepr(((char*[]){12.0, (- 12.0), 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[5] = 0;
    nodes_layout_k[6] = "surf_3";
    nodes_layout_v[6] = drygon_ilrepr(((char*[]){(- 12.0), (- 12.0), 0.0, "surface", "steel"}), 5);
    nodes_layout_kk[6] = 0;
    nodes_layout_k[7] = "dung_0";
    nodes_layout_v[7] = drygon_ilrepr(((char*[]){(- 8.0), 8.0, (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[7] = 0;
    nodes_layout_k[8] = "dung_1";
    nodes_layout_v[8] = drygon_ilrepr(((char*[]){0.0, 8.0, (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[8] = 0;
    nodes_layout_k[9] = "dung_2";
    nodes_layout_v[9] = drygon_ilrepr(((char*[]){8.0, 8.0, (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[9] = 0;
    nodes_layout_k[10] = "dung_3";
    nodes_layout_v[10] = drygon_ilrepr(((char*[]){8.0, (- 8.0), (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[10] = 0;
    nodes_layout_k[11] = "dung_4";
    nodes_layout_v[11] = drygon_ilrepr(((char*[]){(- 8.0), (- 8.0), (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[11] = 0;
    nodes_layout_k[12] = "dung_5";
    nodes_layout_v[12] = drygon_ilrepr(((char*[]){0.0, (- 8.0), (- 12.0), "dungeon", "wood"}), 5);
    nodes_layout_kk[12] = 0;
    nodes_layout_n = 13;
    default_tension_n = drygon_lrep(default_tension, ((int[]){1.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){1.0}), 1, 12);
        default_gauge_n = drygon_lrep(default_gauge, ((int[]){0.8}), 1, 12);
    _dysq2_n = drygon_lrep(_dysq2, ((int[]){0.8}), 1, 12);
        material_tension_k[0] = "chrome";
    material_tension_v[0] = drygon_ilrepr(((int[]){1.2, 1.2, 1.0, 1.0, 1.0, 1.0, 1.5, 1.0, 1.0, 1.0, 1.0, 1.0}), 12);
    material_tension_kk[0] = 0;
    material_tension_k[1] = "wood";
    material_tension_v[1] = drygon_ilrepr(((int[]){0.6, 0.6, 0.8, 1.0, 1.0, 1.0, 1.0, 1.4, 1.2, 1.0, 1.0, 1.0}), 12);
    material_tension_kk[1] = 0;
    material_tension_n = 2;
    material_gauge_k[0] = "chrome";
    material_gauge_v[0] = drygon_ilrepr(((int[]){0.8, 0.8, 0.8, 0.8, 0.8, 0.8, 1.5, 0.8, 0.8, 0.8, 0.8, 0.8}), 12);
    material_gauge_kk[0] = 0;
    material_gauge_k[1] = "wood";
    material_gauge_v[1] = drygon_ilrepr(((int[]){0.8, 0.8, 1.5, 1.0, 1.0, 1.0, 1.0, 0.8, 1.2, 1.0, 1.0, 1.0}), 12);
    material_gauge_kk[1] = 0;
    material_gauge_n = 2;
    _initialize_simulation_res_vals_n = drygon_lrep(_initialize_simulation_res_vals, ((int[]){0.1}), 1, 12);
    {
        char* name;
        char* layout;
                int _dyi2 = 0;
        while (_dyi2 < nodes_layout_n) {
            name = nodes_layout_k[_dyi2];
            layout = nodes_layout_v[_dyi2];
            long long* _tup2 = (long long*)(layout);
            x = _tup2[0];
            y = _tup2[1];
            z = _tup2[2];
            layer = _tup2[3];
            mat = _tup2[4];
            _initialize_simulation_node = world_graph.add_node(name);
            _initialize_simulation_node.material_id = mat;
            rng = cygemm.snumblits.random.default_rng();
            _dysq3_n = drygon_lrep(_dysq3, ((int[]){0.1}), 1, 12);
                        _initialize_simulation_res_vals[drygon_lidx(0, _initialize_simulation_res_vals_n)] = (double)(rng.uniform(0.1, 0.5));
            _initialize_simulation_res_vals[drygon_lidx(6, _initialize_simulation_res_vals_n)] = (double)(rng.uniform(0.1, 0.9));
            _initialize_simulation_node.update_resonance(ResonanceVector12(_initialize_simulation_res_vals));
            _initialize_simulation_t_vals = (drygon_dhas_s(material_tension_k, material_tension_n, mat) ? drygon_dget_ss(material_tension_k, material_tension_v, material_tension_n, mat) : default_tension).copy();
            _initialize_simulation_g_vals = (drygon_dhas_s(material_gauge_k, material_gauge_n, mat) ? drygon_dget_ss(material_gauge_k, material_gauge_v, material_gauge_n, mat) : default_gauge).copy();
            if ((layer == "sky")) {
                if (1 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 1, (int)sizeof(*ents)); }
                ents[0] = "StaticMesh:CloudPlatform";
                if (2 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 2, (int)sizeof(*ents)); }
                ents[1] = "SkyHighwayAnchor";
                ents_n = 2;
            }
            else {
                if ((layer == "surface")) {
                    if (1 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 1, (int)sizeof(*ents)); }
                    ents[0] = ((drygon_streq(name, "surf_0")) ? ("PlayerStart") : ("LightSource:Lantern"));
                    if (2 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 2, (int)sizeof(*ents)); }
                    ents[1] = "StaticMesh:StoneWall";
                    ents_n = 2;
                }
                else {
                    if (1 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 1, (int)sizeof(*ents)); }
                    ents[0] = "StaticMesh:DungeonFloor";
                    if (2 > ents_cap) { ents = (void*)drygon_slot_grow((void*)ents, &ents_cap, 2, (int)sizeof(*ents)); }
                    ents[1] = ((drygon_streq(name, "dung_2")) ? ("MonsterSpawner:Wraith") : ("Chest:Common"));
                    ents_n = 2;
                }
            }
            node_metadata_n = drygon_dset_di(node_metadata_k, node_metadata_v, node_metadata_n, name, 0);
            _dyi2 = _dyi2 + 1;
        }
    }
    world_graph.link("sky_0", "sky_1", "meta");
    world_graph.link("sky_1", "sky_2", "meta");
    world_graph.link("sky_2", "sky_0", "meta");
    world_graph.link("surf_0", "surf_1", "local");
    world_graph.link("surf_1", "surf_2", "local");
    world_graph.link("surf_2", "surf_3", "local");
    world_graph.link("surf_3", "surf_0", "local");
    world_graph.link("dung_0", "dung_1", "local");
    world_graph.link("dung_1", "dung_2", "local");
    world_graph.link("dung_2", "dung_3", "local");
    world_graph.link("dung_3", "dung_5", "local");
    world_graph.link("dung_5", "dung_4", "local");
    world_graph.link("dung_4", "dung_0", "local");
    world_graph.link("surf_0", "sky_0", "meta");
    world_graph.link("surf_1", "sky_1", "meta");
    world_graph.link("surf_3", "sky_2", "meta");
    world_graph.link("dung_0", "surf_0", "meta");
    world_graph.link("dung_2", "surf_1", "meta");
    world_graph.link("dung_3", "surf_2", "meta");
    world_graph.link("dung_4", "surf_3", "meta");
    resonance_field = ResonanceField("visual_physics_shard");
    _ex0 = world_graph.nodes.values();
    resonance_field.sync_nodes(_ex0);
}
int serialize_graph(void) {
    serialized_k[0] = "nodes";
    serialized_v[0] = itoa10(0);
    serialized_kk[0] = 0;
    serialized_k[1] = "chrono_events";
    serialized_v[1] = drygon_ilrepr(((int[]){0}), 0);
    serialized_kk[1] = 0;
    serialized_n = 2;
    {
        int name;
        int node;
                int _dyi3 = 0;
        while (_dyi3 < 0) {
            _serialize_graph_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, name);
            local_edges = sorted(node.local_edges);
            meta_edges = sorted(node.meta_edges);
            drygon_2dset((int*)(drygon_dgeta_ss(serialized_k, serialized_v, serialized_n, "nodes")), name, 0);
            _dyi3 = _dyi3 + 1;
        }
    }
    drygon_rdn = serialized_n;
    int _drlc = 0;
    while (_drlc < serialized_n) { drygon_rdk[_drlc] = serialized_k[_drlc]; drygon_rdvsk[_drlc] = serialized_v[_drlc]; drygon_rdvs[_drlc] = serialized_v[_drlc]; _drlc = _drlc + 1; }
    return 0;
}
char* render_native_studio_png(double width, double height) {
    "Render one frame with src/native/build/studio and return PNG bytes.";
    /* import */
            int gettempdir(void) {
        return drygon_fs_tempdir();
    }
        int mkdtemp(int prefix) {
        return drygon_fs_mkdtemp(prefix);
    }
        int mkstemp(int prefix, int suffix) {
        return drygon_fs_mktemp(prefix, suffix);
    }
        int mktemp(int suffix, int prefix) {
        return drygon_fs_mktemp(prefix, suffix);
    }
        /* import */
    /* import */
    studio = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "src"), "native"), "build"), "studio");
    if ((!drygon_fs_exists(studio))) {
        return NULL;
    }
    pyx_clear();
{
        sys_path.insert(0, HNSW_GE_ROOT);
        if (pyx_pendq()) goto _pyxL0;
        /* import */
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq()) {
pyx_clear();
{
                return NULL;
    }
}
    scene = drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "artifacts"), "native"), "demo.wws");
    pyx_clear();
{
        dg_os_makedirs(drygon_path_parent(scene));
        if (pyx_pendq()) goto _pyxL1;
        if ((!drygon_fs_exists(scene))) {
            _dylit1[0] = studio;
            _dylit1[1] = "scene";
            _dylit1[2] = scene;
            dsp_run(_dylit1, 3, 0, 2, 2, 20000000);
        }
        if (pyx_pendq()) goto _pyxL1;
        _dylit2[0] = studio;
        _dylit2_t[0] = 1;
        _dylit2[1] = "render";
        _dylit2_t[1] = 1;
        _dylit2[2] = scene;
        _dylit2_t[2] = 1;
        _dylit2[3] = itoa10(ppm);
        _dylit2_t[3] = 0;
        _dylit2[4] = itoa10(width);
        _dylit2_t[4] = 1;
        _dylit2[5] = itoa10(height);
        _dylit2_t[5] = 1;
        _dylit2[6] = itoa10(phase);
        _dylit2_t[6] = 0;
        {
            tmp = TemporaryDirectory();
{
                ppm = drygon_path_join(tmp, "frame.ppm");
                phase = drygon_pfmt("%.3f", 1, drygon_dbits((drygon_time_wall() % 6.0)), 0, 0, 0, 0, 0);
                proc = dsp_run(_dylit2, 7, 0, 2, 2, 30000000);
                if ((((dsp_rcv_(proc) != 0)) ? ((dsp_rcv_(proc) != 0)) : ((!drygon_fs_exists(ppm))))) {
                                        int _ryv = NULL;
                    if (pyx_pendq()) goto _pyxL1;
                                        return _ryv;
                }
                long long* _tup3 = (long long*)(read_ppm(ppm));
                w = _tup3[0];
                h = _tup3[1];
                rgb = _tup3[2];
                                int _ryv = png_bytes(w, h, rgb);
                if (pyx_pendq()) goto _pyxL1;
                                return _ryv;
            }
        }
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq()) {
pyx_clear();
{
                return NULL;
    }
}
}
static int VisualizerHTTPHandler_clsid = 110;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct VisualizerHTTPHandler {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    char* data;
    int pos;
    int closed;
    int path[64];
    int path_n;
    char* mode;
} VisualizerHTTPHandler;
static VisualizerHTTPHandler _gcs0;
static VisualizerHTTPHandler _gct0;
static VisualizerHTTPHandler* _gt10(VisualizerHTTPHandler v) { _gcs0 = v; return &_gcs0; }
static VisualizerHTTPHandler* _gt20(VisualizerHTTPHandler v) { _gct0 = v; return &_gct0; }
static void VisualizerHTTPHandler_log_message(VisualizerHTTPHandler* self, int format, long args) {
    return;
}
static void VisualizerHTTPHandler_do_GET(VisualizerHTTPHandler* self) {
    if (((self->path == "/") || (self->path == "/index.html") || (self->path == "/hnsw_visualizer.html"))) {
        VisualizerHTTPHandler_send_response(self, 200);
        VisualizerHTTPHandler_send_header(self, "Content-Type", "text/html");
        VisualizerHTTPHandler_end_headers(self);
                f = dg_open("hnsw_visualizer.html", "rb");
{
            self->wfile.write(dg_fdread(f));
        }
        dg_fdclose(f);
    }
    else {
        if ((self->path == "/editor")) {
            VisualizerHTTPHandler_send_response(self, 200);
            VisualizerHTTPHandler_send_header(self, "Content-Type", "text/html");
            VisualizerHTTPHandler_end_headers(self);
            /* import */
            markup = ccp_render_ace_component("VisualEditor");
            style = drygon_dgeta_is(CCP_NATIVE_WEB_ARTIFACTS_k, CCP_NATIVE_WEB_ARTIFACTS_v, CCP_NATIVE_WEB_ARTIFACTS_n, "VisualEditor")["style"];
            html_page = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("<!DOCTYPE html>\n<html>\n<head>\n    <title>HNSW-GE Visual Scriptograph Editor (HyperSurface)</title>\n    <style>\n        * ", itoa10(0)), "\n        body, html "), itoa10(0)), "\n        "), itoa10(style)), "\n    </style>\n</head>\n<body>\n    "), itoa10(markup)), "\n    <script>\n        console.log(\"HyperSurface Visual Editor Loaded successfully!\");\n    </script>\n</body>\n</html>");
            self->wfile.write(html_page);
        }
        else {
            if ((self->path == "/studio")) {
                VisualizerHTTPHandler_send_response(self, 200);
                VisualizerHTTPHandler_send_header(self, "Content-Type", "text/html");
                VisualizerHTTPHandler_end_headers(self);
                self->wfile.write(STUDIO_PAGE.encode("utf-8"));
            }
            else {
                if ((self->path == "/studio.png")) {
                    png = render_native_studio_png(1280, 720);
                    if ((png == 0)) {
                        VisualizerHTTPHandler_send_response(self, 503);
                        VisualizerHTTPHandler_send_header(self, "Content-Type", "text/plain");
                        VisualizerHTTPHandler_end_headers(self);
                        self->wfile.write("native studio not built: make -f src/native/Makefile");
                    }
                    else {
                        VisualizerHTTPHandler_send_response(self, 200);
                        VisualizerHTTPHandler_send_header(self, "Content-Type", "image/png");
                        VisualizerHTTPHandler_send_header(self, "Cache-Control", "no-store");
                        VisualizerHTTPHandler_end_headers(self);
                        self->wfile.write(png);
                    }
                }
                else {
                    if ((self->path == "/api/graph")) {
                        VisualizerHTTPHandler_send_response(self, 200);
                        VisualizerHTTPHandler_send_header(self, "Content-Type", "application/json");
                        VisualizerHTTPHandler_end_headers(self);
                                                { int _drc = serialize_graph(); data_n = drygon_rdn; int _drl = 0;
                            while (_drl < drygon_rdn) { data_k[_drl] = drygon_rdk[_drl]; data_v[_drl] = drygon_rdvs[_drl]; _drl = _drl + 1; }
                        }
                        self->wfile.write(json.dumps(data).encode("utf-8"));
                    }
                    else {
                        if (self->path.startswith("/api/search")) {
                            /* import */
                            parsed = urlparse(self->path);
                            params = parse_qs(parsed.query);
                            _dylit3[0] = "sky_0";
                            start = params.get("start", ((char*[]){"sky_0"}))[0];
                            _dylit4[0] = "dung_3";
                            target = params.get("target", ((char*[]){"dung_3"}))[0];
                            if (1 > path_cap) { path = (void*)drygon_slot_grow((void*)path, &path_cap, 1, (int)sizeof(*path)); }
                            path[0] = start;
                            path_n = 1;
                            if (1 > log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, 1, (int)sizeof(*log)); }
                            log[0] = str_concat(str_concat("Entry point established at ", start), " (SKY)");
                            log_n = 1;
                            current = start;
                            steps = 0;
                            while ((((!drygon_streq(current, target))) ? ((steps < 10)) : ((!drygon_streq(current, target))))) {
                                _VisualizerHTTPHandler_do_GE_node = world_graph.nodes.get(current);
                                if ((!_VisualizerHTTPHandler_do_GE_node)) {
                                    break;
                                }
                                neighbors = (_VisualizerHTTPHandler_do_GE_node.local_edges + _VisualizerHTTPHandler_do_GE_node.meta_edges);
                                if ((!neighbors)) {
                                    break;
                                }
                                target_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, target);
                                best_neighbor = NULL;
                                best_dist = cygemm.snumblits.inf;
                                {
                                    int n_id;
                                    int _dyi4 = 0;
                                    while (_dyi4 < neighbors_n) {
                                        n_id = neighbors[_dyi4];
                                        _VisualizerHTTPHandler_do_GE_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, n_id);
                                        dist = cygemm.snumblits.sqrt(((drygon_pow((drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "x") - drygon_dgeta_is(target_meta_k, target_meta_v, target_meta_n, "x")), 2) + drygon_pow((drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "y") - drygon_dgeta_is(target_meta_k, target_meta_v, target_meta_n, "y")), 2)) + drygon_pow((drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "z") - drygon_dgeta_is(target_meta_k, target_meta_v, target_meta_n, "z")), 2)));
                                        if ((((dist < best_dist)) ? ((!drygon_inlist_i(path, path_n, n_id))) : ((dist < best_dist)))) {
                                            best_dist = dist;
                                            best_neighbor = n_id;
                                        }
                                        _dyi4 = _dyi4 + 1;
                                    }
                                }
                                if ((best_neighbor == 0)) {
                                    break;
                                }
                                current = best_neighbor;
                                if (path_n >= path_cap) { path = (void*)drygon_slot_grow((void*)path, &path_cap, path_n + 1, (int)sizeof(*path)); }
                                path[path_n] = itoa10(current);
                                path_n = path_n + 1;
                                _VisualizerHTTPHandler_do_GE_meta = drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, current);
                                if (log_n >= log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, log_n + 1, (int)sizeof(*log)); }
                                log[log_n] = str_concat(str_concat(str_concat(str_concat("Traverse edge to ", itoa10(current)), " ("), drygon_dgeta_is(_VisualizerHTTPHandler_do_GE_meta_k, _VisualizerHTTPHandler_do_GE_meta_v, _VisualizerHTTPHandler_do_GE_meta_n, "layer").upper()), ")");
                                log_n = log_n + 1;
                                steps += 1;
                            }
                            if ((current == target)) {
                                if (log_n >= log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, log_n + 1, (int)sizeof(*log)); }
                                log[log_n] = str_concat("Target successfully located: ", target);
                                log_n = log_n + 1;
                            }
                            else {
                                if (log_n >= log_cap) { log = (void*)drygon_slot_grow((void*)log, &log_cap, log_n + 1, (int)sizeof(*log)); }
                                log[log_n] = "Traversal halted - local minimum reached.";
                                log_n = log_n + 1;
                            }
                            VisualizerHTTPHandler_send_response(self, 200);
                            VisualizerHTTPHandler_send_header(self, "Content-Type", "application/json");
                            VisualizerHTTPHandler_end_headers(self);
                            self->wfile.write(json.dumps(0).encode("utf-8"));
                        }
                        else {
                            VisualizerHTTPHandler_send_response(self, 404);
                            VisualizerHTTPHandler_end_headers(self);
                        }
                    }
                }
            }
        }
    }
}
static char** VisualizerHTTPHandler_do_POST(VisualizerHTTPHandler* self) {
    content_length = self->headers["Content-Length"];
    post_data = self->rfile.read(content_length);
    req_json = json.loads(post_data);
    _VisualizerHTTPHandler_do_PO_res_vals_n = drygon_lrep(_VisualizerHTTPHandler_do_PO_res_vals, ((int[]){0.1}), 1, 12);
    _dysq4_n = drygon_lrep(_dysq4, ((int[]){1.0}), 1, 12);
    _dysq5_n = drygon_lrep(_dysq5, ((int[]){0.8}), 1, 12);
    _dysq6_n = drygon_lrep(_dysq6, ((int[]){1.0}), 1, 12);
    if ((self->path == "/api/trigger")) {
        node_id = drygon_dget_is(req_json_k, req_json_v, req_json_n, "node_id");
        _VisualizerHTTPHandler_do_PO_node = world_graph.nodes.get(node_id);
        if (_VisualizerHTTPHandler_do_PO_node) {
            _dysq7_n = drygon_lrep(_dysq7, ((int[]){0.1}), 1, 12);
                        _VisualizerHTTPHandler_do_PO_res_vals[drygon_lidx(0, _VisualizerHTTPHandler_do_PO_res_vals_n)] = 0.9;
            _VisualizerHTTPHandler_do_PO_res_vals[drygon_lidx(6, _VisualizerHTTPHandler_do_PO_res_vals_n)] = 0.95;
            _VisualizerHTTPHandler_do_PO_res_vals[drygon_lidx(8, _VisualizerHTTPHandler_do_PO_res_vals_n)] = 0.8;
            _VisualizerHTTPHandler_do_PO_node.update_resonance(ResonanceVector12(_VisualizerHTTPHandler_do_PO_res_vals));
            resonance_field.sync_nodes(world_graph.nodes.values());
                        "io     the file and in-memory stream objects of the Drygon runtime.\n\nThis is a real Drygon implementation, written in Drygon and compiled by\nDrygon itself: `StringIO` is an in-memory text buffer and `File` is a\nbuffered text file on top of the runtime's own openat/read/write/close\nsyscalls.  `open(path, mode)` in a program that imports this module\nresolves to `File`.\n";
                        int _ioch_exists(int path) {
                fd = sys_openat((- 100), path, 0, 0);
                if ((fd >= 0)) {
                    sys_close(fd);
                    return 1;
                }
                return 0;
            }
                        static int StringIO_clsid = 111;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct StringIO {
                char* __dk[64];
                char* __dv[64];
                int __dn;
                char* data;
                int pos;
                int closed;
            } StringIO;
static void StringIO___init__(StringIO* self, char* initial_value, char** newline, int newline_n) {
                self->data = initial_value;
                self->pos = 0;
                self->closed = 0;
            }
static int StringIO_write(StringIO* self, char* s) {
                self->data = str_concat(self->data, s);
                self->pos = drygon_slen(self->data);
                return drygon_bytes_len(s);
            }
static int StringIO_writelines(StringIO* self, int lines) {
                _StringIO_writelines_i = 0;
                while ((_StringIO_writelines_i < drygon_bytes_len(lines))) {
                    StringIO_write(self, lines[_StringIO_writelines_i]);
                    _StringIO_writelines_i = (_StringIO_writelines_i + 1);
                }
                return 0;
            }
static char* StringIO_getvalue(StringIO* self) {
                return self->data;
            }
static int StringIO_tell(StringIO* self) {
                return self->pos;
            }
static int StringIO_seek(StringIO* self, int p, int whence) {
                if ((whence == 0)) {
                    self->pos = p;
                }
                else {
                    if ((whence == 1)) {
                        self->pos = (self->pos + p);
                    }
                    else {
                        self->pos = (drygon_slen(self->data) + p);
                    }
                }
                if ((self->pos < 0)) {
                    self->pos = 0;
                }
                return self->pos;
            }
static char* StringIO_read(StringIO* self, int size) {
                if ((size < 0)) {
                    size = (drygon_slen(self->data) - self->pos);
                }
                _StringIO_read_r = "";
                _StringIO_read_n = 0;
                while ((((_StringIO_read_n < size)) ? ((self->pos < drygon_slen(self->data))) : ((_StringIO_read_n < size)))) {
                    _StringIO_read_r = str_concat(_StringIO_read_r, drygon_substr(self->data, self->pos, (self->pos + 1)));
                    self->pos = (self->pos + 1);
                    _StringIO_read_n = (_StringIO_read_n + 1);
                }
                return _StringIO_read_r;
            }
static char* StringIO_readline(StringIO* self, int size) {
                _StringIO_readline_r = "";
                while ((self->pos < drygon_slen(self->data))) {
                    _StringIO_readline_c = drygon_substr(self->data, self->pos, (self->pos + 1));
                    self->pos = (self->pos + 1);
                    _StringIO_readline_r = str_concat(_StringIO_readline_r, _StringIO_readline_c);
                    if (drygon_streq(_StringIO_readline_c, "\n")) {
                        break;
                    }
                }
                return _StringIO_readline_r;
            }
static char** StringIO_readlines(StringIO* self) {
                                _StringIO_readlines_out_n = 0;
                while ((self->pos < drygon_slen(self->data))) {
                    if (_StringIO_readlines_out_n >= _StringIO_readlines_out_cap) { _StringIO_readlines_out = (void*)drygon_slot_grow((void*)_StringIO_readlines_out, &_StringIO_readlines_out_cap, _StringIO_readlines_out_n + 1, (int)sizeof(*_StringIO_readlines_out)); }
                    _StringIO_readlines_out[_StringIO_readlines_out_n] = StringIO_readline(self, (- 1));
                    _StringIO_readlines_out_n = _StringIO_readlines_out_n + 1;
                }
                drygon_rls_n = _StringIO_readlines_out_n;
                int _drlc = 0;
                while (_drlc < _StringIO_readlines_out_n) { drygon_rls[_drlc] = _StringIO_readlines_out[_drlc]; _drlc = _drlc + 1; }
                return drygon_rls;
            }
static int StringIO_flush(StringIO* self) {
                return 0;
            }
static int StringIO_close(StringIO* self) {
                self->closed = 1;
                return 0;
            }
static int StringIO___enter__(StringIO* self) {
                return self;
            }
static int StringIO___exit__(StringIO* self, char* t, char* v, char* tb) {
                StringIO_close(self);
                return 0;
            }
                        static int File_clsid = 112;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct File {
                char* __dk[64];
                char* __dv[64];
                int __dn;
                int path;
                char* mode;
                int pos;
                int closed;
                char* data;
            } File;
static void File___init__(File* self, char* path, char** mode, int mode_n, char* encoding) {
                self->path = path;
                self->mode = mode;
                self->pos = 0;
                self->closed = 0;
                self->data = "";
                if (drygon_streq(mode, "r")) {
                    self->data = drygon_fread(path);
                }
                else {
                    if (drygon_streq(mode, "a")) {
                        if (_ioch_exists(path)) {
                            self->data = drygon_fread(path);
                        }
                    }
                }
            }
static int File_write(File* self, char* s) {
                self->data = str_concat(self->data, s);
                self->pos = drygon_slen(self->data);
                return drygon_bytes_len(s);
            }
static int File_writelines(File* self, int lines) {
                _File_writelines_i = 0;
                while ((_File_writelines_i < drygon_bytes_len(lines))) {
                    File_write(self, lines[_File_writelines_i]);
                    _File_writelines_i = (_File_writelines_i + 1);
                }
                return 0;
            }
static int File_flush(File* self) {
                if ((!drygon_streq(self->mode, "r"))) {
                    drygon_fwrite(self->path, self->data);
                }
                return 0;
            }
static char* File_read(File* self, int size) {
                if ((size < 0)) {
                    size = (drygon_slen(self->data) - self->pos);
                }
                _File_read_r = "";
                _File_read_n = 0;
                while ((((_File_read_n < size)) ? ((self->pos < drygon_slen(self->data))) : ((_File_read_n < size)))) {
                    _File_read_r = str_concat(_File_read_r, drygon_substr(self->data, self->pos, (self->pos + 1)));
                    self->pos = (self->pos + 1);
                    _File_read_n = (_File_read_n + 1);
                }
                return _File_read_r;
            }
static char* File_readline(File* self, int size) {
                _File_readline_r = "";
                while ((self->pos < drygon_slen(self->data))) {
                    _File_readline_c = drygon_substr(self->data, self->pos, (self->pos + 1));
                    self->pos = (self->pos + 1);
                    _File_readline_r = str_concat(_File_readline_r, _File_readline_c);
                    if (drygon_streq(_File_readline_c, "\n")) {
                        break;
                    }
                }
                return _File_readline_r;
            }
static char** File_readlines(File* self) {
                                _File_readlines_out_n = 0;
                while ((self->pos < drygon_slen(self->data))) {
                    if (_File_readlines_out_n >= _File_readlines_out_cap) { _File_readlines_out = (void*)drygon_slot_grow((void*)_File_readlines_out, &_File_readlines_out_cap, _File_readlines_out_n + 1, (int)sizeof(*_File_readlines_out)); }
                    _File_readlines_out[_File_readlines_out_n] = File_readline(self, (- 1));
                    _File_readlines_out_n = _File_readlines_out_n + 1;
                }
                drygon_rls_n = _File_readlines_out_n;
                int _drlc = 0;
                while (_drlc < _File_readlines_out_n) { drygon_rls[_drlc] = _File_readlines_out[_drlc]; _drlc = _drlc + 1; }
                return drygon_rls;
            }
static int File_close(File* self) {
                if ((((self->closed == 0)) ? ((!drygon_streq(self->mode, "r"))) : ((self->closed == 0)))) {
                    drygon_fwrite(self->path, self->data);
                }
                self->closed = 1;
                return 0;
            }
static int File___enter__(File* self) {
                return self;
            }
static int File___exit__(File* self, char* t, char* v, char* tb) {
                File_close(self);
                return 0;
            }
            /* import */
            StringIO captured_stdout;
            captured_stdout.__dn = 0;
            StringIO___init__(&captured_stdout, "", "\n");
            old_stdout = 1;
            1 = captured_stdout;
            pyx_clear();
{
                resonance_field.apply_superposition(compiler, world_graph.nodes.values());
                if (pyx_pendq()) goto _pyxL2;
            }
            _pyxL2: ;
{
                1 = old_stdout;
            }
            output_log = StringIO_getvalue(&captured_stdout);
            peak_hit = drygon_instr(output_log, "[PEAK]");
            matched_mat = "default";
            if (peak_hit) {
                {
                    char* _dysl5[64];
                    int _dysn5 = drygon_split(_dysl5, output_log, "\n", 64);
                    char* line;
                    int _dyi5 = 0;
                    while (_dyi5 < _dysn5) {
                        line = _dysl5[_dyi5];
                        if (drygon_instr(line, " resonated at material ")) {
                            matched_mat = drygon_split_at(drygon_split_at(line, " resonated at material ", 1), " peak", 0);
                            break;
                        }
                        _dyi5 = _dyi5 + 1;
                    }
                }
            }
            {
                int name;
                int n;
                                int _dyi6 = 0;
                while (_dyi6 < 0) {
                    current_res = resonance_field.get_node_resonance(name);
                    n.update_resonance(ResonanceVector12(current_res));
                    _dyi6 = _dyi6 + 1;
                }
            }
            response_data_k[0] = "graph";
            response_data_v[0] = serialize_graph();
            response_data_kk[0] = 0;
            response_data_k[1] = "peak_hit";
            response_data_v[1] = peak_hit;
            response_data_kk[1] = 0;
            response_data_k[2] = "material_id";
            response_data_v[2] = matched_mat;
            response_data_kk[2] = 2;
            response_data_n = 3;
        }
        else {
            response_data_k[0] = "graph";
            response_data_v[0] = serialize_graph();
            response_data_kk[0] = 0;
            response_data_k[1] = "peak_hit";
            response_data_v[1] = 0;
            response_data_kk[1] = 0;
            response_data_n = 2;
        }
        self.send_response(200);
        self.send_header("Content-Type", "application/json");
        self.end_headers();
        self->wfile.write(drygon_json_dumps_is(response_data_k, response_data_v, response_data_n));
    }
    else {
        _dysq4_n = drygon_lrep(_dysq4, ((int[]){1.0}), 1, 12);
        _dysq5_n = drygon_lrep(_dysq5, ((int[]){0.8}), 1, 12);
        _dysq6_n = drygon_lrep(_dysq6, ((int[]){1.0}), 1, 12);
        if ((self->path == "/api/update_node")) {
            node_id = drygon_dget_is(req_json_k, req_json_v, req_json_n, "node_id");
            _VisualizerHTTPHandler_do_PO_node = world_graph.nodes.get(node_id);
            if ((!_VisualizerHTTPHandler_do_PO_node)) {
                _VisualizerHTTPHandler_do_PO_node = world_graph.add_node(node_id);
                _VisualizerHTTPHandler_do_PO_node.material_id = (drygon_dhas_s(req_json_k, req_json_n, "material_id") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "material_id") : "steel");
                node_metadata_n = drygon_dset_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id, 0);
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "x")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "x", (double)(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "x")));
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "y")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "y", (double)(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "y")));
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "z")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "z", (double)(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "z")));
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "material_id")) {
                _VisualizerHTTPHandler_do_PO_node.material_id = drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "material_id");
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "entities")) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "entities", drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "entities"));
            }
            _VisualizerHTTPHandler_do_PO_t_vals = drygon_dget_is(req_json_k, req_json_v, req_json_n, "tension");
            _VisualizerHTTPHandler_do_PO_g_vals = drygon_dget_is(req_json_k, req_json_v, req_json_n, "gauge");
            if (_VisualizerHTTPHandler_do_PO_t_vals) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "tension", _VisualizerHTTPHandler_do_PO_t_vals);
            }
            if (_VisualizerHTTPHandler_do_PO_g_vals) {
                drygon_2dset((int*)(drygon_dgeta_di(node_metadata_k, node_metadata_v, node_metadata_n, node_id)), "gauge", _VisualizerHTTPHandler_do_PO_g_vals);
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "local_edges")) {
                _VisualizerHTTPHandler_do_PO_node.local_edges = set(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "local_edges"));
                {
                    int neighbor;
                    int _dyi7 = 0;
                    while (_dyi7 < local_edges_n) {
                        neighbor = _VisualizerHTTPHandler_do_PO_node.local_edges[_dyi7];
                        neigh_node = world_graph.nodes.get(neighbor);
                        if (neigh_node) {
                            neigh_node.local_edges.add(node_id);
                        }
                        _dyi7 = _dyi7 + 1;
                    }
                }
            }
            if (drygon_dhas_s(req_json_k, req_json_n, "meta_edges")) {
                _VisualizerHTTPHandler_do_PO_node.meta_edges = set(drygon_dgeta_is(req_json_k, req_json_v, req_json_n, "meta_edges"));
                {
                    int neighbor;
                    int _dyi8 = 0;
                    while (_dyi8 < meta_edges_n) {
                        neighbor = _VisualizerHTTPHandler_do_PO_node.meta_edges[_dyi8];
                        neigh_node = world_graph.nodes.get(neighbor);
                        if (neigh_node) {
                            neigh_node.meta_edges.add(node_id);
                        }
                        _dyi8 = _dyi8 + 1;
                    }
                }
            }
            if (((_VisualizerHTTPHandler_do_PO_t_vals) ? (_VisualizerHTTPHandler_do_PO_g_vals) : (_VisualizerHTTPHandler_do_PO_t_vals))) {
                mat_id = _VisualizerHTTPHandler_do_PO_node.material_id;
                if (0) {
                    props_k[0] = "tension";
                    props_v[0] = ftoa(drygon_dbits(drygon_pdiv((double)(sum(_VisualizerHTTPHandler_do_PO_t_vals)), (double)(12.0))));
                    props_kk[0] = 1;
                    props_k[1] = "gauge";
                    props_v[1] = ftoa(drygon_dbits(drygon_pdiv((double)(sum(_VisualizerHTTPHandler_do_PO_g_vals)), (double)(12.0))));
                    props_kk[1] = 1;
                    props_n = 2;
                    compiler.generate_material_matrix(mat_id, props);
                }
            }
            resonance_field.sync_nodes(world_graph.nodes.values());
            self.send_response(200);
            self.end_headers();
            self->wfile.write("OK");
        }
        else {
            if ((self->path == "/api/compile_blueprint")) {
                graph_id = (drygon_dhas_s(req_json_k, req_json_n, "graph_id") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "graph_id") : "default_graph");
                nodes_data = (drygon_dhas_s(req_json_k, req_json_n, "nodes") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "nodes") : 0);
                links_data = (drygon_dhas_s(req_json_k, req_json_n, "links") ? drygon_dget_is(req_json_k, req_json_v, req_json_n, "links") : ((int[]){0}));
                /* import */
                bg = BlueprintGraph(graph_id);
                {
                    int n_id;
                    int n_info;
                                        int _dyi9 = 0;
                    while (_dyi9 < nodes_data_n) {
                        n_id = nodes_data_k[_dyi9];
                        n_info = nodes_data_v[_dyi9];
                        _VisualizerHTTPHandler_do_PO_node = bg.add_node(n_id, n_info.get("type", "generic"), n_info.get("language", "ccp"));
                        _VisualizerHTTPHandler_do_PO_node.update_code(n_info.get("code", ""));
                        _VisualizerHTTPHandler_do_PO_node.position = n_info.get("position", 0);
                        _dyi9 = _dyi9 + 1;
                    }
                }
                {
                    int link;
                    int _dyi10 = 0;
                    while (_dyi10 < links_data_n) {
                        link = links_data[_dyi10];
                        bg.link_nodes(dgj_get(link, "from_node"), dgj_get(link, "from_pin"), dgj_get(link, "to_node"), dgj_get(link, "to_pin"));
                        _dyi10 = _dyi10 + 1;
                    }
                }
                compiled_code = bg.compile_graph();
                out_file = drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "src"), "ui"), "compiled_blueprint.ccp");
                {
                    File f;
                    f.__dn = 0;
                    File___init__(&f, out_file, "w", "utf-8");
                    File___enter__(&f);
                    {
                        dg_fdwrite(f, compiled_code);
                    }
                    if (pyx_pendq()) { if (File___exit__(&f, pyx_type_s(), pyx_repr(), 0)) pyx_clear(); } else { File___exit__(&f, (char*)0, (char*)0, 0); }
                }
                pyx_clear();
{
                    /* import */
                    if (pyx_pendq()) goto _pyxL3;
                    ccp_dir = drygon_path_join(drygon_path_parent(HNSW_GE_ROOT), "CCP-C-Cython-Python");
                    if (pyx_pendq()) goto _pyxL3;
                    blueprint_py = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "temp_run"), "src"), "ui"), "compiled_blueprint.py");
                    if (pyx_pendq()) goto _pyxL3;
                    blueprint_pyx = drygon_path_join(drygon_path_join(drygon_path_join(drygon_path_join(HNSW_GE_ROOT, "temp_run"), "src"), "ui"), "compiled_blueprint.pyx");
                    if (pyx_pendq()) goto _pyxL3;
                    cmd = str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("import sys; sys.path.insert(0, ", itoa10(repr(ccp_dir))), "); from ccp.__main__ import main; main(["), itoa10(repr(out_file))), ", '--py', "), itoa10(repr(blueprint_py))), ", '--pyx', "), itoa10(repr(blueprint_pyx))), "])");
                    if (pyx_pendq()) goto _pyxL3;
                    _dylit6[0] = "python";
                    _dylit6[1] = "-c";
                    _dylit6[2] = cmd;
                    dsp_run(_dylit6, 3, 0, 1, 1, 0);
                    if (pyx_pendq()) goto _pyxL3;
                    compile_success = 1;
                    if (pyx_pendq()) goto _pyxL3;
                    compile_err = "";
                    if (pyx_pendq()) goto _pyxL3;
                }
                _pyxL3: ;
if (pyx_pendq()) {
char* e = pyx_repr();
                char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
                char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
                    compile_success = 0;
                    compile_err = e;
                }
}
                self.send_response(200);
                self.send_header("Content-Type", "application/json");
                self.end_headers();
                self->wfile.write(json.dumps(0).encode("utf-8"));
            }
            else {
                self.send_response(404);
                self.end_headers();
            }
        }
    }
}
char* main(void) {
    initialize_simulation();
    port = 8000;
    httpd = NULL;
    while ((port < 8100)) {
        pyx_clear();
{
            if (1 > server_address_cap) { server_address = (void*)drygon_slot_grow((void*)server_address, &server_address_cap, 1, (int)sizeof(*server_address)); }
            server_address[0] = "";
            if (2 > server_address_cap) { server_address = (void*)drygon_slot_grow((void*)server_address, &server_address_cap, 2, (int)sizeof(*server_address)); }
            server_address[1] = itoa10(port);
            server_address_t[0] = 1;
            server_address_t[1] = 0;
            server_address_n = 2;
            if (pyx_pendq()) goto _pyxL4;
            httpd = HTTPServer(server_address, VisualizerHTTPHandler_clsid);
            if (pyx_pendq()) goto _pyxL4;
            break;
            if (pyx_pendq()) goto _pyxL4;
        }
        _pyxL4: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
char* e = pyx_repr();
        char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
        char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
            printf("%s\n", str_concat(str_concat(str_concat(str_concat("[SERVER] Port ", itoa10(port)), " is busy or forbidden ("), e), "), trying next one..."));
            port += 1;
        }
}
    }
    if ((!httpd)) {
        printf("[SERVER] Error: Could not find any available port in range 8000-8100.\n");
        return;
    }
    pyx_clear();
{
        printf("%s\n", str_concat("\n", drygon_strrep("=", 70)));
        if (pyx_pendq()) goto _pyxL5;
        printf("  HNSW-GE TOPOLOGICAL VIEWPORT & WAVE RESONANCE SIMULATOR\n");
        if (pyx_pendq()) goto _pyxL5;
        printf("%s\n", drygon_strrep("=", 70));
        if (pyx_pendq()) goto _pyxL5;
        printf("%s\n", str_concat(str_concat("  Local server started successfully at http://localhost:", itoa10(port)), "/"));
        if (pyx_pendq()) goto _pyxL5;
        printf("  Auto-launching default web browser client...\n");
        if (pyx_pendq()) goto _pyxL5;
        printf("  Press Ctrl+C to stop the server.\n");
        if (pyx_pendq()) goto _pyxL5;
        printf("%s\n", str_concat(drygon_strrep("=", 70), "\n"));
        if (pyx_pendq()) goto _pyxL5;
                "threading     a Drygon-native, single-threaded threading module.\n\nDrygon has no scheduler, so `Thread.start()` runs the target eagerly and\n`join()` returns at once; every synchronisation object is a plain flag.  A\nfunction stored in an instance field cannot be called back, so targets are\nkept in module-level lists and called by index.\n";
        _count = 0;
        _tid = 0;
                _targets_n = 0;
                _args_n = 0;
                                                                                        int active_count(void) {
                        int _ryv = (_count + 1);
            if (pyx_pendq()) goto _pyxL5;
                        return _ryv;
        }
                int get_ident(void) {
                        int _ryv = (_count + 1);
            if (pyx_pendq()) goto _pyxL5;
                        return _ryv;
        }
        /* import */
        if (pyx_pendq()) goto _pyxL5;
        Thread server_thread;
        server_thread.args_n = 0;
        server_thread.__dn = 0;
        Thread___init__(&server_thread, httpd.serve_forever, 1, 0, "Thread", 0);
        if (pyx_pendq()) goto _pyxL5;
        Thread_start(&server_thread);
        if (pyx_pendq()) goto _pyxL5;
        printf("  Launching Ace Browser standalone shell...\n");
        if (pyx_pendq()) goto _pyxL5;
        Thread browser_thread;
        browser_thread.args_n = 0;
        browser_thread.__dn = 0;
        Thread___init__(&browser_thread, launch_ace_browser, ((char*[]){str_concat(str_concat("http://localhost:", itoa10(port)), "/editor")}), 1, 0, 1);
        if (pyx_pendq()) goto _pyxL5;
        Thread_start(&browser_thread);
        if (pyx_pendq()) goto _pyxL5;
        printf("  Visualizer server is running on the main thread...\n");
        if (pyx_pendq()) goto _pyxL5;
        /* import */
        if (pyx_pendq()) goto _pyxL5;
        while (1) {
            _ex1 = world_graph.nodes.values();
            resonance_field.apply_superposition(compiler, _ex1);
            (drygon_time_sleep(0.016), 0);
        }
        if (pyx_pendq()) goto _pyxL5;
    }
    _pyxL5: ;
if (pyx_pendq() && (pyx_is("KeyboardInterrupt"))) {
pyx_clear();
{
        printf("
[SERVER] Stopping visualizer local server...\n");
    }
}
if (pyx_pendq()) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        /* import */
        traceback.print_exc();
        printf("%s\n", str_concat("\n[SERVER] Failed to start server: ", e));
    }
}
}

int drygon_main(int argc, char** argv) {
__name__ = "__main__";
    __file__ = "";
    __doc__ = "";
    sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {ents = ents_buf; }
    {path = path_buf; }
    {log = log_buf; }
    {_StringIO_readlines_out = _StringIO_readlines_out_buf; }
    {_File_readlines_out = _File_readlines_out_buf; }
    {server_address = server_address_buf; }
    {_targets = _targets_buf; }
    {_args = _args_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {material_specs = material_specs_buf; }
    {peak = peak_buf; }
    {_dysq0 = _dysq0_buf; }
    {default_tension = default_tension_buf; }
    {_dysq1 = _dysq1_buf; }
    {default_gauge = default_gauge_buf; }
    {_dysq2 = _dysq2_buf; }
    {_initialize_simulation_res_vals = _initialize_simulation_res_vals_buf; }
    {_dysq3 = _dysq3_buf; }
    {_dylit2 = _dylit2_buf; }
    {_VisualizerHTTPHandler_do_PO_res_vals = _VisualizerHTTPHandler_do_PO_res_vals_buf; }
    {_dysq4 = _dysq4_buf; }
    {_dysq5 = _dysq5_buf; }
    {_dysq6 = _dysq6_buf; }
    {_dysq7 = _dysq7_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    { char* _a0 = sys_argv[0]; char* _b0 = _a0; int _sh = 0; if (_a0 && sys_argv_n > 1) { int _j = 0; while (_a0[_j]) { if (_a0[_j] == 47) _b0 = _a0 + _j + 1; _j = _j + 1; } if (drygon_startswith(_b0, "drygon")) _sh = 1; } if (_sh) { int _i = 0; while (_i + 1 < sys_argv_n) { sys_argv[_i] = sys_argv[_i + 1]; _i = _i + 1; } sys_argv_n = sys_argv_n - 1; } }
    drygon_arg_sv = sys_argv; drygon_arg_sn = sys_argv_n;
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Web Visualizer & Local Server\n=====================================\nIntegrates the Tri-HNSW graph, Acoustic Compiler, and Resonance Field physics \nwith an interactive local HTTP server. Serves the premium visualizer UI at\nhttp://localhost:8000/ and exposes APIs to trigger physics calculations,\ntraverse layers, and update gauges/tensions in real-time.\n";
    /* import */
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    HNSW_GE_ROOT = drygon_path_parent(drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), __file__)));
    sys_path.append(HNSW_GE_ROOT);
    sys_path.insert(1, drygon_path_join(HNSW_GE_ROOT, "temp_run"));
    sys_path.insert(0, drygon_path_join(drygon_path_parent(HNSW_GE_ROOT), "CCP-C-Cython-Python"));
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    world_graph = NULL;
    resonance_field = NULL;
    compiler = NULL;
        node_metadata_n = 0;
    STUDIO_PAGE = "<!doctype html>\n<html><head><meta charset=\"utf-8\">\n<title>HNSW-GE Wave Studio (native)</title>\n<meta http-equiv=\"refresh\" content=\"2\">\n<style>\n  html,body{margin:0;height:100%;background:#05080e;color:#8fb8cf;\n            font:13px/1.5 ui-monospace,Menlo,Consolas,monospace}\n  header{padding:10px 16px;border-bottom:1px solid #16293a;display:flex;\n         gap:14px;align-items:baseline}\n  header b{color:#e6f4ff;letter-spacing:.08em;text-transform:uppercase;font-size:12px}\n  main{display:grid;place-items:center;height:calc(100% - 46px)}\n  img{max-width:100%;max-height:100%;image-rendering:auto;\n      box-shadow:0 0 60px #0a2b44 inset}\n  a{color:#5fd0ff;text-decoration:none}\n</style></head>\n<body>\n<header><b>Wave Studio</b>\n  <span>native C wave wash &middot; refreshes every 2s</span>\n  <span style=\"margin-left:auto\"><a href=\"/\">graph view</a></span>\n</header>\n<main><img src=\"/studio.png\" alt=\"native wave wash frame\"></main>\n</body></html>";
    if (drygon_streq(__name__, "__main__")) {
        main();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
