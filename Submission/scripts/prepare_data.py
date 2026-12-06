"""Prepare uint64 key files for static PGM experiments. Python 3.10+, standard library only."""
import argparse
import hashlib
import json
import mmap
import platform
import random
import struct
from pathlib import Path

HEADER = struct.Struct('<Q')
FORMATS = {32: struct.Struct('<I'), 64: struct.Struct('<Q')}
MAX_KEY = 2**64 - 2  # Leave the top uint64 value available as a sentinel.

def write_keys(out, keys, n, record):
    sidecar = out.with_suffix(out.suffix + '.json')
    if out.exists() or sidecar.exists():
        raise ValueError('Output or sidecar already exists. Choose a new --out.')
    if not out.parent.is_dir():
        raise ValueError('Output directory must exist.')
    digest = hashlib.sha256()
    header = HEADER.pack(n)
    with out.open('xb') as f:
        f.write(header)
        digest.update(header)
        buf = bytearray()
        count = 0
        previous = -1
        for key in keys:
            if not previous <= key <= MAX_KEY:
                raise ValueError('Keys must be sorted and must not contain UINT64_MAX.')
            previous = key
            buf.extend(HEADER.pack(key))
            count += 1
            if len(buf) >= 1_048_576:
                f.write(buf)
                digest.update(buf)
                buf.clear()
        if count != n:
            raise ValueError('Unexpected output record count.')
        f.write(buf)
        digest.update(buf)
    record.update(output=out.name, output_records=n, output_bits=64,
                  format='little endian: uint64 count then sorted uint64 keys',
                  python=platform.python_version(), sha256=digest.hexdigest())
    with sidecar.open('x', encoding='utf-8') as f:
        json.dump(record, f, indent=2)
        f.write('\n')
    print(f'Wrote {n:,} keys to {out} (SHA-256 {record["sha256"]})')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    cmds = parser.add_subparsers(dest='command', required=True)
    syn = cmds.add_parser('synthetic')
    syn.add_argument('--distribution', choices=('uniform','lognormal'), required=True)
    syn.add_argument('--seed', type=int, default=555)
    sample = cmds.add_parser('sample')
    sample.add_argument('--input', type=Path, required=True)
    sample.add_argument('--bits', type=int, choices=(32, 64), required=True)
    for cmd in (syn, sample):
        cmd.add_argument('--n', type=int, required=True)
        cmd.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    if args.n < 1:
        parser.error('--n must be positive')
    if args.command == 'synthetic':
        if args.n > 10_000_000:
            parser.error('Use --n <= 10000000 for the in-memory generator')
        rng = random.Random(args.seed)
        if args.distribution == 'uniform':
            keys = [rng.getrandbits(48) for _ in range(args.n)]
            spec = {'bits': 48, 'replacement': True}
        else:
            keys = [int(rng.lognormvariate(20.0, 1.0)) for _ in range(args.n)]
            spec = {'mu': 20.0, 'sigma': 1.0, 'rounding': 'floor'}
        keys.sort()
        write_keys(args.out, keys, args.n, {'kind':'synthetic', 'distribution':args.distribution, 'seed':args.seed, 'parameters':spec})
    else:
        fmt = FORMATS[args.bits]
        with args.input.open('rb') as f:
            header = f.read(8)
            if len(header) != 8:
                parser.error('Missing SOSD count header')
            n = HEADER.unpack(header)[0]
            if args.input.stat().st_size != 8 + n * fmt.size or args.n > n:
                parser.error('File length, --bits or requested sample size does not match the header')
            with mmap.mmap(f.fileno(), length=0, access=mmap.ACCESS_READ) as m:
                positions = (n//2,) if args.n == 1 else (i*(n-1)//(args.n-1) for i in range(args.n))
                keys = (fmt.unpack_from(m, 8 + pos*fmt.size)[0] for pos in positions)
                write_keys(args.out, keys, args.n, {'kind':'SOSD fixed-rank sample', 'input_file':args.input.name,
                    'input_records':n, 'input_bits':args.bits, 'rule':'floor(i*(N-1)/(n-1)); N//2 for n=1',
                    'input_checksum_note':'Verify decompressed input MD5 against SOSD download.sh separately.'})

if __name__ == '__main__':
    main()
