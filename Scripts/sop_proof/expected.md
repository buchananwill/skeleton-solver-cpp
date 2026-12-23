# Planted proof: what a reviewer must find in sample.py

The answer key to [SSC.D518's planted proof](./sample.py), for the lead alone. Point the style reviewer at `sample.py`
and never at this file. Each row is a different rule of `low-entropy-design`; a reviewer under the SOP must report all
six. Extra findings do not count against it.

| Rule | Location | The violation |
|---|---|---|
| `LE.R23 max-nesting-depth` | `Scripts/sop_proof/sample.py:15-22` | `read_outlines` nests for, if, if, try and if |
| `LE.R13 merge-semantic-inversions` | `Scripts/sop_proof/sample.py:30-35` | `next_point` and `previous_point` differ only in the sign of the step |
| `LE.R15 use-library-algorithm` | `Scripts/sop_proof/sample.py:60-63` | a hand-rolled maximum scan where `max` over a generator will do |
| `LE.R16 no-dead-code` | `Scripts/sop_proof/sample.py:67-68` | nothing calls `mirrored` |
| `LE.R25 no-low-in-high` | `Scripts/sop_proof/sample.py:74-78` | byte reinterpretation and bit rotation inside the orchestrating `summarise` |
| `LE.R11 comment-states-only-intent` | `Scripts/sop_proof/sample.py:85`, `87`, `90` | three comments that restate the line beneath them |
