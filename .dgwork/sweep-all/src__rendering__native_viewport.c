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

int compileProgram(void) { return 0; }
int compileShader(void) { return 0; }
int ResonanceField(void) { return 0; }
int TriHNSWGraph(void) { return 0; }
int HolographicRenderer(void) { return 0; }
char* VERTEX_SHADER;
char* FRAGMENT_SHADER;
int voxels;
int c;
int _NativeViewport_update_vram__vertex_data;
int _NativeViewport_update_vram__stride;
int fx;
int fy;
int fz;
int eye;
int f_vec;
int up;
int s_vec;
int s_vec_norm;
int u_vec;
int projection;
int center;
int view;
int model;
int heat;
int r;
int i;
char* char;
int pixels;
int px;
int py;
int _NativeViewport_draw_dsp_tex_vertex_data;
int _NativeViewport_draw_dsp_tex_stride;
int ident;

int iterable_n;
int* iterable;

double xoffset;
double yoffset;
double sensitivity;
double front_x;
double front_y;
double front_z;
double _NativeViewport_mouse_callba_mag;
double camera_speed;
double _NativeViewport_process_inpu_mag;
double rx;
double ry;
double rz;
double current_frame;
double fov;
double aspect;
double near;
double far;
double f;
double char_spacing;
double jitter_x;
double jitter_y;
double g;
double b;
double vx;
double vy;
double vz;

int _NativeViewport_update_vram__data_buf[DRYGON_SLOT_CAP]; static int * _NativeViewport_update_vram__data = _NativeViewport_update_vram__data_buf;
static int _NativeViewport_update_vram__data_cap = DRYGON_SLOT_CAP;
int _NativeViewport_update_vram__data_n;
int _NativeViewport_draw_dsp_tex_data_buf[DRYGON_SLOT_CAP]; static int * _NativeViewport_draw_dsp_tex_data = _NativeViewport_draw_dsp_tex_data_buf;
static int _NativeViewport_draw_dsp_tex_data_cap = DRYGON_SLOT_CAP;
int _NativeViewport_draw_dsp_tex_data_n;
double _dycp0_buf[DRYGON_SLOT_CAP]; static double * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* font_map_k[DRYGON_SLOT_CAP];
char* font_map_v[DRYGON_SLOT_CAP];
int font_map_n;
int font_map_kk[DRYGON_SLOT_CAP];
char* v_k[DRYGON_SLOT_CAP];
int v_v[DRYGON_SLOT_CAP];
int v_n;
int v_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];
int _dycp0_k[DRYGON_SLOT_CAP];
double _dycp0_v[DRYGON_SLOT_CAP];
int _dycp0_n;
int _dycp0_kk[DRYGON_SLOT_CAP];
int projection_k[DRYGON_SLOT_CAP];
double projection_v[DRYGON_SLOT_CAP];
int projection_n;
int projection_kk[DRYGON_SLOT_CAP];


int _dylit0[2];
double _dylit1[3];
double _dylit2[3];
int _dylit3[1];
double _dylit4[3];
double _dylit5[3];

