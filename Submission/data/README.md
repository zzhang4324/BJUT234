# Data directory

The generated key files and the raw SOSD archive are not committed. This file
documents how to recreate them; the provenance and checksums for the real-data
sample are in `results/sosd_data.md`.

## Binary key-file format

Little endian:

| bytes | content |
|---|---|
| `0..7` | `uint64` record count `N` |
| `8..` | `N` sorted `uint64` keys, no padding |

Each generated sample also has a `.json` sidecar with the record count, key
range, duplicate count and SHA-256 checksum.

## Synthetic data

```bash
python scripts/prepare_data.py synthetic \
  --distribution uniform --n 1000000 --seed 555 --out data/uniform_1m.bin

python scripts/prepare_data.py synthetic \
  --distribution lognormal --n 10000000 --seed 555 \
  --out data/lognormal_10m.bin
```

`uniform` uses 48-bit keys; `lognormal` uses the generator defaults
`mu=20, sigma=1`.

## SOSD wiki timestamps

Download `wiki_ts_200M_uint64` and verify the decompressed MD5 as described in
`results/sosd_data.md`, then create the fixed-rank samples:

```bash
python scripts/prepare_data.py sample \
  --input data/raw/wiki_ts_200M_uint64 --bits 64 --n 1000000 \
  --out data/wiki_1m.bin

python scripts/prepare_data.py sample \
  --input data/raw/wiki_ts_200M_uint64 --bits 64 --n 10000000 \
  --out data/wiki_10m.bin
```

The raw 1.6 GB file and the generated `.bin` files stay out of Git; the
experiment commands in the top-level README consume them in place.
