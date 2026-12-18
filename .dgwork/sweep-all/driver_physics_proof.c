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

int HnswGeDriver(void) { return 0; }
int encode_resonance_as_audio(void) { return 0; }
int decode_audio_to_resonance(void) { return 0; }
int TriHNSWNode(void) { return 0; }
int ResonanceVector12(void) { return 0; }
int ResonanceField(void) { return 0; }
int AcousticCompiler(void) { return 0; }
char* HNSW_GE_ROOT;
int compiler;
int name;
int props;
int s;
int mod;
int i;
int n;
int field;
int sample_rate;
int audio_signal;
int v;
int driver;
int session;
int pushed_samples;
int pulled;
int decoded;
int decoded_vec;
int in_vec;
int out_vec;
int physics_ok;

int iterable_n;
int* iterable;

double duration;
double in_norm;
double out_norm;
double dot;
double mag_a;
double mag_b;
double cos_sim;

int material_specs_buf[DRYGON_SLOT_CAP]; static int * material_specs = material_specs_buf;
static int material_specs_cap = DRYGON_SLOT_CAP;
int material_specs_n;
char* material_specs_lx[DRYGON_SLOT_CAP];
int material_specs_k0[DRYGON_SLOT_CAP];
int material_specs_k1[DRYGON_SLOT_CAP];
char* material_specs_s0[DRYGON_SLOT_CAP];
char* material_specs_s1[DRYGON_SLOT_CAP];
int nodes_buf[DRYGON_SLOT_CAP]; static int * nodes = nodes_buf;
static int nodes_cap = DRYGON_SLOT_CAP;
int nodes_n;
double base_vectors_buf[DRYGON_SLOT_CAP]; static double * base_vectors = base_vectors_buf;
static int base_vectors_cap = DRYGON_SLOT_CAP;
int base_vectors_n;
double base_vectors_back[DRYGON_SLOT_CAP];
int base_vectors_off[DRYGON_SLOT_CAP];
int base_vectors_ln[DRYGON_SLOT_CAP];
char* post_superposition_buf[DRYGON_SLOT_CAP]; static char* * post_superposition = post_superposition_buf;
static int post_superposition_cap = DRYGON_SLOT_CAP;
int post_superposition_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
double peak_buf[DRYGON_SLOT_CAP]; static double * peak = peak_buf;
static int peak_cap = DRYGON_SLOT_CAP;
int peak_n;
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
double summed_input_buf[DRYGON_SLOT_CAP]; static double * summed_input = summed_input_buf;
static int summed_input_cap = DRYGON_SLOT_CAP;
int summed_input_n;
double _dysq1_buf[DRYGON_SLOT_CAP]; static double * _dysq1 = _dysq1_buf;
static int _dysq1_cap = DRYGON_SLOT_CAP;
int _dysq1_n;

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


