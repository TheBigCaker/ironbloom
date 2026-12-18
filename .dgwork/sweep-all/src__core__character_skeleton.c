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

int Dict(void) { return 0; }
int List(void) { return 0; }
int Optional(void) { return 0; }
int TriHNSWGraph(void) { return 0; }
int TriHNSWNode(void) { return 0; }
int ResonanceVector12(void) { return 0; }
char* bone;
int _CharacterSkeleton__build_sk_node;
char* bone_a;
char* bone_b;
char* m;
int _CharacterSkeleton__build_ti_node;
int res_vec;
int _CharacterSkeleton_apply_pos_node;

int iterable_n;
int* iterable;

char* bones_buf[DRYGON_SLOT_CAP]; static char* * bones = bones_buf;
static int bones_cap = DRYGON_SLOT_CAP;
int bones_n;
int joints_buf[DRYGON_SLOT_CAP]; static int * joints = joints_buf;
static int joints_cap = DRYGON_SLOT_CAP;
int joints_n;
char* joints_lx[DRYGON_SLOT_CAP];
int joints_k0[DRYGON_SLOT_CAP];
int joints_k1[DRYGON_SLOT_CAP];
char* joints_s0[DRYGON_SLOT_CAP];
char* joints_s1[DRYGON_SLOT_CAP];
char* muscles_buf[DRYGON_SLOT_CAP]; static char* * muscles = muscles_buf;
static int muscles_cap = DRYGON_SLOT_CAP;
int muscles_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;

char* pose_data_k[DRYGON_SLOT_CAP];
double pose_data_v[DRYGON_SLOT_CAP];
int pose_data_n;
int pose_data_kk[DRYGON_SLOT_CAP];
char* os_environ_k[DRYGON_SLOT_CAP];
char* os_environ_v[DRYGON_SLOT_CAP];
int os_environ_n;
int os_environ_kk[DRYGON_SLOT_CAP];
char* sys_modules_k[DRYGON_SLOT_CAP];
char* sys_modules_v[DRYGON_SLOT_CAP];
int sys_modules_n;
int sys_modules_kk[DRYGON_SLOT_CAP];


static int CharacterSkeleton_clsid = 100;
/* MCSCAN children=1 NOTFOUND */

