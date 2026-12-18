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

int annotations(void) { return 0; }
int array(void) { return 0; }
int List(void) { return 0; }
int Tuple(void) { return 0; }
int Optional(void) { return 0; }
int sin(void) { return 0; }
int pi(void) { return 0; }
int field;
int n_vectors;
int samples_per_vector;
int total_samples;
int _DSPHardwareBridge_send_thro_v;
char* _DSPHardwareBridge_send_thro_vec;
int _DSPHardwareBridge_send_thro_s;
int sample_idx;
int idx;
int output_buffer;
int write_stream;
int read_stream;
int captured;
int chunks_done;
int i;
char* chunk;
int read_chunk;
int overflowed;
int captured_flat;
int _DSPHardwareBridge_send_thro_processed;
int start;
int bridge;
int _prove_dsp_works_v;
int _prove_dsp_works_s;
int _prove_dsp_works_processed;
int input_array;
int output_array;

int iterable_n;
int* iterable;

double freq;
double amp;
double t;
double wave;
double max_val;
double audio;
double max_captured;
double energy;
double diff;
double max_diff;
double mean_diff;
double output_energy;

int test_field_buf[DRYGON_SLOT_CAP]; static int * test_field = test_field_buf;
static int test_field_cap = DRYGON_SLOT_CAP;
int test_field_n;
int _prove_dsp_works_vec_buf[DRYGON_SLOT_CAP]; static int * _prove_dsp_works_vec = _prove_dsp_works_vec_buf;
static int _prove_dsp_works_vec_cap = DRYGON_SLOT_CAP;
int _prove_dsp_works_vec_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int audio_k[DRYGON_SLOT_CAP];
double audio_v[DRYGON_SLOT_CAP];
int audio_n;
int audio_kk[DRYGON_SLOT_CAP];
int _DSPHardwareBridge_send_thro_processed_k[DRYGON_SLOT_CAP];
double _DSPHardwareBridge_send_thro_processed_v[DRYGON_SLOT_CAP];
int _DSPHardwareBridge_send_thro_processed_n;
int _DSPHardwareBridge_send_thro_processed_kk[DRYGON_SLOT_CAP];


