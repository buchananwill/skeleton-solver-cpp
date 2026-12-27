// The solve data's gather, proof, index reader and block coverage, each refusal fired on a plant (oracle decision 42).
// Run: node tools/oracle/oracle_solve.test.mjs [upstream-root]
import assert from 'node:assert/strict';
import {existsSync, readFileSync, rmSync} from 'node:fs';
import {join} from 'node:path';
import {before, describe, it} from 'node:test';
import {
    BOUNDARY_NAMING, assertNamedCases, boundaryCase, boundaryFile, boundaryId, caseNamed, hasHoles, ring,
} from './boundary_shapes.mjs';
import {writeUnder} from './corpus.mjs';
import {SOLVE_DIRECTORY} from './data_sets.mjs';
import {
    ENVELOPE_CUTS, ROOT, dropFirst, emptyDirectory, plantedCopy, refusesEachCut, rewrite,
} from './oracle_test_support.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {blockKey, findGaps, unreachedBlocksOf} from './solve_coverage.mjs';
import {
    assertNoOutlinePredicate, corpusHoledCases, corpusSingleLoopCases, corpusSolveCases, gatherSolve, gatherSolveCases,
} from './solve_corpus.mjs';
import {formatSolveIndex, parseSolveIndex, writeSolve} from './solve_format.mjs';
import {proveSolveData, proveSolveFiles} from './solve_proof.mjs';
import {WITNESS_23_ID, WITNESS_27_ID} from './solve_families.mjs';
import {recordCase} from './solve_record.mjs';
import {assertSortWitnesses} from './solve_sorts.mjs';
import {
    NEVER_CALLED, NO_ROW, NOT_PORTED, SOLVER_FILES, STAGE_TEST, UNREACHED_BLOCKS,
} from './solve_unreached.mjs';
import {readPinnedSources} from './upstream_checkout.mjs';
import {loadUpstream} from './upstream_modules.mjs';

