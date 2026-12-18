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
char* CLOUD;
int bones;
int hw;
int owner;
int part;
int joints;
int n;
int cloud;
int bid;
int pid_all;
int i;
int p;
char* c;
int _reach_b;
int e;
int q;
int d;
char* gl;
char* tag;
int use_mesh;
int fixed;
int ok;

int iterable_n;
int* iterable;

double r;
double R;

int cands_buf[DRYGON_SLOT_CAP]; static int * cands = cands_buf;
static int cands_cap = DRYGON_SLOT_CAP;
int cands_n;
int cands_k0[DRYGON_SLOT_CAP];
int cands_k1[DRYGON_SLOT_CAP];
char* cands_s0[DRYGON_SLOT_CAP];
char* cands_s1[DRYGON_SLOT_CAP];
char* without_buf[DRYGON_SLOT_CAP]; static char* * without = without_buf;
static int without_cap = DRYGON_SLOT_CAP;
int without_n;
int bare_buf[DRYGON_SLOT_CAP]; static int * bare = bare_buf;
static int bare_cap = DRYGON_SLOT_CAP;
int bare_n;
int _dycp0_buf[DRYGON_SLOT_CAP]; static int * _dycp0 = _dycp0_buf;
static int _dycp0_cap = DRYGON_SLOT_CAP;
int _dycp0_n;
char* _dycp1_buf[DRYGON_SLOT_CAP]; static char* * _dycp1 = _dycp1_buf;
static int _dycp1_cap = DRYGON_SLOT_CAP;
int _dycp1_n;
char* _dycp2_buf[DRYGON_SLOT_CAP]; static char* * _dycp2 = _dycp2_buf;
static int _dycp2_cap = DRYGON_SLOT_CAP;
int _dycp2_n;
int _dycp3_buf[DRYGON_SLOT_CAP]; static int * _dycp3 = _dycp3_buf;
static int _dycp3_cap = DRYGON_SLOT_CAP;
int _dycp3_n;
int _dycp4_buf[DRYGON_SLOT_CAP]; static int * _dycp4 = _dycp4_buf;
static int _dycp4_cap = DRYGON_SLOT_CAP;
int _dycp4_n;
char* _dycp5_buf[DRYGON_SLOT_CAP]; static char* * _dycp5 = _dycp5_buf;
static int _dycp5_cap = DRYGON_SLOT_CAP;
int _dycp5_n;
char* sys_argv_buf[DRYGON_SLOT_CAP]; static char* * sys_argv = sys_argv_buf;
static int sys_argv_cap = DRYGON_SLOT_CAP;
int sys_argv_n;
char* sys_path_buf[DRYGON_SLOT_CAP]; static char* * sys_path = sys_path_buf;
static int sys_path_cap = DRYGON_SLOT_CAP;
int sys_path_n;
int _dysq0_buf[DRYGON_SLOT_CAP]; static int * _dysq0 = _dysq0_buf;
static int _dysq0_cap = DRYGON_SLOT_CAP;
int _dysq0_n;
char* _dysq0_lx[DRYGON_SLOT_CAP];
int _dysq0_k0[DRYGON_SLOT_CAP];
int _dysq0_k1[DRYGON_SLOT_CAP];
char* _dysq0_s0[DRYGON_SLOT_CAP];
char* _dysq0_s1[DRYGON_SLOT_CAP];
char* _dylit4_buf[DRYGON_SLOT_CAP]; static char* * _dylit4 = _dylit4_buf;
static int _dylit4_cap = DRYGON_SLOT_CAP;
int _dylit4_n;
char _dylit4_t[DRYGON_SLOT_CAP];

