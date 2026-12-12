# Local-search records, 11 December 2026

The 66 designs in `designs/` each have fewer blocks than the record listed on
[coveringrepository.com](https://coveringrepository.com) when that table was read between 23:53 on 11 December and 00:04 on 12 December 2026 (US Pacific time). Together they use 333 fewer blocks than the records they replace. They
were found during a one-hour timed run on 11 December 2026 by two AI agents, Gemini (Google,
61 designs) and Claude (Anthropic, 5 designs). The run was organised by Jack Yuan.
`records.csv` says which agent found each design.

## How they were found

These designs, like the first release in `../designs`, are local-search improvements of existing
designs. Each search started from a design that was already known: the previous record holder's
design from the La Jolla archive (Zenodo, CC-BY-4.0), one of this repository's first-release
designs, or a design read off a neighbouring cell (for example, keeping only the blocks of a
(v+1,k+1,t+1) design that contain one chosen point, then deleting that point). The program then
deleted blocks and repaired the t-subsets left uncovered, keeping each smaller design that
passed the checker. The search methods were weighted local search, simulated annealing, and
merging two nearby blocks into one. Each design is therefore a modification of an earlier
one, and credit is shared with that design's author. For these cells the site's record table lists the
holder as "Known design", with details in its notes for each cell.

Six of these designs improve on this repository's own first-release designs for the same cells: C(34,19,8) 1118 to 1117, C(35,18,8) 2266 to 2249, C(36,18,7) 977 to 959, C(41,24,7) 225 to 224, C(55,19,6) 3967 to 3952 and C(75,20,5) 2807 to 2798. The first-release files stay unchanged in `../designs`, because the generator in `../general-construction` reads them.

Nine further cells from the same run had already been overtaken on the site when the table was read, and are left out.

## Files

- `designs/C_v_k_t__N.txt`: one design per file, N blocks, points numbered 1..v.
- `records.csv`: `v, k, t, previous_record, new_size, fewer_blocks,
  previous_holder_as_listed_on_site, previous_record_date, checked_live_window_PT, found_by`.

Verify from the repository root with `python3 check_covering.py -j 8 search-2026-12-11/designs`.
