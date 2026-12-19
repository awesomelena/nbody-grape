import collections
import os
import random

import cocotb
from cocotb.clock import Clock
from cocotb.triggers import ClockCycles, ReadOnly, RisingEdge

import formats as F

async def start(dut, period_ns=4, reset_cycles=5):
    Clock(dut.clk, period_ns, unit="ns").start()
    dut.rst.value = 1
    if hasattr(dut, "in_valid"):
        dut.in_valid.value = 0
    await ClockCycles(dut.clk, reset_cycles)
    dut.rst.value = 0
    await RisingEdge(dut.clk)

def drive(dut, **sigs):
    for name, val in sigs.items():
        getattr(dut, name).value = val

def seed():
    s = int(os.environ.get("SEED", "1"))
    random.seed(s)
    return s


def sf(sign, exp, man):
    return (sign << (F.SF_EXP_BITS + F.SF_MAN_BITS)) | (exp << F.SF_MAN_BITS) | man


MAN_MAX = (1 << F.SF_MAN_BITS) - 1
EXP_MAX = (1 << F.SF_EXP_BITS) - 1


def sf_corners():
    out = []
    for s in (0, 1):
        out += [
            sf(s, 0, 0),      
            sf(s, 1, 0),     
            sf(s, EXP_MAX, MAN_MAX),  
            sf(s, F.SF_BIAS, 0),   
            sf(s, F.SF_BIAS, MAN_MAX), 
            sf(s, F.SF_BIAS, 1),   
            sf(s, F.SF_BIAS, 1 << (F.SF_MAN_BITS - 1)), 
        ]
    return out


def sf_random(n, exp_lo=1, exp_hi=None):
    exp_hi = EXP_MAX if exp_hi is None else exp_hi
    return [sf(random.getrandbits(1), random.randint(exp_lo, exp_hi), random.getrandbits(F.SF_MAN_BITS))
            for _ in range(n)]


class Scoreboard:
    def __init__(self, dut, out_signals, valid="out_valid", name="dut"):
        self.dut, self.outs, self.valid, self.name = dut, out_signals, valid, name
        self.q = collections.deque()
        self.n_checked = 0
        self.cycle = 0
        self._task = cocotb.start_soon(self._monitor())

    def expect(self, info=None, **values):
        self.q.append((values, info))

    async def _monitor(self):
        while True:
            await RisingEdge(self.dut.clk)
            await ReadOnly()
            self.cycle += 1
            if int(getattr(self.dut, self.valid).value) != 1:
                continue
            assert self.q, f"[{self.name}] unexpected output in {self.cycle}"
            exp, info = self.q.popleft()
            for sig, want in exp.items():
                got = int(getattr(self.dut, sig).value)
                if got != want:
                    w = len(getattr(self.dut, sig).value)
                    raise AssertionError(
                        f"[{self.name}] first difference at '{sig}', cycle {self.cycle}, input {info}\n"
                        f"  expected {want:0{w}b}\n  got  {got:0{w}b}")
            self.n_checked += 1

    async def drain(self, timeout_cycles=1000):
        for _ in range(timeout_cycles):
            if not self.q:
                break
            await RisingEdge(self.dut.clk)
        assert not self.q, f"[{self.name}] {len(self.q)} expected outputs did not come out"
        self.dut._log.info(f"[{self.name}] checked {self.n_checked} outputs, 0 differences")
