import random

import cocotb
from cocotb.triggers import RisingEdge

import formats as F
from nbmodel import Model
from nbtb import EXP_MAX, Scoreboard, drive, seed, sf_corners, sf_random, start

MASK = (1 << F.ACC_BITS) - 1


def vectors():
    for a in sf_corners():
        for s in (-200, -1, 0, 1, 40, 62, 63, 64, 200):
            yield a, s
    for a in sf_random(100_000):
        e = (a >> F.SF_MAN_BITS) & EXP_MAX
        # position of leading one in the result: from "everything rounds to 0" to "overflow"
        yield a, random.randint(-3, 66) - (e - F.SF_BIAS)


@cocotb.test()
async def matches_model(dut):
    seed()
    M = Model()
    await start(dut)
    sb = Scoreboard(dut, out_signals=["y", "ovf"], name="sf2fx")
    for a, s in vectors():  # scale changes every cycle, so it must be delayed together with a
        if random.random() < 0.1:
            drive(dut, in_valid=0)
            await RisingEdge(dut.clk)
        drive(dut, in_valid=1, a=a, scale=s)
        y, ovf = M.sf2fx(a, s)
        sb.expect(y=y & MASK, ovf=ovf, info=(hex(a), s))
        await RisingEdge(dut.clk)
    drive(dut, in_valid=0)
    await sb.drain()