double main(void) {
    printf("%s\n", drygon_strrep("=", 70));
    printf("  HNSW-GE DRIVER-BASED PHYSICS PROOF (SILENT)\n");
    printf("%s\n", drygon_strrep("=", 70));
    printf("
[1] Building physics scene...\n");
        material_specs[0] = 0;
    material_specs_lx[0] = "('steel', DICT)";
    material_specs_s0[0] = "steel";
    material_specs_k1[0] = 0;
    material_specs[1] = 0;
    material_specs_lx[1] = "('wood', DICT)";
    material_specs_s0[1] = "wood";
    material_specs_k1[1] = 0;
    material_specs[2] = 0;
    material_specs_lx[2] = "('chrome', DICT)";
    material_specs_s0[2] = "chrome";
    material_specs_k1[2] = 0;
    material_specs_n = 3;
    compiler = AcousticCompiler();
    peak_n = drygon_lrep(peak, ((int[]){0.0}), 1, 12);
    {
        char* name = 0;
        int props = 0;
        char* name;
        char* props;
                int _dyi1 = 0;
        while (_dyi1 < material_specs_n) {
            name = material_specs_s0[_dyi1];
            props = material_specs_k1[_dyi1];
            _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.0}), 1, 12);
                        for (s = (0 - 1); ((s + 1) < 12); s = s) {
                s = s + 1;
                mod = props.get(str_concat(str_concat("string_", itoa10(s)), "_modifier"), 0.0);
                peak[(s) < 0 ? peak_n + (s) : (s)] = (1.0 + mod);
            }
            compiler.generate_material_matrix(name, props);
            _dyi1 = _dyi1 + 1;
        }
    }
        nodes_n = 0;
        base_vectors_off[0] = 0;
    base_vectors_back[0] = 0.10;
    base_vectors_back[1] = 0.20;
    base_vectors_back[2] = 0.30;
    base_vectors_back[3] = 0.40;
    base_vectors_back[4] = 0.50;
    base_vectors_back[5] = 0.60;
    base_vectors_back[6] = 0.70;
    base_vectors_back[7] = 0.80;
    base_vectors_back[8] = 0.90;
    base_vectors_back[9] = 1.00;
    base_vectors_back[10] = 0.50;
    base_vectors_back[11] = 0.20;
    base_vectors_ln[0] = 12;
    base_vectors_off[1] = 12;
    base_vectors_back[12] = 0.90;
    base_vectors_back[13] = 0.80;
    base_vectors_back[14] = 0.70;
    base_vectors_back[15] = 0.60;
    base_vectors_back[16] = 0.50;
    base_vectors_back[17] = 0.40;
    base_vectors_back[18] = 0.30;
    base_vectors_back[19] = 0.20;
    base_vectors_back[20] = 0.10;
    base_vectors_back[21] = 0.00;
    base_vectors_back[22] = 0.10;
    base_vectors_back[23] = 0.20;
    base_vectors_ln[1] = 12;
    base_vectors_off[2] = 24;
    base_vectors_back[24] = 0.40;
    base_vectors_back[25] = 0.45;
    base_vectors_back[26] = 0.50;
    base_vectors_back[27] = 0.55;
    base_vectors_back[28] = 0.60;
    base_vectors_back[29] = 0.65;
    base_vectors_back[30] = 0.70;
    base_vectors_back[31] = 0.75;
    base_vectors_back[32] = 0.80;
    base_vectors_back[33] = 0.85;
    base_vectors_back[34] = 0.90;
    base_vectors_back[35] = 0.95;
    base_vectors_ln[2] = 12;
    base_vectors_n = 3;
    for (i = (0 - 1); ((i + 1) < 3); i = i) {
        i = i + 1;
        n = TriHNSWNode(str_concat("node_", itoa10(i)));
        n.material_id = material_specs_s0[i];
        n.resonance_vector = ResonanceVector12(base_vectors[(i) < 0 ? base_vectors_n + (i) : (i)]);
        if (nodes_n >= nodes_cap) { nodes = (void*)drygon_slot_grow((void*)nodes, &nodes_cap, nodes_n + 1, (int)sizeof(*nodes)); }
        nodes[nodes_n] = n;
        nodes_n = nodes_n + 1;
    }
    field = ResonanceField("physics_dsp_shard");
    field.sync_nodes(nodes);
    printf("%s\n", str_concat(str_concat(str_concat("  Created nodes: ", itoa10()), " with materials: "), itoa10()));
    printf("
[2] Running physics math (GEMM superposition + softmax)...\n");
    field.apply_superposition(compiler, nodes);
        post_superposition_n = 0;
    {
        int n;
        int _dyi2 = 0;
        while (_dyi2 < nodes_n) {
            n = nodes[_dyi2];
            post_superposition[(post_superposition_n) < 0 ? post_superposition_n + (post_superposition_n) : (post_superposition_n)] = drygon_substr(field.get_node_resonance(n.node_id), 0, 2147483647);
            post_superposition_n = (post_superposition_n + 1);
            _dyi2 = _dyi2 + 1;
        }
    }
    printf("
[3] Encoding field state as audio (12 strings -> 12 tones)...\n");
    sample_rate = 48000;
    duration = 1.0;
    audio_signal = encode_resonance_as_audio(post_superposition);
    printf("%s\n", str_concat(str_concat(str_concat("  Audio shape: ", itoa10(audio_signal.shape)), ", peak="), drygon_ftoa_prec(drygon_dbits((double)(cygemm.snumblits.max(cygemm.snumblits.abs(audio_signal)))), 4)));
    summed_input_n = drygon_lrep(summed_input, ((int[]){0.0}), 1, 12);
    _dysq1_n = drygon_lrep(_dysq1, ((int[]){0.0}), 1, 12);
        {
        char* v;
        int _dyi3 = 0;
        while (_dyi3 < post_superposition_n) {
            v = post_superposition[_dyi3];
            for (s = (0 - 1); ((s + 1) < 12); s = s) {
                s = s + 1;
                summed_input[(s) < 0 ? summed_input_n + (s) : (s)] += ((char*)(v))[s];
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    printf("%s\n", str_concat("  Expected summed input vector:\n    ", itoa10()));
    printf("
[4] Opening HnswGeAudio driver...\n");
    pyx_clear();
{
        driver = HnswGeDriver.open();
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat("  Driver opened successfully: handle=0x", drygon_itox((long)(driver.handle), 0)));
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq() && (pyx_is("OSError"))) {
char* e = pyx_repr();
    char* e_arg[8]; int e_arg_n = pyx_nargs; { int _ai; for (_ai = 0; _ai < pyx_nargs; _ai++) e_arg[_ai] = pyx_args[_ai]; } int e_code = pyx_coden;
    char* e_field = pyx_nargs > 0 ? pyx_args[0] : "";
pyx_clear();
{
        printf("%s\n", str_concat("  [ERROR] Cannot open driver: ", e));
        printf("  Please make sure the HnswGeAudio service is running.\n");
        sys_exit(1);
    }
}
    pyx_clear();
{
        session = driver.register_session();
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Registered session: id=", itoa10(session.session_id)));
        if (pyx_pendq()) goto _pyxL1;
        printf("
[5] Pushing audio to kernel driver...\n");
        if (pyx_pendq()) goto _pyxL1;
        pushed_samples = session.push(audio_signal);
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("  Pushed ", itoa10(pushed_samples)), " samples (float32 frames) to driver."));
        if (pyx_pendq()) goto _pyxL1;
        (drygon_time_sleep(0.05), 0);
        if (pyx_pendq()) goto _pyxL1;
        printf("
[6] Pulling audio back from driver...\n");
        if (pyx_pendq()) goto _pyxL1;
        pulled = session.pull(drygon_bytes_len(audio_signal));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat(str_concat("  Pulled ", itoa10(pulled.shape[0])), " frames of audio from driver."));
        if (pyx_pendq()) goto _pyxL1;
        printf("
[7] Decoding captured audio back to 12-string vector...\n");
        if (pyx_pendq()) goto _pyxL1;
        decoded = decode_audio_to_resonance(pulled);
        if (pyx_pendq()) goto _pyxL1;
        decoded_vec = decoded[0];
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Decoded vector:\n    ", itoa10()));
        if (pyx_pendq()) goto _pyxL1;
        printf("
[8] Comparing pre-DSP vs post-DSP 12-string vectors:\n");
        if (pyx_pendq()) goto _pyxL1;
        in_vec = cygemm.snumblits.array(summed_input);
        if (pyx_pendq()) goto _pyxL1;
        out_vec = cygemm.snumblits.array(decoded_vec);
        if (pyx_pendq()) goto _pyxL1;
        if ((cygemm.snumblits.max(in_vec) > 1e-9)) {
            in_norm = drygon_pdiv((double)(in_vec), (double)(cygemm.snumblits.max(in_vec)));
        }
        else {
            in_norm = in_vec;
        }
        if (pyx_pendq()) goto _pyxL1;
        if ((cygemm.snumblits.max(out_vec) > 1e-9)) {
            out_norm = drygon_pdiv((double)(out_vec), (double)(cygemm.snumblits.max(out_vec)));
        }
        else {
            out_norm = out_vec;
        }
        if (pyx_pendq()) goto _pyxL1;
        dot = (double)(cygemm.snumblits.dot(in_norm, out_norm));
        if (pyx_pendq()) goto _pyxL1;
        mag_a = (double)(cygemm.snumblits.linalg.norm(in_norm));
        if (pyx_pendq()) goto _pyxL1;
        mag_b = (double)(cygemm.snumblits.linalg.norm(out_norm));
        if (pyx_pendq()) goto _pyxL1;
        cos_sim = ((((mag_a * mag_b) > 1e-9)) ? (drygon_pdiv((double)(dot), (double)((mag_a * mag_b)))) : (0.0));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Cosine similarity: ", drygon_ftoa_prec(drygon_dbits(cos_sim), 6)));
        if (pyx_pendq()) goto _pyxL1;
        physics_ok = (cos_sim > 0.99);
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("  Verdict check: ", ((physics_ok) ? ("PASS") : ("FAIL"))));
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", str_concat("\n", drygon_strrep("=", 70)));
        if (pyx_pendq()) goto _pyxL1;
        if (physics_ok) {
            printf("  [SUCCESS] DRIVER-BASED PHYSICS TEST VERIFIED (100%% SILENT)\n");
            printf("  Resonance field superposition states were successfully encoded,\n");
            printf("  routed through the HnswGeAudio driver, and decoded perfectly.\n");
        }
        else {
            printf("  [FAIL] Resonance profile correlation is below threshold.\n");
        }
        if (pyx_pendq()) goto _pyxL1;
        printf("%s\n", drygon_strrep("=", 70));
        if (pyx_pendq()) goto _pyxL1;
        sys_exit(((physics_ok) ? (0) : (1)));
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
{
        driver.close();
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {material_specs = material_specs_buf; }
    {nodes = nodes_buf; }
    {base_vectors = base_vectors_buf; }
    {post_superposition = post_superposition_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {peak = peak_buf; }
    {_dysq0 = _dysq0_buf; }
    {summed_input = summed_input_buf; }
    {_dysq1 = _dysq1_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "\nHNSW-GE Driver-Based Physics Verification\n=========================================\nRuns the resonance field physics math (GEMM superposition + softmax),\nencodes the 12-string state as audio, routes it through the HnswGeAudio\nkernel-mode driver, and decodes it back to verify the profile matches.\n";
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    HNSW_GE_ROOT = drygon_path_parent(drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), __file__)));
    sys_path.append(HNSW_GE_ROOT);
    sys_path.append(drygon_path_join(HNSW_GE_ROOT, "temp_run"));
    /* import */
    /* import */
    /* import */
    /* import */
    /* import */
    if (drygon_streq(__name__, "__main__")) {
        main();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