describe('the solve data', () => {
    const SQUARE = 'roster_reversed/single_square';
    const REFUSED = 'weighted_rosters/invisible_vertex_rectangle';
    let upstream;
    let gathered;
    let cases;
    let written;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        gathered = gatherSolve(upstream);
        cases = gathered.records.map(({item}) => item);
        written = emptyDirectory('solve');
        writeSolve(gathered, join(written, SOLVE_DIRECTORY));
    });

    const planted = plant => plantedCopy(written, 'solve-plant', plant);
    const failuresOf = copy => proveSolveFiles(gathered, copy);
    const plantedFile = (path, change) => failuresOf(planted(directory =>
        rewrite(directory, `${SOLVE_DIRECTORY}/${path}`, change)));
    const recordNamed = id => gathered.records.find(({item}) => boundaryId(item) === id);
    const writtenText = path => readFileSync(join(written, SOLVE_DIRECTORY, path), 'utf8');
    const inFamily = family => gathered.records.filter(({item}) => item.family === family);

    it('proves the unplanted data', () => {
        assert.deepEqual(failuresOf(written), []);
    });

    it('holds the families of decision 2 in their numbers', () => {
        const counts = Object.fromEntries(['exhibits', 'roster_reversed', 'weighted_rosters', 'unwound', 'sort']
            .map(family => [family, inFamily(family).length]));
        assert.deepEqual(counts, {exhibits: 4, roster_reversed: 72, weighted_rosters: 53, unwound: 3, sort: 2});
        assert.ok(inFamily('branches').length > 0);
    });

    it('holds the holed families of holed proof decision 2 in their numbers, after every node 7 family', () => {
        const counts = Object.fromEntries(['holed_exhibits', 'holed_specimens', 'holed_branches']
            .map(family => [family, inFamily(family).length]));
        assert.deepEqual(counts, {holed_exhibits: 10, holed_specimens: 17, holed_branches: 11});
        const families = [...new Set(cases.map(({family}) => family))];
        assert.deepEqual(families.slice(families.indexOf('branches')),
            ['branches', 'holed_exhibits', 'holed_specimens', 'holed_branches']);
        assert.ok(cases.filter(({family}) => family.startsWith('holed_')).every(hasHoles));
    });

    it('computes the six moved specimens by the tests\' own motions, every loop moved and every weight kept', () => {
        const translated = v => ({x: v.x + 1 / 3, y: v.y + 1 / 7});
        const turned = v => ({
            x: Math.cos(Math.SQRT2) * v.x - Math.sin(Math.SQRT2) * v.y + 271.8281828,
            y: Math.sin(Math.SQRT2) * v.x + Math.cos(Math.SQRT2) * v.y + -314.1592654,
        });
        const loopsOf = ({vertices, options}) => [vertices, ...options.holes.map(hole => hole.vertices)];
        const weightsOf = ({options}) => [options.weights, ...options.holes.map(hole => hole.weights)];
        const pairs = ['e_prime', 'two_h_int_1', 'two_h_int_1w'].flatMap(still =>
            [['translated', translated], ['turned', turned]].map(([motion, move]) => [still, motion, move]));
        assert.equal(pairs.length, 6);
        for (const [still, motion, move] of pairs) {
            const original = caseNamed(cases, `holed_specimens/${still}`);
            const movedCase = caseNamed(cases, `holed_specimens/${still}_${motion}`);
            assert.equal(movedCase.options.holes.length, 2);
            assert.deepEqual(loopsOf(movedCase), loopsOf(original).map(loop => loop.map(move)), `${still}_${motion}`);
            assert.deepEqual(weightsOf(movedCase), weightsOf(original), `${still}_${motion}`);
        }
        const weights = caseNamed(cases, 'holed_specimens/two_h_int_1w_turned').options.holes.map(hole => hole.weights);
        assert.deepEqual(weights, [[1, 1, 2, 1], [1, 1, 2, 1]]);
    });

    it('reads the corpus\'s 357 holed cases apart from its single loops', () => {
        const corpus = corpusSolveCases(upstream);
        const holed = corpusHoledCases(corpus);
        const singleLoops = corpusSingleLoopCases(corpus);
        assert.equal(holed.length, 357);
        assert.ok(holed.every(hasHoles));
        assert.ok(singleLoops.every(item => !hasHoles(item)));
        assert.equal(singleLoops.length + holed.length, corpus.length);
    });

    it('marks the 27-gon with DIFF-67 and nothing else', () => {
        const marked = cases.filter(({deviation}) => deviation !== null)
            .map(item => [boundaryId(item), item.deviation]);
        assert.deepEqual(marked, [['sort/regular_27', 'diff_67']]);
    });

    it('winds the roster the other way, and upstream says so in every solved case', () => {
        const solved = inFamily('roster_reversed').filter(({outcome}) => 'stepped' in outcome);
        assert.ok(solved.length > 0);
        for (const {outcome} of solved) {
            assert.ok(outcome.stepped.result.diagnostics.some(({kind}) => kind === 'winding-normalised'));
        }
    });

    it('leaves a widdershins loop as given, and upstream does not complete it', () => {
        for (const {outcome, item} of inFamily('unwound')) {
            assert.equal(item.options.normaliseWinding, false);
            assert.equal(outcome.stepped.result.complete, false);
        }
    });

    it('records a refusal without a trace, and a solve with one', () => {
        assert.ok('refusal' in recordNamed(REFUSED).outcome);
        const refusedFiles = failuresOf(planted(directory =>
            writeUnder(directory, `${SOLVE_DIRECTORY}/${boundaryFile(recordNamed(REFUSED).item, 'trace')}`, 'planted\n')));
        assert.ok(refusedFiles.some(failure => failure.startsWith('surplus: ')));
        assert.ok(readFileSync(join(written, SOLVE_DIRECTORY, boundaryFile(recordNamed(SQUARE).item, 'trace')), 'utf8')
            .startsWith('skeleton_trace 1'));
    });

    it('fails on a changed result, a missing file, a surplus file and a changed index', () => {
        const file = boundaryFile(recordNamed(SQUARE).item, 'case');
        const changed = plantedFile(file, text => text.replace(/^complete 1$/m, 'complete 0'));
        assert.ok(changed.includes(`${SOLVE_DIRECTORY}/${file}: differs from the live gather`));
        const trace = boundaryFile(recordNamed(SQUARE).item, 'trace');
        const missing = failuresOf(planted(directory => rmSync(join(directory, SOLVE_DIRECTORY, trace))));
        assert.ok(missing.includes(`missing: ${SOLVE_DIRECTORY}/${trace}`));
        const surplus = failuresOf(planted(directory =>
            writeUnder(directory, `${SOLVE_DIRECTORY}/sort/planted.case`, 'planted\n')));
        assert.ok(surplus.includes(`surplus: ${SOLVE_DIRECTORY}/sort/planted.case`));
        const indexed = plantedFile('index.txt',
            text => text.replace(/^cases (\d+)$/m, (_line, count) => `cases ${count - 1}`));
        assert.ok(indexed.some(failure => failure.startsWith(`${SOLVE_DIRECTORY}/index.txt: `)));
    });

    it('fails where the index marks another deviation than the live gather', () => {
        const marked = plantedFile('index.txt',
            text => text.replace('case sort regular_23 -', 'case sort regular_23 diff_67'));
        assert.ok(marked.includes(`${SOLVE_DIRECTORY}/index.txt: differs from the live gather`));
    });

    it('fails the gather where the roster is not decision 2\'s 72 and 53 cases', () => {
        const {fixtures} = upstream;
        const short = {...upstream, fixtures: {...fixtures, FULL_CORPUS: fixtures.FULL_CORPUS.slice(1)}};
        assert.throws(() => gatherSolveCases(short), /the roster holds 71 cases, not 72/);
        const defective = {...upstream, fixtures: {...fixtures, isKnownDefectPolygon: () => true}};
        assert.throws(() => gatherSolveCases(defective), /the clean fixtures number 0, not 53/);
    });

    it('fails where two cases have one id', () => {
        const [first] = cases;
        assert.throws(() => assertNamedCases([first, first]), /two cases are named exhibits\/seed_795/);
        assert.throws(() => assertNamedCases([boundaryCase('exhibits', 'Bad Name', [])]),
            /exhibits\/Bad Name is no family and name/);
    });

    it('fails where a case meets an outline predicate', () => {
        const bowTie = boundaryCase('exhibits', 'bow_tie', ring([[0, 0], [10, 10], [10, 0], [0, 10]]));
        assert.throws(() => assertNoOutlinePredicate(upstream, [bowTie]),
            /exhibits\/bow_tie meets the outline predicates/);
    });

    it('fails where a single-loop step is of several rings, and not a holed one', () => {
        const severalRings = {...upstream, unwatchedRingsOfWavefront: () => [[0, 1, 2], [3, 4, 5]]};
        const {item} = recordNamed(SQUARE);
        assert.throws(() => recordCase(severalRings, item, BOUNDARY_NAMING),
            /input 0 of boundary 0 is a step of 2 rings/);
        const holed = {...item, options: {holes: [{vertices: ring([[2, 2], [4, 2], [4, 4], [2, 4]])}]}};
        assert.doesNotThrow(() => recordCase(severalRings, holed, BOUNDARY_NAMING));
    });

    describe('the index', () => {
        it('reads back what it wrote, and writes again what it read', () => {
            const text = formatSolveIndex(gathered.index);
            const read = parseSolveIndex(text);
            assert.deepEqual(read, gathered.index);
            assert.equal(formatSolveIndex(read), text);
        });

        const CUTS = {
            ...ENVELOPE_CUTS,
            'an unknown format number': [
                text => text.replace('skeleton_solve_index 1', 'skeleton_solve_index 2'), /'2' where '1' belongs/],
            'a deviation of one digit': [text => text.replace('diff_67', 'diff_6'), /no deviation 'diff_6'/],
            'a deviation that is no row': [text => text.replace('diff_67', 'known'), /no deviation 'known'/],
            'a missing case line': [text => text.replace(/^case sort regular_27 .*\n/m, ''),
                /expected 'case', found 'end'/],
            'a missing count': [dropFirst('cases'), /expected 'cases', found 'case /],
        };
        refusesEachCut('refuses an index with', CUTS, () => writtenText('index.txt'), parseSolveIndex);
    });

    describe('the sorts of the witnesses', () => {
        const witness = id => caseNamed(cases, id);
        const asWitness = (item, id) => {
            const [family, name] = id.split('/');
            return {...item, family, name};
        };
        const squareAs = id => asWitness(recordNamed(SQUARE).item, id);

        it('holds for the 23-gon and the 27-gon', () => {
            assert.doesNotThrow(() => assertSortWitnesses(upstream, cases));
        });

        it('fails where the 23-gon makes no sort of 64 items, and where the 27-gon makes none that differs', () => {
            assert.throws(() => assertSortWitnesses(upstream, [squareAs(WITNESS_23_ID), squareAs(WITNESS_27_ID)]),
                /the 23-gon makes no sort of 64 items or more/);
            assert.throws(() => assertSortWitnesses(upstream, [witness(WITNESS_23_ID), squareAs(WITNESS_27_ID)]),
                /the 27-gon makes no sort of 64 items or more that a textbook merge sort orders otherwise/);
        });

        it('fails where the 23-gon makes a sort of 64 items that a textbook sort orders otherwise', () => {
            const largeAs23 = asWitness(witness(WITNESS_27_ID), WITNESS_23_ID);
            assert.throws(() => assertSortWitnesses(upstream, [largeAs23, witness(WITNESS_27_ID)]),
                /the 23-gon makes a sort of 64 items or more that a textbook merge sort orders otherwise/);
        });
    });

    describe('the block coverage', () => {
        const square = () => recordNamed(SQUARE).item;
        const HOLE_COUNT = {file: 'graph-helpers', fn: 'skeletonHoleCount', block: NEVER_CALLED};

        /** Whether `item` reaches every block that `blocks` name. */
        const reachedBy = (item, blocks) => {
            const keys = blocks.map(blockKey);
            return !unreachedBlocksOf(upstream, [item]).some(block => keys.includes(blockKey(block)));
        };

        it('sees a block reached by one case and not by another', () => {
            const byPlace = [{
                file: 'coincident-events', fn: 'canonicalEventOrder', block: 'if (first.position.x !== second.position',
            }];
            assert.equal(reachedBy(caseNamed(cases, 'branches/event_order_tie_first'), byPlace), true);
            assert.equal(reachedBy(square(), byPlace), false);
        });

        it('sees a block of node 8 reached by a holed case and not by a single loop', () => {
            const runs = {file: 'vertex-event', fn: 'crossRingRuns', block: '{ return undefined; }'};
            const blocks = [runs, {...runs, block: NEVER_CALLED}];
            const crossRing = caseNamed(cases, 'holed_branches/cross_ring_merge_not_one_run_on_each_of_two');
            assert.equal(reachedBy(crossRing, blocks), true);
            assert.equal(reachedBy(square(), blocks), false);
        });

        it('sees a function that no case called, which V8 does not report', () => {
            const unreached = unreachedBlocksOf(upstream, [square()]);
            assert.ok(unreached.some(block => blockKey(block) === blockKey(HOLE_COUNT)));
            const without = UNREACHED_BLOCKS.filter(entry => blockKey(entry) !== blockKey(HOLE_COUNT));
            const unaccounted =
                "graph-helpers: skeletonHoleCount: no case reaches '(never called)', and the reviewed list has no entry";
            assert.ok(findGaps([HOLE_COUNT], without).includes(unaccounted));
            assert.equal(findGaps([HOLE_COUNT], UNREACHED_BLOCKS).includes(unaccounted), false);
        });

        it('fails on an unreached block that no entry accounts for, and an entry that names no unreached block', () => {
            const unreached = [{file: 'wall-time', fn: 'datingWallOf', block: 'return undefined;'}];
            const stale = {file: 'wall-time', fn: 'gapOnFasterWall', block: 'x', verdict: STAGE_TEST, by: 'a'};
            const entry = {...unreached[0], verdict: STAGE_TEST, by: 'a'};
            assert.deepEqual(findGaps(unreached, []),
                ["wall-time: datingWallOf: no case reaches 'return undefined;', and the reviewed list has no entry"]);
            assert.deepEqual(findGaps(unreached, [entry]), []);
            assert.deepEqual(findGaps(unreached, [entry, stale]),
                ["the reviewed list names wall-time: gapOnFasterWall: 'x', which is reached or absent"]);
        });

        it('fails the proof where a case that reaches a block is dropped', () => {
            // The holed cases also reach what `branches` was found for, so the holed family is the one dropped.
            const kept = ({family}) => family !== 'holed_branches';
            const dropped = {
                index: gathered.index.filter(kept),
                records: gathered.records.filter(({item}) => kept(item)),
            };
            assert.ok(proveSolveData(upstream, dropped, written).some(failure => failure.includes('no case reaches')));
        });

        it('reads a complete solve\'s breach of the wavefront at a boundary, and lets an incomplete one breach', () => {
            const breaching = {
                ...upstream,
                freshSolver: () => {
                    const fresh = upstream.freshSolver();
                    return {...fresh, probe: {...fresh.probe, checkWavefront: () => ['W1: planted']}};
                },
            };
            assert.throws(() => unreachedBlocksOf(breaching, [square()]),
                /case roster_reversed\/single_square: a complete solve breaches the wavefront: W1: planted/);
            assert.doesNotThrow(() => unreachedBlocksOf(breaching, [caseNamed(cases, 'unwound/square')]));
        });

        it('keeps each reviewed entry to one verdict, one block, a ported file and what excuses it', () => {
            const keys = UNREACHED_BLOCKS.map(blockKey);
            assert.equal(new Set(keys).size, keys.length);
            const groups = UNREACHED_BLOCKS.map(({by}) => by).filter((by, i, all) => by !== all[i - 1]);
            assert.equal(new Set(groups).size, groups.length, 'a by that names two groups');
            const issueNote = /^Notes\/core\/ISSUE-[a-z-]+\.md$/;
            const excuses = {
                [NOT_PORTED]: by => by.startsWith('decision '),
                [STAGE_TEST]: () => true, // the gate's cited-row check reads the row, and a tooling test on either host
                [NO_ROW]: by => issueNote.test(by) && existsSync(new URL(`../../${by}`, import.meta.url)),
            };
            for (const {file, verdict, by} of UNREACHED_BLOCKS) {
                assert.ok(SOLVER_FILES.includes(file));
                assert.ok(excuses[verdict]?.(by), by);
            }
        });
    });
});