static int DSPHardwareBridge_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct DSPHardwareBridge {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int sample_rate;
    int frames_per_chunk;
    int output_device;
    int input_device;
} DSPHardwareBridge;
static DSPHardwareBridge _gcs0;
static DSPHardwareBridge _gct0;
static DSPHardwareBridge* _gt10(DSPHardwareBridge v) { _gcs0 = v; return &_gcs0; }
static DSPHardwareBridge* _gt20(DSPHardwareBridge v) { _gct0 = v; return &_gct0; }
static void DSPHardwareBridge___init__(DSPHardwareBridge* self, int sample_rate, int frames_per_chunk, int output_device, int input_device) {
    self->sample_rate = sample_rate;
    self->frames_per_chunk = frames_per_chunk;
    self->output_device = output_device;
    self->input_device = input_device;
}
static int DSPHardwareBridge_send_through_dsp(DSPHardwareBridge* self, int* resonance_field, int resonance_field_n) {
    "Send resonance field through REAL DSP hardware.";
    /* import */
    field = cygemm.snumblits.array(resonance_field);
    n_vectors = drygon_floordiv(drygon_bytes_len(field), 12);
    samples_per_vector = self->frames_per_chunk;
    total_samples = (n_vectors * samples_per_vector);
    audio = cygemm.snumblits.zeros(((long long)(total_samples) * (long long)(2)));
    for (_DSPHardwareBridge_send_thro_v = (0 - 1); ((_DSPHardwareBridge_send_thro_v + 1) < n_vectors); _DSPHardwareBridge_send_thro_v = _DSPHardwareBridge_send_thro_v) {
        _DSPHardwareBridge_send_thro_v = _DSPHardwareBridge_send_thro_v + 1;
        _DSPHardwareBridge_send_thro_vec = drygon_substr(field, ((long long)(_DSPHardwareBridge_send_thro_v) * (long long)(12)), ((long long)((_DSPHardwareBridge_send_thro_v + 1)) * (long long)(12)));
        for (_DSPHardwareBridge_send_thro_s = (0 - 1); ((_DSPHardwareBridge_send_thro_s + 1) < 12); _DSPHardwareBridge_send_thro_s = _DSPHardwareBridge_send_thro_s) {
            _DSPHardwareBridge_send_thro_s = _DSPHardwareBridge_send_thro_s + 1;
            if ((_DSPHardwareBridge_send_thro_s < 6)) {
                freq = ((100.0 + (_DSPHardwareBridge_send_thro_s * 50.0)) + (drygon_abs(((char*)(_DSPHardwareBridge_send_thro_vec))[_DSPHardwareBridge_send_thro_s]) * 200.0));
            }
            else {
                freq = ((500.0 + ((_DSPHardwareBridge_send_thro_s - 6) * 250.0)) + (drygon_abs(((char*)(_DSPHardwareBridge_send_thro_vec))[_DSPHardwareBridge_send_thro_s]) * 500.0));
            }
            amp = (drygon_abs(((char*)(_DSPHardwareBridge_send_thro_vec))[_DSPHardwareBridge_send_thro_s]) * 0.3);
            if ((amp < 0.01)) {
                amp = 0.01;
            }
            for (sample_idx = (0 - 1); ((sample_idx + 1) < samples_per_vector); sample_idx = sample_idx) {
                sample_idx = sample_idx + 1;
                t = drygon_pdiv((double)(sample_idx), (double)(self->sample_rate));
                wave = (amp * sin(((((long long)(2) * (long long)(pi)) * freq) * t)));
                idx = ((long long)(((_DSPHardwareBridge_send_thro_v * samples_per_vector) + sample_idx)) * (long long)(2));
                audio[idx] += wave;
                audio[(idx + 1)] += wave;
            }
        }
    }
    max_val = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio)));
    if ((max_val > 0.9)) {
        audio = (audio * drygon_pdiv((double)(0.9), (double)(max_val)));
    }
    output_buffer = audio.reshape((- 1), 2);
    printf("%s\n", str_concat(str_concat("[DSP] Output device: ", itoa10(self->output_device)), " (DAC)"));
    printf("%s\n", str_concat(str_concat("[DSP] Input device:  ", itoa10(self->input_device)), " (ADC - mic)"));
    printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat(str_concat("[DSP] Sending ", itoa10(n_vectors)), " vectors ("), itoa10(total_samples)), " samples, "), drygon_ftoa_prec(drygon_dbits(drygon_pdiv((double)(total_samples), (double)(self->sample_rate))), 2)), "s)"));
    printf("%s\n", "[DSP] Speaker volume MUST be audible for mic to capture!");
    write_stream = sd.OutputStream();
    read_stream = sd.InputStream();
    printf("%s\n", "[DSP] Starting DAC write and ADC read simultaneously...");
    write_stream.start();
    read_stream.start();
    captured = cygemm.snumblits.zeros_like(output_buffer);
    chunks_done = 0;
    for (i = (0 - 1); ((i + 1) < n_vectors); i = i) {
        i = i + 1;
        chunk = drygon_substr(output_buffer, (i * samples_per_vector), ((i + 1) * samples_per_vector));
        write_stream.write(chunk);
        long long* _tup1 = (long long*)(read_stream.read(samples_per_vector));
        read_chunk = _tup1[0];
        overflowed = _tup1[1];
        captured[(i * samples_per_vector)] = read_chunk;
        chunks_done += 1;
    }
    write_stream.stop();
    write_stream.close();
    read_stream.stop();
    read_stream.close();
    printf("%s\n", str_concat(str_concat("[DSP] Processed ", itoa10(chunks_done)), " chunks through real DSP"));
    captured_flat = captured.flatten();
    max_captured = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(captured_flat)));
    energy = (double)(cygemm.snumblits.sum(drygon_pow(captured_flat, 2)));
    printf("%s\n", str_concat(str_concat(str_concat("[DSP] Captured: max_amp=", drygon_ftoa_prec(drygon_dbits(max_captured), 4)), ", energy="), drygon_ftoa_prec(drygon_dbits(energy), 4)));
    _DSPHardwareBridge_send_thro_processed = cygemm.snumblits.zeros(((long long)(n_vectors) * (long long)(12)));
    for (_DSPHardwareBridge_send_thro_v = (0 - 1); ((_DSPHardwareBridge_send_thro_v + 1) < n_vectors); _DSPHardwareBridge_send_thro_v = _DSPHardwareBridge_send_thro_v) {
        _DSPHardwareBridge_send_thro_v = _DSPHardwareBridge_send_thro_v + 1;
        for (_DSPHardwareBridge_send_thro_s = (0 - 1); ((_DSPHardwareBridge_send_thro_s + 1) < 12); _DSPHardwareBridge_send_thro_s = _DSPHardwareBridge_send_thro_s) {
            _DSPHardwareBridge_send_thro_s = _DSPHardwareBridge_send_thro_s + 1;
            start = (_DSPHardwareBridge_send_thro_v * samples_per_vector);
            chunk = drygon_substr_step(captured_flat, ((long long)(start) * (long long)(2)), ((long long)((start + samples_per_vector)) * (long long)(2)), 2, 1, 1);
            _DSPHardwareBridge_send_thro_processed[(((long long)(_DSPHardwareBridge_send_thro_v) * (long long)(12)) + _DSPHardwareBridge_send_thro_s)] = (double)(cygemm.snumblits.mean(cygemm.snumblits.abs(chunk)));
        }
    }
    return _DSPHardwareBridge_send_thro_processed;
}
int* prove_dsp_works(void) {
    "Prove DSP hardware processes physics.";
    DSPHardwareBridge bridge;
    bridge.__dn = 0;
    DSPHardwareBridge___init__(&bridge, 48000, 1024, 16, 17);
        test_field_n = 0;
    for (_prove_dsp_works_v = (0 - 1); ((_prove_dsp_works_v + 1) < 8); _prove_dsp_works_v = _prove_dsp_works_v) {
        _prove_dsp_works_v = _prove_dsp_works_v + 1;
                _prove_dsp_works_vec_n = 0;
        for (_prove_dsp_works_s = (0 - 1); ((_prove_dsp_works_s + 1) < 12); _prove_dsp_works_s = _prove_dsp_works_s) {
            _prove_dsp_works_s = _prove_dsp_works_s + 1;
            if ((_prove_dsp_works_s < 6)) {
                if (_prove_dsp_works_vec_n >= _prove_dsp_works_vec_cap) { _prove_dsp_works_vec = (void*)drygon_slot_grow((void*)_prove_dsp_works_vec, &_prove_dsp_works_vec_cap, _prove_dsp_works_vec_n + 1, (int)sizeof(*_prove_dsp_works_vec)); }
                _prove_dsp_works_vec[_prove_dsp_works_vec_n] = ((0.1 + (_prove_dsp_works_s * 0.1)) + (_prove_dsp_works_v * 0.05));
                _prove_dsp_works_vec_n = _prove_dsp_works_vec_n + 1;
            }
            else {
                if (_prove_dsp_works_vec_n >= _prove_dsp_works_vec_cap) { _prove_dsp_works_vec = (void*)drygon_slot_grow((void*)_prove_dsp_works_vec, &_prove_dsp_works_vec_cap, _prove_dsp_works_vec_n + 1, (int)sizeof(*_prove_dsp_works_vec)); }
                _prove_dsp_works_vec[_prove_dsp_works_vec_n] = ((0.3 + ((_prove_dsp_works_s - 6) * 0.1)) + (_prove_dsp_works_v * 0.05));
                _prove_dsp_works_vec_n = _prove_dsp_works_vec_n + 1;
            }
        }
        { int _xk2 = 0; while (_xk2 < _prove_dsp_works_vec_n) { if (test_field_n >= test_field_cap) { test_field = (void*)drygon_slot_grow((void*)test_field, &test_field_cap, test_field_n + 1, (int)sizeof(*test_field)); }
        test_field[test_field_n] = _prove_dsp_works_vec[_xk2]; test_field_n = test_field_n + 1; _xk2 = _xk2 + 1; } }
        ;
    }
    printf("%s\n", str_concat("[DSP PROOF] Input vector 0:  ", itoa10()));
    _prove_dsp_works_processed = DSPHardwareBridge_send_through_dsp(&bridge, test_field, test_field_n);
    printf("%s\n", str_concat("[DSP PROOF] Output vector 0: ", itoa10()));
    _dysq0_n = drygon_lslice_i(_dysq0, test_field, test_field_n, 0, 12);
    input_array = cygemm.snumblits.array(_dysq0);
    output_array = cygemm.snumblits.array(drygon_substr(_prove_dsp_works_processed, 0, 12));
    diff = cygemm.snumblits.abs((input_array - output_array));
    max_diff = (double)(cygemm.snumblits.max(diff));
    mean_diff = (double)(cygemm.snumblits.mean(diff));
    output_energy = (double)(cygemm.snumblits.sum(cygemm.snumblits.abs(output_array)));
    printf("%s\n", str_concat("[DSP PROOF] Max diff: ", drygon_ftoa_prec(drygon_dbits(max_diff), 4)));
    printf("%s\n", str_concat("[DSP PROOF] Output energy: ", drygon_ftoa_prec(drygon_dbits(output_energy), 4)));
    if ((output_energy > 0.001)) {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 1;
        drygon_rl[1] = str_concat(str_concat(str_concat("DSP PROCESSED: energy=", drygon_ftoa_prec(drygon_dbits(output_energy), 4)), ", max_diff="), drygon_ftoa_prec(drygon_dbits(max_diff), 4));
        return drygon_rl;
    }
    else {
        drygon_rl_n = 2;
        drygon_rlXn = 0;
        drygon_rl[0] = 0;
        drygon_rl[1] = str_concat("NO SIGNAL: energy=", drygon_ftoa_prec(drygon_dbits(output_energy), 4));
        return drygon_rl;
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {test_field = test_field_buf; }
    {_prove_dsp_works_vec = _prove_dsp_works_vec_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {_dysq0 = _dysq0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nDSP Hardware Proof for HNSW-GE Physics\n\nTwo-phase approach since full-duplex mixed-API isn't supported:\n1. OutputStream: Write resonance-as-audio to DAC (Speakers via WASAPI)\n2. InputStream: Read DSP-processed audio back via microphone (acoustic feedback)\n\nThe microphone captures the actual sound coming out of the speaker,\nwhich has been processed by the sound card's DSP (mixing, EQ, volume, etc).\nThis proves the DSP is in the audio chain.\n";
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
