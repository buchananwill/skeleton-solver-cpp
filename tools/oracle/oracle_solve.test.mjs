// The solve data's gather, proof, index reader and block coverage, each refusal fired on a plant (oracle decision 42).
// Run: node tools/oracle/oracle_solve.test.mjs [upstream-root]
import assert from 'node:assert/strict';
import {readFileSync, rmSync} from 'node:fs';
import {join} from 'node:path';
import {before, describe, it} from 'node:test';
import {boundaryCase, ring} from './boundary_shapes.mjs';
import {writeUnder} from './corpus.mjs';
import {SOLVE_DIRECTORY} from './data_sets.mjs';
import {
    ENVELOPE_CUTS, ROOT, dropFirst, emptyDirectory, plantedCopy, refusesEachCut, rewrite,
} from './oracle_test_support.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {findGaps, unreachedBlocksOf} from './solve_coverage.mjs';
import {assertNoOutlinePredicate, gatherSolveCases} from './solve_corpus.mjs';
import {gatherSolve} from './solve_data.mjs';
import {solveCaseId} from './solve_families.mjs';
import {formatSolveIndex, parseSolveIndex, solvePath, writeSolve} from './solve_format.mjs';
import {proveSolveFiles} from './solve_proof.mjs';
import {recordCase} from './solve_record.mjs';
import {SOLVER_FILES, UNREACHED_BLOCKS} from './solve_unreached.mjs';
import {readPinnedSources} from './upstream_checkout.mjs';
import {loadUpstream} from './upstream_modules.mjs';

describe('the solve data', () => {
    const SQUARE = 'roster_reversed/single_square';
    const REFUSED = 'weighted_rosters/invisible_vertex_rectangle';
    let upstream;
    let gathered;
    let written;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        gathered = gatherSolve(upstream);
        written = emptyDirectory('solve');
        writeSolve(gathered, join(written, SOLVE_DIRECTORY));
    });

    const planted = plant => plantedCopy(written, 'solve-plant', plant);
    const failuresOf = copy => proveSolveFiles(gathered, copy);
    const plantedFile = (path, change) => failuresOf(planted(directory =>
        rewrite(directory, `${SOLVE_DIRECTORY}/${path}`, change)));
    const recordNamed = id => gathered.records.find(({item}) => `${item.family}/${item.name}` === id);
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

    it('marks the 27-gon with DIFF-67 and nothing else', () => {
        const marked = gathered.cases.filter(({deviation}) => deviation !== null)
            .map(item => [solveCaseId(item), item.deviation]);
        assert.deepEqual(marked, [['sort_regular_27', 'diff_67']]);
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
            writeUnder(directory, `${SOLVE_DIRECTORY}/${solvePath(recordNamed(REFUSED).item, 'trace')}`, 'planted\n')));
        assert.ok(refusedFiles.some(failure => failure.startsWith('surplus: ')));
        assert.ok(readFileSync(join(written, SOLVE_DIRECTORY, solvePath(recordNamed(SQUARE).item, 'trace')), 'utf8')
            .startsWith('skeleton_trace 1'));
    });

    it('fails on a changed result, a missing file, a surplus file and a changed index', () => {
        const file = solvePath(recordNamed(SQUARE).item, 'case');
        const changed = plantedFile(file, text => text.replace(/^complete 1$/m, 'complete 0'));
        assert.ok(changed.includes(`${SOLVE_DIRECTORY}/${file}: differs from the live gather`));
        const trace = solvePath(recordNamed(SQUARE).item, 'trace');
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
    });

    it('fails where a case meets an outline predicate', () => {
        const bowTie = boundaryCase('exhibits', 'bow_tie', ring([[0, 0], [10, 10], [10, 0], [0, 10]]));
        assert.throws(() => assertNoOutlinePredicate(upstream, [bowTie]),
            /exhibits_bow_tie meets the outline predicates/);
    });

    it('fails where a single-loop step is of several rings, and not a holed one', () => {
        const severalRings = {...upstream, ringsOfWavefront: () => [[0, 1, 2], [3, 4, 5]]};
        const {item} = recordNamed(SQUARE);
        assert.throws(() => recordCase(severalRings, item, solveCaseId),
            /input 0 of boundary 0 is a step of 2 rings/);
        const holed = {...item, options: {holes: [{vertices: ring([[2, 2], [4, 2], [4, 4], [2, 4]])}]}};
        assert.doesNotThrow(() => recordCase(severalRings, holed, solveCaseId));
    });

    describe('the index', () => {
        it('reads back what it wrote, and writes again what it read', () => {
            const text = formatSolveIndex(gathered.cases);
            const read = parseSolveIndex(text);
            assert.deepEqual(read, gathered.cases.map(({family, name, deviation}) => ({family, name, deviation})));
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

    describe('the block coverage', () => {
        const BY_TIME = {file: 'coincident-events', fn: 'canonicalEventOrder', block: '{ return byTime; }'};
        const named = (blocks, wanted) => blocks.some(block => Object.entries(wanted).every(([key, value]) =>
            block[key] === value));

        it('sees a block reached by one case and not by another', () => {
            const caseNamed = name => gathered.cases.find(item => item.name === name);
            const castle = unreachedBlocksOf(upstream, [caseNamed('castle_triangle_completion')]);
            const square = unreachedBlocksOf(upstream, [caseNamed('single_square')]);
            assert.equal(named(castle, BY_TIME), false);
            assert.equal(named(square, BY_TIME), true);
        });

        it('fails on an unreached block that no entry accounts for, and an entry that names no unreached block', () => {
            const unreached = [{file: 'wall-time', fn: 'datingWallOf', block: 'return undefined;'}];
            const stale = {file: 'wall-time', fn: 'gapOnFasterWall', block: 'x', verdict: 'stage_test', by: 'a'};
            assert.deepEqual(findGaps(unreached, []),
                ["wall-time: datingWallOf: no case reaches 'return undefined;', and the reviewed list has no entry"]);
            assert.deepEqual(findGaps(unreached, [{...unreached[0], verdict: 'stage_test', by: 'a'}]), []);
            assert.deepEqual(findGaps(unreached, [{...unreached[0], verdict: 'stage_test', by: 'a'}, stale]),
                ["the reviewed list names wall-time: gapOnFasterWall: 'x', which is reached or absent"]);
        });

        it('keeps each reviewed entry to one verdict, one block and a file that node 7 ports', () => {
            const names = UNREACHED_BLOCKS.map(({file, fn, block}) => `${file}|${fn}|${block}`);
            assert.equal(new Set(names).size, names.length);
            for (const {file, verdict, by} of UNREACHED_BLOCKS) {
                assert.ok(SOLVER_FILES.includes(file));
                assert.ok(['not_ported', 'stage_test'].includes(verdict));
                assert.ok(by.length > 0);
            }
        });
    });
});
