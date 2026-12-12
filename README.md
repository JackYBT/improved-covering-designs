# Improved covering designs C(v,k,t)

By Jack Yuan ([@JackYBT](https://github.com/JackYBT)).

This package holds 79 covering designs, each with fewer blocks than the record listed on
[coveringrepository.com](https://coveringrepository.com), the live successor of the La Jolla
Covering Repository, when that table was read on 11 December 2026 between 18:58 and 19:03 US
Pacific time. Every design can be checked exactly with one command (below).

## What is a covering design?

Take the points 1, 2, ..., v. A (v,k,t) covering design is a collection of blocks, each block a set
of k of those points, such that every set of t points lies inside at least one block. The covering
number C(v,k,t) is the smallest number of blocks that can do this. For most (v,k,t) the exact value
is unknown, and the repository lists the smallest design anyone has found so far.

Example: C(5,3,2) = 4. The four blocks {1,2,3}, {1,4,5}, {2,4,5}, {3,4,5} contain all 10 pairs
from {1,...,5}: 12, 13 and 23 lie in the first block; 14, 15 and 45 in the second; 24 and 25 in the
third; 34 and 35 in the fourth. Three blocks cannot do it, because a block of 3 points contains only
3 pairs and 3 x 3 = 9 is less than 10.

## The improvements

"Previous record" is the size shown on coveringrepository.com at the time given in `records.csv`.
"Previous holder" is the creator listed with that record; "LJCR" means a construction made
automatically by the La Jolla Covering Repository.

| C(v,k,t) | previous record | new size | fewer blocks | previous holder (as listed) | method listed | record date |
|---|---:|---:|---:|---|---|---|
| C(68,6,2) | 160 | **159** | 1 | Colin Barker | Constructed using Dynamic Programming | 2008-11-20 |
| C(74,10,2) | 68 | **67** | 1 | LJCR | Multiple of (37,5,2) covering | 2009-01-05 |
| C(75,6,3) | 3905 | **3903** | 2 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(49,7,3) | 654 | **653** | 1 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(71,7,3) | 2069 | **2068** | 1 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(76,7,3) | 2470 | **2469** | 1 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(77,7,3) | 2598 | **2595** | 3 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(78,7,3) | 2681 | **2680** | 1 | Bluskov and Sidorenko | product construction | 2026-02-10 |
| C(86,7,3) | 3599 | **3595** | 4 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(91,7,3) | 4287 | **4286** | 1 | Bluskov and Sidorenko | product construction | 2026-02-14 |
| C(94,7,3) | 4714 | **4703** | 11 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(95,7,3) | 4788 | **4787** | 1 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(97,7,3) | 5168 | **5166** | 2 | Bluskov and Sidorenko | product construction | 2026-02-05 |
| C(44,8,3) | 314 | **313** | 1 | Bluskov and Sidorenko | product construction | 2026-02-18 |
| C(76,8,3) | 1558 | **1557** | 1 | Bluskov and Sidorenko | product construction | 2026-02-20 |
| C(51,12,3) | 129 | **128** | 1 | Jan de Heer and Steve Muir | Dynamic Programming | 2011-10-11 |
| C(95,18,3) | 243 | **242** | 1 | LJCR | Dynamic programming construction | 2025-03-06 |
| C(98,18,3) | 273 | **272** | 1 | LJCR | Dynamic programming construction | 2026-02-19 |
| C(95,24,4) | 443 | **440** | 3 | LJCR | Simple construction from (96,24,4) | 2026-03-06 |
| C(73,20,5) | 2574 | **2564** | 10 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(75,20,5) | 2858 | **2807** | 51 | A. West | Local search | 2024-04-14 |
| C(54,22,5) | 309 | **305** | 4 | Franco Atzeni | Local Search | 2025-04-22 |
| C(41,14,6) | 5058 | **5056** | 2 | A. West | Local search | 2024-02-18 |
| C(34,15,6) | 800 | **798** | 2 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(27,17,6) | 73 | **72** | 1 | Alessandro Jurcovich | not stated | 2024-04-30 |
| C(29,17,6) | 104 | **102** | 2 | Franco Atzeni | local search | 2024-10-03 |
| C(34,17,6) | 311 | **278** | 33 | Franco Atzeni | Local Search | 2025-09-14 |
| C(49,17,6) | 4128 | **4111** | 17 | A. West | Local search | 2023-12-21 |
| C(29,18,6) | 79 | **78** | 1 | Alessandro Jurcovich | not stated | 2024-05-07 |
| C(33,19,6) | 110 | **109** | 1 | Franco Atzeni | local search | 2024-10-02 |
| C(40,19,6) | 408 | **407** | 1 | Franco Atzeni | Local Search | 2025-05-05 |
| C(55,19,6) | 3973 | **3967** | 6 | A. West | Local search | 2024-01-26 |
| C(35,20,6) | 113 | **111** | 2 | A. West | Local search | 2024-10-08 |
| C(33,21,6) | 68 | **65** | 3 | Franco Atzeni | local search | 2024-10-05 |
| C(36,22,6) | 83 | **81** | 2 | LJCR | Dynamic programming construction | 2009-02-04 |
| C(37,22,6) | 91 | **90** | 1 | LJCR | Dynamic programming construction | 2009-02-08 |
| C(49,24,6) | 324 | **323** | 1 | LJCR | Simple construction: combined (48,24,6) and (48,23,5) | 2025-08-19 |
| C(39,25,6) | 66 | **64** | 2 | Giovanni Acerbi | Wheeling Systems Checker 5 | 2023-12-29 |
| C(50,25,6) | 255 | **251** | 4 | Franco Atzeni | local search | 2024-11-04 |
| C(26,14,7) | 504 | **502** | 2 | Bluskov and Sidorenko | union optimization | 2025-09-14 |
| C(23,15,7) | 110 | **106** | 4 | Jan de Heer and Steve Muir | not stated | 2006-02-24 |
| C(27,15,7) | 374 | **370** | 4 | Dietmar Pree | Local search | 2024-07-05 |
| C(28,15,7) | 588 | **587** | 1 | Marco Meoli | not stated | 2018-10-06 |
| C(25,16,7) | 139 | **137** | 2 | Alessandro Jurcovich | not stated | 2024-11-28 |
| C(35,16,7) | 2319 | **2318** | 1 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(36,16,7) | 2682 | **2674** | 8 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(27,17,7) | 143 | **142** | 1 | Franco Atzeni | Local Search | 2025-04-27 |
| C(28,17,7) | 194 | **191** | 3 | Franco Atzeni | Local Search | 2025-09-14 |
| C(29,17,7) | 222 | **218** | 4 | Franco Atzeni | Local Search | 2025-09-14 |
| C(31,18,7) | 244 | **240** | 4 | Franco Atzeni | Local Search | 2025-09-14 |
| C(36,18,7) | 979 | **977** | 2 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(29,19,7) | 112 | **110** | 2 | Giovanni Acerbi | Wheeling Systems Checker 5 | 2024-02-09 |
| C(32,19,7) | 215 | **214** | 1 | Franco Atzeni | Local Search | 2025-09-14 |
| C(33,20,7) | 191 | **190** | 1 | Franco Atzeni | Local Search | 2025-05-09 |
| C(34,20,7) | 220 | **218** | 2 | Franco Atzeni | Local Search | 2025-09-14 |
| C(35,21,7) | 206 | **205** | 1 | Franco Atzeni | Local Search | 2025-09-14 |
| C(36,21,7) | 235 | **231** | 4 | Franco Atzeni | Local Search | 2025-09-14 |
| C(33,22,7) | 99 | **97** | 2 | Jan de Heer and Steve Muir | Private tools | 2015-02-17 |
| C(35,22,7) | 148 | **145** | 3 | LJCR | Dynamic programming construction | 2024-10-04 |
| C(37,22,7) | 213 | **212** | 1 | Franco Atzeni | Local Search | 2025-09-14 |
| C(40,23,7) | 242 | **241** | 1 | Franco Atzeni | Local Search | 2025-09-14 |
| C(41,23,7) | 267 | **263** | 4 | Franco Atzeni | Local Search | 2025-09-14 |
| C(39,24,7) | 173 | **168** | 5 | LJCR | Dynamic programming construction | 2024-10-04 |
| C(41,24,7) | 229 | **225** | 4 | Franco Atzeni | Local Search | 2025-06-16 |
| C(21,14,8) | 193 | **190** | 3 | Luciano Rezende | Using Ininuga, by Uros Boltin | 2014-06-21 |
| C(22,15,8) | 162 | **160** | 2 | Rosario Marino | WSC4 | 2023-12-30 |
| C(23,15,8) | 202 | **198** | 4 | Luciano Rezende | Using Ininuga, by Uros Boltin | 2014-06-21 |
| C(23,16,8) | 142 | **139** | 3 | Alessandro Jurcovich | not stated | 2021-06-24 |
| C(26,16,8) | 367 | **360** | 7 | Dietmar Pree | Local search | 2023-07-24 |
| C(25,17,8) | 150 | **144** | 6 | Mario Pina | private tool | 2011-02-01 |
| C(29,18,8) | 370 | **367** | 3 | Jan de Heer and Steve Muir | Private tools | 2010-03-01 |
| C(33,18,8) | 1487 | **1484** | 3 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(35,18,8) | 2269 | **2266** | 3 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(29,19,8) | 224 | **223** | 1 | Alessandro Jurcovich | not stated | 2023-06-15 |
| C(30,19,8) | 311 | **308** | 3 | Jan de Heer and Steve Muir | Private tools | 2018-01-23 |
| C(34,19,8) | 1119 | **1118** | 1 | Jan de Heer and Steve Muir | Private Tools | 2026-02-28 |
| C(31,20,8) | 275 | **274** | 1 | Jan de Heer and Steve Muir | Private tools | 2019-05-20 |
| C(32,21,8) | 226 | **225** | 1 | Jan de Heer and Steve Muir | Private tools | 2018-02-22 |
| C(35,22,8) | 340 | **328** | 12 | LJCR | Dynamic programming construction | 2025-09-22 |

In total the 79 designs use 304 fewer blocks than the records they replace. They are upper
bounds on C(v,k,t); none is claimed to be optimal.

## Files

- `designs/C_v_k_t__N.txt`: one design per file, where N is its number of blocks. One block per
  line, its k points separated by single spaces, in increasing order. **Points are numbered from 1
  to v (1-based).**
- `records.csv`: one row per design with the columns `v, k, t, previous_record, new_size,
  previous_holder_as_listed_on_site, checked_live_at_PT` (the time the live table was read for that
  cell, US Pacific time).
- `check_covering.py`: a standalone exact checker (Python 3.8 or newer, standard library only).
- `LICENSE`: CC0-1.0 for the designs and data, MIT for the checker.

## How to verify

```
python3 check_covering.py designs
```

For every file in `designs/` this confirms that each line has k distinct points from 1..v, that the
file has exactly N blocks, and that every one of the C(v,t) possible t-subsets lies in some block. It
prints one line per file and exits with status 0 only if all files pass. The whole folder takes
about 2 minutes on one core; add `-j 8` to use 8 processes. One file with explicit parameters:
`python3 check_covering.py 21 14 8 designs/C_21_14_8__190.txt`. `python3 check_covering.py
--selftest` runs small built-in cases, including the C(5,3,2) example above and broken designs that
must be rejected.

How the checker works: a t-subset c1 < c2 < ... < ct of {0,...,v-1} has the unique rank
comb(c1,1) + comb(c2,2) + ... + comb(ct,t), a number from 0 to comb(v,t) - 1. The checker marks
the rank of every t-subset of every block in a byte array and counts what is left unmarked. The
largest case here, C(55,19,6) with 3967 blocks, has 107,632,644 t-subsets inside its blocks
(counted with repeats) to mark among 28,989,675 possible ones; it takes about 6 seconds.

Before release every design also passed a second, separately written checker (in C) that takes each
t-subset in turn and searches the blocks for one containing it.

## How these were found

Each design started from the previous record holder's design for the same (v,k,t), taken from the
La Jolla Covering Repository archive. We removed a block and repaired the t-subsets left uncovered
by computer search, repeating while the repair succeeded, using an AI-written local-search program.
Each new design is therefore a small modification of the previous holder's design, and credit for
it is shared with them.

## Credits

- The previous record holders, named per design in the table above and in `records.csv`.
- The La Jolla Covering Repository, maintained for 30 years by Daniel Gordon with contributions from
  more than a hundred people. Its frozen archive supplied the starting designs: Daniel Gordon,
  *La Jolla Coverings Repository*, Zenodo, doi:10.5281/zenodo.24119701, licensed CC-BY-4.0.
- [coveringrepository.com](https://coveringrepository.com), the live successor of the La Jolla
  repository, for the current record table used to check that these designs are new.
- The search program uses weighted local search, a published method for covering problems; one
  round of its development drew on the method description of W. van Staden's open-source covering
  design tool (github.com/WynandVStaden/covering-design-records).

## Status

These designs have not been submitted to coveringrepository.com. Its table changes often: 5
further designs from the same search had already been overtaken on the site by the time of this
check and are left out.
Each record here was current at the time listed in `records.csv`; see the site for the present state.

## License

The designs, `records.csv` and this README are dedicated to the public domain under CC0-1.0. The
checker `check_covering.py` is under the MIT License. Both texts are in `LICENSE`, clearly
separated. The starting designs came from the CC-BY-4.0 archive credited above; please keep that
credit and the credit to the previous holders when you reuse the designs.
