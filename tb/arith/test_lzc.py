import random

import cocotb
from cocotb.triggers import Timer

from nbtb import seed


@cocotb.test()
async def all_positions_and_random(dut):
    # lzc has no clock: set input, wait a moment, read output
    seed()
    w = len(dut.x)
    vectors = [0, (1 << w) - 1] + [1 << k for k in range(w)]
    vectors += [random.getrandbits(w) >> random.randrange(w) for _ in range(20_000)]
    for x in vectors:
        dut.x.value = x
        await Timer(1, "ns")
        got, want = int(dut.n.value), w - x.bit_length()
        assert got == want, f"x={x:#x}: got {got}, expected {want}"