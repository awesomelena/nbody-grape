import ctypes as C
from pathlib import Path

_LIB = Path(__file__).resolve().parent.parent / "libnbmodel.so"


class Cfg(C.Structure):
    _fields_ = [
        ("sf_exp_bits", C.c_int),
        ("sf_man_bits", C.c_int),
        ("sf_bias", C.c_int),
        ("pos_frac", C.c_int),
        ("time_frac", C.c_int),
        ("acc_guard", C.c_int),
        ("rsqrt_index_bits", C.c_int),
    ]


class JRec(C.Structure):
    _fields_ = [("x", C.c_int64 * 3), ("v", C.c_uint32 * 3), ("a", C.c_uint32 * 3), ("jk", C.c_uint32 * 3), ("m", C.c_uint32), ("t", C.c_uint64)]


class JPred(C.Structure):
    _fields_ = [("x", C.c_int64 * 3), ("v", C.c_uint32 * 3), ("m", C.c_uint32), ("id", C.c_uint16)]


class IPart(C.Structure):
    _fields_ = [("x", C.c_int64 * 3), ("v", C.c_uint32 * 3), ("s_a", C.c_int16), ("s_j", C.c_int16), ("s_phi", C.c_int16), ("id", C.c_uint16)]


class Result(C.Structure):
    _fields_ = [("a", C.c_int64 * 3), ("jk", C.c_int64 * 3), ("phi", C.c_int64), ("nn_id", C.c_uint16), ("nn_r2", C.c_uint32), ("ovf", C.c_uint8)]


class Contrib(C.Structure):
    _fields_ = [("a", C.c_uint32 * 3), ("jk", C.c_uint32 * 3), ("mu", C.c_uint32), ("r2", C.c_uint32), ("masked", C.c_int)]


class Model:
    def __init__(self, lib_path=_LIB, **overrides):
        self.lib = C.CDLL(str(lib_path))
        self.cfg = Cfg()
        self.lib.nbm_cfg_default(C.byref(self.cfg))
        for k, v in overrides.items():
            setattr(self.cfg, k, v)
        L = self.lib
        L.sf_mul.restype = C.c_uint32
        L.sf_add.restype = C.c_uint32
        L.nbm_rsqrt.restype = C.c_uint32
        L.sf_from_fixed.restype = C.c_uint32
        L.sf_from_double.restype = C.c_uint32
        L.sf_to_double.restype = C.c_double
        L.sf_to_fixed.restype = C.c_int64
        L.sf_from_fixed.argtypes = [C.c_void_p, C.c_int64, C.c_int]
        L.sf_from_double.argtypes = [C.c_void_p, C.c_double]
        L.sf_to_double.argtypes = [C.c_void_p, C.c_uint32]
        L.sf_to_fixed.argtypes = [C.c_void_p, C.c_uint32, C.c_int, C.POINTER(C.c_int)]

    def mul(self, a, b):
        return self.lib.sf_mul(C.byref(self.cfg), C.c_uint32(a), C.c_uint32(b))

    def add(self, a, b):
        return self.lib.sf_add(C.byref(self.cfg), C.c_uint32(a), C.c_uint32(b))

    def rsqrt(self, r2):
        return self.lib.nbm_rsqrt(C.byref(self.cfg), C.c_uint32(r2))

    def fx2sf(self, x, frac):
        return self.lib.sf_from_fixed(C.byref(self.cfg), x, frac)

    def sf2fx(self, a, scale):
        ovf = C.c_int(0)
        v = self.lib.sf_to_fixed(C.byref(self.cfg), a, scale, C.byref(ovf))
        return v, ovf.value

    def from_double(self, x):
        return self.lib.sf_from_double(C.byref(self.cfg), x)

    def to_double(self, a):
        return self.lib.sf_to_double(C.byref(self.cfg), a)

    def pair(self, ipart: IPart, jpred: JPred, eps2: int) -> Contrib:
        out = Contrib()
        self.lib.nbm_pair(C.byref(self.cfg), C.byref(ipart), C.byref(jpred),
                          C.c_uint32(eps2), C.byref(out))
        return out

    def force_block(self, jmem, iparts, t_now, eps2):
        n, n_act = len(jmem), len(iparts)
        JArr, IArr, RArr = JRec * n, IPart * n_act, Result * n_act
        out = RArr()
        self.lib.nbm_force_block(C.byref(self.cfg), JArr(*jmem), n, IArr(*iparts), n_act, C.c_uint64(t_now), C.c_uint32(eps2), out)
        return list(out)
