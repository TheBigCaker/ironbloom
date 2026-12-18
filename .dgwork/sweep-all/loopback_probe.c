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

int ole32;
int CLSID_MMDevEnum;
int IID_MMDevEnum;
int IID_IAudioClient;
int IID_IRenderCl;
int IID_ICaptureCl;
int AUDCLNT_SHAREMODE_SHARED;
int AUDCLNT_STREAMFLAGS_LOOPBACK;
int CLSCTX_ALL;
int fn;
char* s;
int ok;
int pEnum;
int hr;
int GetDef;
int pDev;
int Activate;
int pACR;
int pACC;
int GetMixFmt;
int pFmt;
int wfx;
int wFormatTag;
int nCh;
int nSR;
int nAvgBPS;
int nBA;
int nBPS;
int Init;
int GetBufSz;
int bufSz;
int GetSvc;
int pRC;
int InitC;
int GetSvcC;
int pCC;
int sr;
int ch;
int n;
int tone;
int audio;
int Start;
int StartR;
int GBuf;
int RBuf;
int written;
int chunk;
int ppData;
int nbytes;
int GetNextPktSz;
int GetCBuf;
int RelCBuf;
int c;
int pktSz;
int nFrames;
int flags;
int raw;
int total_frames;
int audio_cap;
int freqs;
int bin_1k;

int iterable_n;
int* iterable;

double t;
double t0;
double peak;
double fft;
double snr;

int chunks_buf[DRYGON_SLOT_CAP]; static int * chunks = chunks_buf;
static int chunks_cap = DRYGON_SLOT_CAP;
int chunks_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
int _dycp1_buf[DRYGON_SLOT_CAP]; static int * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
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


