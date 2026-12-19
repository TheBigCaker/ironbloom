import sys

src = sys.argv[1]
dst = sys.argv[2]

with open(src, 'rb') as f:
    data = f.read()

# ---------------------------------------------------------------- fix 1
# The Windows branch of the runtime prelude (slot 0) defines the syscall
# wrappers for PE.  It has no `sys_lseek`, so the GENERIC slot p[1067]
# (`_raw_syscall(62, ...)` -- the Linux lseek number) is the one that
# survives, and on PE syscall 62 is not lseek.
anchor1 = (b'            d_strcat(_s0, "long dg_os_seek(int fd, long off, int whence) '
           b'{ return dg_win_seek((long)fd, off, whence); }\\n");\n')
fix1 = (b'            d_strcat(_s0, "long sys_lseek(int fd, long off, int whence) '
        b'{ return dg_win_seek((long)fd, off, whence); }\\n");\n')

# ---------------------------------------------------------------- fix 2
# The compiler's own file layer calls `sys_lseek`.  The prelude is emitted
# FIRST, and this front end keeps the FIRST definition of a duplicated name,
# so the compiler's own PE-aware `sys_lseek` was shadowed by the prelude's
# Linux-only one.  Rename the compiler's own one so the two cannot collide.
anchor2 = (b'/* SEEK_SET=0, AT_FDCWD=-100 (native AArch64 Linux values) */\n'
           b'static long sys_lseek(int fd, long off, int whence) {\n')
fix2 = (b'/* THE COMPILER\'S OWN FILE LAYER MUST NOT BE SHADOWED BY THE PRELUDE.\n'
        b' *\n'
        b' * The runtime prelude is emitted BEFORE this file, and this front end keeps\n'
        b' * the FIRST definition of a duplicated name.  The prelude\'s slot 0 defines\n'
        b' * `sys_lseek` for PE, and the generic slot p[1067] defines it for Linux --\n'
        b' * so every `sys_lseek` call in this file was resolving to the PRELUDE\'s\n'
        b' * definition, and the compiler\'s own PE-aware copy below was dead code.\n'
        b' *\n'
        b' * On PE that made the size query in `dc_read_file` return the NTSTATUS\n'
        b' * STATUS_INVALID_HANDLE (0xC0000008 = 3221225480) as a positive long, so\n'
        b' * every `#include` failed with "include: cannot open <file>".\n'
        b' *\n'
        b' * The name is renamed so the compiler\'s own implementation is the one that\n'
        b' * is called.  This costs nothing on Linux: the body is the same raw\n'
        b' * syscall, under a name of its own. */\n'
        b'#define sys_lseek dg_sys_lseek\n'
        b'/* SEEK_SET=0, AT_FDCWD=-100 (native AArch64 Linux values) */\n'
        b'static long dg_sys_lseek(int fd, long off, int whence) {\n')

n = data.count(anchor1)
if n != 1:
    print("ANCHOR COUNT %d for fix1" % n)
    sys.exit(1)
data = data.replace(anchor1, anchor1 + fix1)

n = data.count(anchor2)
if n != 1:
    print("ANCHOR COUNT %d for fix2" % n)
    sys.exit(1)
data = data.replace(anchor2, fix2)

with open(dst, 'wb') as f:
    f.write(data)

print("patched %s -> %s (%d -> %d bytes)" % (src, dst, len(open(src, 'rb').read()), len(data)))
