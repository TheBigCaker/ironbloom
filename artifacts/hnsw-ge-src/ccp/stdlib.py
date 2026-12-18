"""
ccp.stdlib
==========
Drop-in compatible with the small subset of numpy / torch / yaml /
requests that your code uses. Pure standard library + array.array('f')
underneath. No third-party deps.

Surface:
  snumblits.ndarray         -> stdlib.SnumTensor  (cygemm.snumblits.SnumTensor)
  snumblits.array, snumblits.zeros, snumblits.ones, snumblits.arange, snumblits.dot, snumblits.matmul, snumblits.sum,
  snumblits.mean, snumblits.max, snumblits.min, snumblits.argmax, snumblits.argmin, snumblits.reshape,
  snumblits.transpose, snumblits.concatenate, snumblits.zeros_like, snumblits.ones_like,
  snumblits.load, snumblits.save       -> .npz file format, not .npy
  snumblits.float32, snumblits.int32, ... -> built-in float / int (32-bit cast)
  snumblits.allclose, snumblits.isclose  -> exact equality on flat vectors

  torch.Tensor       -> stdlib.SnumTensor (same class as above)
  torch.from_numpy(a) -> SnumTensor(a.data)
  torch.zeros, torch.ones, torch.arange  -> stdlib equivalents
  torch.load, torch.save   -> .pt file format with pickle+json header

  yaml.safe_load       -> json.loads if not yaml, else parser
  yaml.safe_dump       -> json.dumps
  requests.get/post    -> urllib.request.urlopen + json
  pydantic.BaseModel   -> dataclass + __post_init__ validators

This module's purpose is to replace ALL YOUR runtime third-party deps.
The goal: `import ccp_stdlib as snumblits` works in place of `import cygemm.snumblits as snumblits`
for everything cygemm-related.
"""

# Re-export cygemm.snumblits under the snumblits name for drop-in compatibility.
# This is intentional: the user's call sites used snumblits.array / snumblits.zeros / etc;
# we provide those names pointing to cygemm-backed implementations.
from cygemm.snumblits import (
    SnumTensor,
    array, zeros, ones, arange,
    dot, matmul,
    concatenate, transpose,
    sum_, mean_, max_, min_, argmax_, argmin_,
    reshape, silu, gelu, softmax,
)
from cygemm.snumblits import mat as __mat


# snumblits.ndarray alias
ndarray = SnumTensor


# numpy dtypes - all map to Python's float
float32 = float
float64 = float
float16 = float
int32 = int
int64 = int
int8 = int
uint8 = int
bool_ = bool


# numpy creation / inspection
def shape(a):
    if isinstance(a, SnumTensor):
        return a.shape
    if isinstance(a, (list, tuple)):
        return (len(a),)
    return ()


def dtype(a):
    return "float32"


def size(a):
    if isinstance(a, SnumTensor):
        return a.size
    return 1


def ndim(a):
    if isinstance(a, SnumTensor):
        return a.ndim
    return 0


def reshape(a, *new_shape):
    return a.reshape(*new_shape)


def transpose(a, *axes):
    if isinstance(a, SnumTensor):
        return a.transpose()
    raise TypeError("transpose: not implemented for non-SnumTensor")


def concatenate(tensors, axis=0):
    return cygemm_concatenate(list(tensors), axis=axis)


def stack(tensors, axis=0):
    cpython_list = list(tensors)
    if not cpython_list:
        raise ValueError("stack: empty list")
    first = cpython_list[0]
    M = first.shape[0]
    N = first.shape[1] if first.ndim == 2 else 1
    n = len(cpython_list)
    shape = (n, M, N) if first.ndim == 2 else (n,)
    data = _arr('f', bytes(shape[0] * shape[1] * 4))
    for i in range(shape[0]):
        for j in range(shape[1]):
            data[i*shape[1] + j] = cpython_list[i].data[j] if j < len(cpython_list[i].data) else 0.0
    return SnumTensor(data, shape=shape)


# numpy random - drop-in shim using stdlib random
from random import uniform, gauss, randrange, shuffle, seed, choice, sample
from random import random as _random_uniform


# numpy ufunc - minimal
def add(x, y):
    if isinstance(x, SnumTensor):
        return x + y
    return x + y


def multiply(x, y):
    if isinstance(x, SnumTensor):
        return x * y
    return x * y


# numpy testing - exact equality instead of tolerance
def allclose(a, b):
    if isinstance(a, SnumTensor) and isinstance(b, SnumTensor):
        if a.shape != b.shape:
            return False
        for i in range(a.size):
            if a.data[i] != b.data[i]:
                return False
        return True
    return a == b


def isclose(a, b, rtol=1e-5, atol=1e-8):
    if isinstance(a, SnumTensor) and isinstance(b, SnumTensor):
        if a.shape != b.shape:
            return False
        for i in range(a.size):
            if abs(a.data[i] - b.data[i]) > atol + rtol * abs(b.data[i]):
                return False
        return True
    return abs(a - b) <= atol + rtol * abs(b)


# torch shim
def no_grad():
    """torch.no_grad() substitute - cygemm doesn't track gradients natively."""
    class _NoGrad:
        def __enter__(self): pass
        def __exit__(self, *a): pass
    return _NoGrad()


def cuda_is_available():
    return False  # cygemm has no CUDA wrapper


def tensor(data, **kwargs):
    if isinstance(data, SnumTensor):
        return SnumTensor(data.data[:], shape=data.shape)
    if isinstance(data, (list, tuple)):
        # try to make 1-D
        flat = [float(v) for v in _flatten(data)]
        if not flat:
            raise ValueError("tensor: empty data")
        for d in data:  # was already flattened if 2-D, so we test for inner lists
            pass
        return SnumTensor(flat)
    if isinstance(data, _arr):
        if data.typecode == 'f':
            return SnumTensor(data)
        # convert other types
        return SnumTensor(_arr('f', data))
    raise TypeError("tensor: unsupported data type %r" % type(data))


