import os

import cocotb
from cocotb.triggers import RisingEdge

import formats as F
from nbmodel import Model
from nbtb import Scoreboard, drive, seed, sf, sf_random, start


def vectors():
    if os.environ.get("EXHAUSTIVE") == "1":
        exps = [1, F.SF_BIAS - 1, F.SF_BIAS, F.SF_BIAS + 1, (1 << F.SF_EXP_BITS) - 1]
        for e in exps:
            for m in range(1 << F.SF_MAN_BITS):
                yield sf(0, e, m)
    else:
        step = 1 << F.RSQRT_INTERP_BITS
        for e in (F.SF_BIAS, F.SF_BIAS + 1):
            for k in range(0, 1 << F.SF_MAN_BITS, step):
                for d in (-1, 0, 1):
                    if 0 <= k + d < (1 << F.SF_MAN_BITS):
                        yield sf(0, e, k + d)
        yield from (v & ~(1 << (F.SF_BITS - 1)) for v in sf_random(50_000))


@cocotb.test()
async def rsqrt_matches_model(dut):
    seed()
    M = Model()
    await start(dut)
    sb = Scoreboard(dut, out_signals=["y"], name="rsqrt")
    for r2 in vectors():
        if (r2 >> F.SF_MAN_BITS) & ((1 << F.SF_EXP_BITS) - 1) == 0:
            continue                   
        drive(dut, in_valid=1, r2=r2)
        sb.expect(y=M.rsqrt(r2), info=hex(r2))
        await RisingEdge(dut.clk)
    drive(dut, in_valid=0)
    await sb.drain()
