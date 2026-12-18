// The boundary data's gather, proof and reader, each refusal fired on a plant (oracle decision 42).
// Run: node tools/oracle/oracle_boundary.test.mjs [upstream-root]
import assert from 'node:assert/strict';
import {readFileSync, rmSync} from 'node:fs';
import {join} from 'node:path';
import {before, describe, it} from 'node:test';
import {gatherBoundaryCases} from './boundary_corpus.mjs';
import {assertBoundaryCoverage} from './boundary_coverage.mjs';
import {TURN_WEIGHTS} from './boundary_families_input.mjs';
import {formatBoundaryCase, parseBoundaryCase, parseBoundaryIndex, writeBoundary} from './boundary_format.mjs';
import {AS_GIVEN_DEGENERATE_HOLE, PINNED_UNDER_FLOOR, prepareRaw, setsDegenerateExtent} from './boundary_probe.mjs';
import {proveBoundary} from './boundary_proof.mjs';
import {gatherBoundary, loopsOf, recordBoundaryCase} from './boundary_record.mjs';
import {TWO_BELOW_PLACES, boundaryId, boundaryPath, reversedWeights} from './boundary_shapes.mjs';
import {writeUnder} from './corpus.mjs';
import {BOUNDARY_DIRECTORY} from './data_sets.mjs';
import {around, aroundTwoBelow, leastHolding} from './double_bits.mjs';
import {
    ENVELOPE_CUTS, ROOT, dropFirst, emptyDirectory, plantedCopy, refusesEachCut, rewrite,
} from './oracle_test_support.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {readPinnedSources} from './upstream_checkout.mjs';
import {loadUpstream} from './upstream_modules.mjs';