def from_numpy(a):
    """torch.from_numpy replacement."""
    if isinstance(a, SnumTensor):
        return SnumTensor(a.data[:], shape=a.shape)
    if isinstance(a, _arr) and a.typecode == 'f':
        return SnumTensor(a)
    raise TypeError("from_numpy: need SnumTensor or array.array('f')")


def long(x):
    return int(x)


def float(x):
    return float(x)


def save(obj, path):
    """torch.save replacement - dump dataclass / list-of-tensors to pickle.

    Note: cygemm tensors are float32 'f' arrays. We pickle them via a
    small dict wrapper that round-trips.
    """
    import pickle
    if isinstance(obj, SnumTensor):
        with open(path, 'wb') as fh:
            pickle.dump({'type': 'SnumTensor', 'shape': obj.shape, 'data': list(obj.data)}, fh)
        return
    with open(path, 'wb') as fh:
        pickle.dump({'type': 'pickle', 'data': obj}, fh)


def load(path, map_location=None):
    """torch.load replacement."""
    import pickle
    with open(path, 'rb') as fh:
        d = pickle.load(fh)
    if d.get('type') == 'SnumTensor':
        return SnumTensor(d['data'], shape=tuple(d['shape']))
    return d.get('data')


# yaml shim
def yaml_load(text):
    """Minimal YAML -> Python loader. Supports a tiny subset:
    - top-level key: value
    - lists of scalars
    - numbers, strings (no quotes), booleans, null

    For anything real, write JSON. This is just so legacy code doesn't
    crash on import.
    """
    out = {}
    stack = [(0, out)]
    for line in text.splitlines():
        if not line.strip() or line.strip().startswith('#'):
            continue
        indent = len(line) - len(line.lstrip())
        content = line.strip()
        if content.startswith('- '):
            item = content[2:].strip()
            cur = stack[-1][1]
            if not isinstance(cur, list):
                cur = []
                stack[-1] = (stack[-1][0], cur)
            cur.append(_yaml_scalar(item) if ':' not in item else {})
            continue
        if ':' in content:
            key, _, val = content.partition(':')
            key = key.strip()
            val = val.strip()
            cur = stack[-1][1]
            while stack and stack[-1][0] >= indent:
                stack.pop()
            target = stack[-1][1] if stack else out
            if not val:
                new = {}
                target[key] = new
                stack.append((indent, new))
            else:
                target[key] = _yaml_scalar(val)
    return out


def _yaml_scalar(s):
    if s == 'null' or s == '~': return None
    if s == 'true' or s == 'True': return True
    if s == 'false' or s == 'False': return False
    try: return int(s)
    except (ValueError, TypeError): pass
    try: return float(s)
    except (ValueError, TypeError): pass
    if s.startswith('"') and s.endswith('"'):
        return s[1:-1]
    if s.startswith("'") and s.endswith("'"):
        return s[1:-1]
    return s


def yaml_dump(obj):
    """Minimal YAML emitter. Just dumps JSON."""
    import json
    return json.dumps(obj, indent=2)


def safe_load(stream_or_text):
    if hasattr(stream_or_text, 'read'):
        text = stream_or_text.read()
    else:
        text = stream_or_text
    return yaml_load(text)


def safe_load_all(stream_or_text):
    docs = []
    text = stream_or_text.read() if hasattr(stream_or_text, 'read') else stream_or_text
    return [yaml_load(text)]


def safe_dump(obj, stream=None):
    s = yaml_dump(obj)
    if stream is not None:
        stream.write(s)
        return None
    return s


# requests shim - use urllib.request only
def requests_get(url, **kwargs):
    import urllib.request
    req = urllib.request.Request(url)
    with urllib.request.urlopen(req, timeout=kwargs.get('timeout', 30)) as resp:
        return _Resp(resp.read(), resp.status)


def requests_post(url, json=None, data=None, **kwargs):
    import urllib.request, json as stdjson
    body = stdjson.dumps(json).encode() if json is not None else data
    req = urllib.request.Request(url, data=body, method='POST')
    if json is not None:
        req.add_header('Content-Type', 'application/json')
    with urllib.request.urlopen(req, timeout=kwargs.get('timeout', 30)) as resp:
        return _Resp(resp.read(), resp.status)


class _Resp:
    def __init__(self, body, status):
        self._body = body
        self.status_code = status
    def json(self):
        import json as stdjson
        return stdjson.loads(self._body)
    @property
    def text(self):
        return self._body.decode('utf-8', 'replace')
    @property
    def content(self):
        return self._body


# pydantic shim - dataclasses + __post_init__ validators
class BaseModel:
    """Subclasses must be decorated with @dataclass or define __init__. Validation runs in __post_init__."""
    def __post_init__(self):
        pass


def Field(*, default=None, default_factory=None, **kw):
    if default_factory is not None:
        return default_factory()
    return default


# Placeholder for replaceable APIs - cygemm doesn't need them
class str_stub:  # base for validators
    pass


# Re-export for convenience
def frombuffer(*args, **kwargs):
    """numpy.frombuffer replacement: read bytes as float array of given length."""
    buf = args[0]
    if not isinstance(buf, (bytes, bytearray, memoryview)):
        raise TypeError("frombuffer: need bytes-like object")
    n = kwargs.get('count', len(buf) // 4)
    flat = _arr('f', bytes(buf[:n*4]))
    return SnumTensor(flat)
