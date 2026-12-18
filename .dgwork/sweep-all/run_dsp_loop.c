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

int TriHNSWGraph(void) { return 0; }
int ResonanceField(void) { return 0; }
int AcousticCompiler(void) { return 0; }
int HnswGeDriver(void) { return 0; }
char* HNSW_GE_ROOT;
int driver;
int session;
int compiler;
int world;
char* m_id;
int props;
int peak;
int i;
int node;
int vec;
int root;
int j;
int child;
int field;
int _ex0;
int zeros;
int ticks;
int consecutive_non_zero_ticks;
int total_non_zero_pulled;
int tick;
int _ex1;
int packer;
int packet_bytes;
int packet_floats;
int audio_data;
int pulled_audio;

int iterable_n;
int* iterable;

double peak_val;
double rms_val;
double pulled_peak;
double pulled_rms;

char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
char* materials_nk[DRYGON_SLOT_CAP];
double materials_back[DRYGON_SLOT_CAP];
int materials_off[DRYGON_SLOT_CAP];
int materials_ln[DRYGON_SLOT_CAP];
int materials_buf[DRYGON_SLOT_CAP]; static int * materials = materials_buf;
static int materials_cap = DRYGON_SLOT_CAP;
int materials_n;
char* _nk[DRYGON_SLOT_CAP];
double _back[DRYGON_SLOT_CAP];
double _dysq0_buf[DRYGON_SLOT_CAP]; static double * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;

char* materials_k[DRYGON_SLOT_CAP];
char* materials_v[DRYGON_SLOT_CAP];
int materials_n;
int materials_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


int _dylit0[2];