char* hr_str(int hr) {
    return str_concat("0x", itoa10((hr & 0xFFFFFFFF)));
}
int vt(int ptr) {
    return ctypes.cast(ptr, ctypes.POINTER(ctypes.c_void_p))[0];
}
int vf(int ptr, int idx, int restype, int* argtypes, int argtypes_n) {
    fn = ctypes.cast(vt(ptr), ctypes.POINTER(ctypes.c_void_p))[idx];
    return ctypes.WINFUNCTYPE(restype, ctypes.c_void_p, )(fn);
}
int check(int hr, char* name) {
    s = hr_str(hr);
    ok = (hr == 0);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("  ", ((ok) ? ("OK") : ("FAIL"))), " "), name), ": "), s));
    if ((!ok)) {
        sys_exit(1);
    }
    return ok;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {chunks = chunks_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nWASAPI Loopback Probe — minimal, fully instrumented.\nCorrect vtable indices:\n  IMMDeviceEnumerator: QI,AddRef,Release,EnumAudioEndpoints,GetDefaultAudioEndpoint,...\n  IMMDevice:           QI,AddRef,Release,Activate,OpenPropertyStore,GetId,GetState\n  IAudioClient:        QI,AddRef,Release,Initialize,GetBufferSize,GetStreamLatency,\n                       GetCurrentPadding,IsFormatSupported,GetMixFormat,...,Start[10],Stop[11],...,GetService[14]\n  IAudioRenderClient:  QI,AddRef,Release,GetBuffer[3],ReleaseBuffer[4]\n  IAudioCaptureClient: QI,AddRef,Release,GetBuffer[3],ReleaseBuffer[4],GetNextPacketSize[5]\n";
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    ole32 = ctypes.windll.ole32;
    ole32.CoInitializeEx(NULL, 0x0);
    CLSID_MMDevEnum = drygon_fromhex("9503debc2fe57c468e3dc4579291692e");
    IID_MMDevEnum = drygon_fromhex("d26456a91496354fa746de8db63617e6");
    IID_IAudioClient = drygon_fromhex("4cadb91cfadb324cb178c2f568a703b2");
    IID_IRenderCl = drygon_fromhex("fcac94f246318344a7bfaddca7c260e2");
    IID_ICaptureCl = drygon_fromhex("64bdadc81ee7a048a4de185c395cd317");
    AUDCLNT_SHAREMODE_SHARED = 0;
    AUDCLNT_STREAMFLAGS_LOOPBACK = 0x00020000;
    CLSCTX_ALL = 23;
    printf("[1] CoCreateInstance(MMDeviceEnumerator)\n");
    pEnum = ctypes.c_void_p();
    hr = ole32.CoCreateInstance(CLSID_MMDevEnum, NULL, CLSCTX_ALL, IID_MMDevEnum, ctypes.byref(pEnum));
    check(hr, "CoCreateInstance");
    printf("[2] GetDefaultAudioEndpoint\n");
    GetDef = vf(pEnum, 4, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(ctypes.c_void_p)}, 3);
    pDev = ctypes.c_void_p();
    hr = GetDef(pEnum, 0, 0, ctypes.byref(pDev));
    check(hr, "GetDefaultAudioEndpoint");
    printf("[3] Activate render IAudioClient\n");
    Activate = vf(pDev, 3, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.c_uint32, ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)}, 4);
    pACR = ctypes.c_void_p();
    hr = Activate(pDev, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(pACR));
    check(hr, "Activate(render)");
    printf("[4] Activate capture IAudioClient\n");
    pACC = ctypes.c_void_p();
    hr = Activate(pDev, IID_IAudioClient, CLSCTX_ALL, NULL, ctypes.byref(pACC));
    check(hr, "Activate(capture)");
    printf("[5] GetMixFormat\n");
    GetMixFmt = vf(pACR, 8, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_void_p)}, 1);
    pFmt = ctypes.c_void_p();
    hr = GetMixFmt(pACR, ctypes.byref(pFmt));
    check(hr, "GetMixFormat");
    wfx = ((long long)(ctypes.c_byte) * (long long)(18)).from_address(pFmt.value);
    long long* _tup1 = (long long*)(drygon_struct_unpack_from("<HHIIHH", bytes(wfx)));
    wFormatTag = _tup1[0];
    nCh = _tup1[1];
    nSR = _tup1[2];
    nAvgBPS = _tup1[3];
    nBA = _tup1[4];
    nBPS = _tup1[5];
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("    Format: tag=", itoa10(wFormatTag)), " sr="), itoa10(nSR)), " ch="), itoa10(nCh)), " bits="), itoa10(nBPS)), " blockAlign="), itoa10(nBA)));
    printf("[6] Initialize render client\n");
    Init = vf(pACR, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p}, 6);
    hr = Init(pACR, AUDCLNT_SHAREMODE_SHARED, 0, 10_000_000, 0, pFmt, NULL);
    check(hr, "Initialize(render)");
    GetBufSz = vf(pACR, 4, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1);
    bufSz = ctypes.c_uint32();
    GetBufSz(pACR, ctypes.byref(bufSz));
    printf("%s\n", str_concat("    Render buffer frames: ", itoa10(bufSz.value)));
    printf("[7] GetService(IAudioRenderClient)\n");
    GetSvc = vf(pACR, 14, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)}, 2);
    pRC = ctypes.c_void_p();
    hr = GetSvc(pACR, IID_IRenderCl, ctypes.byref(pRC));
    check(hr, "GetService(render)");
    printf("[8] Initialize capture client (LOOPBACK)\n");
    InitC = vf(pACC, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int64, ctypes.c_int64, ctypes.c_void_p, ctypes.c_void_p}, 6);
    hr = InitC(pACC, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10_000_000, 0, pFmt, NULL);
    check(hr, "Initialize(capture)");
    ole32.CoTaskMemFree(ctypes.c_void_p(pFmt.value));
    printf("[9] GetService(IAudioCaptureClient)\n");
    GetSvcC = vf(pACC, 14, ctypes.c_long, (int[]){ctypes.c_char_p, ctypes.POINTER(ctypes.c_void_p)}, 2);
    pCC = ctypes.c_void_p();
    hr = GetSvcC(pACC, IID_ICaptureCl, ctypes.byref(pCC));
    check(hr, "GetService(capture)");
    sr = nSR;
    ;
    ch = nCh;
    ;
    n = sr;
    t = drygon_pdiv((double)(cygemm.snumblits.arange(n)), (double)(sr));
    tone = (0.4 * cygemm.snumblits.sin(((((long long)(2) * (long long)(cygemm.snumblits.pi)) * 1000.0) * t))).astype(cygemm.snumblits.float32);
    audio = cygemm.snumblits.stack(((int)drygon_alloc(256))).copy();
    printf("[10] Start capture client\n");
    Start = vf(pACC, 10, ctypes.c_long, (int[]){0}, 0);
    hr = Start(pACC);
    check(hr, "Start(capture)");
    (drygon_time_sleep(0.1), 0);
    printf("[11] Start render client\n");
    StartR = vf(pACR, 10, ctypes.c_long, (int[]){0}, 0);
    hr = StartR(pACR);
    check(hr, "Start(render)");
    printf("[12] Writing 1 second of 1kHz tone @ 0.4 peak to DAC buffer...\n");
    GBuf = vf(pRC, 3, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte))}, 2);
    RBuf = vf(pRC, 4, ctypes.c_long, (int[]){ctypes.c_uint32, ctypes.c_uint32}, 2);
    written = 0;
    while ((written < n)) {
        chunk = ((bufSz.value < (n - written)) ? bufSz.value : (n - written));
        ppData = ctypes.POINTER(ctypes.c_ubyte)();
        hr = GBuf(pRC, chunk, ctypes.byref(ppData));
        if ((hr != 0)) {
            printf("%s\n", str_concat(str_concat(str_concat("    GetBuffer failed at frame ", itoa10(written)), ": "), hr_str(hr)));
            break;
        }
        nbytes = ((long long)((chunk * ch)) * (long long)(4));
        ctypes.memmove(ppData, drygon_substr(audio, written, (written + chunk)).ctypes.data, nbytes);
        RBuf(pRC, chunk, 0);
        written += chunk;
    }
    printf("%s\n", str_concat(str_concat("    Wrote ", itoa10(written)), " frames"));
    (drygon_time_sleep(0.3), 0);
    printf("[13] Draining capture buffer (3s deadline)...\n");
    GetNextPktSz = vf(pCC, 5, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.c_uint32)}, 1);
    GetCBuf = vf(pCC, 3, ctypes.c_long, (int[]){ctypes.POINTER(ctypes.POINTER(ctypes.c_ubyte)), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint64), ctypes.POINTER(ctypes.c_uint64)}, 5);
    RelCBuf = vf(pCC, 4, ctypes.c_long, (int[]){ctypes.c_uint32}, 1);
        chunks_n = 0;
    t0 = drygon_time_wall();
            _dycp0_n = 0;
    {
        int c;
        int _dyi1 = 0;
        while (_dyi1 < chunks_n) {
            c = chunks[_dyi1];
            _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_bytes_len(c);
            _dycp0_n = (_dycp0_n + 1);
            _dyi1 = _dyi1 + 1;
        }
    }
    while (((((drygon_time_wall() - t0) < 3.0)) ? ((drygon_sum_int(_dycp0, _dycp0_n) < n)) : (((drygon_time_wall() - t0) < 3.0)))) {
        pktSz = ctypes.c_uint32();
        hr = GetNextPktSz(pCC, ctypes.byref(pktSz));
        if ((hr != 0)) {
            printf("%s\n", str_concat("    GetNextPacketSize: ", hr_str(hr)));
            break;
        }
        if ((pktSz.value == 0)) {
            (drygon_time_sleep(0.005), 0);
            continue;
        }
        ppData = ctypes.POINTER(ctypes.c_ubyte)();
        nFrames = ctypes.c_uint32();
        flags = ctypes.c_uint32();
        hr = GetCBuf(pCC, ctypes.byref(ppData), ctypes.byref(nFrames), ctypes.byref(flags), NULL, NULL);
        if ((hr != 0)) {
            printf("%s\n", str_concat("    GetBuffer(capture): ", hr_str(hr)));
            break;
        }
        nbytes = ((long long)((nFrames.value * ch)) * (long long)(4));
        raw = ctypes.string_at(ppData, nbytes);
        if (chunks_n >= chunks_cap) { chunks = (void*)drygon_slot_grow((void*)chunks, &chunks_cap, chunks_n + 1, (int)sizeof(*chunks)); }
        chunks[chunks_n] = cygemm.snumblits.frombuffer(raw).copy();
        chunks_n = chunks_n + 1;
        RelCBuf(pCC, nFrames.value);
    }
    vf(pACR, 11, ctypes.c_long, (int[]){0}, 0)(pACR);
    vf(pACC, 11, ctypes.c_long, (int[]){0}, 0)(pACC);
            _dycp1_n = 0;
    {
        int c;
        int _dyi2 = 0;
        while (_dyi2 < chunks_n) {
            c = chunks[_dyi2];
            _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_floordiv(drygon_bytes_len(c), ch);
            _dycp1_n = (_dycp1_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    total_frames = drygon_sum_int(_dycp1, _dycp1_n);
    printf("%s\n", str_concat(str_concat(str_concat(str_concat("\n[RESULT] Captured ", itoa10(total_frames)), " frames out of "), itoa10(n)), " expected"));
    if ((chunks_n != 0)) {
        audio_cap = drygon_substr(cygemm.snumblits.concatenate(chunks), 0, (n * ch)).reshape((- 1), ch);
        peak = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio_cap)));
        fft = cygemm.snumblits.abs(cygemm.snumblits.fft.rfft(drygon_substr(audio_cap, 0, 2147483647), 0));
        ;
        ;
        ;
        freqs = cygemm.snumblits.fft.rfftfreq(len(drygon_substr(audio_cap, 0, 2147483647), 0));
        ;
        ;
        ;
        drygon_pdiv((double)(1), (double)(sr));
        ;
        bin_1k = cygemm.snumblits.argmin(cygemm.snumblits.abs((freqs - 1000.0)));
        snr = (20 * cygemm.snumblits.log10(drygon_pdiv((double)(fft[bin_1k]), (double)((cygemm.snumblits.median(fft) + 1e-12)))));
        printf("%s\n", str_concat("         Peak amplitude : ", drygon_ftoa_prec(drygon_dbits(peak), 4)));
        printf("%s\n", str_concat("         1kHz bin power : ", itoa10(fft[bin_1k])));
        printf("%s\n", str_concat(str_concat("         1kHz SNR       : ", drygon_ftoa_prec(drygon_dbits(snr), 1)), " dB"));
        printf("%s\n", str_concat("\n", "PASS: Loopback is working"));
    }
    else {
        printf("         FAIL: zero frames captured\n");
        printf("         Loopback capture is broken at the driver/endpoint level\n");
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
