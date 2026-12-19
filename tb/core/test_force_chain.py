# mani things to todo
import cocotb

from nbmodel import Model  # noqa: F401
from nbtb import seed, start


def pack_jpred(jp, first, last):
    # todo
    raise NotImplementedError


def unpack_result(v):
    #todo
    raise NotImplementedError


@cocotb.test()
async def one_round(dut):
    seed()
    await start(dut)
    # TODO(faza 3)
    raise NotImplementedError("todo: one round test")
