import sys
base = open('/tmp/g2/drygon.dry','rb').read().decode('utf-8')
flat = open('/tmp/vk/flat.h','rb').read().decode('utf-8')
lines = [l for l in flat.split('\n') if not l.startswith('#define __STDC')]
flat = '\n'.join(lines)
def esc(s):
    out = []
    for ch in s:
        if ch == '\\': out.append('\\\\')
        elif ch == '"': out.append('\\"')
        elif ch == '\n': out.append('\\n')
        elif ch == '\t': out.append('\\t')
        elif ch == '\r': pass
        else: out.append(ch)
    return ''.join(out)
body = esc(flat)
anchor = "        return neonbuf;\n    }\n    return 0;\n}\n"
assert base.count(anchor) == 1, base.count(anchor)
entry = ("        return neonbuf;\n    }\n"
 "    if (d_strcmp(name, \"vulkan/vulkan_core.h\") == 0) {\n"
 "        /* THE vulkan/vulkan_core.h HEADER, INLINE.\n"
 "         *\n"
 "         * Flattened through the C preprocessor first (Khronos Vulkan-Headers\n"
 "         * v1.4.321, VK_HEADER_VERSION 321), so no `#include` line and no\n"
 "         * macro invocation is left in the text: a header in this table cannot\n"
 "         * include another one, and a declaration parser that meets\n"
 "         * `VKAPI_ATTR VkResult VKAPI_CALL` has to expand three macros to read\n"
 "         * it.  The `#define` lines survive, so VK_HEADER_VERSION and the\n"
 "         * version macros still work in the program that includes this.\n"
 "         *\n"
 "         * The size is the reason it is ONE entry and not eighteen: the\n"
 "         * eleven vk_video headers are flattened in place, at the position\n"
 "         * their `#include` sat. */\n"
 "        return \"" + body + "\";\n"
 "    }\n"
 "    return 0;\n}\n")
out = base.replace(anchor, entry)
open('/tmp/g3_drygon.dry','w').write(out)
print('base', len(base), 'escaped', len(body), 'out', len(out))
