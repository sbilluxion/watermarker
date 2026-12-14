"""Запуск из корня проекта: python3 tests/test_bmp.py"""
import sys
from pathlib import Path
from struct import pack
from subprocess import run
from tempfile import TemporaryDirectory


def bitmap(width, top_down=False, gap=b'', edited=False):
    top = bytes([1, 2, 3]) * width
    if edited:
        top = bytes([1, 2, 99]) + top[3:]
    bottom = bytes([4, 5, 6]) * width
    rows = (top, bottom) if top_down else (bottom, top)
    pad = bytes((-len(top)) % 4)
    data = pad.join(rows) + pad
    offset = 54 + len(gap)
    header = pack('<2sIHHI', b'BM', offset + len(data), 0, 0, offset)
    info = pack('<IiiHHIIiiII', 40, width, -2 if top_down else 2,
                1, 24, 0, len(data), 0, 0, 0, 0)
    return header + info + gap + data


with TemporaryDirectory() as directory:
    tmp = Path(directory)
    if len(sys.argv) > 1:
        executable = Path(sys.argv[1]).resolve()
    else:
        executable = tmp / 'test'
        run(['c++', '-std=c++23', '-Wall', '-Wextra', '-Wpedantic', 'bmp.cpp',
             'tests/bmp_test.cpp', '-o', executable], check=True)

    for width in range(1, 5):
        for top_down in (False, True):
            (tmp / 'input.bmp').write_bytes(bitmap(width, top_down, b'gap'))
            run([executable, str(width)], cwd=tmp, check=True)
            assert (tmp / 'output.bmp').read_bytes() == bitmap(width, edited=True)

    valid = bitmap(2)
    for invalid in (valid[:-1], b'', b'XX' + valid[2:],
                    valid[:28] + b'\x20' + valid[29:],
                    valid[:30] + b'\x01' + valid[31:]):
        (tmp / 'input.bmp').write_bytes(invalid)
        run([executable], cwd=tmp, check=True)
    print('13 tests passed')