static int NativeViewport_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct NativeViewport {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int width;
    int height;
    char* title;
    int window;
    int shader;
    int vao;
    int vbo;
    double camera_pos[64];
    int camera_pos_n;
    double camera_front[64];
    int camera_front_n;
    double camera_up[64];
    int camera_up_n;
    double yaw;
    double pitch;
    double last_x;
    double last_y;
    int first_mouse;
    char* keys_k[DRYGON_SLOT_CAP];
    int keys_v[DRYGON_SLOT_CAP];
    int keys_n;
    double delta_time;
    double last_frame;
    int text_vao;
    int text_vbo;
} NativeViewport;
static NativeViewport _gcs0;
static NativeViewport _gct0;
static NativeViewport* _gt10(NativeViewport v) { _gcs0 = v; return &_gcs0; }
static NativeViewport* _gt20(NativeViewport v) { _gct0 = v; return &_gct0; }
static void NativeViewport___init__(NativeViewport* self, int width, int height, char* title) {
    self->width = width;
    self->height = height;
    self->title = title;
    self->window = NULL;
    self->shader = NULL;
    self->vao = NULL;
    self->vbo = NULL;
        self->camera_pos_n = 0;
    self->camera_pos[self->camera_pos_n] = 0.0;
    self->camera_pos_n = self->camera_pos_n + 1;
    self->camera_pos[self->camera_pos_n] = 15.0;
    self->camera_pos_n = self->camera_pos_n + 1;
    self->camera_pos[self->camera_pos_n] = 35.0;
    self->camera_pos_n = self->camera_pos_n + 1;
        self->camera_front_n = 0;
    self->camera_front[self->camera_front_n] = 0.0;
    self->camera_front_n = self->camera_front_n + 1;
    self->camera_front[self->camera_front_n] = (- 0.3);
    self->camera_front_n = self->camera_front_n + 1;
    self->camera_front[self->camera_front_n] = (- 1.0);
    self->camera_front_n = self->camera_front_n + 1;
        self->camera_up_n = 0;
    self->camera_up[self->camera_up_n] = 0.0;
    self->camera_up_n = self->camera_up_n + 1;
    self->camera_up[self->camera_up_n] = 1.0;
    self->camera_up_n = self->camera_up_n + 1;
    self->camera_up[self->camera_up_n] = 0.0;
    self->camera_up_n = self->camera_up_n + 1;
    self->yaw = (- 90.0);
    self->pitch = (- 15.0);
    self->last_x = drygon_pdiv((double)(width), (double)(2.0));
    self->last_y = drygon_pdiv((double)(height), (double)(2.0));
    self->first_mouse = 1;
        self->keys_n = 0;
    self->delta_time = 0.0;
    self->last_frame = 0.0;
    self->text_vao = NULL;
    self->text_vbo = NULL;
}
static void NativeViewport_init_engine(NativeViewport* self) {
    if ((!glfw.init())) {
        pyx_setargs(); pyx_setargsn();
        pyx_addarg("GLFW initialization failed. Unable to hook hardware graphics pipeline.");
        py_raise_str("Exception", "GLFW initialization failed. Unable to hook hardware graphics pipeline.");
    }
    glfw.window_hint(glfw.CONTEXT_VERSION_MAJOR, 3);
    glfw.window_hint(glfw.CONTEXT_VERSION_MINOR, 3);
    glfw.window_hint(glfw.OPENGL_PROFILE, glfw.OPENGL_CORE_PROFILE);
    self->window = glfw.create_window(self->width, self->height, self->title, NULL, NULL);
    if ((!self->window)) {
        glfw.terminate();
        pyx_setargs(); pyx_setargsn();
        pyx_addarg("Failed to open GPU Window.");
        py_raise_str("Exception", "Failed to open GPU Window.");
    }
    glfw.make_context_current(self->window);
    glfw.set_cursor_pos_callback(self->window, self->mouse_callback);
    glfw.set_key_callback(self->window, self->key_callback);
    glfw.set_input_mode(self->window, glfw.CURSOR, glfw.CURSOR_DISABLED);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    self->shader = compileProgram(compileShader(VERTEX_SHADER, GL_VERTEX_SHADER), compileShader(FRAGMENT_SHADER, GL_FRAGMENT_SHADER));
    self->vao = glGenVertexArrays(1);
    self->vbo = glGenBuffers(1);
    self->text_vao = glGenVertexArrays(1);
    self->text_vbo = glGenBuffers(1);
}
static int NativeViewport_update_vram_buffer(NativeViewport* self, int renderer, int field, int world) {
    "Packs and streams the physical ResonanceField values into the GPU Memory Block.";
    voxels = renderer.render_frame_legacy(field, world);
    if ((!voxels)) {
        return 0;
    }
        _NativeViewport_update_vram__data_n = 0;
    {
        int v;
        int _dyi1 = 0;
        while (_dyi1 < voxels_n) {
            v = voxels[_dyi1];
            _NativeViewport_update_vram__data.extend(drygon_dgeta_is(v_k, v_v, v_n, "pos"));
                                    _dycp0_n = 0;
            {
                int c;
                int _dyi2 = 0;
                while (_dyi2 < 0) {
                    c = drygon_dgeta_is(v_k, v_v, v_n, "color")[_dyi2];
                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = drygon_pdiv((double)(c), (double)(255.0));
                    _dycp0_n = (_dycp0_n + 1);
                    _dyi2 = _dyi2 + 1;
                }
            }
            { int _xk1 = 0; while (_xk1 < _dycp0_n) { if (_NativeViewport_update_vram__data_n >= _NativeViewport_update_vram__data_cap) { _NativeViewport_update_vram__data = (void*)drygon_slot_grow((void*)_NativeViewport_update_vram__data, &_NativeViewport_update_vram__data_cap, _NativeViewport_update_vram__data_n + 1, (int)sizeof(*_NativeViewport_update_vram__data)); }
            _NativeViewport_update_vram__data[_NativeViewport_update_vram__data_n] = _dycp0[_xk1]; _NativeViewport_update_vram__data_n = _NativeViewport_update_vram__data_n + 1; _xk1 = _xk1 + 1; } }
            ;
            if (_NativeViewport_update_vram__data_n >= _NativeViewport_update_vram__data_cap) { _NativeViewport_update_vram__data = (void*)drygon_slot_grow((void*)_NativeViewport_update_vram__data, &_NativeViewport_update_vram__data_cap, _NativeViewport_update_vram__data_n + 1, (int)sizeof(*_NativeViewport_update_vram__data)); }
            _NativeViewport_update_vram__data[_NativeViewport_update_vram__data_n] = drygon_dgeta_is(v_k, v_v, v_n, "intensity");
            _NativeViewport_update_vram__data_n = _NativeViewport_update_vram__data_n + 1;
            _dyi1 = _dyi1 + 1;
        }
    }
    _NativeViewport_update_vram__vertex_data = (ctypes.c_float * _NativeViewport_update_vram__data_n)();
    glBindVertexArray(self->vao);
    glBindBuffer(GL_ARRAY_BUFFER, self->vbo);
    glBufferData(GL_ARRAY_BUFFER, ctypes.sizeof(_NativeViewport_update_vram__vertex_data), _NativeViewport_update_vram__vertex_data, GL_DYNAMIC_DRAW);
    _NativeViewport_update_vram__stride = ((long long)(7) * (long long)(4));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, _NativeViewport_update_vram__stride, ctypes.c_void_p(0));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, _NativeViewport_update_vram__stride, ctypes.c_void_p(12));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, _NativeViewport_update_vram__stride, ctypes.c_void_p(24));
    glEnableVertexAttribArray(2);
    return drygon_bytes_len(voxels);
}
static void NativeViewport_mouse_callback(NativeViewport* self, int window, int xpos, int ypos) {
    if (self->first_mouse) {
        self->last_x = xpos;
        self->last_y = ypos;
        self->first_mouse = 0;
    }
    xoffset = (xpos - self->last_x);
    yoffset = (self->last_y - ypos);
    self->last_x = xpos;
    self->last_y = ypos;
    sensitivity = 0.1;
    xoffset *= sensitivity;
    yoffset *= sensitivity;
    self->yaw += xoffset;
    self->pitch += yoffset;
    if ((self->pitch > 89.0)) {
        self->pitch = 89.0;
    }
    if ((self->pitch < (- 89.0))) {
        self->pitch = (- 89.0);
    }
    /* import */
    front_x = (drygon_m_cos(drygon_m_radians(self->yaw)) * drygon_m_cos(drygon_m_radians(self->pitch)));
    front_y = drygon_m_sin(drygon_m_radians(self->pitch));
    front_z = (drygon_m_sin(drygon_m_radians(self->yaw)) * drygon_m_cos(drygon_m_radians(self->pitch)));
    _NativeViewport_mouse_callba_mag = drygon_m_sqrt(((drygon_powf(front_x, 2) + drygon_powf(front_y, 2)) + drygon_powf(front_z, 2)));
        self->camera_front_n = 0;
    self->camera_front[self->camera_front_n] = drygon_pdiv((double)(front_x), (double)(_NativeViewport_mouse_callba_mag));
    self->camera_front_n = self->camera_front_n + 1;
    self->camera_front[self->camera_front_n] = drygon_pdiv((double)(front_y), (double)(_NativeViewport_mouse_callba_mag));
    self->camera_front_n = self->camera_front_n + 1;
    self->camera_front[self->camera_front_n] = drygon_pdiv((double)(front_z), (double)(_NativeViewport_mouse_callba_mag));
    self->camera_front_n = self->camera_front_n + 1;
}
static void NativeViewport_key_callback(NativeViewport* self, int window, int key, int scancode, int action, int mods) {
    if ((((key == glfw.KEY_ESCAPE)) ? ((action == glfw.PRESS)) : ((key == glfw.KEY_ESCAPE)))) {
        glfw.set_window_should_close(window, 1);
    }
    if ((action == glfw.PRESS)) {
        self->keys_n = drygon_dset_is(self->keys_k, self->keys_v, self->keys_n, key, 1);
    }
    else {
        if ((action == glfw.RELEASE)) {
            self->keys_n = drygon_dset_is(self->keys_k, self->keys_v, self->keys_n, key, 0);
        }
    }
}
static void NativeViewport_process_input(NativeViewport* self) {
    camera_speed = (25.0 * self->delta_time);
    /* import */
    long long* _tup2 = (long long*)(self->camera_front);
    fx = _tup2[0];
    fy = _tup2[1];
    fz = _tup2[2];
    if (self->keys.get(glfw.KEY_W)) {
        self->camera_pos[0] += (fx * camera_speed);
        self->camera_pos[1] += (fy * camera_speed);
        self->camera_pos[2] += (fz * camera_speed);
    }
    if (self->keys.get(glfw.KEY_S)) {
        self->camera_pos[0] -= (fx * camera_speed);
        self->camera_pos[1] -= (fy * camera_speed);
        self->camera_pos[2] -= (fz * camera_speed);
    }
    if (((self->keys.get(glfw.KEY_A)) ? (self->keys.get(glfw.KEY_A)) : (self->keys.get(glfw.KEY_D)))) {
        rx = ((fy * self->camera_up[2]) - (fz * self->camera_up[1]));
        ry = ((fz * self->camera_up[0]) - (fx * self->camera_up[2]));
        rz = ((fx * self->camera_up[1]) - (fy * self->camera_up[0]));
        _NativeViewport_process_inpu_mag = drygon_m_sqrt(((drygon_pow(rx, 2) + drygon_pow(ry, 2)) + drygon_pow(rz, 2)));
                double _sw3 = drygon_pdiv((double)(rx), (double)(_NativeViewport_process_inpu_mag));
        double _sw4 = drygon_pdiv((double)(ry), (double)(_NativeViewport_process_inpu_mag));
        double _sw5 = drygon_pdiv((double)(rz), (double)(_NativeViewport_process_inpu_mag));
rx = _sw3;
        ry = _sw4;
        rz = _sw5;
        if (self->keys.get(glfw.KEY_A)) {
            self->camera_pos[0] -= (rx * camera_speed);
            self->camera_pos[1] -= (ry * camera_speed);
            self->camera_pos[2] -= (rz * camera_speed);
        }
        if (self->keys.get(glfw.KEY_D)) {
            self->camera_pos[0] += (rx * camera_speed);
            self->camera_pos[1] += (ry * camera_speed);
            self->camera_pos[2] += (rz * camera_speed);
        }
    }
}
static void NativeViewport_draw_frame(NativeViewport* self, int num_points) {
    /* import */
    current_frame = drygon_time_wall();
    self->delta_time = (current_frame - self->last_frame);
    self->last_frame = current_frame;
    NativeViewport_process_input(self);
    "Executes a single hardware frame draw call.";
    if ((num_points == 0)) {
        glfw.swap_buffers(self->window);
        glfw.poll_events();
        return;
    }
    glClearColor(0.02, 0.02, 0.04, 1.0);
    glClear((GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));
    glUseProgram(self->shader);
    py_raise_str("ImportError", "No module named 'ccp'");
    eye = cygemm.snumblits.array(self->camera_pos);
    f_vec = cygemm.snumblits.array(self->camera_front);
    up = cygemm.snumblits.array(self->camera_up);
    s_vec = cygemm.snumblits.cross(f_vec, up);
    s_vec_norm = cygemm.snumblits.linalg.norm(s_vec);
    if ((s_vec_norm > 0)) {
        s_vec /= s_vec_norm;
    }
    u_vec = cygemm.snumblits.cross(s_vec, f_vec);
    fov = drygon_m_radians(45.0);
    aspect = drygon_pdiv((double)(self->width), (double)(self->height));
    near = 0.1;
    far = 100.0;
    f = drygon_pdiv((double)(1.0), (double)(drygon_m_tan(drygon_pdiv((double)(fov), (double)(2.0)))));
    _dylit0[0] = 4;
    _dylit0[1] = 4;
    projection = cygemm.snumblits.zeros(((int[]){4, 4}));
    projection[drygon_igv(0, 0, 2)] = drygon_pdiv((double)(f), (double)(aspect));
    projection[drygon_igv(1, 1, 2)] = f;
    projection[drygon_igv(2, 2, 2)] = drygon_pdiv((double)((far + near)), (double)((near - far)));
    projection[drygon_igv(2, 3, 2)] = (- 1.0);
    projection[drygon_igv(3, 2, 2)] = drygon_pdiv((double)(((2.0 * far) * near)), (double)((near - far)));
    _dylit1[0] = 0.0;
    _dylit1[1] = 10.0;
    _dylit1[2] = 0.0;
    center = cygemm.snumblits.array(((int[]){0.0, 10.0, 0.0}));
    _dylit2[0] = 0.0;
    _dylit2[1] = 1.0;
    _dylit2[2] = 0.0;
    up = cygemm.snumblits.array(((int[]){0.0, 1.0, 0.0}));
    f_vec = (center - eye);
    f_vec /= cygemm.snumblits.linalg.norm(f_vec);
    s_vec = cygemm.snumblits.cross(f_vec, up);
    s_vec /= cygemm.snumblits.linalg.norm(s_vec);
    u_vec = cygemm.snumblits.cross(s_vec, f_vec);
    view = cygemm.snumblits.identity(4);
    view[drygon_igv(0, 0, 2)] = s_vec;
    view[drygon_igv(1, 0, 2)] = u_vec;
    view[drygon_igv(2, 0, 2)] = (- f_vec);
    view[drygon_igv(0, 3, 2)] = (- cygemm.snumblits.dot(s_vec, eye));
    view[drygon_igv(1, 3, 2)] = (- cygemm.snumblits.dot(u_vec, eye));
    view[drygon_igv(2, 3, 2)] = cygemm.snumblits.dot(f_vec, eye);
    model = cygemm.snumblits.identity(4);
    glUniformMatrix4fv(glGetUniformLocation(self->shader, "projection"), 1, GL_FALSE, projection.T);
    glUniformMatrix4fv(glGetUniformLocation(self->shader, "view"), 1, GL_FALSE, view.T);
    glUniformMatrix4fv(glGetUniformLocation(self->shader, "model"), 1, GL_FALSE, model.T);
    glBindVertexArray(self->vao);
    glDrawArrays(GL_POINTS, 0, num_points);
}
static void NativeViewport_draw_dsp_text(NativeViewport* self, int text, int x_start, int y_start, int dsp_tension, int dsp_gauge) {
    "\n        Renders 2D text where the intensity and color is physically driven \n        by the hardware DSP tension and gauge metrics.\n        ";
    if ((!text)) {
        return;
    }
    font_map_k[0] = "A";
    font_map_v[0] = drygon_ilrepr(((int[]){((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){0, 1}), ((int[]){4, 1}), ((int[]){0, 2}), ((int[]){1, 2}), ((int[]){2, 2}), ((int[]){3, 2}), ((int[]){4, 2}), ((int[]){0, 3}), ((int[]){4, 3}), ((int[]){0, 4}), ((int[]){4, 4})}), 14);
    font_map_kk[0] = 0;
    font_map_k[1] = "T";
    font_map_v[1] = drygon_ilrepr(((int[]){((int[]){0, 4}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4}), ((int[]){4, 4}), ((int[]){2, 3}), ((int[]){2, 2}), ((int[]){2, 1}), ((int[]){2, 0})}), 9);
    font_map_kk[1] = 0;
    font_map_k[2] = "E";
    font_map_v[2] = drygon_ilrepr(((int[]){((int[]){0, 0}), ((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){4, 0}), ((int[]){0, 1}), ((int[]){0, 2}), ((int[]){1, 2}), ((int[]){2, 2}), ((int[]){0, 3}), ((int[]){0, 4}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4}), ((int[]){4, 4})}), 15);
    font_map_kk[2] = 0;
    font_map_k[3] = "S";
    font_map_v[3] = drygon_ilrepr(((int[]){((int[]){0, 0}), ((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){4, 0}), ((int[]){4, 1}), ((int[]){0, 2}), ((int[]){1, 2}), ((int[]){2, 2}), ((int[]){3, 2}), ((int[]){4, 2}), ((int[]){0, 3}), ((int[]){0, 4}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4}), ((int[]){4, 4})}), 17);
    font_map_kk[3] = 0;
    font_map_k[4] = "I";
    font_map_v[4] = drygon_ilrepr(((int[]){((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4}), ((int[]){2, 3}), ((int[]){2, 2}), ((int[]){2, 1}), ((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0})}), 9);
    font_map_kk[4] = 0;
    font_map_k[5] = "N";
    font_map_v[5] = drygon_ilrepr(((int[]){((int[]){0, 0}), ((int[]){0, 1}), ((int[]){0, 2}), ((int[]){0, 3}), ((int[]){0, 4}), ((int[]){1, 3}), ((int[]){2, 2}), ((int[]){3, 1}), ((int[]){4, 0}), ((int[]){4, 1}), ((int[]){4, 2}), ((int[]){4, 3}), ((int[]){4, 4})}), 13);
    font_map_kk[5] = 0;
    font_map_k[6] = "O";
    font_map_v[6] = drygon_ilrepr(((int[]){((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){0, 1}), ((int[]){4, 1}), ((int[]){0, 2}), ((int[]){4, 2}), ((int[]){0, 3}), ((int[]){4, 3}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4})}), 12);
    font_map_kk[6] = 0;
    font_map_k[7] = "D";
    font_map_v[7] = drygon_ilrepr(((int[]){((int[]){0, 0}), ((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){0, 1}), ((int[]){4, 1}), ((int[]){0, 2}), ((int[]){4, 2}), ((int[]){0, 3}), ((int[]){4, 3}), ((int[]){0, 4}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4})}), 14);
    font_map_kk[7] = 0;
    font_map_k[8] = "P";
    font_map_v[8] = drygon_ilrepr(((int[]){((int[]){0, 0}), ((int[]){0, 1}), ((int[]){0, 2}), ((int[]){0, 3}), ((int[]){0, 4}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4}), ((int[]){4, 3}), ((int[]){1, 2}), ((int[]){2, 2}), ((int[]){3, 2})}), 12);
    font_map_kk[8] = 0;
    font_map_k[9] = "-";
    font_map_v[9] = drygon_ilrepr(((int[]){((int[]){1, 2}), ((int[]){2, 2}), ((int[]){3, 2})}), 3);
    font_map_kk[9] = 0;
    font_map_k[10] = "1";
    font_map_v[10] = drygon_ilrepr(((int[]){((int[]){2, 0}), ((int[]){2, 1}), ((int[]){2, 2}), ((int[]){2, 3}), ((int[]){1, 3}), ((int[]){2, 4})}), 6);
    font_map_kk[10] = 0;
    font_map_k[11] = "5";
    font_map_v[11] = drygon_ilrepr(((int[]){((int[]){0, 4}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4}), ((int[]){4, 4}), ((int[]){0, 3}), ((int[]){0, 2}), ((int[]){1, 2}), ((int[]){2, 2}), ((int[]){3, 2}), ((int[]){4, 2}), ((int[]){4, 1}), ((int[]){0, 0}), ((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){4, 0})}), 17);
    font_map_kk[11] = 0;
    font_map_k[12] = "0";
    font_map_v[12] = drygon_ilrepr(((int[]){((int[]){1, 0}), ((int[]){2, 0}), ((int[]){3, 0}), ((int[]){0, 1}), ((int[]){4, 1}), ((int[]){3, 1}), ((int[]){0, 2}), ((int[]){4, 2}), ((int[]){2, 2}), ((int[]){0, 3}), ((int[]){4, 3}), ((int[]){1, 3}), ((int[]){1, 4}), ((int[]){2, 4}), ((int[]){3, 4})}), 15);
    font_map_kk[12] = 0;
    font_map_k[13] = ".";
    font_map_v[13] = drygon_ilrepr(((int[]){((int[]){2, 0})}), 1);
    font_map_kk[13] = 0;
    font_map_n = 14;
        _NativeViewport_draw_dsp_tex_data_n = 0;
    char_spacing = 0.05;
    jitter_x = ((drygon_m_sin((drygon_time_wall() * dsp_gauge)) * 0.01) * drygon_pdiv((double)(dsp_tension), (double)(150.0)));
    jitter_y = ((drygon_m_cos((drygon_time_wall() * dsp_gauge)) * 0.01) * drygon_pdiv((double)(dsp_tension), (double)(150.0)));
    heat = ((1.0 < ((0.0 > drygon_pdiv((double)(dsp_tension), (double)(150.0))) ? 0.0 : drygon_pdiv((double)(dsp_tension), (double)(150.0)))) ? 1.0 : ((0.0 > drygon_pdiv((double)(dsp_tension), (double)(150.0))) ? 0.0 : drygon_pdiv((double)(dsp_tension), (double)(150.0))));
    r = heat;
    g = (0.5 * (1.0 - heat));
    b = (1.0 - heat);
    {
        char* _dyst3 = text.upper();
        char* char;
        int i;
        int _dyi3 = 0;
        while (_dyst3[_dyi3] != 0) {
            i = _dyi3;
            char = drygon_substr(_dyst3, _dyi3, _dyi3 + 1);
            pixels = (drygon_dhas_s(font_map_k, font_map_n, char) ? drygon_dget_ss(font_map_k, font_map_v, font_map_n, char) : ((int[]){0}));
            {
                char* px;
                char* py;
                                int _dyi4 = 0;
                while (_dyi4 < pixels_n) {
                    TUPLE = pixels[_dyi4];
                    vx = (((x_start + (i * char_spacing)) + (px * 0.008)) + jitter_x);
                    vy = ((y_start - (py * 0.012)) + jitter_y);
                    vz = 0.0;
                    _dylit4[0] = vx;
                    _dylit4[1] = vy;
                    _dylit4[2] = vz;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = vx;
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = vy;
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = vz;
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    _dylit5[0] = r;
                    _dylit5[1] = g;
                    _dylit5[2] = b;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = r;
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = g;
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = b;
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    if (_NativeViewport_draw_dsp_tex_data_n >= _NativeViewport_draw_dsp_tex_data_cap) { _NativeViewport_draw_dsp_tex_data = (void*)drygon_slot_grow((void*)_NativeViewport_draw_dsp_tex_data, &_NativeViewport_draw_dsp_tex_data_cap, _NativeViewport_draw_dsp_tex_data_n + 1, (int)sizeof(*_NativeViewport_draw_dsp_tex_data)); }
                    _NativeViewport_draw_dsp_tex_data[_NativeViewport_draw_dsp_tex_data_n] = (1.0 + (heat * 2.0));
                    _NativeViewport_draw_dsp_tex_data_n = _NativeViewport_draw_dsp_tex_data_n + 1;
                    _dyi4 = _dyi4 + 1;
                }
            }
            _dyi3 = _dyi3 + 1;
        }
    }
    if ((!(_NativeViewport_draw_dsp_tex_data_n != 0))) {
        return;
    }
    _NativeViewport_draw_dsp_tex_vertex_data = (ctypes.c_float * _NativeViewport_draw_dsp_tex_data_n)();
    glBindVertexArray(self->text_vao);
    glBindBuffer(GL_ARRAY_BUFFER, self->text_vbo);
    glBufferData(GL_ARRAY_BUFFER, ctypes.sizeof(_NativeViewport_draw_dsp_tex_vertex_data), _NativeViewport_draw_dsp_tex_vertex_data, GL_DYNAMIC_DRAW);
    _NativeViewport_draw_dsp_tex_stride = ((long long)(7) * (long long)(4));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, _NativeViewport_draw_dsp_tex_stride, ctypes.c_void_p(0));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, _NativeViewport_draw_dsp_tex_stride, ctypes.c_void_p(12));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, _NativeViewport_draw_dsp_tex_stride, ctypes.c_void_p(24));
    glEnableVertexAttribArray(2);
    py_raise_str("ImportError", "No module named 'ccp'");
    ident = cygemm.snumblits.identity(4);
    glUseProgram(self->shader);
    glUniformMatrix4fv(glGetUniformLocation(self->shader, "projection"), 1, GL_FALSE, ident.T);
    glUniformMatrix4fv(glGetUniformLocation(self->shader, "view"), 1, GL_FALSE, ident.T);
    glUniformMatrix4fv(glGetUniformLocation(self->shader, "model"), 1, GL_FALSE, ident.T);
    glDrawArrays(GL_POINTS, 0, drygon_floordiv(_NativeViewport_draw_dsp_tex_data_n, 7));
}
static void NativeViewport_present(NativeViewport* self) {
    glfw.swap_buffers(self->window);
    glfw.poll_events();
}
static int NativeViewport_should_close(NativeViewport* self) {
    return glfw.window_should_close(self->window);
}
static void NativeViewport_close(NativeViewport* self) {
    glfw.terminate();
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {_NativeViewport_update_vram__data = _NativeViewport_update_vram__data_buf; }
    {_NativeViewport_draw_dsp_tex_data = _NativeViewport_draw_dsp_tex_data_buf; }
    {_dycp0 = _dycp0_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    py_raise_str("ImportError", "No module named 'ctypes'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    /* import */
    /* import */
    pyx_clear();
{
        py_raise_str("ImportError", "No module named 'glfw'");
        if (pyx_pendq()) goto _pyxL0;
        /* import */
        if (pyx_pendq()) goto _pyxL0;
        /* import */
        if (pyx_pendq()) goto _pyxL0;
    }
    _pyxL0: ;
if (pyx_pendq() && (pyx_is("ImportError"))) {
pyx_clear();
{
        /* pass */
    }
}
    pyx_clear();
{
        /* import */
        if (pyx_pendq()) goto _pyxL1;
        /* import */
        if (pyx_pendq()) goto _pyxL1;
        /* import */
        if (pyx_pendq()) goto _pyxL1;
    }
    _pyxL1: ;
if (pyx_pendq() && (pyx_is("ImportError"))) {
pyx_clear();
{
        /* pass */
    }
}
    VERTEX_SHADER = "\n#version 330 core\nlayout (location = 0) in vec3 aPos;\nlayout (location = 1) in vec3 aColor;\nlayout (location = 2) in float aIntensity;\n\nout vec3 ourColor;\nout float ourIntensity;\n\nuniform mat4 model;\nuniform mat4 view;\nuniform mat4 projection;\n\nvoid main()\n{\n    gl_Position = projection * view * model * vec4(aPos, 1.0);\n    gl_PointSize = max(5.0, aIntensity * 25.0);\n    ourColor = aColor;\n    ourIntensity = aIntensity;\n}\n";
    FRAGMENT_SHADER = "\n#version 330 core\nin vec3 ourColor;\nin float ourIntensity;\nout vec4 FragColor;\n\nvoid main()\n{\n    // Soft circular particle\n    vec2 circCoord = 2.0 * gl_PointCoord - 1.0;\n    float dist = dot(circCoord, circCoord);\n    if (dist > 1.0) {\n        discard;\n    }\n    // Radial glowing gradient\n    float alpha = ourIntensity * (1.0 - dist);\n    FragColor = vec4(ourColor, alpha);\n}\n";
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
