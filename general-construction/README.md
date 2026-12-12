# One construction, 213 new covering records

The 213 designs in `designs/` all come from one short C program, `pg_trace.c`. Each has fewer
blocks than the record listed on [coveringrepository.com](https://coveringrepository.com) when that
table was read between 23:53 on 11 December and 00:04 on 12 December 2026 (US Pacific time). Together they use 721,310 fewer blocks than the
records they replace. The median design is 4.8% smaller than the previous record, and the
largest cut is C(64,20,6), from 7,063 to 5,460 blocks (22.7% fewer).

The program was written by Gemini (Google), working as an AI agent, during a one-hour timed run on
11 December 2026. The run was organised by Jack Yuan.

## The idea in plain language

A covering design C(v,k,t) is a list of blocks of k points chosen from v points, such that every
group of t points sits together inside at least one block (see the main README for an example). The
aim is to use as few blocks as possible.

**Step 1: place the points in a finite geometry.** A finite projective space PG(t,q) is a geometry
whose coordinates come from a finite number system with q elements, for example arithmetic modulo
3. It has finitely many points, and its "hyperplanes" are the sets of points that satisfy one linear
equation a0·x0 + a1·x1 + ... + at·xt = 0. The program picks v of its points with a fixed
algebraic rule and calls them 1, 2, ..., v.

**Step 2: every t points lie on a hyperplane.** A hyperplane is fixed by its t+1 coefficients a0..at,
up to a common factor. Asking it to pass through t given points gives t linear equations in t+1
unknowns, and such a system always has a non-zero solution. So whatever t points you choose, some
hyperplane contains all of them.

**Step 3: turn each hyperplane into blocks.** For every hyperplane H, look at the chosen points that
lie on it, its "section". If the section has at most k points, it becomes one block, topped up to k
points by a fixed rule. If it has more than k points, it is covered by a smaller (s,k,t) covering
design, where s is the section size. That design is taken from the public La Jolla archive or built
from simple standard rules. By step 2 the union of all these blocks covers every t-subset.

**Step 4: tidy up.** Identical blocks are merged. For 63 of the 213 designs (marked by a
final argument `1` in `MANIFEST.tsv`), a last pass also drops any block whose t-subsets are all
covered by other blocks.

Smallest example: the Fano plane. PG(2,2) has 7 points and 7 lines (its hyperplanes), each line
holding 3 points. Every pair of points lies on a line, so the 7 lines form a C(7,3,2) covering with
7 blocks, which is optimal.

What made this run work was the choice of point sets and parameters, not the principle. The
designs here use five fixed rules for choosing the points (`poly`, `cyclic`, `stride`, `singer`,
`ag2`; usage at the top of `pg_trace.c`) and number systems with q = 2, 3, 4 or 5 elements. The
best rules for each (v,k,t) give hyperplane sections whose sizes sit close to k. Then few points
are wasted in padding, and few sections need to be split.

The general idea of building coverings from hyperplane sections in finite geometry is old. On the
day of this run, another contributor to coveringrepository.com, listed as "Dan M", also posted
records with this kind of construction. The designs here are a separate implementation, and each
one was checked against the live table, Dan M's records included, before release.

## Files

- `designs/C_v_k_t__N.txt.gz`: one gzip-compressed design per file, N blocks, points numbered 1..v.
- `records.csv`: one row per design: `v, k, t, previous_record, new_size, fewer_blocks,
  previous_holder_as_listed_on_site, previous_record_date, checked_live_window_PT`.
- `pg_trace.c`: the generator (C99, no dependencies).
- `MANIFEST.tsv`: for each design, the exact `pg_trace` arguments that produce it.
- `ljcr-archive-designs.tar.gz`: the 1,490 La Jolla Covering Repository archive designs that
  `pg_trace` may use to split oversized sections. They come from Daniel Gordon's archive on Zenodo
  (doi:10.5281/zenodo.24119701), licensed CC-BY-4.0, and are included unchanged.
- `regenerate.sh`: rebuilds every design from scratch and compares it byte for byte.

## How to verify

Check the designs themselves (from the repository root):

```
python3 check_covering.py -j 8 general-construction/designs
```

This takes about 15 minutes with 8 processes.

Rebuild them from the generator (needs a C compiler; takes a few minutes):

```
sh general-construction/regenerate.sh
```

It should end with "213 designs regenerated identically, 0 different". `pg_trace` is
deterministic. Besides the archive designs it reads the 79 designs in `../designs` (this
repository's first release), so those files must stay as they are.

## Credit and license

The designs, `records.csv`, `MANIFEST.tsv` and this README are CC0-1.0, and `pg_trace.c` and
`regenerate.sh` are MIT (see `../LICENSE`). The archive designs in `ljcr-archive-designs.tar.gz`
remain under CC-BY-4.0. Please credit Daniel Gordon's La Jolla Covering Repository when you reuse
them, or any design here whose oversized sections were split with them.
