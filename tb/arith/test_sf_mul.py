import itertools
import random

import cocotb
from cocotb.triggers import RisingEdge

from nbmodel import Model
from nbtb import Scoreboard, drive, seed, sf_corners, sf_random, start


@cocotb.test()
async def corners_and_random(dut):
    seed()
    M = Model()
    await start(dut)
    sb = Scoreboard(dut, out_signals=["y"], name="sf_mul")

    corners = sf_corners()
    vectors = list(itertools.product(corners, corners))  
    vectors += list(zip(sf_random(100_000), sf_random(100_000)))
    # todo

    for a, b in vectors:       
        drive(dut, in_valid=1, a=a, b=b)
        sb.expect(y=M.mul(a, b), info=(hex(a), hex(b)))
        await RisingEdge(dut.clk)
    drive(dut, in_valid=0)
    await sb.drain()


@cocotb.test()
async def bubbles(dut):
    seed()
    M = Model()
    await start(dut)
    sb = Scoreboard(dut, out_signals=["y"], name="sf_mul/bubbles")
    for a, b in zip(sf_random(5_000), sf_random(5_000)):
        v = random.random() < 0.6
        drive(dut, in_valid=int(v), a=a, b=b)
        if v:
            sb.expect(y=M.mul(a, b), info=(hex(a), hex(b)))
        await RisingEdge(dut.clk)
    drive(dut, in_valid=0)
    await sb.drain()