/* class attribute globals */
typedef struct CharacterSkeleton {
    char* __dk[64];
    char* __dv[64];
    int __dn;
    int char_id;
    int graph;
} CharacterSkeleton;
static CharacterSkeleton _gcs0;
static CharacterSkeleton _gct0;
static CharacterSkeleton* _gt10(CharacterSkeleton v) { _gcs0 = v; return &_gcs0; }
static CharacterSkeleton* _gt20(CharacterSkeleton v) { _gct0 = v; return &_gct0; }
static void CharacterSkeleton___init__(CharacterSkeleton* self, char* char_id) {
    self->char_id = char_id;
    self->graph = TriHNSWGraph(str_concat("skeleton_", itoa10(char_id)));
    CharacterSkeleton__build_skeleton(self);
}
static void CharacterSkeleton__build_skeleton(CharacterSkeleton* self) {
    if (1 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 1, (int)sizeof(*bones)); }
    bones[0] = "pelvis";
    if (2 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 2, (int)sizeof(*bones)); }
    bones[1] = "spine_01";
    if (3 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 3, (int)sizeof(*bones)); }
    bones[2] = "spine_02";
    if (4 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 4, (int)sizeof(*bones)); }
    bones[3] = "spine_03";
    if (5 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 5, (int)sizeof(*bones)); }
    bones[4] = "neck";
    if (6 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 6, (int)sizeof(*bones)); }
    bones[5] = "head";
    if (7 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 7, (int)sizeof(*bones)); }
    bones[6] = "clavicle_l";
    if (8 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 8, (int)sizeof(*bones)); }
    bones[7] = "upperarm_l";
    if (9 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 9, (int)sizeof(*bones)); }
    bones[8] = "lowerarm_l";
    if (10 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 10, (int)sizeof(*bones)); }
    bones[9] = "hand_l";
    if (11 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 11, (int)sizeof(*bones)); }
    bones[10] = "clavicle_r";
    if (12 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 12, (int)sizeof(*bones)); }
    bones[11] = "upperarm_r";
    if (13 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 13, (int)sizeof(*bones)); }
    bones[12] = "lowerarm_r";
    if (14 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 14, (int)sizeof(*bones)); }
    bones[13] = "hand_r";
    if (15 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 15, (int)sizeof(*bones)); }
    bones[14] = "thigh_l";
    if (16 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 16, (int)sizeof(*bones)); }
    bones[15] = "calf_l";
    if (17 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 17, (int)sizeof(*bones)); }
    bones[16] = "foot_l";
    if (18 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 18, (int)sizeof(*bones)); }
    bones[17] = "thigh_r";
    if (19 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 19, (int)sizeof(*bones)); }
    bones[18] = "calf_r";
    if (20 > bones_cap) { bones = (void*)drygon_slot_grow((void*)bones, &bones_cap, 20, (int)sizeof(*bones)); }
    bones[19] = "foot_r";
    bones_n = 20;
    {
        char* bone;
        int _dyi1 = 0;
        while (_dyi1 < bones_n) {
            bone = bones[_dyi1];
            _CharacterSkeleton__build_sk_node = self->graph.add_node(bone);
            _CharacterSkeleton__build_sk_node.material_id = "bone_calcium";
            _CharacterSkeleton__build_sk_node.sub_graph = TriHNSWGraph(str_concat("tissue_", bone));
            CharacterSkeleton__build_tissue_subgraph(self, _CharacterSkeleton__build_sk_node.sub_graph);
            _dyi1 = _dyi1 + 1;
        }
    }
        joints[0] = 0;
    joints_lx[0] = "('pelvis', 'spine_01')";
    joints_s0[0] = "pelvis";
    joints_s1[0] = "spine_01";
    joints[1] = 0;
    joints_lx[1] = "('spine_01', 'spine_02')";
    joints_s0[1] = "spine_01";
    joints_s1[1] = "spine_02";
    joints[2] = 0;
    joints_lx[2] = "('spine_02', 'spine_03')";
    joints_s0[2] = "spine_02";
    joints_s1[2] = "spine_03";
    joints[3] = 0;
    joints_lx[3] = "('spine_03', 'neck')";
    joints_s0[3] = "spine_03";
    joints_s1[3] = "neck";
    joints[4] = 0;
    joints_lx[4] = "('neck', 'head')";
    joints_s0[4] = "neck";
    joints_s1[4] = "head";
    joints[5] = 0;
    joints_lx[5] = "('spine_03', 'clavicle_l')";
    joints_s0[5] = "spine_03";
    joints_s1[5] = "clavicle_l";
    joints[6] = 0;
    joints_lx[6] = "('clavicle_l', 'upperarm_l')";
    joints_s0[6] = "clavicle_l";
    joints_s1[6] = "upperarm_l";
    joints[7] = 0;
    joints_lx[7] = "('upperarm_l', 'lowerarm_l')";
    joints_s0[7] = "upperarm_l";
    joints_s1[7] = "lowerarm_l";
    joints[8] = 0;
    joints_lx[8] = "('lowerarm_l', 'hand_l')";
    joints_s0[8] = "lowerarm_l";
    joints_s1[8] = "hand_l";
    joints[9] = 0;
    joints_lx[9] = "('spine_03', 'clavicle_r')";
    joints_s0[9] = "spine_03";
    joints_s1[9] = "clavicle_r";
    joints[10] = 0;
    joints_lx[10] = "('clavicle_r', 'upperarm_r')";
    joints_s0[10] = "clavicle_r";
    joints_s1[10] = "upperarm_r";
    joints[11] = 0;
    joints_lx[11] = "('upperarm_r', 'lowerarm_r')";
    joints_s0[11] = "upperarm_r";
    joints_s1[11] = "lowerarm_r";
    joints[12] = 0;
    joints_lx[12] = "('lowerarm_r', 'hand_r')";
    joints_s0[12] = "lowerarm_r";
    joints_s1[12] = "hand_r";
    joints[13] = 0;
    joints_lx[13] = "('pelvis', 'thigh_l')";
    joints_s0[13] = "pelvis";
    joints_s1[13] = "thigh_l";
    joints[14] = 0;
    joints_lx[14] = "('thigh_l', 'calf_l')";
    joints_s0[14] = "thigh_l";
    joints_s1[14] = "calf_l";
    joints[15] = 0;
    joints_lx[15] = "('calf_l', 'foot_l')";
    joints_s0[15] = "calf_l";
    joints_s1[15] = "foot_l";
    joints[16] = 0;
    joints_lx[16] = "('pelvis', 'thigh_r')";
    joints_s0[16] = "pelvis";
    joints_s1[16] = "thigh_r";
    joints[17] = 0;
    joints_lx[17] = "('thigh_r', 'calf_r')";
    joints_s0[17] = "thigh_r";
    joints_s1[17] = "calf_r";
    joints[18] = 0;
    joints_lx[18] = "('calf_r', 'foot_r')";
    joints_s0[18] = "calf_r";
    joints_s1[18] = "foot_r";
    joints_n = 19;
    {
        char* bone_a = 0;
        char* bone_b = 0;
        char* bone_a;
        char* bone_b;
                int _dyi2 = 0;
        while (_dyi2 < joints_n) {
            bone_a = joints_s0[_dyi2];
            bone_b = joints_s1[_dyi2];
            self->graph.link(bone_a, bone_b);
            _dyi2 = _dyi2 + 1;
        }
    }
}
static void CharacterSkeleton__build_tissue_subgraph(CharacterSkeleton* self, long tissue_graph) {
    "\n        Populates the fractal sub-graph of a bone with muscle and tissue nodes.\n        These nodes act as acoustic/tension modifiers on the parent bone.\n        ";
    if (1 > muscles_cap) { muscles = (void*)drygon_slot_grow((void*)muscles, &muscles_cap, 1, (int)sizeof(*muscles)); }
    muscles[0] = "muscle_flexor";
    if (2 > muscles_cap) { muscles = (void*)drygon_slot_grow((void*)muscles, &muscles_cap, 2, (int)sizeof(*muscles)); }
    muscles[1] = "muscle_extensor";
    if (3 > muscles_cap) { muscles = (void*)drygon_slot_grow((void*)muscles, &muscles_cap, 3, (int)sizeof(*muscles)); }
    muscles[2] = "connective_fascia";
    muscles_n = 3;
    {
        char* m;
        int _dyi3 = 0;
        while (_dyi3 < muscles_n) {
            m = muscles[_dyi3];
            _CharacterSkeleton__build_ti_node = tissue_graph.add_node(m);
            _CharacterSkeleton__build_ti_node.material_id = "muscle_tissue";
            _dyi3 = _dyi3 + 1;
        }
    }
    tissue_graph.link("muscle_flexor", "muscle_extensor");
    tissue_graph.link("muscle_extensor", "connective_fascia");
    tissue_graph.link("connective_fascia", "muscle_flexor");
}
static void CharacterSkeleton_apply_pose_resonance(CharacterSkeleton* self, char** pose_data_k, double* pose_data_v, int pose_data_n) {
    "\n        Applies a pose or animation frame by injecting spatial resonance into the bone nodes.\n        ";
    {
        char* bone;
        int res_vec;
                int _dyi4 = 0;
        while (_dyi4 < pose_data_n) {
            bone = pose_data_k[_dyi4];
            res_vec = pose_data_v[_dyi4];
            _CharacterSkeleton_apply_pos_node = self->graph.nodes.get(bone);
            if (_CharacterSkeleton_apply_pos_node) {
                _CharacterSkeleton_apply_pos_node.update_resonance(res_vec);
                _CharacterSkeleton_apply_pos_node.propagate_resonance(res_vec);
            }
            _dyi4 = _dyi4 + 1;
        }
    }
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {bones = bones_buf; }
    {joints = joints_buf; }
    {muscles = muscles_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        /* import */
    /* import */
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