char* byid_k[DRYGON_SLOT_CAP];
char* byid_v[DRYGON_SLOT_CAP];
int byid_n;
int byid_kk[DRYGON_SLOT_CAP];
int part_pts_k[DRYGON_SLOT_CAP];
int part_pts_v[DRYGON_SLOT_CAP];
int part_pts_n;
int part_pts_kk[DRYGON_SLOT_CAP];
int own_k[DRYGON_SLOT_CAP];
int own_v[DRYGON_SLOT_CAP];
int own_n;
int own_kk[DRYGON_SLOT_CAP];
int part_bone_k[DRYGON_SLOT_CAP];
int part_bone_v[DRYGON_SLOT_CAP];
int part_bone_n;
int part_bone_kk[DRYGON_SLOT_CAP];
int bone_parts_k[DRYGON_SLOT_CAP];
int bone_parts_v[DRYGON_SLOT_CAP];
int bone_parts_n;
int bone_parts_kk[DRYGON_SLOT_CAP];
int bone_mesh_k[DRYGON_SLOT_CAP];
int bone_mesh_v[DRYGON_SLOT_CAP];
int bone_mesh_n;
int bone_mesh_kk[DRYGON_SLOT_CAP];
char* res_k[DRYGON_SLOT_CAP];
int res_v[DRYGON_SLOT_CAP];
int res_n;
int res_kk[DRYGON_SLOT_CAP];
char* b_k[DRYGON_SLOT_CAP];
int b_v[DRYGON_SLOT_CAP];
int b_n;
int b_kk[DRYGON_SLOT_CAP];
char* j_k[DRYGON_SLOT_CAP];
int j_v[DRYGON_SLOT_CAP];
int j_n;
int j_kk[DRYGON_SLOT_CAP];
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
char* _dycp5_k[DRYGON_SLOT_CAP];
char* _dycp5_v[DRYGON_SLOT_CAP];
int _dycp5_n;
int _dycp5_kk[DRYGON_SLOT_CAP];


int _dylit0[1];
int _dylit1[1];
int _dylit2[1];
int _dylit3[1];
int _dylit5[1];
int _dylit6[1];

double reach(char** j_k, int* j_v, int j_n) {
    r = 0.0;
    {
        int _reach_b;
        int _dyi1 = 0;
        while (_dyi1 < 0) {
            _reach_b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi1];
            m = drygon_dgeta_ss(byid_k, byid_v, byid_n, _reach_b);
            {
                char* _dyl2[2];
                _dyl2[0] = "head";
                _dyl2[1] = "tail";
                char* e;
                int _dyi2 = 0;
                while (_dyi2 < 2) {
                    e = _dyl2[_dyi2];
                    r = ((r > (bb.dist3(drygon_dgeta_is(m_k, m_v, m_n, e), drygon_dgeta_is(j_k, j_v, j_n, "at")) + drygon_dgeta_is(m_k, m_v, m_n, "thickness"))) ? r : (bb.dist3(drygon_dgeta_is(m_k, m_v, m_n, e), drygon_dgeta_is(j_k, j_v, j_n, "at")) + drygon_dgeta_is(m_k, m_v, m_n, "thickness")));
                    _dyi2 = _dyi2 + 1;
                }
            }
            _dyi1 = _dyi1 + 1;
        }
    }
    return r;
}

