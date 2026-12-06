# SOSD wiki dataset — download and sample record

Downloaded on 2026-12-03. Raw files live under `data/raw/` and are git-ignored.

## Source

- Dataset: SOSD `wiki_ts_200M_uint64`
- URL (from the SOSD download script):
  `https://dataverse.harvard.edu/api/access/datafile/:persistentId?persistentId=doi:10.7910/DVN/JGVF9A/SVN8PI`
- Compressed file: `wiki_ts_200M_uint64.zst`, 116,483,593 bytes
- Decompressed file: `wiki_ts_200M_uint64`, 1,600,000,008 bytes
- Records: 200,000,000 (`u64` count header + 200M `u64` keys)
- MD5 (decompressed): `4f1402b1c476d67f77d2da4955432f7d` — **verified match**
- Key range in the sample: 979,672,113 .. 1,216,240,436 (span 236,568,323)

## Samples

Generated with `scripts/prepare_data.py sample`, fixed-rank rule
`floor(i * (N - 1) / (n - 1))`. This preserves the overall distribution but
changes local gaps and duplicate runs; it is not an official pre-built dataset.

| sample | records | SHA-256 | distinct | duplicates | max duplicate run |
|---|---:|---|---:|---:|---:|
| `wiki_1m.bin` | 1,000,000 | `76b7ac027af87ab6545c0bc8669bde0466f4ad5e1e57bf8e4cec8ae5dc71d9eb` | 999,816 | 184 | 105 |
| `wiki_10m.bin` | 10,000,000 | `c5ebf09ad57e7f85ace725c98790758c5e89fd73c3d7fb18bb17b899b0772abe` | 9,997,577 | 2,423 | 1,051 |

## Reproduction commands

```bash
curl -fL --retry 5 --retry-delay 3 -C - \
  -o data/raw/wiki_ts_200M_uint64.zst \
  'https://dataverse.harvard.edu/api/access/datafile/:persistentId?persistentId=doi:10.7910/DVN/JGVF9A/SVN8PI'
zstd -d -f data/raw/wiki_ts_200M_uint64.zst -o data/raw/wiki_ts_200M_uint64
md5sum data/raw/wiki_ts_200M_uint64   # must equal 4f1402b1c476d67f77d2da4955432f7d

python scripts/prepare_data.py sample \
  --input data/raw/wiki_ts_200M_uint64 --bits 64 --n 1000000 --out data/wiki_1m.bin
python scripts/prepare_data.py sample \
  --input data/raw/wiki_ts_200M_uint64 --bits 64 --n 10000000 --out data/wiki_10m.bin
```