describe('the boundary data', () => {
    const TRIANGLE = 'canonicalisation/triangle';
    const SQUARE_SIDE = 'extent/side_2_pow_1022';
    let upstream;
    let gathered;
    let written;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        gathered = gatherBoundary(upstream);
        written = emptyDirectory('boundary');
        writeBoundary(gathered, join(written, BOUNDARY_DIRECTORY));
    });

    const planted = plant => plantedCopy(written, 'boundary-plant', plant);
    const failuresOf = copy => proveBoundary(upstream, copy);
    const plantedFile = (path, change) => failuresOf(planted(directory =>
        rewrite(directory, `${BOUNDARY_DIRECTORY}/${path}`, change)));
    const recordNamed = id => gathered.records.find(({item}) => boundaryId(item) === id);
    const fileOf = id => boundaryPath(recordNamed(id).item);
    const writtenText = path => readFileSync(join(written, BOUNDARY_DIRECTORY, path), 'utf8');
    const without = keep => gathered.records.filter(keep);
    const replacing = (id, change) =>
        gathered.records.map(record => boundaryId(record.item) === id ? change(record) : record);

    it('proves the unplanted data', () => {
        assert.deepEqual(failuresOf(written), []);
    });

    it('classes the 13 diagnostic kinds as decision 46 does', () => {
        const informational = gathered.index.blocking.filter(({blocking}) => !blocking).map(({kind}) => kind);
        assert.deepEqual(informational, ['winding-normalised', 'vertices-canonicalised', 'coaxial-completion',
            'causality-violation', 'holed-unculled-self-loop']);
        assert.equal(gathered.index.blocking.length, 13);
    });

    it('fails on a changed result, a missing file, a surplus file and a changed index', () => {
        const changed = plantedFile(fileOf(SQUARE_SIDE),
            text => text.replace(/^unit_vertex 0 .*$/m, 'unit_vertex 0 7 7'));
        assert.ok(changed.includes(`boundary/${fileOf(SQUARE_SIDE)}: differs from the live gather`));
        const missing = failuresOf(planted(directory =>
            rmSync(join(directory, BOUNDARY_DIRECTORY, fileOf(SQUARE_SIDE)))));
        assert.ok(missing.includes(`missing: boundary/${fileOf(SQUARE_SIDE)}`));
        const surplus = failuresOf(planted(directory =>
            writeUnder(directory, `${BOUNDARY_DIRECTORY}/extent/planted.boundary`, 'planted\n')));
        assert.ok(surplus.includes('surplus: boundary/extent/planted.boundary'));
        const indexed = plantedFile('index.txt',
            text => text.replace(/^cases (\d+)$/m, (_line, count) => `cases ${count - 1}`));
        assert.ok(indexed.some(failure => failure.startsWith('boundary/index.txt: ')));
    });

    describe('the coverage of decision 56', () => {
        const fails = (records, pattern) => assert.throws(() => assertBoundaryCoverage(records), pattern);
        const reversedHole = ({outcome}) => 'prepared' in outcome
            && outcome.prepared.loopMaps.some(({reversed}, k) => reversed && k > 0);
        const sees = fact => ({observed}) => !observed.includes(fact);

        it('fails where a fact has no case', () => {
            fails(without(({outcome}) => outcome.refusal?.kind !== 'weight-ratio'), /no refusal weight-ratio none/);
            fails(without(({item}) => item.family !== 'extent'),
                /issue_half_side_4_4e307 is not refused as extent-out/);
            fails(without(sees('contact')), /never seen to give contact/);
            fails(without(sees(PINNED_UNDER_FLOOR)), /never seen to give pinned-under-floor/);
            fails(without(sees(AS_GIVEN_DEGENERATE_HOLE)), /never seen to give as-given-degenerate-hole/);
            fails(without(record => !reversedHole(record)), /no hole is reversed/);
            fails(without(({item}) => item.name !== 'staircase_above_the_floor'), /does not keep every vertex/);
        });

        it('fails where an extent row is not what its name says, whatever the flag', () => {
            const preparedFlagged = replacing('extent/side_first_flagged',
                record => ({...record, outcome: recordNamed('extent/side_below_first_flagged').outcome}));
            fails(preparedFlagged, /side_first_flagged is not refused as extent-out-of-range/);
            const flaggedCeiling = replacing('extent/side_2_pow_1022', record => ({...record, flagged: true}));
            fails(flaggedCeiling, /side_2_pow_1022 is not prepared with degenerate_extent clear/);
        });

        it('fails where the rows either side of a threshold do not differ as the bisection says', () => {
            const outcomeOf = id => recordNamed(id).outcome;
            const turnedBack = replacing('weight_door/turn_bar_below_1',
                record => ({...record, outcome: outcomeOf('weight_door/turn_bar_at')}));
            fails(turnedBack, /turn_bar_below_2, turn_bar_below_1, turn_bar_at: not alike/);
            const ratioAlike = replacing('weight_door/ratio_floor_default_above',
                record => ({...record, outcome: outcomeOf('weight_door/ratio_floor_default_below')}));
            fails(ratioAlike, /ratio_floor_default_below, ratio_floor_default_above: the rows do not differ/);
        });
    });

    it('fails where the solve disagrees with the boundary', () => {
        const solving = solve => ({...upstream, core: {...upstream.core, solveSkeleton: solve}});
        const refusing = solving(() => {
            throw new upstream.core.SkeletonInputRefusal('weight-count', 'planted');
        });
        const ratio = recordNamed('weight_door/ratio_floor_default_above').item;
        assert.throws(() => recordBoundaryCase(refusing, ratio), /refuse differently/);
        const weighing = solving((vertices, options) =>
            ({...upstream.core.solveSkeleton(vertices, options), weights: [7]}));
        assert.throws(() => recordBoundaryCase(weighing, recordNamed(TRIANGLE).item), /the solve has other weights/);
        const merged = solving((vertices, options) =>
            ({...upstream.core.solveSkeleton(vertices, options), loopMaps: null}));
        assert.throws(() => recordBoundaryCase(merged, recordNamed(TRIANGLE).item),
            /no loop maps but the outline does not cross/);
    });

    it('fails the gather where the roster is not decision 55\'s 93 cases', () => {
        const {fixtures} = upstream;
        const short = {...upstream, fixtures: {...fixtures, FULL_CORPUS: fixtures.FULL_CORPUS.slice(1)}};
        assert.throws(() => gatherBoundaryCases(short), /the roster holds 92 cases and 21 holed, not 93 and 21/);
    });

    describe('what upstream is asked and seen to do', () => {
        const watched = () => [upstream.loops.findLoopConflict, upstream.loops.isDegenerateHole,
            upstream.canonicalisation.canonicalisePolygon];
        const holed = () => recordNamed('loop_conflicts/contact_outline_hole').item;
        const preparing = prepare => ({...upstream, boundary: {...upstream.boundary, prepareBoundary: prepare}});

        it('puts back what it watched, after an answer and after a failure', () => {
            const before = watched();
            prepareRaw(upstream, holed());
            assert.deepEqual(watched(), before);
            const failing = preparing(() => {
                throw new Error('planted');
            });
            assert.throws(() => prepareRaw(failing, holed()), /planted/);
            assert.deepEqual(watched(), before);
        });

        it('fails where the boundary changes its input, whether it answers or refuses', () => {
            const mutating = refuses => preparing(request => {
                request.vertices.push({x: 0, y: 0});
                if (refuses) throw new upstream.core.SkeletonInputRefusal('weight-count', 'planted');
                return upstream.boundary.prepareBoundary(request, []);
            });
            assert.throws(() => prepareRaw(mutating(false), holed()), /mutated its input/);
            assert.throws(() => prepareRaw(mutating(true), holed()), /mutated its input/);
        });

        it('fails where a probe of the extent is refused', () => {
            assert.throws(() => setsDegenerateExtent(upstream, {vertices: [], options: {}}),
                /upstream refuses a probe: too-few-vertices/);
        });
    });

    /** A case's loops in the one unit space that upstream normalises them to. */
    function unitLoopsOf(id) {
        const loops = loopsOf(recordNamed(id).item);
        const normalisation = upstream.numeric.makeSkeletonNormalisation(loops.flat());
        return loops.map(loop => upstream.numeric.normalisePolygon(loop, normalisation));
    }
    const PLACES = TWO_BELOW_PLACES.slice(1);

    it('holds a turn sine at the bar and one ulp either side', () => {
        const {makeBasis, crossProduct, minWeightTurnSine} = upstream.numeric;
        const sines = PLACES.map(place => {
            const [, hole] = unitLoopsOf(`weight_door/turn_bar_${place}`);
            return Math.abs(crossProduct(makeBasis(hole[0], hole[1]), makeBasis(hole.at(-1), hole[0])));
        });
        const slowest = Math.min(...TURN_WEIGHTS);
        const stepOverSlowest = (Math.max(...TURN_WEIGHTS) - slowest) / slowest;
        assert.deepEqual(sines, around(minWeightTurnSine(upstream.core.SKELETON_NOISE_FLOOR, stepOverSlowest)));
    });

    it('holds a near contact at the floor and one ulp either side', () => {
        /** The vertices of `slotted`: the spike's apex, and the two ends of the slot's floor. */
        const [apex, floorStart, floorEnd] = [9, 3, 4];
        const distances = PLACES.map(place => {
            const [outline] = unitLoopsOf(`outline_rules/near_contact_${place}`);
            return upstream.numeric.distanceToSegment(outline[apex], outline[floorStart], outline[floorEnd]);
        });
        assert.deepEqual(distances, around(upstream.core.SKELETON_NOISE_FLOOR));
    });

    it('removes the lower of two vertices whose deviations are the same', () => {
        const [unit] = unitLoopsOf('canonicalisation/equal_deviations');
        const deviationOf = i => upstream.numeric.distanceToSupportingLine(unit[i], unit[i - 1], unit[i + 1]);
        const [lowerTied, upperTied] = [2, 3];
        assert.equal(deviationOf(lowerTied), deviationOf(upperTied));
        assert.deepEqual(recordNamed('canonicalisation/equal_deviations').forSolve.indexRemap, [0, 1, -1, 2, 3, 4]);
    });

    it('finds the least double that holds on the bit patterns, and refuses ends that do not switch', () => {
        const bar = 1 + 2 ** -40;
        assert.equal(leastHolding(1, 2, value => value >= bar), bar);
        assert.throws(() => leastHolding(1, 2, () => false), /no switch/);
        assert.throws(() => leastHolding(1, 2, () => true), /no switch/);
        assert.deepEqual(aroundTwoBelow(1), [1 - 2 ** -52, 1 - 2 ** -53, 1, 1 + 2 ** -52]);
    });

    it('reverses weights as the loop map does: edge j takes edge m - 2 - j', () => {
        assert.deepEqual(reversedWeights([1, 2, 3, 4]), [3, 2, 1, 4]);
    });

    const CUTS = {
        ...ENVELOPE_CUTS,
        'an unknown format number': [
            text => text.replace('skeleton_boundary 1', 'skeleton_boundary 2'), /'2' where '1' belongs/],
        'an unknown outcome': [text => text.replace('outcome prepared', 'outcome solved'), /no outcome 'solved'/],
        'an unknown outline predicate': [
            text => text.replace(/^outline .*$/m, 'outline 1 round'), /no outline predicate 'round'/],
        'an unknown for_solve word': [
            text => text.replace('for_solve solved', 'for_solve prepared'), /no for_solve 'prepared'/],
        'a for_solve count that is short': [
            text => text.replace(/^for_solve solved 3/m, 'for_solve solved 2'),
            /expected 'for_solve_remap', found 'for_solve_vertex 2 /],
        'a missing unit vertex': [
            text => text.replace(/^unit_vertex 2 .*\n/m, ''), /expected 'unit_vertex', found 'exterior_weights /],
        'a missing outline': [text => text.replace(/^outline .*\n/m, ''), /expected 'outline', found 'for_solve /],
        'a missing for_solve': [
            text => text.replace(/^for_solve[\s\S]*(?=^end$)/m, ''), /expected 'for_solve', found 'end'/],
    };
    refusesEachCut('refuses', CUTS, () => writtenText(fileOf(TRIANGLE)), parseBoundaryCase);

    it('refuses the records of a single loop in a holed case', () => {
        const text = writtenText(fileOf('winding/outline_cw_hole_a_cw_hole_b_cw_normalise'));
        for (const line of ['outline 0', 'for_solve solved 0 0 0 0 0']) {
            const carrying = text.replace(/^end$/m, `${line}\nend`);
            assert.notEqual(carrying, text);
            assert.throws(() => parseBoundaryCase(carrying), /expected 'end', found '(outline|for_solve) /);
        }
    });

    const INDEX_CUTS = {
        'an unknown outline predicate': [
            text => text.replace(/^cases /m, 'corpus_outline single square 1 round\ncases '),
            /no outline predicate 'round'/],
        'a corpus outline of no predicate': [
            text => text.replace(/^cases /m, 'corpus_outline single square 0\ncases '), /holds no predicate/],
        'a missing blocking line': [
            dropFirst('blocking'), /'vertices_canonicalised' where 'winding_normalised' belongs/],
        'a kind that is none of the 13': [
            text => text.replace('blocking step_failure ', 'blocking step_fail '),
            /'step_fail' where 'step_failure' belongs/],
        'no last blocking line': [
            text => text.replace(/^blocking holed_unculled_self_loop .*\n/m, ''), /expected 'blocking', found /],
    };
    refusesEachCut('refuses an index with', INDEX_CUTS, () => writtenText('index.txt'), parseBoundaryIndex);

    it('reads with LF or CRLF, and writes again what it read', () => {
        const text = writtenText(fileOf(TRIANGLE));
        const read = parseBoundaryCase(text);
        assert.deepEqual(parseBoundaryCase(text.replaceAll('\n', '\r\n')), read);
        const {vertices, options, outcome, forSolve} = read;
        assert.equal(formatBoundaryCase({item: {vertices, options}, outcome, forSolve}), text);
    });
});
