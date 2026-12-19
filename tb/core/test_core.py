import cocotb

from nbtb import seed, start

SCENARIOS = [
    (1, 1, "one body: just self-pair, result is zero"),
    (2, 1, "two bodies, one active"),
    (2, 2, "two bodies, both active"),
    (3, 3, "three bodies"),
    (37, 37, "N is not num that us power of 2"),
    (64, 1, "n_act = 1 (most common block irl)"),
    (64, 3, "n_act < P"),
    (64, 64, "all active"),
    (257, 129, "N and n_act are not divisible with P"),
]
# check everything!!!


@cocotb.test()
async def scenarios(dut):
    seed()
    await start(dut)
    # todo
    raise NotImplementedError("TODO(faza 3)")