double main(void) {
    printf("=== STARTING DSP PHYSICS MATH LOOP IN KERNEL ===\n");
    driver = HnswGeDriver.open();
    printf("%s\n", str_concat("Driver opened: handle=0x", drygon_itox((long)(driver.handle), 0)));
    session = driver.register_session();
    printf("%s\n", str_concat("Registered session: id=", itoa10(session.session_id)));
    _dysq0_n = drygon_lrep(_dysq0, ((int[]){0.1}), 1, 12);
    pyx_clear();
{
        compiler = AcousticCompiler();
        if (pyx_pendq()) goto _pyxL0;
        world = TriHNSWGraph("ping_test_world");
        if (pyx_pendq()) goto _pyxL0;
        { int _dtop = 0;
        materials_k[0] = "chrome";
        materials_off[0] = _dtop;
        materials_nk[_dtop + 0] = "tension";
        materials_back[_dtop + 0] = 1.2;
        materials_nk[_dtop + 1] = "gauge";
        materials_back[_dtop + 1] = 0.8;
        materials_nk[_dtop + 2] = "string_0_modifier";
        materials_back[_dtop + 2] = 0.5;
        materials_ln[0] = 3;
        _dtop = _dtop + 3;
        materials_k[1] = "obsidian";
        materials_off[1] = _dtop;
        materials_nk[_dtop + 0] = "tension";
        materials_back[_dtop + 0] = 0.7;
        materials_nk[_dtop + 1] = "gauge";
        materials_back[_dtop + 1] = 1.5;
        materials_nk[_dtop + 2] = "string_6_modifier";
        materials_back[_dtop + 2] = (- 0.2);
        materials_ln[1] = 3;
        _dtop = _dtop + 3;
        materials_n = 2; }
        if (pyx_pendq()) goto _pyxL0;
        {
            char* m_id;
            char* props;
                        int _dyi1 = 0;
            while (_dyi1 < materials_n) {
                m_id = materials_k[_dyi1];
                int _ddo1 = materials_off[_dyi1];
                props_n = materials_ln[_dyi1];
                int _ddj1 = 0;
                while (_ddj1 < props_n) { props_k[_ddj1] = materials_nk[_ddo1 + _ddj1]; props_v[_ddj1] = materials_back[_ddo1 + _ddj1]; _ddj1 = _ddj1 + 1; }
                peak = ((drygon_streq(m_id, "chrome")) ? (_dysq0) : (NULL));
                compiler.generate_material_matrix(m_id, props);
                _dyi1 = _dyi1 + 1;
            }
        }
        if (pyx_pendq()) goto _pyxL0;
        for (i = (0 - 1); ((i + 1) < 8); i = i) {
            i = i + 1;
            m_id = (((drygon_mod(i, 2) == 0)) ? ("chrome") : ("obsidian"));
            node = world.add_node(str_concat("node_", itoa10(i)));
            node.material_id = m_id;
            vec = compiler.compile_asset(NULL, ((char*)(materials[(m_id) < 0 ? materials_n + (m_id) : (m_id)])));
            node.update_resonance(vec[0]);
        }
        if (pyx_pendq()) goto _pyxL0;
        root = world.add_node("fractal_root");
        if (pyx_pendq()) goto _pyxL0;
        root.material_id = "chrome";
        if (pyx_pendq()) goto _pyxL0;
        root.sub_graph = TriHNSWGraph("sub_cluster");
        if (pyx_pendq()) goto _pyxL0;
        for (j = (0 - 1); ((j + 1) < 3); j = j) {
            j = j + 1;
            child = root.sub_graph.add_node(str_concat("child_", itoa10(j)));
            child.material_id = "obsidian";
            child.update_resonance(compiler.compile_asset(NULL, ((char*)(materials[("obsidian") < 0 ? materials_n + ("obsidian") : ("obsidian")])))[0]);
        }
        if (pyx_pendq()) goto _pyxL0;
        field = ResonanceField("physics_dsp_shard");
        if (pyx_pendq()) goto _pyxL0;
        _ex0 = world.nodes.values();
        if (pyx_pendq()) goto _pyxL0;
        field.sync_nodes(_ex0);
        if (pyx_pendq()) goto _pyxL0;
        printf("Priming driver with zero buffer...\n");
        if (pyx_pendq()) goto _pyxL0;
        _dylit0[0] = 1024;
        _dylit0[1] = 2;
        zeros = cygemm.snumblits.zeros(((int[]){1024, 2}));
        if (pyx_pendq()) goto _pyxL0;
        session.push(zeros);
        if (pyx_pendq()) goto _pyxL0;
        ticks = 100;
        if (pyx_pendq()) goto _pyxL0;
        consecutive_non_zero_ticks = 0;
        if (pyx_pendq()) goto _pyxL0;
        total_non_zero_pulled = 0;
        if (pyx_pendq()) goto _pyxL0;
        peak_val = 0.0;
        if (pyx_pendq()) goto _pyxL0;
        rms_val = 0.0;
        if (pyx_pendq()) goto _pyxL0;
        printf("%s\n", str_concat(str_concat("Running ", itoa10(ticks)), " ticks of superposition..."));
        if (pyx_pendq()) goto _pyxL0;
        for (tick = (0 - 1); ((tick + 1) < ticks); tick = tick) {
            tick = tick + 1;
            _ex1 = world.nodes.values();
            field.apply_superposition(compiler, _ex1);
            packer = ccp.native_asio.create_packer();
            packet_bytes = packer.pack(field.current_field);
            packet_floats = cygemm.snumblits.frombuffer(packet_bytes);
            if ((drygon_mod(drygon_bytes_len(packet_floats), 2) != 0)) {
                packet_floats = cygemm.snumblits.append(packet_floats, 0.0);
            }
            audio_data = packet_floats.reshape((- 1), 2);
            session.push(audio_data);
            pulled_audio = session.pull(audio_data.shape[0]);
            pulled_peak = (double)(cygemm.snumblits.max(cygemm.snumblits.abs(pulled_audio)));
            pulled_rms = (double)(cygemm.snumblits.sqrt(cygemm.snumblits.mean(drygon_pow(pulled_audio, 2))));
            if ((pulled_peak > 0)) {
                consecutive_non_zero_ticks += 1;
                total_non_zero_pulled += 1;
                if ((pulled_peak > peak_val)) {
                    peak_val = pulled_peak;
                }
                rms_val = pulled_rms;
            }
            else {
                consecutive_non_zero_ticks = 0;
            }
        }
        if (pyx_pendq()) goto _pyxL0;
        printf("--------------------------------------------------\n");
        if (pyx_pendq()) goto _pyxL0;
        if ((total_non_zero_pulled == ticks)) {
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("DSP LIVE: ", itoa10(ticks)), " ticks, peak="), drygon_ftoa_prec(drygon_dbits(peak_val), 6)), ", capture_rms="), drygon_ftoa_prec(drygon_dbits(rms_val), 6)));
        }
        else {
            printf("%s\n", str_concat(str_concat(str_concat(str_concat(str_concat("FAILED: Only ", itoa10(total_non_zero_pulled)), "/"), itoa10(ticks)), " ticks were non-zero. Consecutive="), itoa10(consecutive_non_zero_ticks)));
            sys_exit(1);
        }
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
{
        driver.close();
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    {materials = materials_buf; }
    {_dysq0 = _dysq0_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'cygemm'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    HNSW_GE_ROOT = drygon_path_parent(drygon_path_normalize(drygon_path_join(drygon_fs_getcwd(), __file__)));
    sys_path.append(HNSW_GE_ROOT);
    sys_path.append(drygon_path_join(HNSW_GE_ROOT, "temp_run"));
    /* import */
    /* import */
    /* import */
    /* import */
    py_raise_str("ImportError", "No module named 'ccp'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    if (drygon_streq(__name__, "__main__")) {
        main();
    }
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