int drygon_main(int argc, char** argv) {
sys_argv = sys_argv_buf;
    sys_path = sys_path_buf;
    {cands = cands_buf; }
    {without = without_buf; }
    {bare = bare_buf; }
    {_dycp0 = _dycp0_buf; }
    {_dycp1 = _dycp1_buf; }
    {_dycp2 = _dycp2_buf; }
    {_dycp3 = _dycp3_buf; }
    {_dycp4 = _dycp4_buf; }
    {_dycp5 = _dycp5_buf; }
    {sys_argv = sys_argv_buf; }
    {sys_path = sys_path_buf; }
    sys_argv_n = dg_argv_fill(sys_argv, DRYGON_SLOT_CAP);
    sys_path_n = dg_path_fill(sys_path, DRYGON_SLOT_CAP);
    os_environ_n = dg_env_fill(os_environ_k, os_environ_v, DRYGON_SLOT_CAP);
        "Which parts belong to which joint, if a part is judged whole and the joint\ntakes the part of its own bones that reaches nearest.";
    /* import */
    /* import */
    sys_path.insert(0, "artifacts/hnsw-ge-live/tools/skeleton-harness");
    py_raise_str("ImportError", "No module named 'build_bones'");
printf("%s: %s\n", pyx_type_s(), pyx_repr());
return 1;
    CLOUD = "/tmp/up/ib/frame.bin";
    res = bb.build(CLOUD, 2.0, 5.0, 2.0, 0.0, 0.5, 0);
    bones = drygon_dgeta_is(res_k, res_v, res_n, "members");
            byid_n = 0;
    {
        int b;
        int _dyi3 = 0;
        while (_dyi3 < bones_n) {
            b = bones[_dyi3];
                        byid_n = drygon_dset_ss(byid_k, byid_v, byid_n, drygon_dgeta_is(b_k, b_v, b_n, "id"), itoa10(b));
            _dyi3 = _dyi3 + 1;
        }
    }
    hw = drygon_dgeta_is(res_k, res_v, res_n, "_hw_pts");
    owner = drygon_dgeta_is(res_k, res_v, res_n, "_hw_owner");
    part = drygon_dgeta_is(res_k, res_v, res_n, "_hw_part");
    joints = drygon_dgeta_is(res_k, res_v, res_n, "joints");
    long long* _tup1 = (long long*)(bb.read_cloud(CLOUD));
    n = _tup1[0];
    cloud = _tup1[1];
    bid = bb.read_bone_ids("/tmp/up/ib/frame.bone.bin", n);
    pid_all = bb.read_bone_ids("/tmp/up/ib/frame.part.bin", n);
        part_pts_n = 0;
    {
        int p;
        int i;
        int _dyi4 = 0;
        while (_dyi4 < pid_all_n) {
            i = _dyi4;
            p = pid_all[_dyi4];
            ((void)0);
            _dyi4 = _dyi4 + 1;
        }
    }
        own_n = 0;
    {
        char* i;
                int _dyi5 = 0;
        while (_dyi5 < in_n) {
            TUPLE = 0[_dyi5];
            drygon_dsd_ii(own_k, own_v, &own_n, p, Counter())[o];
            ;
            1;
            _dyi5 = _dyi5 + 1;
        }
    }
            part_bone_n = 0;
    {
        int p;
        int c;
                int _dyi6 = 0;
        while (_dyi6 < own_n) {
            p = own_k[_dyi6];
            c = own_v[_dyi6];
                        part_bone_n = drygon_dset_ii(part_bone_k, part_bone_v, part_bone_n, p, ((char*)(c.most_common(1)[0]))[0]);
            _dyi6 = _dyi6 + 1;
        }
    }
        bone_parts_n = 0;
    {
        int p;
        int b;
                int _dyi7 = 0;
        while (_dyi7 < part_bone_n) {
            p = part_bone_k[_dyi7];
            b = part_bone_v[_dyi7];
            drygon_dsd_ii(bone_parts_k, bone_parts_v, &bone_parts_n, b, ((int[]){0})).add(p);
            _dyi7 = _dyi7 + 1;
        }
    }
        bone_mesh_n = 0;
    {
        int p;
        int i;
        int _dyi8 = 0;
        while (_dyi8 < pid_all_n) {
            i = _dyi8;
            p = pid_all[_dyi8];
            if ((bid[i] > 0)) {
                drygon_dsd_ii(bone_mesh_k, bone_mesh_v, &bone_mesh_n, bid[i], ((int[]){0})).add(p);
            }
            _dyi8 = _dyi8 + 1;
        }
    }
        bare_n = 0;
    {
        int j;
        int _dyi9 = 0;
        while (_dyi9 < joints_n) {
            j = joints[_dyi9];
            if ((drygon_dgeta_is(j_k, j_v, j_n, "type") == "bare")) {
                bare[(bare_n) < 0 ? bare_n + (bare_n) : (bare_n)] = j;
                bare_n = (bare_n + 1);
            }
            _dyi9 = _dyi9 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("joints %d  bare %d", 0, drygon_bytes_len(joints), bare_n, 0, 0, 0, 0));
    printf("%s\n", drygon_pfmt("\n%-4s %-5s %-28s %-6s %-6s %s", 2730, (long)("idx"), (long)("kind"), (long)("bones(group)"), (long)("reach"), (long)("gap"), (long)("nearest own parts: dist points")));
    _dysq0_n = cands_n;
    int _ts = 0; if (_ts < 0) _ts = 0; if (_ts > cands_n) _ts = cands_n;
    int _te = 3; if (_te > cands_n) _te = cands_n;
    _dysq0_n = 0;
    int _ti = _ts; while (_ti < _te) { _dysq0_lx[_dysq0_n] = cands_lx[_ti]; _dysq0[_dysq0_n] = _ti; _dysq0_k0[_dysq0_n] = cands_k0[_ti]; _dysq0_k1[_dysq0_n] = cands_k1[_ti]; _dysq0_s0[_dysq0_n] = cands_s0[_ti]; _dysq0_s1[_dysq0_n] = cands_s1[_ti]; _dysq0_n = _dysq0_n + 1; _ti = _ti + 1; }
    {
        int j;
        int _dyi10 = 0;
        while (_dyi10 < bare_n) {
            j = bare[_dyi10];
                        cands_n = 0;
            {
                int b;
                int _dyi11 = 0;
                while (_dyi11 < 0) {
                    b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi11];
                    {
                        int p;
                        int _dyi12 = 0;
                        while (_dyi12 < 0) {
                                                                                    _dycp0_n = 0;
                            {
                                int q;
                                int _dyi13 = 0;
                                while (_dyi13 < 0) {
                                    q = drygon_dgeta_ii(part_pts_k, part_pts_v, part_pts_n, p)[_dyi13];
                                    _dycp0[(_dycp0_n) < 0 ? _dycp0_n + (_dycp0_n) : (_dycp0_n)] = bb.dist3(q, drygon_dgeta_is(j_k, j_v, j_n, "at"));
                                    _dycp0_n = (_dycp0_n + 1);
                                    _dyi13 = _dyi13 + 1;
                                }
                            }
                            d = drygon_lmin_int(_dycp0, _dycp0_n);
                            _dylit4[0] = itoa10(d);
                            _dylit4_t[0] = 0;
                            _dylit4[1] = itoa10(p);
                            _dylit4_t[1] = 0;
                            _dylit4[2] = itoa10(drygon_bytes_len(drygon_dgeta_ii(part_pts_k, part_pts_v, part_pts_n, p)));
                            _dylit4_t[2] = 0;
                            _dylit4[3] = "hw";
                            _dylit4_t[3] = 1;
                            cands_k0[cands_n] = d;
                            cands_k1[cands_n] = p;
                            cands[cands_n] = 0;
                            cands_n = cands_n + 1;
                            _dyi12 = _dyi12 + 1;
                        }
                    }
                    _dyi11 = _dyi11 + 1;
                }
            }
            { int _ti2 = 1; while (_ti2 < cands_n) { int _ts02 = cands_k0[_ti2]; int _ts12 = cands_k1[_ti2]; char* _tl2 = cands_lx[_ti2]; int _tj2 = _ti2 - 1; while (_tj2 >= 0 && cands_k0[_tj2] > _ts02) { cands_k0[_tj2 + 1] = cands_k0[_tj2]; cands_k1[_tj2 + 1] = cands_k1[_tj2]; cands_lx[_tj2 + 1] = cands_lx[_tj2]; _tj2 = _tj2 - 1; } cands_k0[_tj2 + 1] = _ts02; cands_k1[_tj2 + 1] = _ts12; cands_lx[_tj2 + 1] = _tl2; _ti2 = _ti2 + 1; } }
            ;
                                    _dycp1_n = 0;
            {
                char* _dyst14 = drygon_substr(drygon_dgeta_is(j_k, j_v, j_n, "bones"), 0, 6);
                char* b;
                int _dyi14 = 0;
                while (_dyst14[_dyi14] != 0) {
                    b = drygon_substr(_dyst14, _dyi14, _dyi14 + 1);
                    _dycp1[(_dycp1_n) < 0 ? _dycp1_n + (_dycp1_n) : (_dycp1_n)] = drygon_pfmt("%d:%s", 2, (long)(b), ((char*)(drygon_dgeta_ss(byid_k, byid_v, byid_n, b)))["group"], 0, 0, 0, 0);
                    _dycp1_n = (_dycp1_n + 1);
                    _dyi14 = _dyi14 + 1;
                }
            }
            gl = drygon_join(" ", _dycp1, _dycp1_n);
                                    _dycp2_n = 0;
            {
                int c;
                int _dyi15 = 0;
                while (_dyi15 < _dysq0_n) {
                    c = _dysq0[_dyi15];
                    _dycp2[(_dycp2_n) < 0 ? _dycp2_n + (_dycp2_n) : (_dycp2_n)] = drygon_pfmt("d%.3f p%d n%d%s", 0, c, 0, 0, 0, 0, 0);
                    _dycp2_n = (_dycp2_n + 1);
                    _dyi15 = _dyi15 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("%-4d %-5s %-28s %-6.3f %-6s %s", 2656, joints.index(j), drygon_dgeta_is(j_k, j_v, j_n, "kind"), (long)(gl), drygon_dbits(reach(j_k, j_v, j_n)), (long)((((drygon_dget_is(j_k, j_v, j_n, "gap") != 0)) ? (drygon_pfmt("%.3f", 0, drygon_dgeta_is(j_k, j_v, j_n, "gap"), 0, 0, 0, 0, 0)) : ("-"))), (long)(drygon_join("  ", _dycp2, _dycp2_n))));
            _dyi10 = _dyi10 + 1;
        }
    }
    {
        char* _dyt16_0[2];
        int _dyt16_1[2];
        _dyt16_0[0] = "hardware parts only";
        _dyt16_1[0] = 0;
        _dyt16_0[1] = "hardware + bone meshes";
        _dyt16_1[1] = 1;
        char* tag = 0;
        int use_mesh = 0;
        char* tag;
        int use_mesh;
                int _dyi16 = 0;
        while (_dyi16 < 2) {
            TUPLE = _dyt16_0[_dyi16];
            tag = _dyt16_0[_dyi16];
            use_mesh = _dyt16_1[_dyi16];
            fixed = 0;
                        without_n = 0;
            {
                int j;
                int _dyi17 = 0;
                while (_dyi17 < bare_n) {
                    j = bare[_dyi17];
                    R = reach(j_k, j_v, j_n);
                    ok = 0;
                    {
                        int b;
                        int _dyi18 = 0;
                        while (_dyi18 < 0) {
                            b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi18];
                            {
                                int p;
                                int _dyi19 = 0;
                                while (_dyi19 < 0) {
                                                                                                            _dycp3_n = 0;
                                    {
                                        int q;
                                        int _dyi20 = 0;
                                        while (_dyi20 < 0) {
                                            q = drygon_dgeta_ii(part_pts_k, part_pts_v, part_pts_n, p)[_dyi20];
                                            _dycp3[(_dycp3_n) < 0 ? _dycp3_n + (_dycp3_n) : (_dycp3_n)] = bb.dist3(q, drygon_dgeta_is(j_k, j_v, j_n, "at"));
                                            _dycp3_n = (_dycp3_n + 1);
                                            _dyi20 = _dyi20 + 1;
                                        }
                                    }
                                    if ((drygon_lmin_int(_dycp3, _dycp3_n) <= R)) {
                                        ok = 1;
                                    }
                                    _dyi19 = _dyi19 + 1;
                                }
                            }
                            _dyi18 = _dyi18 + 1;
                        }
                    }
                    if ((!((ok) ? (use_mesh) : (ok)))) {
                        {
                            int b;
                            int _dyi21 = 0;
                            while (_dyi21 < 0) {
                                b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi21];
                                {
                                    int p;
                                    int _dyi22 = 0;
                                    while (_dyi22 < 0) {
                                                                                                                        _dycp4_n = 0;
                                        {
                                            int q;
                                            int _dyi23 = 0;
                                            while (_dyi23 < 0) {
                                                q = drygon_dgeta_ii(part_pts_k, part_pts_v, part_pts_n, p)[_dyi23];
                                                _dycp4[(_dycp4_n) < 0 ? _dycp4_n + (_dycp4_n) : (_dycp4_n)] = bb.dist3(q, drygon_dgeta_is(j_k, j_v, j_n, "at"));
                                                _dycp4_n = (_dycp4_n + 1);
                                                _dyi23 = _dyi23 + 1;
                                            }
                                        }
                                        if ((drygon_lmin_int(_dycp4, _dycp4_n) <= R)) {
                                            ok = 1;
                                        }
                                        _dyi22 = _dyi22 + 1;
                                    }
                                }
                                _dyi21 = _dyi21 + 1;
                            }
                        }
                    }
                    fixed += ok;
                    if ((!ok)) {
                                                                        _dycp5_n = 0;
                        {
                            int b;
                            int _dyi24 = 0;
                            while (_dyi24 < 0) {
                                b = drygon_dgeta_is(j_k, j_v, j_n, "bones")[_dyi24];
                                _dycp5[(_dycp5_n) < 0 ? _dycp5_n + (_dycp5_n) : (_dycp5_n)] = b;
                                _dycp5_n = (_dycp5_n + 1);
                                _dyi24 = _dyi24 + 1;
                            }
                        }
                        if (without_n >= without_cap) { without = (void*)drygon_slot_grow((void*)without, &without_cap, without_n + 1, (int)sizeof(*without)); }
                        without[without_n] = drygon_join(" ", _dycp5, _dycp5_n);
                        without_n = without_n + 1;
                    }
                    _dyi17 = _dyi17 + 1;
                }
            }
            printf("%s\n", drygon_pfmt("\n%s: %d of %d bare joints get a part inside their own reach; %d left: %s", 514, (long)(tag), fixed, bare_n, without_n, (long)(drygon_join("; ", without, without_n)), 0));
            _dyi16 = _dyi16 + 1;
        }
    }
    printf("%s\n", drygon_pfmt("parts total %d  hardware-owned %d", 0, part_pts_n, part_bone_n, 0, 0, 0, 0));
if (pyx_pendq()) { printf("%s: %s\n", pyx_type_s(), pyx_repr()); return 1; }
    return 0;
}
