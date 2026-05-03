```

                                                =================================================
                                                                     LOOGAL
                                                             Google your own machine.
                                                =================================================
```
Loogal is a tiny local-first visual search engine.

Give it an image.
Give it a directory.
It learns what it needs.
It searches what it sees.
It explains what happened.

No cloud.
No account.
No database server.
No Python required.
No silent failure.

------------------------------------------------------------
THE CORE COMMAND
------------------------------------------------------------

  loogal search target.png ~/Pictures

Meaning:

  Here is what I am looking for.
  Search this place.
  Show me what matches.

If the directory has never been learned before, Loogal does not
fail. It learns the directory, builds the needed records and
signatures, then continues the search.

Missing data becomes work.
Work becomes memory.
Memory becomes search.

------------------------------------------------------------
WHAT FINISHED V0 OFFERS
------------------------------------------------------------

Loogal V0 provides:

  loogal search <image> <directory>
      Search a directory for visually similar images.

  loogal learn <directory>
      Pre-index a directory before searching.

  loogal scan <directory>
      Walk a directory and record what exists.

  loogal remember <directory>
      Save a searchable location.

  loogal places
      List remembered locations.

  loogal why <id>
      Explain why a result matched.

  loogal from <id>
      Show where a result came from.

  loogal where
      Show Loogal config, data, records, signatures, and log paths.

  loogal health
      Check system state.

  loogal fix
      Repair missing folders, indexes, and recoverable state.

------------------------------------------------------------
THE SEARCH EXPERIENCE
------------------------------------------------------------

Run:

  loogal search ~/Desktop/target.png ~/Pictures

Get:

  1. ~/Pictures/chart.png
  2. ~/Pictures/screenshot.jpg
  3. ~/Pictures/diagram.png

Also available:

  loogal search ~/Desktop/target.png ~/Pictures --json

So humans can read it,
scripts can use it,
GUIs can wrap it,
and future systems can build on it.

------------------------------------------------------------
THE ENGINE
------------------------------------------------------------

Finished V0 uses Loogal Native Vector 1:

  LNV-1

A native C visual signature made from:

  perceptual hash
  difference hash
  average hash
  color histogram
  edge histogram
  aspect ratio
  brightness
  contrast

It is not cloud AI.
It is not a Python model.
It is not a hidden service.

It is fast, local, inspectable visual memory.

------------------------------------------------------------
THE CORE PROMISE
------------------------------------------------------------

Every command produces:

  1. Human-readable output
  2. Machine-readable JSON with --json
  3. Timestamped JSONL logs

No dead screens.
No trapped output.
No mystery state.

If something stalls, stops, breaks, or hurts,
Loogal leaves a trail.

------------------------------------------------------------
STORAGE
------------------------------------------------------------

Loogal stores its memory in plain, inspectable files:

  ~/.config/loogal/
    config.json

  ~/.local/share/loogal/
    records.jsonl
    places.jsonl
    last_results.json

    records/by_id/
    places/by_id/

    signatures/
      lnv1.bin
      lnv1.idx

    logs/
      loogal.jsonl
      search.jsonl
      learn.jsonl
      errors.jsonl

    cache/
      previews/

History stays append-only.
Current state stays deduped.
Search stays clean.

------------------------------------------------------------
BUILD
------------------------------------------------------------

Requirements:

  gcc
  make
  Linux

Build:

  make

Test:

  make test

Run:

  ./loogal search target.png ~/Pictures

------------------------------------------------------------
EXAMPLES
------------------------------------------------------------

Learn first:

  ./loogal learn ~/Pictures

Search:

  ./loogal search ~/Desktop/target.png ~/Pictures

Explain a match:

  ./loogal why 1

Find its source:

  ./loogal from 1

List remembered places:

  ./loogal places

Inspect logs:

  tail -n 50 ~/.local/share/loogal/logs/loogal.jsonl

------------------------------------------------------------
WHY THIS SMALL PACKAGE MATTERS
------------------------------------------------------------

Loogal gives your machine a visual memory layer.

It can learn folders,
remember image signatures,
compare visuals,
rank matches,
explain results,
and preserve logs for every step.

For such a small binary, it offers the spine of something much
larger:

  local visual search
  deduplication
  screenshot recall
  image memory
  GUI-ready results
  scriptable machine vision
  future PDF and document visual search

------------------------------------------------------------
THE FINISHED V0 STANDARD
------------------------------------------------------------

Loogal V0 is complete when this works:

  loogal learn ~/Pictures
  loogal search ~/Desktop/target.png ~/Pictures
  loogal why 1
  loogal from 1

And every step is:

  local
  logged
  inspectable
  scriptable
  recoverable

------------------------------------------------------------
DESIGN PHILOSOPHY
------------------------------------------------------------

Small tool.
Open seams.
Readable files.
Inspectable state.
Logs everywhere.
No hidden magic.
Built alone.
Designed to join.

Make search feel like magic.
Make everything else explainable.
```
============================================================
                    LOOGAL V0
          The visual memory layer of your machine.
============================================================
```
