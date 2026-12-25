import random

import cocotb
from cocotb.triggers import RisingEdge

import formats as F
from nbmodel import Model
from nbtb import Scoreboard, drive, seed, start


def vectors():
    yield from (0, 1, -1, 2**63 - 1, -(2**63), -(2**63) + 1)
    for k in range(63):  # every position of leading one, and its neighbours
        for d in (-1, 0, 1):
            yield 2**k + d
            yield -(2**k) + d
    for _ in range(100_000):
        yield (random.getrandbits(64) - 2**63) >> random.randrange(64)
    for _ in range(20_000):  # exact half between two results (tests "to even")
        m, s = random.getrandbits(F.SF_MAN_BITS) | 1 << F.SF_MAN_BITS, random.randint(1, 45)
        yield random.choice((1, -1)) * ((2 * m + 1) << (s - 1))


@cocotb.test()
async def matches_model(dut):
    seed()
    M = Model()
    await start(dut)
    sb = Scoreboard(dut, out_signals=["y"], name="fx2sf")
    for x in vectors():
        if random.random() < 0.1:
            drive(dut, in_valid=0)
            await RisingEdge(dut.clk)
        drive(dut, in_valid=1, x=x)
        sb.expect(y=M.fx2sf(x, F.POS_FRAC), info=x)
        await RisingEdge(dut.clk)
    drive(dut, in_valid=0)
    await sb.drain()