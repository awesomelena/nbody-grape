import itertools
import random

import cocotb
from cocotb.triggers import RisingEdge

import formats as F
from nbmodel import Model
from nbtb import EXP_MAX, Scoreboard, drive, seed, sf, sf_corners, sf_random, start

SIGN = 1 << (F.SF_BITS - 1)


def vectors():
    c = sf_corners()
    yield from itertools.product(c, c)
    yield from zip(sf_random(20_000), sf_random(20_000))
    for _ in range(100_000):  # close exponents: alignment, sticky, normalization
        e = random.randint(30, EXP_MAX)
        d = random.randint(0, F.SF_MAN_BITS + 5)
        a = sf(random.getrandbits(1), e, random.getrandbits(F.SF_MAN_BITS))
        b = sf(random.getrandbits(1), e - d, random.getrandbits(F.SF_MAN_BITS))
        yield (a, b) if random.getrandbits(1) else (b, a)
    for a in sf_random(20_000):  # cancellation: b = -a, or -a with a few last bits changed
        yield a, a ^ SIGN ^ random.choice((0, 1, 2, 3))


async def run(dut, vecs, p_valid, name):
    seed()
    M = Model()
    await start(dut)
    sb = Scoreboard(dut, out_signals=["y"], name=name)
    for a, b in vecs:
        while random.random() >= p_valid:
            drive(dut, in_valid=0, a=random.getrandbits(F.SF_BITS), b=random.getrandbits(F.SF_BITS))
            await RisingEdge(dut.clk)
        drive(dut, in_valid=1, a=a, b=b)
        sb.expect(y=M.add(a, b), info=(hex(a), hex(b)))
        await RisingEdge(dut.clk)
    drive(dut, in_valid=0)
    await sb.drain()


@cocotb.test()
async def matches_model(dut):
    await run(dut, vectors(), 1.1, "sf_add")


@cocotb.test()
async def bubbles(dut):
    await run(dut, itertools.islice(vectors(), 5_000), 0.6, "sf_add/bubbles")